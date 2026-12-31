#!/usr/bin/env python3
"""Fail-closed second-decoder confirmation runner for validation-87
(D-2ND-1, bench/decisions/D-2ND-1.md). Stdlib only, streaming 1 MiB.

Refuses (exit 2, nothing decoded) unless ALL hold:
- manifest: exactly 87 tracks = 83 FLAC + 4 WAV, every track has
  frames/pcm_bytes/pcm_sha256/canonical_identity_sha256/distributed_sha256,
  canonical test vector passes;
- decision record file present and its sha256 == --decision-sha256
  (D-2ND-1 recorded pre-run);
- competitor pins: flac-5/flac-8/flac-8pe-p0 complete (url https, sha256,
  licence_text_sha256, binary_sha256, version_output, version 1.5.0) and
  mutually identical artefact fields;
- tool pins: flac_decoder + ffmpeg + ffprobe complete (binary_sha256,
  version, version_output); flac_decoder.binary_sha256 must equal the
  FLAC competitor pin binary (same pinned build, docs/PUBLIC_BENCHMARK.md);
- decoder binaries on disk hash to their pins, --version output matches
  pin verbatim (checked in run mode only);
- MemAvailable >= --min-mem-available-mib (default 900, wave397 guard).

Run mode per track: assert distributed_sha256 of the fetched file BEFORE
decode (mismatch = ERROR row + stop, never re-record), stream-decode with
pinned decoder only (FLAC: flac -d --force-raw-format --endian=little
--sign=signed -c, never -F, MD5 check on; WAV: pinned ffmpeg raw
s16le/s24le, no resample/dither flags), assert shape from STREAMINFO
(FLAC) / ffprobe (WAV), pcm_bytes == frames*channels*bits/8, PCM MD5 ==
STREAMINFO MD5 (FLAC), emit confirmation-row JSONL
(bench/confirmation-row.schema.json). Identity hash
header uses manifest frames; frames_match is asserted separately, so a
frame-count mismatch can never yield CONFIRMED. Any non-CONFIRMED row or
count/set mismatch => exit 1. This runner never writes the manifest.
"""
import argparse, hashlib, json, os, subprocess, sys, tempfile

CHUNK = 1 << 20
PREFIX = bytes.fromhex("666c69747a736f756e642d63616e6f6e6963616c2d70636d2f3100")
HEX64 = lambda s: isinstance(s, str) and len(s) == 64 and all(c in "0123456789abcdef" for c in s)

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(CHUNK), b""): h.update(b)
    return h.hexdigest()

def mem_available_mib():
    try:
        for line in open("/proc/meminfo"):
            if line.startswith("MemAvailable:"):
                return int(line.split()[1]) // 1024
    except OSError: pass
    return None

def parse_streaminfo(path):
    """Minimal fail-closed FLAC STREAMINFO parser (first metadata block)."""
    with open(path, "rb") as f: head = f.read(4 + 4 + 34)
    if len(head) < 42 or head[:4] != b"fLaC": raise ValueError("not FLAC (no fLaC marker)")
    block_type, length = head[4] & 0x7F, int.from_bytes(head[5:8], "big")
    if block_type != 0 or length != 34: raise ValueError("first block not STREAMINFO/34")
    si = head[8:42]
    rate = int.from_bytes(si[10:13], "big") >> 4
    channels = ((si[12] >> 1) & 0x7) + 1
    bits = (((si[12] & 1) << 4) | (si[13] >> 4)) + 1
    total = int.from_bytes(si[13:18], "big") & ((1 << 36) - 1)
    return {"sample_rate": rate, "channels": channels, "bits": bits,
            "total_samples": total, "md5": si[18:34].hex()}

def identity_hasher(rate, channels, bits, frames):
    h = hashlib.sha256(); h.update(PREFIX)
    for v in (rate, channels, bits, frames): h.update(v.to_bytes(8, "big"))
    return h

