#!/usr/bin/env python3
"""FlitzSound benchmark harness.

Encodes every WAV in a corpus directory with FlitzSound (several efforts)
and with reference codecs via ffmpeg (FLAC, ALAC, WavPack, TTA), verifies
bit-exact round-trip for each, and reports complete file sizes. A codec
that fails verification is reported as FAILED, never silently dropped.

Usage:
    python3 tools/benchmark.py --corpus DIR --flitzsound build/flitzsound \
        [--efforts 3,6,9] [--json receipt.json]

Methodology rules live in docs/BENCHMARKS.md. Sizes are complete file
bytes; PCM size is frames*channels*bytes_per_sample from the WAV header.
"""
import argparse
import hashlib
import json
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def wav_pcm_info(path: Path):
    data = path.read_bytes()
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError(f"{path}: not WAV")
    pos = 12
    fmt = None
    pcm = None
    while pos + 8 <= len(data):
        chunk = data[pos:pos + 4]
        length = struct.unpack_from("<I", data, pos + 4)[0]
        body = data[pos + 8:pos + 8 + length]
        if chunk == b"fmt ":
            fmt = struct.unpack_from("<HHIIHH", body, 0)
        elif chunk == b"data":
            pcm = body
        pos += 8 + length + (length & 1)
    if fmt is None or pcm is None:
        raise ValueError(f"{path}: missing fmt/data")
    _, channels, rate, _, _, bits = fmt
    return {"channels": channels, "sample_rate": rate, "bits": bits,
            "pcm_bytes": len(pcm), "pcm_sha256": hashlib.sha256(pcm).hexdigest()}


def run(cmd):
    start = time.perf_counter()
    proc = subprocess.run(cmd, capture_output=True, text=True)
    elapsed = time.perf_counter() - start
    if proc.returncode != 0:
        raise RuntimeError(f"{' '.join(map(str, cmd))} failed: {proc.stderr.strip()}")
    return elapsed


def decode_pcm_sha256(ffmpeg_decode_cmd, tmp: Path, bits: int):
    """Decode to raw PCM via ffmpeg and hash it. Caller supplies input args."""
    raw = tmp / "decoded.raw"
    fmt = {8: "s8", 16: "s16le", 24: "s24le", 32: "s32le"}[bits]
    run(ffmpeg_decode_cmd + ["-f", fmt, "-y", str(raw)])
    return hashlib.sha256(raw.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--corpus", required=True)
    parser.add_argument("--flitzsound", required=True)
    parser.add_argument("--efforts", default="3,6,9")
    parser.add_argument("--json", default=None)
    args = parser.parse_args()

    corpus = sorted(Path(args.corpus).glob("*.wav"))
    if not corpus:
        sys.exit(f"no .wav files in {args.corpus}")
    efforts = [int(e) for e in args.efforts.split(",")]

    codecs = []
    for effort in efforts:
        codecs.append((f"flitzsound-{effort}", "flitz", effort))
    codecs += [("flac-8", "ffmpeg", ["-c:a", "flac", "-compression_level", "8"]),
               ("flac-5", "ffmpeg", ["-c:a", "flac", "-compression_level", "5"]),
               ("alac", "ffmpeg", ["-c:a", "alac"]),
               ("wavpack", "ffmpeg", ["-c:a", "wavpack", "-compression_level", "5"]),
               ("tta", "ffmpeg", ["-c:a", "tta"])]

    results = []
    with tempfile.TemporaryDirectory() as tmp_name:
        tmp = Path(tmp_name)
        for wav in corpus:
            info = wav_pcm_info(wav)
            row = {"file": wav.name, **info, "codecs": {}}
            for name, kind, spec in codecs:
                try:
                    if kind == "flitz":
                        encoded = tmp / "out.flsound"
                        elapsed = run([args.flitzsound, "encode", "--effort", str(spec),
                                       str(wav), str(encoded)])
                        decoded = tmp / "out.wav"
                        run([args.flitzsound, "decode", str(encoded), str(decoded)])
                        verified = wav_pcm_info(decoded)["pcm_sha256"] == info["pcm_sha256"]
                    else:
                        encoded = tmp / "out.bin"
                        elapsed = run(["ffmpeg", "-v", "error", "-y", "-i", str(wav),
                                       *spec, "-f", "matroska", str(encoded)])
                        sha = decode_pcm_sha256(
                            ["ffmpeg", "-v", "error", "-i", str(encoded)], tmp,
                            info["bits"])
                        verified = sha == info["pcm_sha256"]
                    row["codecs"][name] = {
                        "bytes": encoded.stat().st_size,
                        "percent_of_pcm": 100.0 * encoded.stat().st_size / info["pcm_bytes"],
                        "encode_seconds": elapsed,
                        "verified_lossless": verified,
                    }
                except Exception as exc:  # retain failures, never drop them
                    row["codecs"][name] = {"error": str(exc)}
            results.append(row)

    # Summary table.
    names = [c[0] for c in codecs]
    total_pcm = sum(r["pcm_bytes"] for r in results)
    print(f"corpus: {len(results)} files, {total_pcm} PCM bytes")
    print(f"{'codec':<16} {'total bytes':>12} {'% PCM':>8} {'vs flac-8':>10}  verified")
    flac_total = sum(r["codecs"]["flac-8"]["bytes"] for r in results
                     if "bytes" in r["codecs"].get("flac-8", {}))
    for name in names:
        entries = [r["codecs"][name] for r in results if "bytes" in r["codecs"].get(name, {})]
        if len(entries) != len(results):
            print(f"{name:<16} FAILED on {len(results) - len(entries)}/{len(results)} files "
                  f"(see receipt for errors)")
            continue
        total = sum(e["bytes"] for e in entries)
        verified = all(e["verified_lossless"] for e in entries)
        rel = 100.0 * (total - flac_total) / flac_total if flac_total else 0.0
        print(f"{name:<16} {total:>12} {100.0 * total / total_pcm:>7.2f}% "
              f"{rel:>+9.2f}%  {'yes' if verified else 'NO'}")

    if args.json:
        Path(args.json).write_text(json.dumps(
            {"corpus_files": [r["file"] for r in results], "results": results}, indent=2))
        print(f"receipt: {args.json}")


if __name__ == "__main__":
    main()
