#!/usr/bin/env python3
"""Distill / fine-tune / full-track training for the small-AI
correction model (docs/NEURAL.md, 2026-12-18 round).

Follow-up to tools/ai_diverse_train.py (mlp64, -0.133% held-out,
below gate). This tool develops, on the same frozen performer
split and the same per-leaf exact-admission evaluation against
the shipped enhanced+cross probability (model flag +1 bit/leaf):

- longer mlp64 training and seed variance;
- distillation of mlp64 into (a) an additive LUT student: 1-D
  tables over all 64 decoder-causal features plus selected pair
  tables, inference = table reads + adds, 0 MACs/row, int8
  deltas; and (b) smaller MLPs (mlp16/mlp8), soft-target loss
  against the teacher probability plus hard-bit CE;
- per-profile fine-tuning: profiles are decoder-known
  (stream_bits 16 vs >16) x (stream 0 vs 1), so a fine-tuned
  model per profile needs no signalling bits;
- int8 fake-quantization of every variant (per-output-channel
  symmetric weights for MLPs, 1/1024-logit deltas for the LUT (C++ trainer));
- full-track training rows: point --datadir at rows extracted
  from full-track dumps (tools/ai_distill_fulltrack.py +
  tools/ai_diverse_extract.cpp --cap-rows N) instead of the
  3 s-crop rows; held-out evaluation stays on the frozen
  held-out eval leaves for comparability.

Selection protocol: hyper-parameters are chosen on validation
(train split only); final models retrain on train+validation
and are evaluated on held-out. Real data only, clean-room.

Examples:
  ai_distill_train.py mlp --hidden 64 --epochs 12
  ai_distill_train.py lut --epochs 4 --lr 3e-3 --wd 3e-4
  ai_distill_train.py mlp --hidden 16 --epochs 8 --distill 1       --teacher model_mlp64_seed42.pt
  ai_distill_train.py profile --init mlp64.pt --epochs 1
  ai_distill_train.py mlp --hidden 64 --epochs 10       --trainset trainval --eval heldout --seeds 42,7,123
"""
import argparse, csv, json, math, os, time, copy
import numpy as np, torch, torch.nn as nn, torch.nn.functional as F
torch.set_num_threads(2)
ROW=np.dtype([("feat","i1",(64,)),("p","<u2"),("bit","u1"),("pad","u1"),("leaf","<i4")])
D=os.environ.get("AI_DIVERSE_ROWS", "ai-diverse-rows")
# --datadir must apply before leaves.csv is read below.
for _i, _a in enumerate(__import__("sys").argv):
    if _a == "--datadir" and _i + 1 < len(__import__("sys").argv):
        D = __import__("sys").argv[_i + 1]
    elif _a.startswith("--datadir="):
        D = _a.split("=", 1)[1]
def load(p): return np.memmap(p,dtype=ROW,mode="r")
leaves={}
for row in csv.DictReader(open(os.path.join(D,"leaves.csv"))):
    leaves[int(row["leaf_id"])]={k:(float(row[k]) if k in("other","plain","enh","current") else int(row[k]) if k in("stream","n") else row[k]) for k in row}

class MLP(nn.Module):
    def __init__(self,h=64,depth=2,inp=64,feat_cols=None):
        self.feat_cols=feat_cols
        super().__init__(); layers=[]; d=inp
        for _ in range(depth): layers+=[nn.Linear(d,h),nn.GELU()]; d=h
        self.body=nn.Sequential(*layers); self.head=nn.Linear(d,1)
        nn.init.zeros_(self.head.weight); nn.init.zeros_(self.head.bias)
    def forward(self,x): return self.head(self.body(x)).squeeze(-1)
    def macs(self): return sum(l.in_features*l.out_features for l in self.modules() if isinstance(l,nn.Linear))