def test_vector(manifest):
    tv = manifest["canonical_pcm"]["canonical_identity_sha256"]["test_vector"]
    pcm = bytes.fromhex(tv["pcm_hex"])
    if hashlib.sha256(pcm).hexdigest() != tv["pcm_sha256"]: return False
    h = identity_hasher(tv["sample_rate"], tv["channels"], tv["bits"], tv["frames"])
    h.update(pcm); return h.hexdigest() == tv["canonical_identity_sha256"]

def validate(manifest, pins, tool_pins, decision_path, decision_sha):
    """Return list of refusal reasons; empty = may run."""
    errs = []
    tracks = manifest.get("tracks", [])
    flac = [t for t in tracks if t.get("distributed_format") == "FLAC"]
    wav = [t for t in tracks if t.get("distributed_format") == "WAV"]
    if (len(tracks), len(flac), len(wav)) != (87, 83, 4):
        errs.append(f"track counts {len(tracks)}/{len(flac)}/{len(wav)} != 87/83/4")
    if len({t.get("id") for t in tracks}) != len(tracks): errs.append("duplicate track ids")
    for t in tracks:
        for f in ("frames", "pcm_bytes", "pcm_sha256", "canonical_identity_sha256", "distributed_sha256"):
            if not t.get(f): errs.append(f"{t.get('id')}: {f} null")
        if t.get("frames") and t["pcm_bytes"] != t["frames"] * t["channels"] * t["bits"] // 8:
            errs.append(f"{t['id']}: pcm_bytes != frames*channels*bits/8")
        if t.get("wasted_bits") not in (0, None): errs.append(f"{t['id']}: wasted_bits != 0")
    try:
        if not test_vector(manifest): errs.append("canonical test vector FAILS")
    except Exception as e: errs.append(f"canonical test vector unreadable: {e}")
    if not decision_path or not decision_sha:
        errs.append("D-2ND-1 decision record + sha256 required pre-run")
    elif not os.path.isfile(decision_path): errs.append("decision record file missing")
    elif sha256_file(decision_path) != decision_sha: errs.append("decision record sha256 mismatch")
    rows = pins.get("pins", {})
    artefact = None
    for rid in ("flac-5", "flac-8", "flac-8pe-p0"):
        r = rows.get(rid, {})
        for f in ("url", "sha256", "licence_text_sha256", "binary_sha256", "version_output"):
            if not r.get(f): errs.append(f"pin {rid}: {f} null")
        if r.get("url") and not r["url"].startswith("https://"): errs.append(f"pin {rid}: url not https")
        if r.get("version") != "1.5.0": errs.append(f"pin {rid}: version != 1.5.0")
        for f in ("sha256", "licence_text_sha256", "binary_sha256"):
            if r.get(f) and not HEX64(r[f]): errs.append(f"pin {rid}: {f} not hex64")
        cur = tuple(r.get(f) for f in ("url", "sha256", "licence_text_sha256",
                                       "binary_sha256", "version_output"))
        if artefact is None: artefact = cur
        elif cur != artefact: errs.append(f"pin {rid}: artefact differs from flac-5")
    for name in ("flac_decoder", "ffmpeg", "ffprobe"):
        tp = (tool_pins or {}).get(name, {})
        for f in ("binary_sha256", "version", "version_output"):
            if not tp.get(f): errs.append(f"tool pin {name}: {f} null/missing")
        if tp.get("binary_sha256") and not HEX64(tp["binary_sha256"]):
            errs.append(f"tool pin {name}: binary_sha256 not hex64")
    if (tool_pins or {}).get("flac_decoder", {}).get("version") not in (None, "1.5.0"):
        errs.append("tool pin flac_decoder: version != 1.5.0")
    fd = (tool_pins or {}).get("flac_decoder", {}).get("binary_sha256")
    if fd and rows.get("flac-5", {}).get("binary_sha256") and fd != rows["flac-5"]["binary_sha256"]:
        errs.append("flac_decoder binary != FLAC competitor pin binary (must be same pinned build)")
    return errs

