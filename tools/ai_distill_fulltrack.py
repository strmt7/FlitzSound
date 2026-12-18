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
import os
import subprocess
import sys
import time


def probe(path):
    out = subprocess.run(
        ["ffprobe", "-v", "error", "-select_streams", "a:0",
         "-show_entries",
         "stream=codec_name,sample_rate,channels,bits_per_raw_sample,"
         "bits_per_sample,sample_fmt,duration",
         "-show_entries", "format=duration", "-of", "json", path],
        capture_output=True, text=True, check=True)
    info = json.loads(out.stdout)
    st = info["streams"][0]
    bits = int(st.get("bits_per_raw_sample") or st.get("bits_per_sample") or 16)
    duration = float(info.get("format", {}).get("duration")
                     or st.get("duration") or 0)
    return bits, duration, st


def encode_one(job):
    name, src, dumpdir, exe, effort, proxy_exe, keep_every = job
    base = name.rsplit(".", 1)[0]
    dump = os.path.join(dumpdir, base + ".jsonl")
    if os.path.exists(dump) and os.path.getsize(dump) > 0:
        return (base, "skip", 0.0, os.path.getsize(dump))
    t0 = time.time()
    bits, duration, st = probe(src)
    if proxy_exe:
        # Bound per-track contribution to ~80 kept segments
        # regardless of track length.
        total_segs = max(1, int(duration * int(st.get("sample_rate")
                                               or 44100) / 16384))
        keep_every = max(keep_every, total_segs // 80)
    if bits not in (16, 24, 32):
        return (base, f"unsupported bits {bits}", 0.0, 0)
    wav = os.path.join(dumpdir, base + ".tmp.wav")
    fls = os.path.join(dumpdir, base + ".tmp.fls")
    tmp_dump = dump + ".tmp"
    try:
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
        os.replace(tmp_dump, dump)
        return (base, f"ok {duration:.0f}s {bits}bit",
                time.time() - t0, os.path.getsize(dump))
    except subprocess.CalledProcessError as e:
        return (base, f"FAIL {e.cmd[0]}: {(e.stderr or '')[-300:]}",
                time.time() - t0, 0)
    finally:
        for p in (wav, fls, tmp_dump):
            if os.path.exists(p):
                os.remove(p)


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

    splits = json.load(open(args.splits))
    want = set(args.splits_filter.split(","))
    assert "heldout" not in want, "held-out must never be training input"
    sources = {}
    for path in glob.glob(os.path.join(args.corpus_root, "**", "*.*"),
                          recursive=True):
        if path.rsplit(".", 1)[-1].lower() in ("flac", "wav"):
            # Prefer the full track over an excerpt directory.
            name = os.path.basename(path)
            if name not in sources or "excerpt" in sources[name]:
                if "excerpt" not in path or name not in sources:
                    sources[name] = path
    jobs = []
    for name, meta in sorted(splits.items()):
        if meta["split"] not in want:
            continue
        src = sources.get(name)
        if src is None:
            print(f"MISSING SOURCE {name}", flush=True)
            continue
        jobs.append((name, src, args.dumpdir, args.flitzsound,
                     args.effort, args.proxy_exe, args.keep_every))
    if args.limit:
        jobs = jobs[:args.limit]
    os.makedirs(args.dumpdir, exist_ok=True)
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
