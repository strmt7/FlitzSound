#!/usr/bin/env python3
"""Per-track / pool fine-tune of the diverse-pretrained mlp64
correction model with charged int8 delta weights (2026-12-18,
Wave3). Distinct from tools/ai_distill_train.py (longer training /
distillation / per-profile fine-tune by another agent): this tool
tests revisit path (4) of docs/NEURAL.md -- the B11 adapter was ~0
from scratch; here the adapter starts from the pretrained mlp64
and only a small charged delta is transmitted per track / pool.

Protocol (selection on validation, held-out touched once with the
frozen recipe):
- Validation: init = mlp64 trained on train split only (ep12).
  Per validation track, fine-tune on that track's
  validation_train rows whose leaf is NOT an eval leaf
  (leaf-disjoint, same track: the realizable encoder protocol
  minus the eval leaves, so the number is a generalization
  estimate, not in-sample). Evaluate per-leaf exact admission
  min(current, 28+CE) on validation_eval vs the generic model,
  delta charge added per track.
- Held-out: init = mlp64 trained on train+validation (ep12).
  Split-half leaves per track (train half A -> eval half B and
  reverse is approximated by A->B only, declared), in-sample
  (train on eval rows, realizable with charge), and pool
  (one adapter for all held-out tracks, charged once).
  Also seed-ensemble delta average (seed42+seed7) as a
  zero-charge control in the same streaming pass.

Adapter families (all on top of frozen pretrained body unless
noted; delta = correction logit):
- scale: delta' = a*delta + b                    (2 params)
- head:  delta' = (w+dw).h2 + (b+db)             (65)
- film:  h2' = (1+g)*h2 + s, head frozen         (128)
- filmhead: film + head                          (193)
- last:  layer2 + head retrained (validation only, 4225)
- full:  all weights (validation only, 8385)
Charge: int8 delta q with one shared step (grid chosen on
validation), raw = 8*params + 32 header bits; entropy estimate =
order-0 entropy of q bytes + 32. Exact admission per leaf vs
current min(other, plain, enhanced(+cross)) at 27-bit header,
model flag +1 bit/leaf (28+CE), as in ai_diverse_train.py.
Int8 fake-quant of the base model is evaluated for the generic
control; adapters are evaluated after delta quantization.

Real licence-verified corpus rows only (rows2 extraction of
effort-5 3 s crops, frozen performer split). Clean-room.

Usage:
  ai_pertrack_finetune.py val --init mlp64_train_ep12.pt
  ai_pertrack_finetune.py heldout --init final_mlp64_seed42.pt \
      --init2 final_mlp64_seed7.pt --recipe film:3:3e-3:1e-3
"""
import argparse, csv, json, math, os, time, collections
import numpy as np
import torch, torch.nn as nn, torch.nn.functional as F
torch.set_num_threads(2)
ROW = np.dtype([("feat", "i1", (64,)), ("p", "<u2"), ("bit", "u1"),
                ("pad", "u1"), ("leaf", "<i4")])
D = os.environ.get("AI_DIVERSE_ROWS", "ai-diverse-rows")
OUT = os.environ.get("AI_PERTRACK_OUT", ".")
os.makedirs(OUT, exist_ok=True)
leaves = {}
for row in csv.DictReader(open(os.path.join(D, "leaves.csv"))):
    leaves[int(row["leaf_id"])] = {
        k: (float(row[k]) if k in ("other", "plain", "enh", "current")
            else int(row[k]) if k in ("stream", "n") else row[k])
        for k in row}


class MLP(nn.Module):
    def __init__(self, h=64):
        super().__init__()
        self.l1 = nn.Linear(64, h); self.l2 = nn.Linear(h, h)
        self.head = nn.Linear(h, 1)
    def hidden(self, x):
        h1 = F.gelu(self.l1(x)); h2 = F.gelu(self.l2(h1))
        return h1, h2
    def forward(self, x):
        return self.head(self.hidden(x)[1]).squeeze(-1)


def load_mlp(path):
    sd = torch.load(path, map_location="cpu")
    m = MLP()
    # ai_distill_train checkpoint keys: body.0/body.2/head
    m.l1.weight.data = sd["body.0.weight"]; m.l1.bias.data = sd["body.0.bias"]
    m.l2.weight.data = sd["body.2.weight"]; m.l2.bias.data = sd["body.2.bias"]
    m.head.weight.data = sd["head.weight"]; m.head.bias.data = sd["head.bias"]
    m.eval()
    return m