def check_binary(path, pin, version_argv):
    if not path or not os.path.isfile(path): return f"binary missing: {path}"
    if sha256_file(path) != pin["binary_sha256"]: return f"binary sha256 != pin: {path}"
    out = subprocess.run([path] + version_argv, capture_output=True, timeout=60)
    got = (out.stdout + out.stderr).decode("utf-8", "replace").strip()
    if got != pin["version_output"].strip(): return f"version_output mismatch: {path}: {got!r}"
    return None

def error_row(t, why, dist_match=True):
    fmt = t["distributed_format"]
    return {"schema": "flitzsound-second-decoder-confirmation/1", "track_id": t["id"],
            "distributed_format": fmt, "distributed_sha256": t["distributed_sha256"],
            "distributed_sha256_match": dist_match,
            "first_decoder": {"name": "ffmpeg-native-flac" if fmt == "FLAC" else "own-riff-parser",
                              "version": "9.1" if fmt == "FLAC" else "wave394",
                              "binary_sha256": None, "pinned": False},
            "sample_rate": t["sample_rate"], "channels": t["channels"], "bits": t["bits"],
            "status": "ERROR", "decode_argv": [], "frames": 0, "pcm_bytes": 0,
            "pcm_sha256": "0" * 64, "canonical_identity_sha256": "0" * 64,
            "pcm_sha256_match": False, "canonical_identity_sha256_match": False,
            "frames_match": False, "pcm_bytes_match": False, "streaminfo_md5": None,
            "pcm_md5": "0" * 32, "streaminfo_md5_match": None, "decoder_exit_code": -1,
            "stderr_sha256": hashlib.sha256(why.encode()).hexdigest(),
            "second_decoder": {"name": "not-run", "version": "not-run",
                               "binary_sha256": None, "pinned": False}}

def decode_track(t, audio_path, flac_bin, ffmpeg_bin, ffprobe_bin, tool_pins):
    fmt = t["distributed_format"]
    dist_match = sha256_file(audio_path) == t["distributed_sha256"]
    row = {"schema": "flitzsound-second-decoder-confirmation/1", "track_id": t["id"],
           "distributed_format": fmt, "distributed_sha256": t["distributed_sha256"],
           "distributed_sha256_match": dist_match,
           "first_decoder": {"name": "ffmpeg-native-flac" if fmt == "FLAC" else "own-riff-parser",
                             "version": "9.1" if fmt == "FLAC" else "wave394", "binary_sha256": None, "pinned": False},
           "sample_rate": t["sample_rate"], "channels": t["channels"], "bits": t["bits"]}
    if not dist_match:
        return error_row(t, "distributed sha mismatch; not decoded", dist_match=False)
    if fmt == "FLAC":
        si = parse_streaminfo(audio_path)
        if (si["sample_rate"], si["channels"], si["bits"]) != (t["sample_rate"], t["channels"], t["bits"]):
            raise ValueError(f"{t['id']}: STREAMINFO shape != manifest")
        if si["total_samples"] and si["total_samples"] != t["frames"]:
            raise ValueError(f"{t['id']}: STREAMINFO total_samples != manifest frames")
        argv = [flac_bin, "-d", "--force-raw-format", "--endian=little", "--sign=signed", "-c", audio_path]
        dec = {"name": "flac", "version": tool_pins["flac_decoder"]["version"],
               "binary_sha256": tool_pins["flac_decoder"]["binary_sha256"], "pinned": True}
        streaminfo_md5 = si["md5"]
    else:
        probe = subprocess.run([ffprobe_bin, "-v", "error", "-select_streams", "a:0",
                                "-show_entries", "stream=sample_rate,channels,bits_per_raw_sample",
                                "-of", "json", audio_path], capture_output=True, timeout=120)
        st = json.loads(probe.stdout)["streams"][0]
        if (int(st["sample_rate"]), int(st["channels"]), int(st["bits_per_raw_sample"])) != \
           (t["sample_rate"], t["channels"], t["bits"]):
            raise ValueError(f"{t['id']}: ffprobe shape != manifest")
        argv = [ffmpeg_bin, "-v", "error", "-i", audio_path, "-map", "0:a:0",
                "-c:a", f"pcm_s{t['bits']}le", "-f", f"s{t['bits']}le", "-"]
        dec = {"name": "ffmpeg", "version": tool_pins["ffmpeg"]["version"],
               "binary_sha256": tool_pins["ffmpeg"]["binary_sha256"], "pinned": True}
        streaminfo_md5 = None
    pcm_h, md5_h = hashlib.sha256(), hashlib.md5()
    id_h = identity_hasher(t["sample_rate"], t["channels"], t["bits"], t["frames"])
    nbytes, stderr = 0, b""
    with tempfile.TemporaryFile() as errf:
        p = subprocess.Popen(argv, stdout=subprocess.PIPE, stderr=errf)
        while True:
            b = p.stdout.read(CHUNK)
            if not b: break
            pcm_h.update(b); md5_h.update(b); id_h.update(b); nbytes += len(b)
        rc = p.wait(); errf.seek(0); stderr = errf.read()
    frame_bytes = t["channels"] * t["bits"] // 8
    frames = nbytes // frame_bytes if nbytes % frame_bytes == 0 else -1
    row.update(second_decoder=dec, decode_argv=argv, frames=max(frames, 0), pcm_bytes=nbytes,
               pcm_sha256=pcm_h.hexdigest(), canonical_identity_sha256=id_h.hexdigest(),
               pcm_sha256_match=pcm_h.hexdigest() == t["pcm_sha256"],
               canonical_identity_sha256_match=id_h.hexdigest() == t["canonical_identity_sha256"],
               frames_match=frames == t["frames"], pcm_bytes_match=nbytes == t["pcm_bytes"],
               streaminfo_md5=streaminfo_md5, pcm_md5=md5_h.hexdigest(),
               streaminfo_md5_match=(md5_h.hexdigest() == streaminfo_md5) if fmt == "FLAC" else None,
               decoder_exit_code=rc, stderr_sha256=hashlib.sha256(stderr).hexdigest())
    ok = rc == 0 and all(row[k] for k in ("pcm_sha256_match", "canonical_identity_sha256_match",
                                          "frames_match", "pcm_bytes_match")) \
        and (fmt == "WAV" or row["streaminfo_md5_match"])
    row["status"] = "CONFIRMED" if ok else "MISMATCH"
    return row

