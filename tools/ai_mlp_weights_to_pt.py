#!/usr/bin/env python3
"""FLSMLPW1 binary weights -> torch state_dict .pt (body.0/body.2/
head naming for tools/ai_mlp_int_export.py; depth 2 only)."""
import struct, sys
import numpy as np, torch
data=open(sys.argv[1],'rb').read()
assert data[:8]==b'FLSMLPW1'
hidden,depth=struct.unpack_from('<ii',data,8);off=16
assert depth==2,depth
sd={}
names=['body.0','body.2','head']
for name in names:
    inn,outn=struct.unpack_from('<ii',data,off);off+=8
    w=np.frombuffer(data,dtype='<f4',count=inn*outn,offset=off).reshape(outn,inn).copy();off+=4*inn*outn
    b=np.frombuffer(data,dtype='<f4',count=outn,offset=off).copy();off+=4*outn
    sd[name+'.weight']=torch.from_numpy(w);sd[name+'.bias']=torch.from_numpy(b)
assert off==len(data)
torch.save(sd,sys.argv[2]);print('wrote',sys.argv[2],'hidden',hidden)
