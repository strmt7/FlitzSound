import numpy as np, wave, glob, os, json
files=sorted(glob.glob(os.path.expanduser('~/workspace/flitzsound-work/corpus/extra3-excerpts/*.wav')))
sel=[]
for f in files:
    w=wave.open(f)
    if w.getframerate()==44100 and w.getsampwidth()==2 and any(a in f for a in ['komiku','loyalty','soft']): sel.append(f)
sel=sel[::2]
SEG=4096; segs=[]; meta=[]
for ti,f in enumerate(sel):
    w=wave.open(f); n=w.getnframes(); ch=w.getnchannels()
    x=np.frombuffer(w.readframes(n),dtype=np.int16).reshape(-1,ch).astype(np.float64); mono=x.mean(1)
    for s in range(0,len(mono)-SEG,4*SEG):
        seg=mono[s:s+SEG]
        if np.sqrt((seg**2).mean())<100: continue
        spec=np.abs(np.fft.rfft(seg*np.hanning(SEG)))
        bands=np.array([spec[int(2**(i/8)):max(int(2**((i+1)/8)),int(2**(i/8))+1)].mean() for i in range(64)])
        v=np.log1p(bands); v-=v.mean(); v/=np.linalg.norm(v)+1e-9
        segs.append(seg); meta.append((ti,s,v))
print(len(sel),'tracks',len(segs),'segments',flush=True)
V=np.stack([m[2] for m in meta]); T=np.array([m[0] for m in meta]); sim=V@V.T
def rice_bps(d):
    z=np.where(d>=0,2*d,-2*d-1).astype(np.int64)
    # optimal k approx via mean
    m=z.mean(); k=max(0,int(np.floor(np.log2(max(m,1)))))
    return min(np.mean((z>>kk)+1+kk) for kk in range(max(0,k-2),k+3))
out={}
for kind in ['cross','within']:
    rows=[]
    for i in range(len(segs)):
        if kind=='cross': mask=T!=T[i]
        else: mask=(T==T[i])&(np.abs(np.arange(len(segs))-i)>2)
        s=np.where(mask,sim[i],-2); j=int(np.argmax(s))
        if s[j]<0.90: rows.append((float(s[j]),0.0,0.0,0.0)); continue
        x,y=segs[i],segs[j]
        # FFT cross-correlation for best shift +-2048
        X=np.fft.rfft(x,4*SEG); Y=np.fft.rfft(y,4*SEG)
        corr=np.fft.irfft(X*np.conj(Y))
        shifts=np.concatenate([np.arange(0,2049),np.arange(-2048,0)])
        vals=np.concatenate([corr[:2049],corr[-2048:]])
        sh=int(shifts[np.argmax(np.abs(vals))])
        yy=np.roll(y,sh); a=np.dot(x,yy)/max(np.dot(yy,yy),1); a=np.clip(a,-2,2)
        d=np.round(x-a*yy)
        pred=lambda v: v[2:]-2*v[1:-1]+v[:-2]
        rows.append((float(s[j]),float(rice_bps(pred(d))),float(np.corrcoef(x,yy)[0,1]),float(rice_bps(pred(np.round(x))))))
    a=np.array(rows); out[kind]=rows
    print(kind)
    for th in [0.85,0.9,0.95,0.99]: print(f' sim>{th}: {(a[:,0]>th).mean()*100:.2f}%')
    m=a[:,1]>0
    print(' matched',m.mean(),'diff bps median',np.median(a[m,1]),'base bps median',np.median(a[m,3]),'corr median',np.median(a[m,2]))
    print(' saving vs own base bps mean admitted',np.sum(np.maximum(a[m,3]-a[m,1],0))/len(a),'cov diff<base',(m&(a[:,1]<a[:,3])).mean())
    for bar in [9.222,5,3]:
        cov=(m&(a[:,1]<bar)).mean(); save=np.sum(np.maximum(bar-a[m,1],0))/len(a)
        print(f' bar{bar}: cov {cov*100:.2f}% gross {save:.4f} bps ({save/bar*100:.3f}%) net-ref32 {save-32/SEG:.4f}')
    for i in np.argsort(-a[:,0])[:4]: print(' top',os.path.basename(sel[meta[i][0]])[:38],meta[i][1],np.round(a[i],3))
json.dump(out,open(os.path.expanduser('~/workspace/flitzsound-work/pattern_probe.json'),'w'))
