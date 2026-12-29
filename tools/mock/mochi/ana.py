import numpy as np, pickle, sys
from scipy.io import wavfile
from scipy.signal import resample_poly, firwin, fftconvolve
from concurrent.futures import ProcessPoolExecutor
SR=22050
NAMES="E1 G#1 C2 E2 G#2 C3 E3 G#3 C4 E4 G#4 C5 E5 G#5 C6 E6 G#6 C7".split()
KEYS=[28+4*i for i in range(18)]
def load(n,v):
    sr,x=wavfile.read(f'src/JHPiano_Sus_Close_{n}_vl{v}_rr1.wav')
    x=x.astype(float)/(2**31 if x.dtype==np.int32 else 32768.)
    x=x.mean(1) if x.ndim>1 else x
    x=x[:sr*7]; x=x-x.mean()
    return resample_poly(x,1,2,window=('kaiser',10.0))
def partials(x,key):
    n=int(1.5*SR); s=x[int(.04*SR):int(.04*SR)+n]*np.hanning(n); N=1<<18
    X=np.abs(np.fft.rfft(s,N)); df=SR/N; f0=440*2**((key-69)/12)
    def peak(f,w):
        a,b=int((f-w)/df),int((f+w)/df)+1
        if b>=len(X)-2: return None
        k=a+np.argmax(X[a:b]); return k*df,X[k]
    # f0 from the first partials, then f0 and B refined upwards
    B=1e-4*2**((key-48)/9) if key>48 else 1.2e-4; ks=[];fs=[];ws=[]
    cur=f0
    for k in range(1,90):
        f=k*cur*np.sqrt(1+B*k*k)
        if f>9800: break
        p=peak(f,min(.3*f0,.02*f+1.0))
        if p is None: break
        floor=np.median(X[int(max(0,f-f0*.5)/df):int((f+f0*.5)/df)+1])
        if p[1]>8*floor:
            ks.append(k);fs.append(p[0]);ws.append(1.0)
        if len(ks)>=3:
            K=np.array(ks,float);F=np.array(fs)
            A=np.stack([np.ones_like(K),K*K],1); y=(F/K)**2
            for _ in range(3):
                w=1/(1+((A@np.linalg.lstsq(A,y,rcond=None)[0]-y)/(y*4e-3))**2)
                c=np.linalg.lstsq(A*w[:,None],y*w,rcond=None)[0]
            if c[0]>0: cur=np.sqrt(c[0]); B=float(np.clip(c[1]/c[0],1e-6,2e-2))
    return cur,B
def modes(x,f0,B):
    out=[]; T=len(x)
    for k in range(1,90):
        f=k*f0*np.sqrt(1+B*k*k)
        if f>9300: break
        bw=min(f0*.42,40.0); D=int(SR/(bw*4)); 
        h=firwin(int(SR/bw*2.2)|1,bw,fs=SR)
        n=np.arange(T); z=fftconvolve(x*np.exp(-2j*np.pi*f*n/SR),h)[len(h)//2:][:T:D]*2; fs=SR/D
        a=int(.03*fs)+1; b=int(min(4.0,.6+260/f*2+1.5)*fs); s=z[a:b]
        noise=np.median(np.abs(z[-len(z)//8:]))
        good=np.nonzero(np.abs(s)>noise*2.5)[0]
        if len(good)<8: continue
        s=s[:max(good[-1],12)]
        L=min(len(s)//2,80)
        if L<4: continue
        H=np.lib.stride_tricks.sliding_window_view(s,L+1)[:600]
        U,S_,V=np.linalg.svd(H[:, :],full_matrices=False)
        best=None
        for r in (1,2):
            W=V[:r].conj().T if False else V[:r].T
            p=np.linalg.eigvals(np.linalg.pinv(W[:-1])@W[1:])
            d=-np.log(np.abs(p))*fs; w=np.angle(p)*fs/(2*np.pi)
            if np.any(d<.05) or np.any(d>400) or np.any(np.abs(w)>bw): 
                d=np.clip(d,.05,400)
                if np.any(np.abs(w)>bw): continue
            q=np.exp((-d+2j*np.pi*w)/fs); E=q[None,:]**np.arange(len(s))[:,None]
            c=np.linalg.lstsq(E,s,rcond=None)[0]; e=np.mean(np.abs(E@c-s)**2)/np.mean(np.abs(s)**2)
            if best is None or e<best[0]*.6: best=(e,[(k,f+w[i],d[i]) for i in range(r)])
        if best: out+=best[1]
    return out
def fit(x,ms,t0=0.012,t1=1.6):
    a,b=int(t0*SR),int(t1*SR); t=np.arange(a,b)/SR
    f=np.array([m[1] for m in ms]); d=np.array([m[2] for m in ms])
    g=np.exp(-1.2*t)[:,None]       # (the start matters most)
    E=np.exp(-np.outer(t,d))*g; A=np.hstack([E*np.cos(2*np.pi*np.outer(t,f)),E*np.sin(2*np.pi*np.outer(t,f))])
    G=A.T@A; lam=1e-5*np.trace(G)/len(G)
    c=np.linalg.solve(G+lam*np.eye(len(G)),A.T@(x[a:b]*g[:,0])); n=len(ms)
    return c[:n]-1j*c[n:]         # Re(c e^{jwt})
def synth(ms,c,T,r=1.0):
    t=np.arange(T)/SR; y=np.zeros(T)
    for m,q in zip(ms,c): y+=np.real(q*np.exp((2j*np.pi*m[1]*r-m[2])*t))
    return y
def one(i):
    n,key=NAMES[i],KEYS[i]; h=load(n,4); s=load(n,2)
    f0,B=partials(h,key); ms=modes(h,f0,B); ch=fit(h,ms); cs=fit(s,ms)
    r=h-synth(ms,ch,len(h)); rs=s-synth(ms,cs,len(s))
    e=lambda y,a,b:10*np.log10(np.mean(y[int(a*SR):int(b*SR)]**2)+1e-12)
    print(f"{n:4} f0 {f0:7.2f} ({1200*np.log2(f0/(440*2**((key-69)/12))):+5.1f}c) B {B:.1e} modes {len(ms):3}  left over, dB under the note: hard",*[f"{e(r,a,b)-e(h,a,b):5.1f}" for a,b in((0,.02),(.02,.06),(.06,.12),(.12,.25),(.25,.6),(.6,1.5))]," soft",*[f"{e(rs,a,b)-e(s,a,b):5.1f}" for a,b in((0,.02),(.02,.06),(.12,.25),(.6,1.5))],flush=True)
    return dict(name=n,key=key,f0=f0,B=B,ms=ms,ch=ch,cs=cs)
if __name__=='__main__':
    import os; os.environ['OMP_NUM_THREADS']='1'
    with ProcessPoolExecutor(5) as ex: R=list(ex.map(one,range(18)))
    pickle.dump(R,open('ana.pkl','wb'))