class Ensemble(nn.Module):
    """Delta-average of same-shape MLPs (seed ensemble control;
    decode MACs multiply by the member count)."""
    def __init__(self,members):
        super().__init__(); self.members=nn.ModuleList(members)
        self.feat_cols=getattr(members[0],"feat_cols",None)
    def forward(self,x):
        return torch.stack([m(x) for m in self.members]).mean(0)
    def macs(self): return sum(m.macs() for m in self.members)

PAIRS=[(0,1),(0,4),(0,12),(0,37),(0,38),(0,48),(0,50),(0,44),(0,46),(0,47),
       (1,12),(4,12),(15,16),(37,38),(40,38),(44,46),(49,50),(53,54),(9,12),(55,58),
       (0,15),(0,21),(0,59),(0,60),(0,17),(0,40),(1,4),(12,15)]
class LUT(nn.Module):
    def __init__(self,bins=16,pair_bins=16,use_1d=True,pairs=PAIRS):
        super().__init__(); self.bins=bins; self.pb=pair_bins; self.pairs=pairs; self.use_1d=use_1d
        if use_1d: self.t1=nn.Parameter(torch.zeros(64,bins))
        self.tp=nn.Parameter(torch.zeros(len(pairs),pair_bins,pair_bins))
        self.bias=nn.Parameter(torch.zeros(1))
        self.register_buffer("pa",torch.tensor([p[0] for p in pairs]))
        self.register_buffer("pc",torch.tensor([p[1] for p in pairs]))
    def forward_i8(self,feat_i8):
        b=((feat_i8.int()+128)*self.bins//256).clamp(0,self.bins-1).long()
        out=self.bias.expand(len(feat_i8))
        if self.use_1d:
            idx=b+torch.arange(64)*self.bins
            out=out+F.embedding(idx,self.t1.reshape(-1,1)).sum(1)
        pb=((feat_i8.int()+128)*self.pb//256).clamp(0,self.pb-1).long()
        pidx=pb[:,self.pa]*self.pb+pb[:,self.pc]+torch.arange(len(self.pairs))*self.pb*self.pb
        out=out+F.embedding(pidx,self.tp.reshape(-1,1)).sum(1)
        return out
    def forward(self,x):
        return self.forward_i8(torch.round(x*32).to(torch.int16))
    def macs(self): return 0

def batches(rows,bs,seed,mask_fn=None):
    n=len(rows); chunk=65536; starts=list(range(0,n,chunk))
    rng=np.random.default_rng(seed); rng.shuffle(starts)
    for st in starts:
        block=rows[st:min(n,st+chunk)]
        block=block[np.random.default_rng(seed+st).permutation(len(block))]
        if mask_fn is not None:
            block=block[mask_fn(block["feat"])]
            if len(block)==0: continue
        for s in range(0,len(block),bs):
            r=block[s:s+bs]
            yield (torch.from_numpy(r["feat"].astype(np.float32)/32.0),
                   torch.from_numpy(r["feat"].astype(np.int16)),
                   torch.from_numpy(r["p"].astype(np.float32)/32768.0),
                   torch.from_numpy(r["bit"].astype(np.float32)))

def delta_of(model,x,xi):
    if isinstance(model,LUT): return model.forward_i8(xi)
    cols=getattr(model,"feat_cols",None)
    return model(x[:,cols]) if cols else model(x)

def train(model,files,epochs,seed,lr=2e-3,wd=1e-4,bs=8192,teacher=None,distill=0.0,mask_fn=None,mask_frac=1.0,freeze_body=False,label="",start_epoch=0):
    torch.manual_seed(seed); np.random.seed(seed)
    if freeze_body and isinstance(model,MLP):
        for p in model.body.parameters(): p.requires_grad=False
    params=[p for p in model.parameters() if p.requires_grad]
    opt=torch.optim.AdamW(params,lr=lr,weight_decay=wd)
    rows_list=[load(p) for p in files]; total=sum(len(r) for r in rows_list)
    steps=max(10,int(epochs*total*mask_frac/bs))
    sched=torch.optim.lr_scheduler.OneCycleLR(opt,lr,total_steps=steps)
    if start_epoch:
        # Resume from a per-epoch checkpoint (weights only; Adam
        # state is fresh). Advance the OneCycle schedule and the
        # epoch loop so data order and LR match the original run.
        import warnings
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            for _ in range(int(start_epoch*total*mask_frac/bs)):
                sched.step()
        print(f"  {label} resumed at epoch {start_epoch} "
              f"lr {opt.param_groups[0]['lr']:.2e}",flush=True)
    for ep in range(start_epoch,epochs):
        model.train(); tot=cnt=0
        for fi,rows in enumerate(rows_list):
            for x,xi,p,y in batches(rows,bs,seed*100+ep+fi,mask_fn):
                d=delta_of(model,x,xi)
                logit=torch.log(p/(1-p))+d
                loss=F.binary_cross_entropy_with_logits(logit,y)
                if teacher is not None and distill>0:
                    with torch.no_grad(): td=teacher(x)
                    tprob=torch.sigmoid(torch.log(p/(1-p))+td)
                    loss=loss+distill*F.binary_cross_entropy_with_logits(logit,tprob)
                opt.zero_grad(); loss.backward(); opt.step()
                if sched.last_epoch<steps-1: sched.step()
                tot+=loss.item()*len(y); cnt+=len(y)
        print(f"  {label} ep{ep} loss/row {tot/cnt/math.log(2):.5f} cnt={cnt}",flush=True)
    return model

def eval_adm(model,path,split,profile_fn=None,leaves_override=None):
    lv=leaves_override or leaves
    rows=load(path); lid=np.asarray(rows["leaf"])
    ch=np.flatnonzero(lid[1:]!=lid[:-1])+1; bounds=[0]+ch.tolist()+[len(rows)]
    per={}; model_is_dict=isinstance(model,dict)
    if not model_is_dict: model.eval()
    with torch.no_grad():
        for s,e in zip(bounds[:-1],bounds[1:]):
            r=rows[s:e]; ce=0.0
            m=model[profile_fn(r["feat"][0])] if model_is_dict else model
            m.eval()
            for a in range(0,len(r),262144):
                rr=r[a:a+262144]
                x=torch.from_numpy(rr["feat"].astype(np.float32)/32.0)
                xi=torch.from_numpy(rr["feat"].astype(np.int16))
                p=torch.from_numpy(rr["p"].astype(np.float32)/32768.0)
                y=torch.from_numpy(rr["bit"].astype(np.float32))
                d=delta_of(m,x,xi)
                ce+=F.binary_cross_entropy_with_logits(torch.log(p/(1-p))+d,y,reduction="sum").item()/math.log(2)
            per[int(lid[s])]=ce
    cur=adm=enh=0.0; res=0; per_track={}
    for leaf_id,ce in per.items():
        info=lv[leaf_id]; assert info["split"]==split,(info,split)
        a=min(info["current"],28.0+ce); cur+=info["current"]; adm+=a; enh+=info["enh"]; res+=info["n"]
        t=per_track.setdefault(info["track"],[0.,0.]); t[0]+=info["current"]; t[1]+=a
    wins=sum(1 for c,a in per_track.values() if a<c-0.5)
    return {"pct":(adm/cur-1)*100,"enh_pct":(enh/cur-1)*100,"wins":wins,"tracks":len(per_track),
            "leaves":len(per),"res":res,"bpr":cur/res,
            "per_track":{k:(v[1]/v[0]-1)*100 for k,v in sorted(per_track.items())}}

def eval_fast(model,path,split,profile_fn=None,leaves_override=None,chunk=262144):
    """Sequential-block exact-admission eval (eval_adm's strided
    leaf-id copy over the memmap was IO-bound). Same accounting:
    min(current, 28+model CE) vs current, +1 flag bit/leaf."""
    lv=leaves_override or leaves
    rows=load(path)
    per={}
    is_dict=isinstance(model,dict)
    if not is_dict: model.eval()
    else:
        for m in model.values(): m.eval()
    with torch.no_grad():
        for s in range(0,len(rows),chunk):
            block=rows[s:s+chunk]
            feat=np.array(block["feat"]); p=np.array(block["p"])
            bit=np.array(block["bit"]); leaf=np.array(block["leaf"])
            if is_dict:
                # profile is constant per leaf; group rows by profile
                prof=np.stack([(feat[:,25]>26).astype(np.int64),
                               (feat[:,24]>0).astype(np.int64)],axis=1)
                delta=np.empty(len(feat),dtype=np.float32)
                for prof_key,m in model.items():
                    sel=(prof[:,0]==prof_key[0])&(prof[:,1]==prof_key[1])
                    if sel.any():
                        x=torch.from_numpy(feat[sel].astype(np.float32)/32.0)
                        xi=torch.from_numpy(feat[sel].astype(np.int16))
                        delta[sel]=delta_of(m,x,xi).numpy()
            else:
                x=torch.from_numpy(feat.astype(np.float32)/32.0)
                xi=torch.from_numpy(feat.astype(np.int16))
                delta=delta_of(model,x,xi).numpy()
            pp=p.astype(np.float64)/32768.0
            logit=np.log(pp/(1-pp))+delta
            # stable BCE in bits
            ce=np.maximum(logit,0)-logit*bit+np.log1p(np.exp(-np.abs(logit)))
            ce/=math.log(2)
            uniq,inv=np.unique(leaf,return_inverse=True)
            sums=np.bincount(inv,weights=ce)
            for u,v in zip(uniq,sums):
                per[int(u)]=per.get(int(u),0.0)+float(v)
    cur=adm=enh=0.0; res=0; per_track={}
    for leaf_id,ce in per.items():
        info=lv[leaf_id]; assert info["split"]==split,(info,split)
        a=min(info["current"],28.0+ce); cur+=info["current"]; adm+=a; enh+=info["enh"]; res+=info["n"]
        t=per_track.setdefault(info["track"],[0.,0.]); t[0]+=info["current"]; t[1]+=a
    wins=sum(1 for c,a in per_track.values() if a<c-0.5)
    return {"pct":(adm/cur-1)*100,"enh_pct":(enh/cur-1)*100,"wins":wins,"tracks":len(per_track),
            "leaves":len(per),"res":res,"bpr":cur/res,
            "per_track":{k:(v[1]/v[0]-1)*100 for k,v in sorted(per_track.items())}}

def fake_quant(model,delta_step=None):
    m=copy.deepcopy(model)
    with torch.no_grad():
        if isinstance(m,LUT):
            step=delta_step or (1/64)
            for p in m.parameters(): p.data=torch.round(p.data/step)*step
        else:
            for layer in m.modules():
                if isinstance(layer,nn.Linear):
                    w=layer.weight.data; scale=(w.abs().amax(dim=1,keepdim=True)/127).clamp(min=1e-12)
                    layer.weight.data=torch.round(w/scale).clamp(-127,127)*scale
    return m

def train_chunked(model,files,epochs,seed,lr=2e-3,wd=1e-4,bs=16384,teacher=None,distill=0.0,mask_fn=None,mask_frac=1.0,freeze_body=False,label="",chunk=262144,checkpoint="",start_epoch=0):
    """Low-memory training: sequential 262k-row blocks (shuffled block
    order, shuffled rows inside), no full preload (OOM under VM
    contention). Teacher deltas precomputed sequentially if needed."""
    torch.manual_seed(seed); np.random.seed(seed)
    rows_list=[load(f) for f in files]
    total=sum(len(r) for r in rows_list)
    tdeltas=None
    if teacher is not None and distill>0:
        tdeltas=[]
        teacher.eval()
        with torch.no_grad():
            for rows in rows_list:
                td=np.empty(len(rows),dtype=np.float32)
                for s in range(0,len(rows),65536):
                    x=torch.from_numpy(rows[s:s+65536]["feat"].astype(np.float32)/32.0)
                    td[s:s+65536]=teacher(x).numpy()
                tdeltas.append(td)
        print(f"  {label} teacher delta precomputed",flush=True)
    if freeze_body and isinstance(model,MLP):
        for par in model.body.parameters(): par.requires_grad=False
    params=[par for par in model.parameters() if par.requires_grad]
    opt=torch.optim.AdamW(params,lr=lr,weight_decay=wd)
    steps=max(10,int(epochs*total*mask_frac/bs))
    sched=torch.optim.lr_scheduler.OneCycleLR(opt,lr,total_steps=steps)
    if start_epoch:
        # Resume from a per-epoch checkpoint (weights only; Adam
        # state is fresh). Advance the OneCycle schedule and the
        # epoch loop so data order and LR match the original run.
        import warnings
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            for _ in range(int(start_epoch*total*mask_frac/bs)):
                sched.step()
        print(f"  {label} resumed at epoch {start_epoch} "
              f"lr {opt.param_groups[0]['lr']:.2e}",flush=True)
    for ep in range(start_epoch,epochs):
        model.train(); tot=cnt=0; t0=time.time()
        blocks=[]
        for fi,rows in enumerate(rows_list):
            for st in range(0,len(rows),chunk): blocks.append((fi,st))
        order=np.random.default_rng(seed*100+ep).permutation(len(blocks))
        for bi in order:
            fi,st=blocks[bi]; rows=rows_list[fi]
            block=rows[st:min(len(rows),st+chunk)]
            feat=np.array(block["feat"]); p=np.array(block["p"]); bit=np.array(block["bit"])
            td=tdeltas[fi][st:st+len(block)] if tdeltas is not None else None
            if mask_fn is not None:
                m=mask_fn(feat); feat,p,bit=feat[m],p[m],bit[m]
                if td is not None: td=td[m]
                if len(feat)==0: continue
            perm=np.random.default_rng(seed*1000+ep*131+bi).permutation(len(feat))
            feat,p,bit=feat[perm],p[perm],bit[perm]
            if td is not None: td=td[perm]
            for s in range(0,len(feat),bs):
                ii=slice(s,s+bs)
                x=torch.from_numpy(feat[ii].astype(np.float32)/32.0)
                xi=torch.from_numpy(feat[ii].astype(np.int16))
                pp=torch.from_numpy(p[ii].astype(np.float32)/32768.0)
                y=torch.from_numpy(bit[ii].astype(np.float32))
                d=delta_of(model,x,xi)
                logit=torch.log(pp/(1-pp))+d
                loss=F.binary_cross_entropy_with_logits(logit,y)
                if td is not None:
                    tprob=torch.sigmoid(torch.log(pp/(1-pp))+torch.from_numpy(td[ii]))
                    loss=loss+distill*F.binary_cross_entropy_with_logits(logit,tprob)
                opt.zero_grad(); loss.backward(); opt.step()
                if sched.last_epoch<steps-1: sched.step()
                tot+=loss.item()*len(y); cnt+=len(y)
        print(f"  {label} ep{ep} loss/row {tot/cnt/math.log(2):.5f} cnt={cnt} {time.time()-t0:.0f}s",flush=True)
        if checkpoint: torch.save(model.state_dict(),checkpoint)
    return model


def profile_of(feat_row):
    # Decoder-known profile: (stream_bits>16, stream). feat25 =
    # stream_bits/24*32 (16-bit -> 21, 24-bit -> 32), feat24 =
    # stream*32. No signalling needed at decode.
    return (1 if int(feat_row[25]) > 26 else 0, 1 if int(feat_row[24]) > 0 else 0)

def profile_mask(profile):
    def mask(feat):
        bits = (feat[:, 25] > 26).astype(np.int64)
        stream = (feat[:, 24] > 0).astype(np.int64)
        return (bits == profile[0]) & (stream == profile[1])
    return mask

def export_json(model, path):
    """Int8 export: MLP per-output-channel scales, LUT 1/64 deltas."""
    out = {"kind": "lut" if isinstance(model, LUT) else "mlp"}
    if isinstance(model, LUT):
        out["bins"] = model.bins; out["pair_bins"] = model.pb
        out["pairs"] = model.pairs; out["delta_step"] = 1 / 64
        out["t1_q"] = np.round(model.t1.detach().numpy() * 64).astype(int).tolist()
        out["tp_q"] = np.round(model.tp.detach().numpy() * 64).astype(int).tolist()
        out["bias_q"] = int(round(float(model.bias.detach()) * 64))
    else:
        layers = []
        for layer in model.modules():
            if isinstance(layer, nn.Linear):
                w = layer.weight.detach().numpy()
                scale = np.maximum(np.abs(w).max(axis=1) / 127, 1e-12)
                q = np.round(w / scale[:, None]).clip(-127, 127).astype(int)
                layers.append({"w_q": q.tolist(), "scale": scale.tolist(),
                               "bias": layer.bias.detach().numpy().tolist()})
        out["layers"] = layers
    with open(path, "w") as f:
        json.dump(out, f)

def make(cmd, hidden, feat_cols=None):
    if cmd.startswith("mlp"):
        return MLP(hidden, inp=len(feat_cols) if feat_cols else 64,
                   feat_cols=feat_cols)
    if cmd == "lut": return LUT()
    if cmd == "lut32": return LUT(bins=32, pair_bins=16)
    if cmd == "lutbig": return LUT(bins=32, pair_bins=32)
    raise SystemExit(cmd)

if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", help="mlp|lut|lut32|lutbig|profile|eval "
                    "(eval: --init ckpt[,ckpt...] ensemble, no training)")
    ap.add_argument("--epochs", type=int, default=4)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--seeds", default="", help="comma list; overrides --seed")
    ap.add_argument("--lr", type=float, default=2e-3)
    ap.add_argument("--wd", type=float, default=1e-4)
    ap.add_argument("--hidden", type=int, default=64)
    ap.add_argument("--bs", type=int, default=8192)
    ap.add_argument("--distill", type=float, default=0.0)
    ap.add_argument("--teacher", default="", help="mlp64 checkpoint to distill")
    ap.add_argument("--out", default="")
    ap.add_argument("--export", default="", help="int8 JSON export path")
    ap.add_argument("--init", default="")
    ap.add_argument("--start-epoch", type=int, default=0,
                    help="resume epoch (with --init checkpoint)")
    ap.add_argument("--eval", default="validation")
    ap.add_argument("--trainset", default="train")  # train | trainval
    ap.add_argument("--datadir", default="")
    ap.add_argument("--features", default="",
                    help="comma list of feature indices (reduced-"
                         "feature student; decoder-computable subset)")
    ap.add_argument("--freeze-body", action="store_true",
                    help="profile fine-tune: head only")
    a = ap.parse_args()
    dd = a.datadir or D
    tfiles = [os.path.join(dd, "train_train.bin")] + (
        [os.path.join(dd, "validation_train.bin")]
        if a.trainset == "trainval" else [])
    efile = os.path.join(dd, f"{a.eval}_eval.bin")
    lv = leaves
    if a.datadir:
        lv = {}
        for row in csv.DictReader(open(os.path.join(dd, "leaves.csv"))):
            lv[int(row["leaf_id"])] = {
                k: (float(row[k]) if k in ("other", "plain", "enh", "current")
                    else int(row[k]) if k in ("stream", "n") else row[k])
                for k in row}
    teacher = None
    if a.distill > 0:
        teacher = MLP(64)
        teacher.load_state_dict(torch.load(
            a.teacher or os.path.join(D, "model_mlp64_seed42.pt")))
        teacher.eval()
    seeds = [int(x) for x in a.seeds.split(",")] if a.seeds else [a.seed]
    for seed in seeds:
        t0 = time.time()
        if a.cmd == "profile":
            # Fine-tune one copy per decoder-known profile on that
            # profile's training rows only, from --init.
            assert a.init, "profile needs --init checkpoint"
            models = {}
            # profile fractions for the LR schedule (sampled)
            _all = load(tfiles[0])
            sample = _all[::max(1, len(_all)//200000)]["feat"]
            for prof in [(0, 0), (0, 1), (1, 0), (1, 1)]:
                frac = float(profile_mask(prof)(sample).mean())
                m = MLP(a.hidden)
                m.load_state_dict(torch.load(a.init))
                if frac > 0.005:
                    train_chunked(m, tfiles, a.epochs, seed, lr=a.lr, wd=a.wd,
                          bs=a.bs, mask_fn=profile_mask(prof),
                          mask_frac=max(frac, 0.01),
                          freeze_body=a.freeze_body,
                          label=f"profile{prof}")
                models[prof] = m
                print(f"  profile {prof} train-row fraction {frac:.3f}",
                      flush=True)
            ev = eval_fast(models, efile, a.eval, profile_fn=profile_of,
                          leaves_override=lv)
            qmodels = {k: fake_quant(m) for k, m in models.items()}
            q = eval_fast(qmodels, efile, a.eval, profile_fn=profile_of,
                         leaves_override=lv)
            base = MLP(a.hidden); base.load_state_dict(torch.load(a.init))
            bev = eval_fast(base, efile, a.eval, leaves_override=lv)
            print(f"RESULT profile h{a.hidden} ep{a.epochs} seed{seed} "
                  f"lr{a.lr} freeze={a.freeze_body} trainset={a.trainset} "
                  f"eval={a.eval}: {ev['pct']:+.4f}% int8 {q['pct']:+.4f}% "
                  f"(global init {bev['pct']:+.4f}%) wins "
                  f"{ev['wins']}/{ev['tracks']} time {time.time()-t0:.0f}s",
                  flush=True)
            continue
        feat_cols = ([int(x) for x in a.features.split(",")]
                     if a.features else None)
        # Seed before model creation so --seed controls both
        # initialization and data order (previously initialization
        # was uncontrolled per-process randomness; docs/NEURAL.md).
        torch.manual_seed(seed); np.random.seed(seed)
        if a.cmd == "eval":
            assert a.init, "eval needs --init checkpoint(s)"
            members = []
            for ckpt in a.init.split(","):
                m = MLP(a.hidden,
                        inp=len(feat_cols) if feat_cols else 64,
                        feat_cols=feat_cols)
                m.load_state_dict(torch.load(ckpt)); m.eval()
                members.append(m)
            model = members[0] if len(members) == 1 else Ensemble(members)
        else:
            model = make(a.cmd, a.hidden, feat_cols)
            if a.init:
                model.load_state_dict(torch.load(a.init))
            train_chunked(model, tfiles, a.epochs, seed, lr=a.lr, wd=a.wd,
                  bs=a.bs, teacher=teacher, distill=a.distill, label=a.cmd,
                  checkpoint=a.out,
                  start_epoch=a.start_epoch)
        if a.eval == "none":
            ev = {"pct": 0.0, "wins": 0, "tracks": 0, "bpr": 0.0,
                  "enh_pct": 0.0}
            q = {"pct": 0.0}
        else:
            ev = eval_fast(model, efile, a.eval, leaves_override=lv)
            q = eval_fast(fake_quant(model), efile, a.eval,
                          leaves_override=lv)
        print(f"RESULT {a.cmd} h{a.hidden} ep{a.epochs} seed{seed} "
              f"lr{a.lr} wd{a.wd} bs{a.bs} distill{a.distill} "
              f"trainset={a.trainset} eval={a.eval} datadir={dd}: "
              f"{ev['pct']:+.4f}% int8 {q['pct']:+.4f}% wins "
              f"{ev['wins']}/{ev['tracks']} bpr {ev['bpr']:.4f} "
              f"enh {ev['enh_pct']:+.4f}% time {time.time()-t0:.0f}s "
              f"params {sum(p.numel() for p in model.parameters())} "
              f"macs/row {model.macs()}", flush=True)
        if a.out:
            out = a.out if len(seeds) == 1 else a.out.replace(
                ".pt", f"_seed{seed}.pt")
            torch.save(model.state_dict(), out)
        if a.export:
            export_json(model, a.export)
