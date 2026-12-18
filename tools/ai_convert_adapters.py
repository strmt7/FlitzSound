#!/usr/bin/env python3
"""Convert ai_pertrack_finetune.py val_adapters.json to the
text format tools/ai_pertrack_eval.cpp reads. Every adapter
kind is affine in h2, so each becomes u[64], c plus its
raw/entropy int8 charge. Usage:
  ai_convert_adapters.py val_adapters.json base.pt out.txt"""
import json, math, sys, torch
dump=json.load(open(sys.argv[1])); sd=torch.load(sys.argv[2])
hw=sd["head.weight"].numpy().reshape(-1); hb=float(sd["head.bias"][0])
def charge(qb):
    if len(qb)==0: return 1.0,1.0
    from collections import Counter
    n=len(qb); ent=-sum((c/n)*math.log2(c/n) for c in Counter(qb).values())*n+32
    return 8*n+32, ent
def uc(kind,vec):
    import numpy as np
    v=np.array(vec,dtype=np.float64)
    if kind=="scale": return (1+v[0])*hw, (1+v[0])*hb+v[1]
    if kind=="head": return hw+v[:64], hb+v[64]
    if kind=="film": return (1+v[:64])*hw, float(v[64:]@hw)+hb
    if kind=="filmhead":
        w=hw+v[128:192]; return (1+v[:64])*w, float(v[64:128]@w)+hb+v[192]
    raise ValueError(kind)
with open(sys.argv[3],"w") as f:
    for key,d in dump.items():
        f.write(f"KIND {key}\n")
        for track,a in sorted(d["per_track"].items()):
            u,c=uc(d["kind"],a["vec"]); raw,ent=charge(a["qb"])
            f.write(f"TRACK {track} {raw:.1f} {ent:.3f} {c:.9g} "+" ".join(f"{x:.9g}" for x in u)+"\n")
        if d["pool"]:
            u,c=uc(d["kind"],d["pool"]["vec"]); raw,ent=charge(d["pool"]["qb"])
            f.write(f"POOL {raw:.1f} {ent:.3f} {c:.9g} "+" ".join(f"{x:.9g}" for x in u)+"\n")
    f.write("END\n")
print("wrote",sys.argv[3],list(dump))