def main():
    ap = argparse.ArgumentParser()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ap.add_argument("--manifest", default=os.path.join(root, "bench/corpus-public.validation87.draft.json"))
    ap.add_argument("--pins", default=os.path.join(root, "bench/competitor-pins.draft.json"))
    ap.add_argument("--tool-pins", default=os.path.join(root, "bench/tool-pins.draft.json"))
    ap.add_argument("--decision", default=os.path.join(root, "bench/decisions/D-2ND-1.md"))
    ap.add_argument("--decision-sha256")
    ap.add_argument("--audio-dir"); ap.add_argument("--out"); ap.add_argument("--header-out")
    ap.add_argument("--flac-bin"); ap.add_argument("--ffmpeg-bin"); ap.add_argument("--ffprobe-bin")
    ap.add_argument("--min-mem-available-mib", type=int, default=900)
    ap.add_argument("--dry-validate", action="store_true", help="validate inputs only; decode nothing")
    ap.add_argument("--self-test", action="store_true")
    a = ap.parse_args()
    if a.self_test: return self_test()
    if not a.dry_validate and not (a.audio_dir and a.out and a.header_out):
        print(json.dumps({"refused": True, "reasons":
              ["run mode requires --audio-dir, --out and --header-out"]})); return 2
    try:
        manifest = json.load(open(a.manifest)); pins = json.load(open(a.pins))
    except (OSError, ValueError) as e:
        print(json.dumps({"refused": True, "reasons": [f"input unreadable: {e}"]})); return 2
    tool_pins = json.load(open(a.tool_pins)) if a.tool_pins else {}
    errs = validate(manifest, pins, tool_pins, a.decision, a.decision_sha256)
    mem = mem_available_mib()
    if mem is not None and mem < a.min_mem_available_mib:
        errs.append(f"MemAvailable {mem} MiB < guard {a.min_mem_available_mib} MiB")
    if errs:
        print(json.dumps({"refused": True, "reasons": errs}, indent=1)); return 2
    if a.dry_validate:
        print(json.dumps({"refused": False, "dry_validate": "PASS", "mem_available_mib": mem})); return 0
    for path, name, vargv in ((a.flac_bin, "flac_decoder", ["--version"]),
                              (a.ffmpeg_bin, "ffmpeg", ["-version"]),
                              (a.ffprobe_bin, "ffprobe", ["-version"])):
        e = check_binary(path, tool_pins[name], vargv)
        if e: print(json.dumps({"refused": True, "reasons": [e]})); return 2
    rows = []
    for t in manifest["tracks"]:
        # audio-dir layout: raw distributed files <id>.flac/.wav. NOTE landed
        # fetch_corpus deletes raw FLAC after decode (raw = <path>.download,
        # transient) and places WAV as-is, so confirmation needs its own
        # fetch/keep-raw step; .wav.download accepted for a keep-raw fetch.
        cand = [os.path.join(a.audio_dir, t["id"] + ext)
                for ext in (".flac", ".wav", ".wav.download")]
        path = next((c for c in cand if os.path.isfile(c)), None)
        if not path:
            print(json.dumps({"refused": True, "reasons": [f"audio missing for {t['id']}"]})); return 2
        try:
            rows.append(decode_track(t, path, a.flac_bin, a.ffmpeg_bin, a.ffprobe_bin, tool_pins))
        except Exception as e:  # shape/probe/parser failure: retain ERROR row, stop
            rows.append(error_row(t, f"{type(e).__name__}: {e}"))
        if rows[-1]["status"] == "ERROR": break
    with open(a.out, "w") as f:
        for r in rows: f.write(json.dumps(r, sort_keys=True) + "\n")
    header = {"schema": "flitzsound-second-decoder-confirmation-header/1",
              "manifest_sha256": sha256_file(a.manifest), "pins_sha256": sha256_file(a.pins),
              "tool_pins_sha256": sha256_file(a.tool_pins), "decision_sha256": a.decision_sha256,
              "runner_sha256": sha256_file(os.path.abspath(__file__)),
              "rows": len(rows), "confirmed": sum(r["status"] == "CONFIRMED" for r in rows)}
    json.dump(header, open(a.header_out, "w"), indent=1, sort_keys=True)
    ok = len(rows) == 87 and header["confirmed"] == 87
    print(json.dumps(header)); return 0 if ok else 1

