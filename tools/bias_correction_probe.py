#!/usr/bin/env python3
"""Context/fractional bias correction probe (offline, held-out).

Question: after the NLMS/sign-sign cascade, do coded residuals carry
a decoder-causal conditional mean (bias) that a cheap integer stage
can remove before entropy coding? Simple global bias measured
negative in 2026-12-14 OLS-residual tests; context-dependent
constant removal (CDCCR lineage) and fractional-part bias were the
untested variants (docs/EXTREME.md rank 4).

Design space developed here, all decoder-causal (context from past
*reconstructed* coded residuals only), integer/fixed-point, state
reset per leaf unless stated:

  online   global EMA mean (Q8) at several decays; sign tracker;
           median tracker; scale-proportional bias; extra FIR tap
           on past residuals (bias = a*r[-1] + b*r[-2]).
  context  per-context EMA mean: prev signed bucket, prev magnitude
           x sign, local-scale bucket x prev sign, prev+prev2 sign,
           leaf-config key; with/without count shrinkage.
  learned  offline context->mean tables trained on the train split
           only, shrinkage alpha grid; optionally + online EMA of
           the remaining residual on top.
  fraction Q8 EMA bias subtracted with deterministic hash dither
           (subtract floor(bias) or ceil with probability = frac,
           decoder reproduces the hash), vs plain rounding.
  oracle   per-leaf mean/median (charged 17 bits) and held-out
           context means: upper bounds, not deployable.

Evaluation: frozen performer split (45 train / 33 held-out),
effort-5 residual dumps (dumps34 population; residuals predate
long frames/rounding/gate-depth, recorded plainly), leaf cap
8,192 residuals/file preferring small leaves (MoE protocol).
Per leaf, exact admission: min(current chosen-method bits,
1 flag bit + min(bitplane corrected/uncorrected ideal bits,
exact Rice, exact partitioned Rice) of bias-removed residuals).
Current coder replicated exactly (integer adaptation + shipped
correction table + per-leaf flag), as in neural_moe_probe.py.

Usage: bias_correction_probe.py [--dumps DIR] [--cap 8192]
"""
import argparse
import multiprocessing as mp
import glob
import json
import math
import os
import random
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from corpus_splits import split_for  # noqa: E402
from neural_real_probe import current_bits  # noqa: E402
from train_correction_table import (  # noqa: E402
    HEADER_BITS, corrected_p_q15, exact_partitioned_bits,
    exact_rice_bits)

NCELL = 32 * 24 * 2
BITS1 = [0.0] + [-math.log2(p / 32768.0) for p in range(1, 32768)]
BITS0 = [0.0] + [-math.log2(1.0 - p / 32768.0) for p in range(1, 32768)]


def load_correction_table(path):
    text = open(path).read()
    body = text.split("kCorrectionDeltaQ[32][24][2] = {", 1)[1]
    body = body.split("};", 1)[0]
    vals = [int(v) for v in re.findall(r"-?\d+", body)]
    assert len(vals) == NCELL, len(vals)
    return vals


def load_dump(path):
    header, leaves = None, []
    with open(path) as fh:
        for line in fh:
            rec = json.loads(line)
            if rec.get("type") == "header":
                header = rec
            elif rec.get("coded_residuals"):
                leaves.append(rec)
    return header, leaves


def select_leaves(leaves, residual_cap, seed=42):
    rng = random.Random(seed)
    order = list(range(len(leaves)))
    rng.shuffle(order)
    order.sort(key=lambda i: min(len(leaves[i]["coded_residuals"]),
                                 16384))
    chosen, total = [], 0
    for i in order:
        n = len(leaves[i]["coded_residuals"])
        if chosen and total + n > residual_cap:
            continue
        chosen.append(leaves[i])
        total += n
        if total >= residual_cap:
            break
    return chosen


