#!/usr/bin/env python3
"""Full-track residual-dump generation for AI correction training.

The diverse-corpus round (docs/NEURAL.md) trained on 3 s crops.
This generates effort-5 residual dumps from the *full* licence-
verified source tracks (train + validation splits only; held-out
is never encoded here, so it cannot leak into training), for
extraction with tools/ai_diverse_extract.cpp --cap-rows N.

Source audio is decoded with ffmpeg at its native bit depth
(pcm_s16le / pcm_s24le / pcm_s32le, no resampling, no channel
change), encoded once with verify-by-readback, and the WAV/FLS
intermediates are deleted; only the JSONL dump is kept. Existing
dumps are skipped, so the run is resumable. Real data only.

Usage:
  ai_distill_fulltrack.py <splits.json> <corpus_root> <dumpdir>
      [--flitzsound PATH] [--effort 5] [--jobs 2]
      [--splits-filter train,validation] [--limit N]
      [--proxy-exe PATH --keep-every K]

With --proxy-exe (tools/ai_fulltrack_residuals.cpp), dumps come
from the fixed LPC+NLMS proxy predictor over the full track
instead of the encoder portfolio; see that file for the
measured cost/quality tradeoff.
"""
import argparse
import concurrent.futures
import glob
import json
import math
import os
import subprocess
import sys
import time

CANONICAL_SPLITS = ("train", "validation", "heldout")


