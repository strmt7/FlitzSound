import math
shapes=[(882000,262144,17),(960000,262144,8),(1920000,524288,7),(670320,262144,1)]
for div in (2,4):
    tot_spans=tot_samp=tot_N=0
    print(f"grid=tier/{div}")
    for N,tier,n in shapes:
        g=tier//div; starts=list(range(0,N,g))
        spans=[]
        for s in starts:
            for L in range(g,tier+1,g):
                if s+L<=N: spans.append((s,L))
            if 0<N-s<=tier and (s,N-s) not in spans: spans.append((s,N-s))
        # max frames: shortest path count = ceil-ish via DP min length g except final
        maxf=math.ceil(N/g) if div==2 else None
        print(N,tier,"x",n,"spans/track",len(spans),"redund",round(sum(l for _,l in spans)/N,4),"starts",len(starts))
        tot_spans+=len(spans)*n; tot_samp+=sum(l for _,l in spans)*n; tot_N+=N*n
    print(" total spans",tot_spans,"weighted redund",round(tot_samp/tot_N,4),"span-samples",tot_samp)
print("incumbent job-sec 35750; tier2 est",35750*2.7875,"tier4 est",35750*8.7641)
for pct in (0.0002,0.0005,0.001):
    print(pct, math.ceil(90411667*pct))
# max frames tier/2 (min len tier/2, final partial any) and tier/4, incumbent frames, extra overhead cap
for N,tier,n in shapes:
    for div in (2,4):
        g=tier//div; maxf=math.ceil(N/g)
        inc=math.ceil(N/tier)
        print(N,"div",div,"maxframes",maxf,"incumbent",inc,"extra32B<=",(maxf-inc)*32)
print("payload retain est MB tier2",2.7875*90411667/1e6,"tier4",8.7641*90411667/1e6)
print("EV illustrative: G3",0.175*0.4,"G1",0.25*0.3,"G4",0.11*0.35)