def fake_quant_base(m):
    import copy
    q = copy.deepcopy(m)
    with torch.no_grad():
        for layer in (q.l1, q.l2, q.head):
            w = layer.weight.data
            scale = (w.abs().amax(dim=1, keepdim=True) / 127).clamp(min=1e-12)
            layer.weight.data = torch.round(w / scale).clamp(-127, 127) * scale
    return q


class Adapter(nn.Module):
    """Charged-delta adapter on frozen h2/delta."""
    def __init__(self, kind, base):
        super().__init__()
        self.kind = kind
        self.register_buffer("hw", base.head.weight.detach().clone())
        self.register_buffer("hb", base.head.bias.detach().clone())
        if kind == "scale":
            self.ab = nn.Parameter(torch.tensor([1.0, 0.0]))
        elif kind in ("head", "filmhead"):
            self.dw = nn.Parameter(torch.zeros(64))
            self.db = nn.Parameter(torch.zeros(1))
        if kind in ("film", "filmhead"):
            self.g = nn.Parameter(torch.zeros(64))
            self.s = nn.Parameter(torch.zeros(64))
    def delta(self, h2, base_delta):
        if self.kind == "scale":
            return self.ab[0] * base_delta + self.ab[1]
        h = h2
        if self.kind in ("film", "filmhead"):
            h = (1 + self.g) * h2 + self.s
        w = self.hw.squeeze(0)
        b = self.hb.squeeze(0)
        if self.kind in ("head", "filmhead"):
            w = w + self.dw; b = b + self.db.squeeze(0)
        return h @ w + b
    def params_vec(self):
        if self.kind == "scale":
            return torch.cat([self.ab[:1] - 1, self.ab[1:]])
        parts = []
        if self.kind in ("film", "filmhead"):
            parts += [self.g, self.s]
        if self.kind in ("head", "filmhead"):
            parts += [self.dw, self.db]
        return torch.cat(parts)
    def set_vec(self, v):
        with torch.no_grad():
            if self.kind == "scale":
                self.ab.copy_(torch.cat([v[:1] + 1, v[1:]])); return
            i = 0
            if self.kind in ("film", "filmhead"):
                self.g.copy_(v[i:i+64]); self.s.copy_(v[i+64:i+128]); i += 128
            if self.kind in ("head", "filmhead"):
                self.dw.copy_(v[i:i+64]); self.db.copy_(v[i+64:i+65])


def quantize_vec(v, step):
    q = torch.round(v / step).clamp(-127, 127)
    return q * step, q.numpy().astype(np.int8)


def charge_bits(qbytes):
    if len(qbytes) == 0:
        return 1, 1  # presence bit only: ship no adapter
    raw = 8 * len(qbytes) + 32
    cnt = np.bincount(qbytes.astype(np.uint8), minlength=256).astype(float)
    p = cnt[cnt > 0] / len(qbytes)
    ent = float(-(p * np.log2(p)).sum() * len(qbytes)) + 32
    return raw, ent


def ce_bits(logit, y):
    return (F.binary_cross_entropy_with_logits(
        logit, y, reduction="sum") / math.log(2)).item()


def rows_arrays(path, cap=None, leaf_filter=None):
    """Load (feat,p,bit,leaf) numpy arrays, optionally only rows
    whose leaf is in leaf_filter (set) and capped per leaf order."""
    r = np.memmap(path, dtype=ROW, mode="r")
    feats, ps, bits, lids = [], [], [], []
    for s in range(0, len(r), 1000000):
        b = r[s:s + 1000000]
        lid = np.asarray(b["leaf"])
        if leaf_filter is not None:
            m = np.isin(lid, np.fromiter(leaf_filter, dtype=np.int32))
            if not m.any():
                continue
            b = b[m]; lid = lid[m]
        feats.append(np.array(b["feat"])); ps.append(np.array(b["p"]))
        bits.append(np.array(b["bit"])); lids.append(lid)
        if cap and sum(len(x) for x in lids) >= cap:
            break
    if not lids:
        return (np.zeros((0, 64), np.int8), np.zeros(0, np.uint16),
                np.zeros(0, np.uint8), np.zeros(0, np.int32))
    return (np.concatenate(feats), np.concatenate(ps),
            np.concatenate(bits), np.concatenate(lids))


