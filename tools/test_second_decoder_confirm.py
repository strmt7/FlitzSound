#!/usr/bin/env python3
"""Tests for second_decoder_confirm: refusal on landed draft inputs,
ERROR-row schema validity, synthetic WAV mechanics with a fake pinned
ffmpeg/ffprobe (shell scripts echoing fixed raw PCM). No corpus audio,
no downloads, no real codec; mechanics only, not confirmation evidence."""
import hashlib, json, os, stat, subprocess, sys, tempfile
from pathlib import Path
HERE = Path(__file__).resolve().parent; ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import second_decoder_confirm as sd  # noqa: E402
import jsonschema  # noqa: E402

passed = []
def check(name, cond):
    assert cond, name; passed.append(name)

schema = json.loads((ROOT / "bench/confirmation-row.schema.json").read_text())
V = jsonschema.Draft202012Validator(schema); V.check_schema(schema)

# Landed inputs validate clean since wave406 filled the ffmpeg/ffprobe
# tool pins from CI capture 53005133218 (FLAC rows filled wave405).
m = json.loads((ROOT / "bench/corpus-public.validation87.draft.json").read_text())
pins = json.loads((ROOT / "bench/competitor-pins.draft.json").read_text())
tp = json.loads((ROOT / "bench/tool-pins.draft.json").read_text())
dec = ROOT / "bench/decisions/D-2ND-1.md"
errs = sd.validate(m, pins, tp, str(dec), sd.sha256_file(dec))
check("landed draft validates clean (pins filled)", errs == [])
check("decision hash binds (no decision reason)",
      not any("decision" in e for e in errs))

# ERROR rows (both formats) are schema-valid and never CONFIRMED.
for fmt in ("FLAC", "WAV"):
    t = {"id": "x", "distributed_format": fmt, "distributed_sha256": "a" * 64,
         "sample_rate": 44100, "channels": 2, "bits": 16, "frames": 3,
         "pcm_bytes": 12, "pcm_sha256": "b" * 64,
         "canonical_identity_sha256": "c" * 64}
    r = sd.error_row(t, "boom", dist_match=False)
    check(f"{fmt} ERROR row schema-valid", not list(V.iter_errors(r)))
    check(f"{fmt} ERROR row not confirmed", r["status"] == "ERROR")

# Synthetic 24-bit mono WAV through decode_track with fake pinned tools.
with tempfile.TemporaryDirectory() as d:
    d = Path(d); pcm = bytes(range(36))  # 12 frames x 3 bytes
    wav = d / "t.wav"; wav.write_bytes(b"RIFF" + pcm)  # content only hashed
    fake = d / "ffmpeg"; fake.write_bytes(b"#!/bin/sh\nprintf '" +
        "".join("\\%03o" % b for b in pcm).encode() + b"'\n")
    probe = d / "ffprobe"; probe.write_text(
        '#!/bin/sh\necho \'{"streams":[{"sample_rate":"48000",'
        '"channels":1,"bits_per_raw_sample":24}]}\'\n')
    for f in (fake, probe): f.chmod(f.stat().st_mode | stat.S_IEXEC)
    h = sd.identity_hasher(48000, 1, 24, 12); h.update(pcm)
    t = {"id": "t", "distributed_format": "WAV",
         "distributed_sha256": sd.sha256_file(wav), "sample_rate": 48000,
         "channels": 1, "bits": 24, "frames": 12, "pcm_bytes": len(pcm),
         "pcm_sha256": hashlib.sha256(pcm).hexdigest(),
         "canonical_identity_sha256": h.hexdigest()}
    tp2 = {"ffmpeg": {"version": "fake", "binary_sha256": "d" * 64},
           "flac_decoder": {"version": "1.5.0", "binary_sha256": "e" * 64}}
    row = sd.decode_track(t, str(wav), "unused", str(fake), str(probe), tp2)
    check("synthetic WAV CONFIRMED (mechanics)", row["status"] == "CONFIRMED")
    check("synthetic WAV row schema-valid", not list(V.iter_errors(row)))
    t2 = dict(t, distributed_sha256="0" * 64)
    row2 = sd.decode_track(t2, str(wav), "unused", str(fake), str(probe), tp2)
    check("tampered distributed sha -> ERROR, not decoded",
          row2["status"] == "ERROR" and row2["decode_argv"] == [])

# CLI: dry-validate on landed defaults passes rc0 (pins filled wave406).
r = subprocess.run([sys.executable, str(HERE / "second_decoder_confirm.py"),
                    "--dry-validate", "--min-mem-available-mib", "0",
                    "--decision-sha256", sd.sha256_file(dec)],
                   capture_output=True, text=True)
check("CLI dry-validate passes rc0 on filled pins", r.returncode == 0)
print(f"test_second_decoder_confirm PASS ({len(passed)} checks)")
