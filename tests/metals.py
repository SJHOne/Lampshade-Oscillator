"""Measures recordings of gongs and cymbals, kept outside the project, against the engine's: how loud each octave is as time goes by, and how long it takes to die.
python metals.py file ... (WAV, or .f32 at 48000)"""
import sys, os, numpy as np, soundfile as sf, scipy.signal as ss
sr=48000; bands=[(45,90),(90,180),(180,355),(355,710),(710,1400),(1400,2800),(2800,5600),(5600,11000),(11000,18000)]; times=(.01,.03,.06,.12,.25,.5,1,2,4,7)
def read(p):
    if p.endswith('.f32'): x=np.fromfile(p,np.float32).astype(float); r=sr
    else: x,r=sf.read(p); x=x.mean(1) if x.ndim>1 else x
    x=ss.resample_poly(x,sr,r) if r!=sr else x; e=np.abs(x); on=int(np.argmax(e>.05*e.max())); return np.concatenate([x[max(0,on-48):],np.zeros(sr//10)])
def levels(x):
    """dB of each band at each time, against the loudest 50 ms of the whole."""
    k=lambda n:np.ones(n)/n; whole=10*np.log10(ss.fftconvolve(x**2,k(2400),'same').max()); out=[]
    for a,b in bands: y=ss.sosfiltfilt(ss.butter(3,[a,b],'band',fs=sr,output='sos'),x)**2; out.append([10*np.log10(y[int(t*sr*.8):int(t*sr*1.25)+240].mean()+1e-14)-whole if t*sr*1.25+240<len(y) else np.nan for t in times])
    return np.array(out)
def tones(x,n=10):
    s=x[int(.3*sr):int(3*sr)]; F=np.abs(np.fft.rfft(s*np.hanning(len(s)),1<<18)); f=np.fft.rfftfreq(1<<18,1/sr); F[f<30]=0; p,_=ss.find_peaks(F,distance=int(4/f[1]),height=F.max()*.02); p=sorted(p[np.argsort(-F[p])][:n]); return [(round(f[i],1),round(20*np.log10(F[i]/F.max()))) for i in p]
if __name__=='__main__':
    print('times',*times)
    for p in sys.argv[1:]:
        x=read(p); L=levels(x); print(os.path.basename(p),'%.1f s'%(len(x)/sr)); [print('  %5d-%-5d'%b,' '.join('%5.0f'%v for v in r)) for b,r in zip(bands,L)]; print('   tones',' '.join('%s(%d)'%t for t in tones(x)))