def base_feats(model, feat):
    """h2 and base delta for int8 feature rows, batched."""
    h2s, ds = [], []
    with torch.no_grad():
        for s in range(0, len(feat), 65536):
            x = torch.from_numpy(feat[s:s+65536].astype(np.float32) / 32.0)
            _, h2 = model.hidden(x)
            h2s.append(h2); ds.append(model.head(h2).squeeze(-1))
    return torch.cat(h2s), torch.cat(ds)


def train_adapter(kind, base, feat, p, bit, epochs, lr, wd, seed=42,
                  bs=8192, h2bd=None):
    torch.manual_seed(seed)
    h2, bd = h2bd if h2bd is not None else base_feats(base, feat)
    logit0 = torch.log(torch.from_numpy(p.astype(np.float32) / 32768.0) /
                       (1 - torch.from_numpy(p.astype(np.float32) / 32768.0)))
    y = torch.from_numpy(bit.astype(np.float32))
    ad = Adapter(kind, base)
    opt = torch.optim.AdamW(ad.parameters(), lr=lr, weight_decay=wd)
    n = len(y); steps = max(10, epochs * (n + bs - 1) // bs)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, lr, total_steps=steps)
    for ep in range(epochs):
        perm = torch.randperm(n, generator=torch.Generator().manual_seed(
            seed * 100 + ep))
        for s in range(0, n, bs):
            i = perm[s:s + bs]
            loss = F.binary_cross_entropy_with_logits(
                logit0[i] + ad.delta(h2[i], bd[i]), y[i])
            opt.zero_grad(); loss.backward(); opt.step()
            if sched.last_epoch < steps - 1:
                sched.step()
    return ad


def train_full(kind, base, feat, p, bit, epochs, lr, wd, seed=42,
               bs=16384):
    """last/full retraining (validation only). Returns model and
    delta vec vs base (all weights+biases of trained layers)."""
    import copy
    torch.manual_seed(seed)
    m = copy.deepcopy(base)
    layers = [m.l2, m.head] if kind == "last" else [m.l1, m.l2, m.head]
    for l in (m.l1, m.l2, m.head):
        for par in l.parameters():
            par.requires_grad = l in layers
    opt = torch.optim.AdamW([par for l in layers for par in l.parameters()],
                            lr=lr, weight_decay=wd)
    x_all = torch.from_numpy(feat.astype(np.float32) / 32.0)
    pp = torch.from_numpy(p.astype(np.float32) / 32768.0)
    logit0 = torch.log(pp / (1 - pp))
    y = torch.from_numpy(bit.astype(np.float32))
    n = len(y); steps = max(10, epochs * (n + bs - 1) // bs)
    sched = torch.optim.lr_scheduler.OneCycleLR(opt, lr, total_steps=steps)
    for ep in range(epochs):
        perm = torch.randperm(n, generator=torch.Generator().manual_seed(
            seed * 100 + ep))
        for s in range(0, n, bs):
            i = perm[s:s + bs]
            loss = F.binary_cross_entropy_with_logits(
                logit0[i] + m(x_all[i]), y[i])
            opt.zero_grad(); loss.backward(); opt.step()
            if sched.last_epoch < steps - 1:
                sched.step()
    vec = torch.cat([(l.weight.data - b.weight.data).reshape(-1)
                     for l, b in zip(layers,
                                     [base.l2, base.head] if kind == "last"
                                     else [base.l1, base.l2, base.head])] +
                    [(l.bias.data - b.bias.data).reshape(-1)
                     for l, b in zip(layers,
                                     [base.l2, base.head] if kind == "last"
                                     else [base.l1, base.l2, base.head])])
    return m, vec


def eval_leaf_ce(delta_fn, feat, p, bit, lid):
    """Per-leaf CE bits. delta_fn(feat_chunk)->delta tensor."""
    per = collections.defaultdict(float)
    with torch.no_grad():
        for s in range(0, len(feat), 65536):
            f = feat[s:s+65536]
            pp = torch.from_numpy(p[s:s+65536].astype(np.float32) / 32768.0)
            logit = torch.log(pp / (1 - pp)) + delta_fn(f)
            y = torch.from_numpy(bit[s:s+65536].astype(np.float32))
            ce = (F.binary_cross_entropy_with_logits(
                logit, y, reduction="none") / math.log(2)).numpy()
            u, inv = np.unique(lid[s:s+65536], return_inverse=True)
            sums = np.bincount(inv, weights=ce)
            for uu, vv in zip(u, sums):
                per[int(uu)] += float(vv)
    return per


def admitted(per_leaf_ce, leaf_ids):
    cur = adm = 0.0
    for i in leaf_ids:
        info = leaves[i]
        cur += info["current"]
        adm += min(info["current"], 28.0 + per_leaf_ce.get(i, 1e18))
    return cur, adm


def run_val(a):
    base = load_mlp(a.init)
    qbase = fake_quant_base(base)
    # eval leaves = leaves actually present in validation_eval.bin
    # (leaves.csv lists every leaf; only a hash-selected subset is
    # in the eval rows -- 18 of 77 validation leaves). Leaf->track
    # code via lookup table (leaf ids are small in rows2).
    max_leaf = max(leaves) + 1
    track_names = sorted(set(info["track"] for info in leaves.values()
                             if info["split"] == "validation"))
    tcode = {t: i for i, t in enumerate(track_names)}
    leaf_tcode = np.full(max_leaf, -1, dtype=np.int32)
    for i, info in leaves.items():
        if info["split"] == "validation":
            leaf_tcode[i] = tcode[info["track"]]
    r_eval = np.memmap(os.path.join(D, "validation_eval.bin"),
                       dtype=ROW, mode="r")
    eval_leaf_set = set()
    for s in range(0, len(r_eval), 2000000):
        eval_leaf_set.update(np.unique(
            np.asarray(r_eval["leaf"][s:s + 2000000])).tolist())
    eval_leaves = collections.defaultdict(list)
    for i in sorted(eval_leaf_set):
        assert leaves[i]["split"] == "validation"
        eval_leaves[leaves[i]["track"]].append(i)
    print("val tracks", len(eval_leaves), "eval leaves",
          len(eval_leaf_set), "eval rows", len(r_eval), flush=True)
    # training rows: validation_train, leaf-disjoint from eval
    feat, p, bit, lid = rows_arrays(os.path.join(D, "validation_train.bin"))
    keep = ~np.isin(lid, np.fromiter(eval_leaf_set, dtype=np.int32))
    feat, p, bit, lid = feat[keep], p[keep], bit[keep], lid[keep]
    trk_code = leaf_tcode[lid]
    print("disjoint train rows", len(lid),
          {track_names[i]: int((trk_code == i).sum())
           for i in range(len(track_names))}, flush=True)
    train_h2, train_bd = base_feats(base, feat)
    train_h2 = train_h2.half(); train_bd = train_bd.half()
    recipes = [tuple(float(x) if j else int(x)
                     for j, x in enumerate(r.split(":")))
               for r in a.recipes.split(",")]
    variants = [(kind, ep, lr, wd) for kind in a.kinds.split(",")
                for (ep, lr, wd) in recipes]
    # train all adapters first (small), then one streaming eval pass
    trained = {}   # key -> {track: (adapter_or_model, qb)}, pool
    for kind, epochs, lr, wd in variants:
        t0 = time.time()
        per_track_ad = {}
        for track in track_names:
            m = trk_code == tcode[track]
            if kind in ("last", "full"):
                model, vec = train_full(kind, base, feat[m], p[m], bit[m],
                                        epochs, lr, wd)
                qv, qb = quantize_vec(vec, 1 / 512)
                import copy
                model = copy.deepcopy(base)
                layers = ([model.l2, model.head] if kind == "last"
                          else [model.l1, model.l2, model.head])
                off = 0
                for l in layers:
                    n = l.weight.numel()
                    l.weight.data += qv[off:off+n].reshape(l.weight.shape)
                    off += n
                for l in layers:
                    n = l.bias.numel()
                    l.bias.data += qv[off:off+n]; off += n
                per_track_ad[track] = (model, qb, int(m.sum()))
            elif m.sum() == 0:
                # no leaf-disjoint train rows: ship no adapter
                per_track_ad[track] = (Adapter(kind, base),
                                       np.zeros(0, np.int8), 0)
            else:
                mi = torch.from_numpy(np.flatnonzero(m))
                ad = train_adapter(kind, base, feat[m], p[m], bit[m],
                                   epochs, lr, wd,
                                   h2bd=(train_h2[mi].float(),
                                         train_bd[mi].float()))
                qv, qb = quantize_vec(ad.params_vec().detach(), a.step)
                ad.set_vec(qv)
                per_track_ad[track] = (ad, qb, int(m.sum()))
        pool = None
        if kind not in ("last", "full"):
            ad = train_adapter(kind, base, feat, p, bit, epochs, lr, wd,
                               h2bd=(train_h2.float(), train_bd.float()))
            qv, qb = quantize_vec(ad.params_vec().detach(), a.step)
            ad.set_vec(qv)
            pool = (ad, qb)
        key = f"{kind}:ep{epochs}:lr{lr}:wd{wd}"
        trained[key] = (kind, per_track_ad, pool)
        print("trained", key, f"{time.time()-t0:.0f}s", flush=True)
    # Durable adapter dump BEFORE the (slow, contention-bound)
    # Python eval pass, so a killed run never loses training.
    # Every adapter kind here is affine in h2, so the quantized
    # params_vec plus kind fully determines the delta; an
    # external evaluator can rebuild u/c per track exactly.
    dump = {}
    for key, (kind, per_track_ad, pool) in trained.items():
        if kind in ("last", "full"):
            continue
        dump[key] = {
            "kind": kind, "step": a.step,
            "per_track": {
                t: {"vec": obj.params_vec().detach().tolist(),
                    "qb": [int(x) for x in qb], "ntrain": n}
                for t, (obj, qb, n) in per_track_ad.items()},
            "pool": ({"vec": pool[0].params_vec().detach().tolist(),
                      "qb": [int(x) for x in pool[1]]}
                     if pool is not None else None)}
    with open(os.path.join(OUT, "val_adapters.json"), "w") as fh:
        json.dump(dump, fh)
    print("saved adapters", list(dump), flush=True)
    if getattr(a, "train_only", False):
        return
    del feat, p, bit, lid
    # streaming eval: per-leaf CE for generic, int8 generic, and
    # every variant (per-track adapter + pool)
    names = ["gen", "genq"] + list(trained) + \
            [k + "|pool" for k, v in trained.items() if v[2] is not None]
    per = {n: collections.defaultdict(float) for n in names}
    for s in range(0, len(r_eval), 262144):
        b = r_eval[s:s + 262144]
        f = np.array(b["feat"]); pp = np.array(b["p"])
        bb = np.array(b["bit"]); ll = np.array(b["leaf"])
        x = torch.from_numpy(f.astype(np.float32) / 32.0)
        codes = leaf_tcode[ll]
        with torch.no_grad():
            _, h2 = base.hidden(x)
            bd = base.head(h2).squeeze(-1)
            deltas = {"gen": bd, "genq": qbase(x)}
            for key, (kind, per_track_ad, pool) in trained.items():
                d = torch.empty(len(f))
                for track in track_names:
                    m = np.flatnonzero(codes == tcode[track])
                    if not len(m):
                        continue
                    mi = torch.from_numpy(m)
                    obj = per_track_ad[track][0]
                    if kind in ("last", "full"):
                        d[mi] = obj(x[mi])
                    else:
                        d[mi] = obj.delta(h2[mi], bd[mi])
                deltas[key] = d
                if pool is not None:
                    deltas[key + "|pool"] = pool[0].delta(h2, bd)
            ppp = torch.from_numpy(pp.astype(np.float32) / 32768.0)
            logit0 = torch.log(ppp / (1 - ppp))
            y = torch.from_numpy(bb.astype(np.float32))
            u, inv = np.unique(ll, return_inverse=True)
            for n in names:
                ce = (F.binary_cross_entropy_with_logits(
                    logit0 + deltas[n], y, reduction="none") /
                    math.log(2)).numpy()
                for uu, vv in zip(u, np.bincount(inv, weights=ce)):
                    per[n][int(uu)] += float(vv)
    all_ids = sorted(eval_leaf_set)
    cur, gen_adm = admitted(per["gen"], all_ids)
    _, genq_adm = admitted(per["genq"], all_ids)
    print(f"GENERIC val admitted {(gen_adm/cur-1)*100:+.4f}% "
          f"int8 {(genq_adm/cur-1)*100:+.4f}% cur_bpr "
          f"{cur/sum(leaves[i]['n'] for i in all_ids):.4f}", flush=True)
    results = {"generic_pct": (gen_adm / cur - 1) * 100,
               "generic_int8_pct": (genq_adm / cur - 1) * 100,
               "variants": {}}
    for key, (kind, per_track_ad, pool) in trained.items():
        tot_adm = tot_raw = tot_ent = 0.0
        wins = 0; per_track = {}
        for track, ids in sorted(eval_leaves.items()):
            _, qb, ntrain = per_track_ad[track]
            raw, ent = charge_bits(qb)
            c, adm = admitted(per[key], ids)
            _, gadm = admitted(per["gen"], ids)
            tot_adm += adm; tot_raw += raw; tot_ent += ent
            if adm + ent < gadm - 0.5:
                wins += 1
            per_track[track] = {
                "gross_pp_vs_generic": (adm - gadm) / cur * 100,
                "charge_ent_bits": ent, "charge_raw_bits": raw,
                "train_rows": ntrain}
        pool_pct = None
        if pool is not None:
            _, padm = admitted(per[key + "|pool"], all_ids)
            praw, pent = charge_bits(pool[1])
            pool_pct = {"gross_pp": (padm - gen_adm) / cur * 100,
                        "net_ent_pp": (padm + pent - gen_adm) / cur * 100,
                        "charge_ent": pent}
        results["variants"][key] = {
            "pertrack_gross_pp": (tot_adm - gen_adm) / cur * 100,
            "pertrack_net_raw_pp": (tot_adm + tot_raw - gen_adm) / cur * 100,
            "pertrack_net_ent_pp": (tot_adm + tot_ent - gen_adm) / cur * 100,
            "pertrack_total_pct_vs_current":
                (tot_adm + tot_ent) / cur * 100 - 100,
            "wins_vs_generic": wins, "tracks": len(eval_leaves),
            "pool": pool_pct, "per_track": per_track}
        print(f"VAL {key}: pertrack gross "
              f"{(tot_adm-gen_adm)/cur*100:+.4f}pp net_ent "
              f"{(tot_adm+tot_ent-gen_adm)/cur*100:+.4f}pp net_raw "
              f"{(tot_adm+tot_raw-gen_adm)/cur*100:+.4f}pp wins "
              f"{wins}/{len(eval_leaves)} pool {pool_pct}", flush=True)
    with open(os.path.join(OUT, "val_results.json"), "w") as fh:
        json.dump(results, fh, indent=1)


def run_heldout(a):
    kind, epochs, lr, wd = a.recipe.split(":")
    epochs, lr, wd = int(epochs), float(lr), float(wd)
    base = load_mlp(a.init)
    base2 = load_mlp(a.init2) if a.init2 else None
    qbase = fake_quant_base(base)
    # eval leaves = leaves present in heldout_eval.bin (103 of 507)
    r0 = np.memmap(os.path.join(D, "heldout_eval.bin"), dtype=ROW, mode="r")
    eval_set = set()
    for s in range(0, len(r0), 2000000):
        eval_set.update(np.unique(
            np.asarray(r0["leaf"][s:s + 2000000])).tolist())
    del r0
    eval_leaves = collections.defaultdict(list)
    for i in sorted(eval_set):
        assert leaves[i]["split"] == "heldout"
        eval_leaves[leaves[i]["track"]].append(i)
    # split-half: even-index leaves train, odd eval (per track)
    halfA = {t: ids[0::2] for t, ids in eval_leaves.items()}
    halfB = {t: ids[1::2] for t, ids in eval_leaves.items()}
    setA = set(i for v in halfA.values() for i in v)
    setB = set(i for v in halfB.values() for i in v)
    track_of_leaf = {i: info["track"] for i, info in leaves.items()}
    track_names = sorted(eval_leaves)
    tcode = {t: i for i, t in enumerate(track_names)}
    leaf_tcode = np.full(max(leaves) + 1, -1, dtype=np.int32)
    for i, info in leaves.items():
        if info["split"] == "heldout":
            leaf_tcode[i] = tcode[info["track"]]
    # pass 1: collect capped train rows per track from half A,
    # and in-sample rows (cap) from all leaves
    cap = a.cap_rows
    store = {t: [[], [], []] for t in eval_leaves}   # A rows
    store_all = {t: [[], [], []] for t in eval_leaves}
    cntA = collections.Counter(); cntAll = collections.Counter()
    r = np.memmap(os.path.join(D, "heldout_eval.bin"), dtype=ROW, mode="r")
    print("heldout rows", len(r), "tracks", len(eval_leaves), flush=True)
    for s in range(0, len(r), 1000000):
        b = r[s:s + 1000000]
        lid = np.asarray(b["leaf"])
        codes = leaf_tcode[lid]
        for t in eval_leaves:
            if cntA[t] < cap:
                m = (codes == tcode[t]) & np.isin(lid, np.fromiter(
                    halfA[t], dtype=np.int32))
                if m.any():
                    take = np.flatnonzero(m)[:cap - cntA[t]]
                    store[t][0].append(np.array(b["feat"][take]))
                    store[t][1].append(np.array(b["p"][take]))
                    store[t][2].append(np.array(b["bit"][take]))
                    cntA[t] += len(take)
            if cntAll[t] < cap:
                m = codes == tcode[t]
                if m.any():
                    take = np.flatnonzero(m)[:cap - cntAll[t]]
                    store_all[t][0].append(np.array(b["feat"][take]))
                    store_all[t][1].append(np.array(b["p"][take]))
                    store_all[t][2].append(np.array(b["bit"][take]))
                    cntAll[t] += len(take)
    print("collected A", sum(cntA.values()), "all", sum(cntAll.values()),
          flush=True)
    # train adapters: per-track A, per-track in-sample, pool A
    adsA, adsAll, charges = {}, {}, {}
    pool_feat, pool_p, pool_bit = [], [], []
    for t in sorted(eval_leaves):
        f = np.concatenate(store[t][0]); pp = np.concatenate(store[t][1])
        bb = np.concatenate(store[t][2])
        pool_feat.append(f[::4]); pool_p.append(pp[::4]); pool_bit.append(bb[::4])
        ad = train_adapter(kind, base, f, pp, bb, epochs, lr, wd)
        qv, qb = quantize_vec(ad.params_vec().detach(), a.step)
        ad.set_vec(qv); adsA[t] = ad; charges[t] = charge_bits(qb)
        f2 = np.concatenate(store_all[t][0])
        p2 = np.concatenate(store_all[t][1]); b2 = np.concatenate(store_all[t][2])
        ad2 = train_adapter(kind, base, f2, p2, b2, epochs, lr, wd)
        qv2, qb2 = quantize_vec(ad2.params_vec().detach(), a.step)
        ad2.set_vec(qv2); adsAll[t] = ad2
        print("trained", t, cntA[t], "charge ent", round(charges[t][1]),
              flush=True)
    pool_ad = train_adapter(kind, base, np.concatenate(pool_feat),
                            np.concatenate(pool_p), np.concatenate(pool_bit),
                            epochs, lr, wd)
    qv, qb = quantize_vec(pool_ad.params_vec().detach(), a.step)
    pool_ad.set_vec(qv); pool_charge = charge_bits(qb)
    # pass 2: streaming eval CE per leaf for generic, int8 generic,
    # ensemble, per-track A adapter, per-track in-sample, pool
    names = ["gen", "genq", "ens", "pertrackA", "pertrackAll", "pool"]
    per = {n: collections.defaultdict(float) for n in names}
    for s in range(0, len(r), 262144):
        b = r[s:s + 262144]
        feat = np.array(b["feat"]); pp = np.array(b["p"])
        bit = np.array(b["bit"]); lid = np.array(b["leaf"])
        x = torch.from_numpy(feat.astype(np.float32) / 32.0)
        with torch.no_grad():
            _, h2 = base.hidden(x)
            bd = base.head(h2).squeeze(-1)
            deltas = {"gen": bd, "genq": qbase(x)}
            if base2 is not None:
                deltas["ens"] = (bd + base2(x)) / 2
            else:
                deltas["ens"] = bd
            codes = leaf_tcode[lid]
            dA = torch.empty(len(feat)); dAll = torch.empty(len(feat))
            for t in eval_leaves:
                m = np.flatnonzero(codes == tcode[t])
                if len(m):
                    mi = torch.from_numpy(m)
                    dA[mi] = adsA[t].delta(h2[mi], bd[mi])
                    dAll[mi] = adsAll[t].delta(h2[mi], bd[mi])
            deltas["pertrackA"] = dA; deltas["pertrackAll"] = dAll
            deltas["pool"] = pool_ad.delta(h2, bd)
            ppp = torch.from_numpy(pp.astype(np.float32) / 32768.0)
            logit0 = torch.log(ppp / (1 - ppp))
            y = torch.from_numpy(bit.astype(np.float32))
            u, inv = np.unique(lid, return_inverse=True)
            for n in names:
                ce = (F.binary_cross_entropy_with_logits(
                    logit0 + deltas[n], y, reduction="none") /
                    math.log(2)).numpy()
                for uu, vv in zip(u, np.bincount(inv, weights=ce)):
                    per[n][int(uu)] += float(vv)
        if s % (262144 * 40) == 0:
            print("eval", s, "/", len(r), flush=True)
    all_ids = sorted(i for v in eval_leaves.values() for i in v)
    b_ids = sorted(setB)
    res = {"recipe": a.recipe, "step": a.step, "cap_rows": cap}
    cur, gen_adm = admitted(per["gen"], all_ids)
    res["current_bpr"] = cur / sum(leaves[i]["n"] for i in all_ids)
    for n in ("gen", "genq", "ens", "pertrackAll", "pool"):
        c, adm = admitted(per[n], all_ids)
        res[n + "_pct"] = (adm / cur - 1) * 100
    # charges: pertrackAll net, pool net (pool trained on A rows
    # but evaluated all leaves: declared, charge once)
    tot_ent = sum(charges[t][1] for t in eval_leaves)
    tot_raw = sum(charges[t][0] for t in eval_leaves)
    _, adm_all = admitted(per["pertrackAll"], all_ids)
    res["pertrackAll_net_ent_pct"] = ((adm_all + tot_ent) / cur - 1) * 100
    res["pertrackAll_net_raw_pct"] = ((adm_all + tot_raw) / cur - 1) * 100
    _, adm_pool = admitted(per["pool"], all_ids)
    res["pool_net_ent_pct"] = ((adm_pool + pool_charge[1]) / cur - 1) * 100
    # split-half B evaluation
    curB, genB = admitted(per["gen"], b_ids)
    _, admA_B = admitted(per["pertrackA"], b_ids)
    _, poolB = admitted(per["pool"], b_ids)
    res["splitB"] = {
        "generic_pct": (genB / curB - 1) * 100,
        "pertrack_gross_pp": (admA_B - genB) / curB * 100,
        "pertrack_net_ent_pp": (admA_B + tot_ent - genB) / curB * 100,
        "pertrack_net_raw_pp": (admA_B + tot_raw - genB) / curB * 100,
        "pool_gross_pp": (poolB - genB) / curB * 100,
        "pool_net_ent_pp": (poolB + pool_charge[1] - genB) / curB * 100,
        "leaves": len(b_ids),
        "residuals": sum(leaves[i]["n"] for i in b_ids)}
    wins = 0; per_track = {}
    for t, ids in sorted(eval_leaves.items()):
        _, g = admitted(per["gen"], halfB[t])
        _, aa = admitted(per["pertrackA"], halfB[t])
        if aa + charges[t][1] < g - 0.5:
            wins += 1
        per_track[t] = {"splitB_gross_bits": aa - g,
                        "charge_ent": charges[t][1]}
    res["splitB_wins"] = wins; res["tracks"] = len(eval_leaves)
    res["per_track"] = per_track
    res["charge_ent_total"] = tot_ent; res["charge_raw_total"] = tot_raw
    print(json.dumps({k: v for k, v in res.items() if k != "per_track"},
                     indent=1), flush=True)
    with open(os.path.join(OUT, "heldout_results.json"), "w") as f:
        json.dump(res, f, indent=1)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["val", "heldout"])
    ap.add_argument("--init", required=True)
    ap.add_argument("--init2", default="")
    ap.add_argument("--kinds", default="scale,head,film,filmhead")
    ap.add_argument("--recipes", default="3:3e-3:1e-3")
    ap.add_argument("--recipe", default="film:3:3e-3:1e-3")
    ap.add_argument("--step", type=float, default=1 / 256)
    ap.add_argument("--cap-rows", type=int, default=150000)
    ap.add_argument("--train-only", action="store_true",
                    help="val: train + save adapters, skip Python eval")
    a = ap.parse_args()
    if a.cmd == "val":
        run_val(a)
    else:
        run_heldout(a)
