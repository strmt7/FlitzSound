#!/usr/bin/env python3
"""Exact-flagged sparse-PCM lane: prototype container (docs/CODEC.md).

This is the implementable form of the sparse-PCM portfolio lane, kept
outside the normative .fls format until a format revision bundles it:
the encoder trials each applicable sparse/quantized transform
(tools/sparse_pcm_probe.py LANES), encodes the transformed PCM with the
current codec, and emits whichever is smallest in *complete container
bytes* -- plain (flag 0, the untransformed .fls payload) or a lane
(flag 1 + lane id + parameters + transformed .fls payload).  Admission
is exact: a lane is chosen only if its charged total, header included,
is below the plain total, so clean material regresses by at most the
container header (and by zero once the flag lives in the format).

Container layout (prototype, not .fls):
  magic "FSPC1\\n", u32le header length, JSON header, .fls payload.
Header: {lane, params, sr, bps, channels, samples}.  The JSON header
is deliberately wasteful (w lists as text); the probe charges the
compact format side bits, this container charges its real bytes, so
container wins reported here are conservative lower bounds.

Usage:
  sparse_pcm_lane.py encode --codec /path/to/flitzsound [--effort 5]
                     [--lanes grid512,mulaw,...] in.wav out.fspc
  sparse_pcm_lane.py decode --codec /path/to/flitzsound in.fspc out.wav
  sparse_pcm_lane.py info in.fspc
"""
import argparse
import json
import os
import struct
import subprocess
import sys
import tempfile

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sparse_pcm_probe as probe

MAGIC = b"FSPC1\n"
DEFAULT_LANES = ("grid128,grid256,grid512,grid1024,grid512cap3,"
                 "gcd512,dict,mulaw,alaw,decim,mono")


def invert(lane, params, q, channels):
    """Reconstruct original PCM from transformed PCM + header params."""
    if lane == "plain":
        return q
    if lane.startswith("grid"):
        w = np.array(params["w"], dtype=np.int64)
        scales = (1 << w).astype(np.int64)
        return probe.invert_block_scale(q, params["block"], scales)
    if lane.startswith("gcd"):
        g = np.array(params["g"], dtype=np.int64)
        scales = np.where(g == 0, 1, g).astype(np.int64)
        return probe.invert_block_scale(q, params["block"], scales)
    if lane == "dict":
        vals = np.array(params["values"], dtype=np.int64)
        return vals[(q + len(vals) // 2).ravel()].reshape(q.shape)
    if lane in ("mulaw", "alaw"):
        lv = np.array(probe.mulaw_levels() if lane == "mulaw"
                      else probe.alaw_levels(), dtype=np.int64)
        return lv[(q // 128 + len(lv) // 2).ravel()].reshape(q.shape)
    if lane == "decim":
        mode, factor = params["mode"], params["factor"]
        if mode == "repeat":
            return np.repeat(q, factor, axis=0)
        if mode == "zero":
            out = np.zeros((len(q) * 2, q.shape[1]), dtype=np.int64)
            out[0::2] = q
            return out
        out = np.empty((len(q) * 2, q.shape[1]), dtype=np.int64)
        out[0::2] = q
        out[1:-1:2] = (q[:-1] + q[1:]) // 2
        out[-1] = q[-1]
        return out
    if lane == "mono":
        z = np.zeros_like(q)
        mode = params["mode"]
        if mode == 0:
            return np.hstack([q, q])
        if mode == 1:
            return np.hstack([q, z])
        return np.hstack([z, q])
    raise ValueError(f"unknown lane {lane}")


def encode_payload(codec, effort, a, sr, bps, workdir, tag):
    wav = os.path.join(workdir, tag + ".wav")
    fls = os.path.join(workdir, tag + ".fls")
    probe.write_wav(wav, a, sr, bps)
    subprocess.run([codec, "encode", "--effort", str(effort), wav, fls],
                   check=True, stdout=subprocess.DEVNULL)
    with open(fls, "rb") as f:
        return f.read()


def container_bytes(header, payload):
    hj = json.dumps(header, separators=(",", ":")).encode()
    return MAGIC + struct.pack("<I", len(hj)) + hj + payload


def cmd_encode(args):
    a, sr, bps = probe.read_wav(args.infile)
    base_header = {"sr": sr, "bps": bps, "channels": a.shape[1],
                   "samples": len(a)}
    candidates = []
    with tempfile.TemporaryDirectory(prefix="fspc_") as workdir:
        payload = encode_payload(args.codec, args.effort, a, sr, bps,
                                 workdir, "plain")
        blob = container_bytes({**base_header, "lane": "plain",
                                "params": {}}, payload)
        candidates.append((len(blob), "plain", blob))
        for lane in args.lanes.split(","):
            got = probe.LANES[lane](a, bps)
            if got is None:
                continue
            q, _side_bits, inv, params = got
            assert np.array_equal(inv(q), a), f"{lane} inverse"
            payload = encode_payload(args.codec, args.effort, q, sr, bps,
                                     workdir, lane)
            blob = container_bytes({**base_header, "lane": lane,
                                    "params": params}, payload)
            candidates.append((len(blob), lane, blob))
    candidates.sort(key=lambda c: c[0])
    for size, lane, _ in sorted(candidates, key=lambda c: c[1]):
        print(f"{lane}: {size} bytes")
    size, lane, blob = candidates[0]
    with open(args.outfile, "wb") as f:
        f.write(blob)
    plain = next(s for s, l, _ in candidates if l == "plain")
    print(f"admitted {lane}: {size} bytes "
          f"({100.0 * (size - plain) / plain:+.2f}% vs plain container)")


def read_container(path):
    with open(path, "rb") as f:
        data = f.read()
    assert data.startswith(MAGIC), "bad magic"
    (hlen,) = struct.unpack("<I", data[len(MAGIC):len(MAGIC) + 4])
    start = len(MAGIC) + 4
    header = json.loads(data[start:start + hlen])
    return header, data[start + hlen:]


def cmd_decode(args):
    header, payload = read_container(args.infile)
    with tempfile.TemporaryDirectory(prefix="fspc_") as workdir:
        fls = os.path.join(workdir, "payload.fls")
        wav = os.path.join(workdir, "payload.wav")
        with open(fls, "wb") as f:
            f.write(payload)
        subprocess.run([args.codec, "decode", fls, wav], check=True,
                       stdout=subprocess.DEVNULL)
        q, sr, bps = probe.read_wav(wav)
    a = invert(header["lane"], header["params"], q, header["channels"])
    assert len(a) == header["samples"], "sample count mismatch"
    probe.write_wav(args.outfile, a, header["sr"], header["bps"])
    print(f"decoded lane={header['lane']} samples={len(a)} "
          f"channels={header['channels']} sr={header['sr']} "
          f"bps={header['bps']}")


def cmd_info(args):
    header, payload = read_container(args.infile)
    print(json.dumps({**header, "params": "...",
                      "payload_bytes": len(payload),
                      "total_bytes": os.path.getsize(args.infile)},
                     indent=1))


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("encode", "decode", "info"):
        p = sub.add_parser(name)
        p.add_argument("--codec", default="flitzsound")
        p.add_argument("--effort", type=int, default=5)
        p.add_argument("--lanes", default=DEFAULT_LANES)
        p.add_argument("infile")
        if name != "info":
            p.add_argument("outfile")
    args = ap.parse_args()
    {"encode": cmd_encode, "decode": cmd_decode,
     "info": cmd_info}[args.cmd](args)


if __name__ == "__main__":
    main()
