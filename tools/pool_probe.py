#!/usr/bin/env python3
"""Pooled-archive probe (docs/POOL.md).

Proxy residuals: mid/side, fixed order-2 predictor, zigzag, byte planes.
Mechanisms, all bytes charged:
  standalone : zstd per track
  pool-dict  : zstd dictionary trained on the pool itself, charged once,
               each track compressed with it
  pool-concat: residuals concatenated, one zstd stream with long window
               (true pool: deleting a track means recompressing the pool)
Weak-baseline caveat applies (see docs/LIBRARY_MODEL.md): percentages do
not transfer to the real codec; this measures whether cross-track
structure exists and how it scales with pool size.
"""
import glob, json, os, subprocess, sys, tempfile, wave
import numpy as np

CORPUS = os.path.expanduser("~/workspace/flitzsound-work/corpus")
LEVEL = ["-3", "-q", "-f"]

def residuals(path):
    w = wave.open(path)
    n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
    raw = np.frombuffer(w.readframes(n), dtype="<i2" if sw == 2 else "<i4")
    x = raw.reshape(-1, ch).astype(np.int64)
    if ch == 2:
        mid = (x[:, 0] + x[:, 1]) >> 1
        side = x[:, 0] - x[:, 1]
        streams = [mid, side]
    else:
        streams = [x[:, 0]]
    out = []
    for s in streams:
        r = s.copy()
        r[2:] = s[2:] - (2 * s[1:-1] - s[:-2])
        r[1] = s[1] - s[0]
        zz = np.where(r >= 0, 2 * r, -2 * r - 1).astype(np.uint32)
        out.append(zz.astype("<u2").tobytes())  # low plane bytes interleaved
    return b"".join(out)

def zstd_size(data, extra=()):
    p = subprocess.run(["zstd", *LEVEL, *extra, "-c"], input=data,
                       capture_output=True)
    assert p.returncode == 0, p.stderr
    return len(p.stdout)

def measure(paths, tmp):
    blobs = [residuals(p) for p in paths]
    standalone = sum(zstd_size(b) for b in blobs)
    # dictionary trained on pool itself, charged once
    dict_path = os.path.join(tmp, "pool.dict")
    samples = []
    for i, b in enumerate(blobs):
        sub = b[::4]  # subsample for training speed
        for j in range(0, len(sub), 65536):
            sp = os.path.join(tmp, f"s{i}_{j}")
            open(sp, "wb").write(sub[j:j + 65536])
            samples.append(sp)
    subprocess.run(["zstd", "--train", *samples, "-o", dict_path,
                    "--maxdict=32768", "-q", "-f"], check=True)
    dict_bytes = os.path.getsize(dict_path)
    pool_dict = dict_bytes + sum(
        zstd_size(b, ["-D", dict_path]) for b in blobs)
    pool_concat = zstd_size(b"".join(blobs), ["--long=27"])
    return dict(n=len(paths), standalone=standalone, dict_bytes=dict_bytes,
                pool_dict=pool_dict, pool_concat=pool_concat)

def main():
    loyalty = sorted(glob.glob(f"{CORPUS}/extra3-excerpts/*loyalty*.wav")) + \
              sorted(glob.glob(f"{CORPUS}/extra-excerpts/*loyalty*.wav"))
    cross = sorted(glob.glob(f"{CORPUS}/extra3-excerpts/*.wav"))[:25]
    # deterministic cross-artist mix: stride through extra3+extra4
    allx = sorted(glob.glob(f"{CORPUS}/extra3-excerpts/*.wav")) + \
           sorted(glob.glob(f"{CORPUS}/extra4-excerpts/*.wav"))
    cross = allx[::3][:25]
    results = {}
    with tempfile.TemporaryDirectory() as tmp:
        for name, pool in [("same", loyalty), ("cross", cross)]:
            for n in (1, 5, 10, 25):
                if n > len(pool):
                    print(f"{name} n={n}: only {len(pool)} available")
                    n = len(pool)
                r = measure(pool[:n], tmp)
                results[f"{name}{r['n']}"] = r
                print(name, r, flush=True)
        # deletion: cross25 -> remove 5 -> recompress remaining 20
        r = measure(cross[:20], tmp)
        results["cross20_after_delete5"] = r
        print("cross20_after_delete5", r, flush=True)
    print(json.dumps(results, indent=1))

if __name__ == "__main__":
    main()