def bitplane_bits(r, delta_q):
    """Header + min(corrected, uncorrected) ideal bitplane bits."""
    z = [v * 2 if v >= 0 else -v * 2 - 1 for v in r]
    n = len(z)
    max_plane = max((v.bit_length() - 1 for v in z), default=0)
    ctx = [16384] * (24 * 8)
    ctx2 = [16384] * (24 * 8)
    sse = [pb * 2048 + 1024 for _ in range(24) for pb in range(16)]
    sig = [0] * n
    corr = uncorr = 0.0
    for plane in range(max_plane, -1, -1):
        bucket = plane if plane < 23 else 23
        base = bucket * 8
        sse_base = bucket * 16
        for i in range(n):
            zv = z[i]
            bit = (zv >> plane) & 1
            self_sig = sig[i]
            idx = base + self_sig * 4 + (sig[i - 1] if i else 0) * 2 \
                + (sig[i + 1] if i + 1 < n else 0)
            prob = ctx[idx]
            higher = (z[i - 1] if i else 0) >> (plane + 1)
            pmb = higher.bit_length()
            if pmb > 7:
                pmb = 7
            idx2 = base + pmb
            second = ctx2[idx2]
            sse_idx = sse_base + min(15, prob >> 11)
            sse_p = sse[sse_idx]
            p_mix = (2 * prob + second + sse_p) // 4
            cell = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig
            pc = corrected_p_q15(p_mix, delta_q[cell])
            if bit:
                corr += BITS1[pc]
                uncorr += BITS1[p_mix]
                prob += (32768 - prob) >> 5
                ctx[idx] = 32767 if prob > 32767 else prob
                second += (32768 - second) >> 5
                ctx2[idx2] = 32767 if second > 32767 else second
                sse_p += (32768 - sse_p) >> 5
                sse[sse_idx] = 32767 if sse_p > 32767 else sse_p
                sig[i] = 1
            else:
                corr += BITS0[pc]
                uncorr += BITS0[p_mix]
                prob -= prob >> 5
                ctx[idx] = prob if prob else 1
                second -= second >> 5
                ctx2[idx2] = second if second else 1
                sse_p -= sse_p >> 5
                sse[sse_idx] = sse_p if sse_p else 1
    return HEADER_BITS[3] + min(corr, uncorr)


def current_leaf_bits(leaf, delta_q):
    method = leaf["entropy_method"]
    r = leaf["coded_residuals"]
    if method == 3:
        return bitplane_bits(r, delta_q)
    if method == 0:
        return float(exact_rice_bits(r))
    if method == 2:
        return float(exact_partitioned_bits(r))
    return current_bits(leaf) + HEADER_BITS[1]


def variant_leaf_bits(r2, delta_q):
    return 1.0 + min(bitplane_bits(r2, delta_q),
                     float(exact_rice_bits(r2)),
                     float(exact_partitioned_bits(r2)))


# --- contexts (decoder-causal, from past reconstructed residuals) ---

def signed_bucket(v):
    if v == 0:
        return 8
    b = min(7, abs(v).bit_length())
    return 8 + b if v > 0 else 8 - b


def mag_bucket(v):
    return min(7, abs(v).bit_length())


def ctx_key(kind, leaf, r, i, scale_q8):
    prev = r[i - 1] if i else 0
    if kind == "prev_signed17":
        return signed_bucket(prev)
    if kind == "prev_mag_sign":
        return mag_bucket(prev) * 2 + (1 if prev > 0 else 0)
    if kind == "scale_sign":
        sb = min(7, (scale_q8 >> 8).bit_length())
        return sb * 2 + (1 if prev > 0 else 0)
    if kind == "prev2_sign":
        p2 = r[i - 2] if i > 1 else 0
        return (1 if prev > 0 else 0) * 2 + (1 if p2 > 0 else 0)
    if kind == "prev_signed_x_scale":
        sb = min(3, (scale_q8 >> 8).bit_length())
        return signed_bucket(prev) * 4 + sb
    if kind == "leaf_config":
        nl = leaf.get("nlms") or {}
        return ((leaf["stream"] * 5 + leaf["decorrelation_mode"]) * 6
                + leaf["predictor_kind"]) * 4 \
            + (2 if nl.get("enabled") else 0) \
            + (1 if nl.get("signsign_enabled") else 0)
    raise ValueError(kind)


CTX_SIZE = {"prev_signed17": 17, "prev_mag_sign": 16,
            "scale_sign": 16, "prev2_sign": 4,
            "prev_signed_x_scale": 68, "leaf_config": 2 * 5 * 6 * 4}


def trunc_shift(v, shift):
    return v >> shift if v >= 0 else -((-v) >> shift)


def round_q8(q8):
    return (q8 + 128) >> 8 if q8 >= 0 else -((-q8 + 128) >> 8)


