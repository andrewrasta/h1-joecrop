import numpy as np, pickle, sys, os
from concurrent.futures import ProcessPoolExecutor
from scipy.signal import resample_poly, firwin, fftconvolve
from ana import SR, load, NAMES, KEYS
R=pickle.load(open('ana.pkl','rb'))
STEP=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IDX=[-1,-1,-1,-1,2,4,6,8]
RAMP=44                                         # samples at 22.05 kHz: 2 ms
def ramp(n):
    r=np.ones(n); r[:RAMP]=.5-.5*np.cos(np.pi*np.arange(RAMP)/RAMP); return r
def adpcm(x,s0):
    p=0;s=s0;out=[];y=[]
    for v in np.round(x).astype(int):
        st=STEP[s]; d=v-p; c=8 if d<0 else 0; d=abs(d); q=min(7,(d*4)//st); 
        e=st>>3; e+=(st if q&4 else 0)+(st>>1 if q&2 else 0)+(st>>2 if q&1 else 0)
        p=max(-32768,min(32767,p-e if c else p+e)); s=max(0,min(88,s+IDX[q])); out.append(c|q); y.append(p)
    return out,np.array(y,float)
def best(x):
    g=min(30000/np.abs(x).max(),1e6); r=min(((np.sum((adpcm(x*g,s)[1]-x*g)**2),s) for s in (8,20,32,44,56,68)))
    c,y=adpcm(x*g,r[1]); return c,y/g,1/g*32768,r[1]
def fitq(x,f,d,t1=1.3):
    b=int(t1*SR); t=np.arange(b)/SR; w=ramp(b)*np.exp(-1.0*t); 
    E=np.exp(-np.outer(t,d))*w[:,None]; ph=2*np.pi*np.outer(t,f); A=np.hstack([E*np.cos(ph),E*np.sin(ph)])
    G=A.T@A; c=np.linalg.solve(G+1e-5*np.trace(G)/len(G)*np.eye(len(G)),A.T@(x[:b]*np.exp(-1.0*t))); n=len(f); return c[:n]-1j*c[n:]
def one(a):
    i,na,nb,ra=a; z=R[i]; h=load(z['name'],4); s=load(z['name'],2); f=np.array([m[1] for m in z['ms']]); d=np.array([m[2] for m in z['ms']]); c=z['ch']; cs=z['cs']
    e=np.maximum(np.abs(c),np.abs(cs))**2*np.minimum(1/(2*d),1.0)*(f/(f+500))**1.0
    M=int(round(np.interp(z['key'],[28,96],[44,10]))); k=np.sort(np.argsort(-e)[:M]); f=f[k]; d=d[k]
    qf=np.round(np.log2(f/20)*6553.6).clip(0,65535).astype(int); f=20*2**(qf/6553.6)
    qd=np.round(20*np.log2(d/.05)).clip(0,255).astype(int); d=.05*2**(qd/20)
    ch=fitq(h,f,d); cs=fitq(s,f,d)
    amp=lambda c:np.round(-12*np.log2(np.abs(c)+1e-9)).clip(0,255).astype(int)
    ah,as_=amp(ch),amp(cs); ph=np.round(np.angle(ch)/(2*np.pi)*256).astype(int)%256
    T=int(.5*SR); t=np.arange(T)/SR; y=ramp(T)*np.sum([2**(-a/12)*np.exp(-D*t)*np.cos(2*np.pi*F*t+p*2*np.pi/256) for a,D,F,p in zip(ah,d,f,ph)],0)
    r=h[:T]-y
    rb=r[:nb].copy(); n4=nb//4; rb[-n4:]*=.5+.5*np.cos(np.pi*np.arange(n4)/n4); cb,yb,gb,sb=best(rb)
    lo=resample_poly(r,1,2)[:na].copy(); n4=na//3; lo[-n4:]*=.5+.5*np.cos(np.pi*np.arange(n4)/n4); ca,ya,ga,sa=best(lo)
    db=lambda u,v:10*np.log10(np.mean(u**2)/np.mean(v**2))
    print(f"{z['name']:4} modes {len(f):2}  first 0.25 s, error under the recording: ring alone {db(r[:nb],h[:nb]):6.1f} dB, B {db(yb-r[:nb],h[:nb]):6.1f} dB",flush=True)
    return dict(key=z['key'],f=qf,d=qd,ph=ph,ah=ah,as_=as_,ca=ca,ga=ga,sa=sa,cb=cb,gb=gb,sb=sb)
if __name__=='__main__':
    NA,NB=int(sys.argv[1]),int(sys.argv[2])
    with ProcessPoolExecutor(5) as ex: Z=list(ex.map(one,[(i,NA,NB,0) for i in range(18)]))
    nib=lambda c:[c[j]|(c[j+1]<<4) for j in range(0,len(c)-1,2)]
    K=Z[1::3]                                       # (a knock serves three notes: it is the case more than the string)
    o=["/* h1 - MOCHI's GRAND: a Steinway B's overtones, and its hammer. Written by tools/mock/mochi/pack.py from VCSL's"," * recordings (CC0): do not edit. */","#pragma once","#include <stdint.h>",
       "typedef struct PMode { uint16_t f; uint8_t d, ph, ah, as; } PMode;    /* pitch, decay, phase, level struck hard and softly */",
       "typedef struct PZone { uint8_t key, n; uint16_t mode; } PZone;","typedef struct PKnock { uint8_t key, step; float g; } PKnock;",f"#define PA_N {NA}",f"#define PZONES {len(Z)}",f"#define PKNOCKS {len(K)}"]
    o.append("static const PMode p_modes[] = {"); m=0; zs=[]
    for z in Z:
        o.append("".join("{%d,%d,%d,%d,%d},"%t for t in zip(z['f'],z['d'],z['ph'],z['ah'],z['as_']))); zs.append("{%d,%d,%d},"%(z['key'],len(z['f']),m)); m+=len(z['f'])
    o.append("};\nstatic const PZone p_zones[PZONES] = {"+"".join(zs)+"};")
    o.append("static const PKnock p_knocks[PKNOCKS] = {"+"".join("{%d,%d,%.6ff},"%(z['key'],z['sa'],z['ga']) for z in K)+"};")
    o.append("static const uint8_t p_a[PKNOCKS][PA_N / 2] = {"); o+=["{"+",".join(map(str,nib(z['ca'])))+"}," for z in K]; o.append("};")
    open(sys.argv[3],'w').write("\n".join(o)+"\n"); print(m*6+len(Z)*4+len(K)*(8+NA//2),'bytes')