def self_test():
    # canonical vector (values from landed manifest, checked in dry-validate too)
    pcm = bytes.fromhex("000102030405060708090a0b")
    h = identity_hasher(44100, 2, 16, 3); h.update(pcm)
    assert h.hexdigest() == "d29692f88ca08a64ec7272b182b78d94fb620e936208a8529efcf7f46861e518"
    # synthetic STREAMINFO: 44100/2/16, total 3, md5 = 00..0f
    si = bytearray(34); si[10:13] = ((44100 << 4) | (1 << 1) | 0).to_bytes(3, "big")
    si[13] = (15 << 4) | 0; si[14:18] = (3).to_bytes(4, "big"); si[18:34] = bytes(range(16))
    # fix bit packing: bits-1=15 spans si[12] low bit + si[13] high nibble
    si[12] = (si[12] & 0xFE) | ((15 >> 4) & 1); si[13] = ((15 & 0xF) << 4)
    with tempfile.NamedTemporaryFile(delete=False) as f:
        f.write(b"fLaC" + bytes([0x80]) + (34).to_bytes(3, "big") + bytes(si)); path = f.name
    got = parse_streaminfo(path); os.unlink(path)
    assert (got["sample_rate"], got["channels"], got["bits"], got["total_samples"]) == (44100, 2, 16, 3), got
    assert got["md5"] == bytes(range(16)).hex()
    # refusal: empty inputs must refuse, never pass
    assert validate({"tracks": [], "canonical_pcm": {}}, {}, {}, None, None)
    print("self-test PASS (canonical vector, STREAMINFO parser, empty-input refusal)")
    return 0

if __name__ == "__main__": sys.exit(main())