def transform(spec, leaf, table=None):
    """Return bias-removed residuals for one leaf."""
    r = leaf["coded_residuals"]
    kind = spec[0]
    out = [0] * len(r)
    if kind == "oracle_mean":
        b = round(sum(r) / len(r)) if r else 0
        return [v - b for v in r]
    if kind == "oracle_median":
        s = sorted(r)
        b = s[len(s) // 2] if s else 0
        return [v - b for v in r]
    if kind == "tap":
        _, a_num, b_num = spec  # coefficients /16
        for i, v in enumerate(r):
            p1 = r[i - 1] if i else 0
            p2 = r[i - 2] if i > 1 else 0
            out[i] = v - round_q8((a_num * p1 + b_num * p2) << 4)
        return out
    if kind == "learned":
        _, ctx_kind, alpha, online_shift = spec
        ema = 0
        scale_q8 = 0
        for i, v in enumerate(r):
            key = ctx_key(ctx_kind, leaf, r, i, scale_q8)
            ssum, cnt = table[key]
            bias_q8 = (ssum << 8) // (cnt + alpha) if cnt else 0
            if online_shift:
                bias_q8 += ema
            out[i] = v - round_q8(bias_q8)
            if online_shift:
                d = (out[i] << 8) - ema
                ema += trunc_shift(d, online_shift)
            d = (abs(v) << 8) - scale_q8
            scale_q8 += trunc_shift(d, 5)
        return out
    if kind in ("ctx_ema", "ctx_dither", "ctx_tap"):
        _, ctx_kind, shift, shrink = spec[:4]
        strength = spec[4] if len(spec) > 4 else 256  # /256
        size = CTX_SIZE[ctx_kind]
        ema = [0] * size
        cnt = [0] * size
        scale_q8 = 0
        for i, v in enumerate(r):
            key = ctx_key(ctx_kind, leaf, r, i, scale_q8)
            bias_q8 = ema[key]
            if shrink:
                bias_q8 = bias_q8 * cnt[key] // (cnt[key] + shrink)
            bias_q8 = trunc_shift(bias_q8 * strength, 8)
            if kind == "ctx_tap":
                prev = r[i - 1] if i else 0
                bias_q8 += prev << 3  # tap 2/16 in Q8
            if kind == "ctx_dither":
                fl = bias_q8 >> 8
                frac = bias_q8 - (fl << 8)
                h = ((i + 1) * 2654435761) & 0xFFFFFFFF
                bias = fl + (1 if (h >> 24) < frac else 0)
                out[i] = v - bias
            else:
                out[i] = v - round_q8(bias_q8)
            d = (v << 8) - ema[key]
            ema[key] += trunc_shift(d, shift)
            cnt[key] += 1
            d = (abs(v) << 8) - scale_q8
            scale_q8 += trunc_shift(d, 5)
        return out
    # scalar-state variants
    ema = 0          # Q8 bias estimate
    scale_q8 = 0     # Q8 EMA of |r|
    for i, v in enumerate(r):
        if kind == "ema":
            bias = round_q8(ema)
        elif kind == "ema_dither":
            fl = ema >> 8
            frac = ema - (fl << 8)
            h = ((i + 1) * 2654435761) & 0xFFFFFFFF
            bias = fl + (1 if (h >> 24) < frac else 0)
        elif kind in ("sign", "median"):
            bias = round_q8(ema)
        elif kind == "scale_prop":
            prev = r[i - 1] if i else 0
            coef = spec[1]  # /64
            bias = round_q8(trunc_shift(scale_q8 * coef, 6)
                            * (1 if prev > 0 else -1 if prev < 0 else 0))
        else:
            raise ValueError(kind)
        out[i] = v - bias
        if kind in ("ema", "ema_dither"):
            ema += trunc_shift((v << 8) - ema, spec[1])
        elif kind == "sign":
            step = spec[1]  # Q8 units
            err = v - bias
            ema += step if err > 0 else -step if err < 0 else 0
            ema -= trunc_shift(ema, 10)  # leak
        elif kind == "median":
            step = spec[1] << 8
            d = (v << 8) - ema
            ema += max(-step, min(step, trunc_shift(d, 3)))
        d = (abs(v) << 8) - scale_q8
        scale_q8 += trunc_shift(d, 5)
    return out


def train_table(ctx_kind, train_leaves):
    size = CTX_SIZE[ctx_kind]
    table = [[0, 0] for _ in range(size)]
    for leaf in train_leaves:
        r = leaf["coded_residuals"]
        scale_q8 = 0
        for i, v in enumerate(r):
            key = ctx_key(ctx_kind, leaf, r, i, scale_q8)
            table[key][0] += v
            table[key][1] += 1
            d = (abs(v) << 8) - scale_q8
            scale_q8 += trunc_shift(d, 5)
    return table


_G = {}

def _init(test, tables, delta_q, cur):
    _G["test"] = test; _G["tables"] = tables
    _G["delta"] = delta_q; _G["cur"] = cur

def _screen(item):
    name, spec = item
    table = _G["tables"].get(spec[1]) if spec[0] == "learned" else None
    tot = sum(exact_rice_bits(transform(spec, leaf, table))
              for _, leaf in _G["test"])
    return name, spec, tot

def _exact(item):
    name, spec, screen_gain = item
    table = _G["tables"].get(spec[1]) if spec[0] == "learned" else None
    cur_total = sum(_G["cur"])
    total = always = 0.0
    for (_, leaf), cur_bits in zip(_G["test"], _G["cur"]):
        vb = variant_leaf_bits(transform(spec, leaf, table),
                               _G["delta"])
        if spec[0].startswith("oracle"):
            vb += 16.0
        total += min(cur_bits, vb); always += vb
    return (name, (total / cur_total - 1) * 100,
            (always / cur_total - 1) * 100, screen_gain)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dumps", default=os.path.expanduser(
        "~/workspace/flitzsound-work/dumps34"))
    ap.add_argument("--cap", type=int, default=8192)
    ap.add_argument("--round2", action="store_true")
    ap.add_argument("--only", default="")
    ap.add_argument("--correction-header", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "core",
        "include", "flitzsound", "correction_table.hpp"))
    args = ap.parse_args()
    delta_q = load_correction_table(args.correction_header)

    # Frozen split by performer via manifests.
    repo = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    split = {}
    for man in ("extra3-manifest.json", "extra4-manifest.json"):
        data = json.load(open(os.path.join(
            repo, "docs", "corpus", man)))
        for track in data["tracks"]:
            performer = track.get("performer") or track.get("artist")
            stem = track["file"].rsplit(".", 1)[0]
            split[stem] = split_for(performer)

    train_leaves, test = [], []  # test: (stem, leaf)
    for path in sorted(glob.glob(os.path.join(args.dumps, "*.jsonl"))):
        stem = os.path.basename(path)[:-6]
        _, leaves = load_dump(path)
        chosen = select_leaves(leaves, args.cap)
        if split.get(stem) == "heldout":
            test += [(stem, leaf) for leaf in chosen]
        elif split.get(stem) == "train":
            train_leaves += chosen
    print(f"train leaves {len(train_leaves)} "
          f"held-out leaves {len(test)} "
          f"held-out residuals "
          f"{sum(len(l['coded_residuals']) for _, l in test)}")

    cur = [current_leaf_bits(leaf, delta_q) for _, leaf in test]
    cur_total = sum(cur)
    nres = sum(len(l["coded_residuals"]) for _, l in test)
    print(f"current coder {cur_total / nres:.4f} bits/residual "
          f"({cur_total:.0f} bits)")

    specs = []
    for shift in (3, 4, 5, 6, 7, 8):
        specs.append((f"ema shift{shift}", ("ema", shift)))
    for shift in (4, 5, 6):
        specs.append((f"ema_dither shift{shift}",
                      ("ema_dither", shift)))
    for step in (2, 4, 8, 16, 32, 64):
        specs.append((f"sign step{step}/256", ("sign", step)))
    for step in (1, 2, 4, 8):
        specs.append((f"median step{step}", ("median", step)))
    for coef in (2, 4, 8, 16):
        specs.append((f"scale_prop {coef}/64", ("scale_prop", coef)))
    for a, b in ((1, 0), (2, 0), (4, 0), (2, -1), (4, -2), (-1, 0),
                 (-2, 0)):
        specs.append((f"tap {a}/16,{b}/16", ("tap", a, b)))
    for ctx_kind in CTX_SIZE:
        for shift in (4, 5, 6):
            for shrink in (0, 8):
                specs.append((f"ctx_ema {ctx_kind} s{shift} sh{shrink}",
                              ("ctx_ema", ctx_kind, shift, shrink)))
    tables = {}
    for ctx_kind in CTX_SIZE:
        tables[ctx_kind] = train_table(ctx_kind, train_leaves)
        for alpha in (10, 100, 1000):
            specs.append((f"learned {ctx_kind} a{alpha}",
                          ("learned", ctx_kind, alpha, 0)))
        specs.append((f"learned {ctx_kind} a100+ema6",
                      ("learned", ctx_kind, 100, 6)))
    specs.append(("oracle_mean +17b", ("oracle_mean",)))
    specs.append(("oracle_median +17b", ("oracle_median",)))

    if args.round2:
        specs = []
        for shift in (6, 7, 8):
            for shrink in (0, 4, 8, 16, 32):
                for strength in (128, 192, 256, 320):
                    specs.append(
                        (f"ctx_ema prev_signed17 s{shift} sh{shrink} "
                         f"st{strength}",
                         ("ctx_ema", "prev_signed17", shift, shrink,
                          strength)))
        for shift in (6, 7, 8):
            specs.append((f"ctx_ema prev2_sign s{shift} sh8",
                          ("ctx_ema", "prev2_sign", shift, 8)))
            specs.append((f"ctx_dither prev_signed17 s{shift} sh8",
                          ("ctx_dither", "prev_signed17", shift, 8)))
            specs.append((f"ctx_tap prev_signed17 s{shift} sh8",
                          ("ctx_tap", "prev_signed17", shift, 8)))
    # Stage 1: Rice screening of every variant (fast, ranking only).
    if args.round2:
        screened = [(n, sp, 0.0) for n, sp in specs]
    else:
        rice_base = sum(exact_rice_bits(l["coded_residuals"])
                        for _, l in test)
        with mp.Pool(4, initializer=_init,
                     initargs=(test, tables, delta_q, cur)) as pool:
            raw = pool.map(_screen, specs)
        screened = [(n, sp, (tot / rice_base - 1) * 100)
                    for n, sp, tot in raw]
    screened.sort(key=lambda x: x[2])
    print("\nRice screening (all variants, always-on):")
    for name, _, gain in screened:
        print(f"  {name:42s} {gain:+.3f}%")

    # Stage 2: exact admission for top candidates + oracles +
    # representative families (screening can misrank vs bitplane).
    keep = {name for name, _, _ in screened[:14]} if not args.round2 else {n for n, _, _ in screened}
    keep |= {name for name, spec, _ in screened
             if spec[0].startswith("oracle")}
    for prefix in ("ema shift5", "ema_dither shift5", "sign step8",
                   "median step2", "scale_prop 4", "tap 2/16,0",
                   "ctx_ema prev_signed17 s5 sh8",
                   "learned prev_signed17 a100"):
        keep |= {name for name, _, _ in screened
                 if name.startswith(prefix)}
    only = [o for o in args.only.split(",") if o]
    todo = [x for x in screened if x[0] in keep
            and (not only or any(o in x[0] for o in only))]
    with mp.Pool(4, initializer=_init,
                 initargs=(test, tables, delta_q, cur)) as pool:
        results = pool.map(_exact, todo)
    results.sort(key=lambda x: x[1])
    print("\nexact admission (flag + min bitplane/Rice/partitioned):")
    for name, admit, always, screen_gain in results:
        print(f"{name:42s} admit {admit:+.3f}%"
              f"  always {always:+.3f}%"
              f"  (rice screen {screen_gain:+.3f}%)", flush=True)

    # Primary-residual proxy (Rice only): does bias exist pre-cascade?
    print("\nprimary residuals, optimal-Rice proxy (screening):")
    base = sum(exact_rice_bits(l["primary_residuals"])
               for _, l in test if l["primary_residuals"])
    for name, spec in [("ema shift5", ("ema", 5)),
                       ("ctx_ema prev_signed17 s5 sh8",
                        ("ctx_ema", "prev_signed17", 5, 8)),
                       ("oracle_mean", ("oracle_mean",))]:
        tot = 0
        for _, leaf in test:
            if not leaf["primary_residuals"]:
                continue
            fake = dict(leaf)
            fake["coded_residuals"] = leaf["primary_residuals"]
            tot += exact_rice_bits(transform(spec, fake))
        print(f"  {name:32s} {(tot / base - 1) * 100:+.3f}%")

    best = min(results, key=lambda x: x[1])
    print(f"\nbest admitted: {best[0]} {best[1]:+.3f}% "
          f"(gate -0.250%)")


if __name__ == "__main__":
    main()