def valid_jsonl(path):
    """True iff path is a non-empty file of JSON-per-line records."""
    lines = 0
    with open(path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            json.loads(line)
            lines += 1
    return lines > 0


def probe(path):
    out = subprocess.run(
        ["ffprobe", "-v", "error", "-select_streams", "a:0",
         "-show_entries",
         "stream=codec_name,sample_rate,channels,bits_per_raw_sample,"
         "bits_per_sample,sample_fmt,duration",
         "-show_entries", "format=duration", "-of", "json", path],
        capture_output=True, text=True, check=True)
    info = json.loads(out.stdout)
    streams = info.get("streams") if isinstance(info, dict) else None
    if not streams or not isinstance(streams[0], dict):
        raise ValueError("ffprobe returned no audio stream")
    st = streams[0]
    raw_bits = st.get("bits_per_raw_sample") or st.get("bits_per_sample")
    if not raw_bits:
        raise ValueError("ffprobe returned no bit depth")
    bits = int(raw_bits)
    raw_rate = st.get("sample_rate")
    if not raw_rate or int(raw_rate) <= 0:
        raise ValueError("ffprobe returned no positive sample_rate")
    raw_duration = (info.get("format", {}).get("duration")
                    or st.get("duration"))
    if not raw_duration:
        raise ValueError("ffprobe returned no duration")
    duration = float(raw_duration)
    if not math.isfinite(duration) or duration <= 0:
        raise ValueError(f"ffprobe returned bad duration {duration!r}")
    return bits, duration, st


def encode_one(job):
    name, src, dumpdir, exe, effort, proxy_exe, keep_every = job
    base = name.rsplit(".", 1)[0]
    dump = os.path.join(dumpdir, base + ".jsonl")
    if os.path.islink(dump):
        return (base, "FAIL existing dump is a symlink", 0.0, 0)
    if os.path.exists(dump) and os.path.getsize(dump) > 0:
        try:
            ok = valid_jsonl(dump)
        except (OSError, ValueError):
            ok = False
        if not ok:
            return (base, "FAIL existing dump is not valid JSONL",
                    0.0, 0)
        return (base, "skip", 0.0, os.path.getsize(dump))
    t0 = time.time()
    wav = os.path.join(dumpdir, base + ".tmp.wav")
    fls = os.path.join(dumpdir, base + ".tmp.fls")
    tmp_dump = dump + ".tmp"
    try:
        bits, duration, st = probe(src)
        if proxy_exe:
            # Bound per-track contribution to ~80 kept segments
            # regardless of track length.
            total_segs = max(1, int(duration * int(st["sample_rate"])
                                    / 16384))
            keep_every = max(keep_every, total_segs // 80)
        if bits not in (16, 24, 32):
            return (base, f"unsupported bits {bits}", 0.0, 0)
        for p in (wav, fls, tmp_dump):
            if os.path.islink(p):
                raise ValueError(f"refusing symlinked temp path {p}")
            if os.path.exists(p):
                os.remove(p)
        subprocess.run(
            ["ffmpeg", "-v", "error", "-y", "-i", src, "-map", "0:a:0",
             "-c:a", f"pcm_s{bits}le", wav],
            check=True, capture_output=True, text=True)
        if proxy_exe:
            subprocess.run(
                [proxy_exe, wav, tmp_dump,
                 "--keep-every", str(keep_every)],
                check=True, capture_output=True, text=True)
        else:
            subprocess.run(
                [exe, "encode", "--effort", str(effort),
                 "--dump-residuals", tmp_dump, wav, fls],
                check=True, capture_output=True, text=True)
        if not os.path.exists(tmp_dump) \
                or os.path.getsize(tmp_dump) == 0 \
                or not valid_jsonl(tmp_dump):
            raise ValueError("encoder produced no valid JSONL dump")
        os.replace(tmp_dump, dump)
        return (base, f"ok {duration:.0f}s {bits}bit",
                time.time() - t0, os.path.getsize(dump))
    except subprocess.CalledProcessError as e:
        return (base, f"FAIL {e.cmd[0]}: {(e.stderr or '')[-300:]}",
                time.time() - t0, 0)
    except (OSError, ValueError, KeyError) as e:
        return (base, f"FAIL {e}", time.time() - t0, 0)
    finally:
        for p in (wav, fls, tmp_dump):
            if os.path.lexists(p) and not os.path.islink(p):
                os.remove(p)


def fail(msg):
    print(f"error: {msg}", file=sys.stderr)
    return 2


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("splits")
    ap.add_argument("corpus_root")
    ap.add_argument("dumpdir")
    ap.add_argument("--flitzsound", default="flitzsound")
    ap.add_argument("--effort", type=int, default=5)
    ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--splits-filter", default="train,validation")
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--proxy-exe", default="")
    ap.add_argument("--keep-every", type=int, default=16)
    args = ap.parse_args()

    if not 0 <= args.effort <= 10:
        return fail(f"--effort {args.effort} outside 0..10")
    if args.jobs < 1:
        return fail(f"--jobs {args.jobs} must be >= 1")
    if args.limit < 0:
        return fail(f"--limit {args.limit} must be >= 0")
    if args.keep_every < 1:
        return fail(f"--keep-every {args.keep_every} must be >= 1")
    tokens = [t.strip().lower()
              for t in args.splits_filter.split(",")]
    if not tokens or any(not t for t in tokens):
        return fail("--splits-filter has an empty split name")
    if "heldout" in tokens:
        return fail("held-out must never be training input")
    unknown = [t for t in tokens if t not in CANONICAL_SPLITS]
    if unknown:
        return fail(f"unknown split(s) in --splits-filter: {unknown}")
    want = set(tokens)

    try:
        with open(args.splits, encoding="utf-8") as f:
            splits = json.load(f)
    except (OSError, ValueError) as e:
        return fail(f"cannot read splits file: {e}")
    if not isinstance(splits, dict) or not splits:
        return fail("splits file must be a non-empty JSON object")
    for name, meta in splits.items():
        if not isinstance(name, str) or not name \
                or os.path.basename(name) != name \
                or "\\" in name \
                or name.rsplit(".", 1)[-1].lower() not in ("flac", "wav") \
                or not name.rsplit(".", 1)[0]:
            return fail(f"bad track name in splits file: {name!r}")
        if not isinstance(meta, dict) \
                or meta.get("split") not in CANONICAL_SPLITS:
            return fail(f"track {name!r} has no canonical split "
                        f"(train/validation/heldout): {meta!r}")
    if not os.path.isdir(args.corpus_root):
        return fail(f"corpus root is not a directory: "
                    f"{args.corpus_root}")

    candidates = {}
    for path in glob.glob(os.path.join(args.corpus_root, "**", "*.*"),
                          recursive=True):
        if path.rsplit(".", 1)[-1].lower() in ("flac", "wav") \
                and os.path.isfile(path):
            candidates.setdefault(os.path.basename(path),
                                  []).append(path)
    jobs = []
    errors = []
    seen_bases = {}
    for name, meta in sorted(splits.items()):
        if meta["split"] not in want:
            continue
        base = name.rsplit(".", 1)[0]
        if base in seen_bases:
            errors.append(f"tracks {seen_bases[base]!r} and {name!r} "
                          f"share dump name {base}.jsonl")
            continue
        seen_bases[base] = name
        paths = candidates.get(name, [])
        # Prefer the full track over an excerpt directory.
        full = [p for p in paths if "excerpt" not in p]
        pool = full if full else paths
        if not pool:
            errors.append(f"MISSING SOURCE {name}")
            continue
        if len(pool) > 1:
            errors.append(f"ambiguous source for {name}: "
                          f"{sorted(pool)}")
            continue
        jobs.append((name, pool[0], args.dumpdir, args.flitzsound,
                     args.effort, args.proxy_exe, args.keep_every))
    if errors:
        for e in errors:
            print(f"error: {e}", file=sys.stderr)
        return 2
    if not jobs:
        return fail("no tracks selected; refusing empty run")
    if args.limit:
        jobs = jobs[:args.limit]
    try:
        os.makedirs(args.dumpdir, exist_ok=True)
    except OSError as e:
        return fail(f"cannot create dumpdir: {e}")
    if not os.path.isdir(args.dumpdir):
        return fail(f"dumpdir is not a directory: {args.dumpdir}")
    print(f"{len(jobs)} full tracks, effort {args.effort}, "
          f"jobs {args.jobs}", flush=True)
    done = failed = 0
    t0 = time.time()
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for base, status, secs, size in pool.map(encode_one, jobs):
            done += 1
            failed += status.startswith(("FAIL", "unsupported"))
            print(f"[{done}/{len(jobs)}] {base}: {status} "
                  f"{secs:.0f}s dump {size/1e6:.0f}MB "
                  f"elapsed {time.time()-t0:.0f}s", flush=True)
    print(f"done {done} failed {failed} total {time.time()-t0:.0f}s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
