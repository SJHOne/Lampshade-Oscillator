"""Trial sounds for the lampshade. All are calculated from measured frequencies and decays: no recording is played. python lampshade.py"""
import numpy as np, scipy.signal as ss, soundfile as sf, os
sr=48000; TAU8=np.pi/4; here=os.path.dirname(os.path.abspath(__file__)); rnd=np.random.default_rng(1968)
# Each pair of modes: waves round the rim (n), the two frequencies, their decays (seconds to -60 dB) and level.
GREEN=[(2,144.44,147.86,11.9,15.0,.0102),(3,431.85,434.75,11.2,10.5,.037),(4,868.70,871.77,6.4,5.0,.0206),(5,1438.72,1442.70,3.7,4.1,.0087),(6,2127.0,2133.9,3.2,2.2,.0034),(7,2923.9,2926.0,1.46,.9,.0030),(8,3784.1,3786.9,.6,1.07,.0042),(3,1737.8,1743.1,.54,1.9,.0007)]
WHITE=[(2,133.6,134.4,8,8,.004),(3,413.6,414.5,6.5,7.5,.0073),(4,764.32,765.84,3.5,4.3,.032),(3,827.05,829.91,4.2,3.3,.011),(4,943.0,944.2,1.0,3.0,.0036),(5,1113.8,1119.7,3.2,2.2,.036),(4,1241.7,1244.1,1.3,2.0,.0035),(5,1378.2,1382.8,2.3,2.6,.0255),(6,1569.3,1571.7,3.1,1.7,.007),(5,1715.6,1719.7,2.5,2.6,.0029),(6,1840.5,1843.1,3.0,2.4,.0048),(7,1941.5,1948.1,1.8,1.9,.0054),(6,1968.2,1973.8,1.0,1.1,.0074),(7,2037.0,2041.4,2.2,2.0,.0019),(8,2119.8,2125.2,2.3,1.6,.0016),(7,2294.7,2299.4,1.2,.9,.0018),(9,2834.0,2838.1,1.6,.9,.0043),(8,2930.0,2944.6,.29,.22,.014),(9,3063.7,3065.0,.8,.3,.0035),(10,3926.2,3932.8,.25,.45,.0037)]
def ring(modes,secs,place=.13,hard=.6,pitch=1.,decay=1.,hit=True,seed=0):
    """place: where on the rim, 0 to 1 round it. It sets the balance within each pair, since each member has its own still points. hard: 0 felt, 1 metal."""
    t=np.arange(int(secs*sr))/sr; y=np.zeros((len(t),2)); q=np.random.default_rng(seed); cut=350*40**hard
    for k,(n,f1,f2,d1,d2,a) in enumerate(modes):
        still=(k*.137)%1; ph=TAU8 if place is None else 2*np.pi*n*(place-still)
        for j,(f,d,g) in enumerate(((f1,d1,abs(np.cos(ph))),(f2,d2,abs(np.sin(ph))))):
            f=f*pitch; w=a*(.12+.88*g)/(1+(f/cut)**2)*(1+(1000/cut)**2)**.5; e=w*np.exp(-6.9078*t/(d*decay))*(1-np.exp(-t/.0006)); s=e*np.sin(2*np.pi*f*t); p=.5+.3*np.sin(2*np.pi*k*.31)+.06*(j*2-1)*(k%3)/2; y[:,0]+=s*np.sqrt(1-p); y[:,1]+=s*np.sqrt(p)
    if hit:                                          # the knock: many small modes that die at once, and the touch of the beater
        for i in range(60):
            f=np.exp(q.uniform(np.log(1500),np.log(13000)))*pitch; s=.0022*q.uniform(.2,1)*np.exp(-6.9078*t/q.uniform(.04,.28))*np.sin(2*np.pi*f*t+q.uniform(0,6))/(1+(f/cut)**2); y+=s[:,None]
        n=int(.006*sr); b=q.normal(0,1,n)*np.hanning(n); so=ss.butter(2,min(cut,20000),fs=sr,output='sos'); y[:n]+=.02*hard*ss.sosfilt(so,b)[:,None]
    return y
def norm(y,peak=.7): return y*peak/np.abs(y).max()
def room(y,secs=4.,wet=.35,dark=4500):
    n=int(secs*sr); t=np.arange(n)/sr; h=rnd.normal(0,1,(n,2))*np.exp(-6.9*t/secs)[:,None]*(1-np.exp(-t/.03))[:,None]; h=ss.sosfilt(ss.butter(1,dark,fs=sr,output='sos'),h,0); h/=np.sqrt((h**2).sum(0)); y=np.vstack([y,np.zeros((n,2))]); return y+wet*np.stack([ss.fftconvolve(y[:,c],h[:,c])[:len(y)] for c in (0,1)],1)
def faded(y,cut,rise): s=y[int(cut*sr):].copy(); n=int(rise*sr); s[:n]*=(np.sin(np.linspace(0,np.pi/2,n))**2)[:,None]; return s
def out(y,s,at): i=int(at*sr); n=min(len(s),len(y)-i); y[i:i+n]+=s[:n]
def save(name,y,fade=.4): n=int(fade*sr); y=y.copy(); y[-n:]*=np.linspace(1,0,n)[:,None]; y=norm(y); sf.write(os.path.join(here,name+'.wav'),y,sr,subtype='PCM_24'); print('%-46s %5.1f s'%(name,len(y)/sr))
note=lambda semis:2**(semis/12)
if __name__=='__main__':
    save('1 Green shade, struck',ring(GREEN,11,None)); save('2 White shade, struck',ring(WHITE,8,None,.7))
    y=np.zeros((int(17*sr),2))
    for i,h in enumerate((.05,.35,.65,1.)): out(y,norm(ring(GREEN,5,None,h,seed=i),.5+.1*i)*np.minimum(1,np.linspace(12,0,int(5*sr)))[:,None],i*4)
    save('3 Four beaters, felt to metal',y)
    y=np.zeros((int(15*sr),2))
    for i in range(8): out(y,ring(GREEN if i<4 else WHITE,3.5,i*.125,.6,seed=3),i*1.5)
    save('4 Struck in eight places',y)
    save('5 Without the strike',room(faded(ring(GREEN,14,None,hit=False,decay=1.3),.25,1.4),4,.3)); save('6 Turned over',np.vstack([norm(ring(GREEN,5,None)[::-1]),np.zeros((sr//2,2))]))
    # The twelve strongest, one to an oscillator: steady tones, each faded up and down by hand.
    S=26; t=np.arange(S*sr)/sr; y=np.zeros((len(t),2)); twelve=sorted([(f,a) for n,f1,f2,_,_,a in GREEN[:6] for f in (f1,f2)])
    for i,(f,a) in enumerate(twelve):
        e=np.zeros(len(t))
        for w in range(4): c=rnd.uniform(1,S-3); b=rnd.uniform(2.2,5); e+=np.exp(-((t-c)/b)**2)*rnd.uniform(.4,1)
        p=.5+.4*np.sin(i*2.4); s=a**.55*e*np.sin(2*np.pi*f*t+i); y[:,0]+=s*np.sqrt(1-p); y[:,1]+=s*np.sqrt(p)
    y*=np.minimum(1,np.minimum(t/3,(S-t)/4))[:,None]; twelve_=room(y,5,.4); save('7 Twelve oscillators',twelve_,1)
    # Our own slow phrase, the strike cut off each note, as tape would do it: higher notes are shorter.
    tune=[(0,0),(2.4,7),(4.2,5),(6.6,-5),(9.6,2),(11.4,3),(13.8,-2)]; y=np.zeros((int(20*sr),2))
    for at,s in tune: p=note(s); out(y,.8*faded(ring(GREEN,7/p,None,.5,p,1/p,False),.05/p,.16/p),at)
    save('8 A slow phrase, without strikes',room(y,5,.45),1)
    # Bed of oscillators, distant strikes, and a thin high reed from square waves with everything low filtered away.
    n=int(34*sr); y=np.zeros((n,2)); bed=norm(twelve_,.32); out(y,bed,0); out(y,bed[::-1],8)
    for i,(at,s) in enumerate([(3,0),(7.5,-5),(12,0),(16.5,3),(21,-5)]): out(y,.22*norm(faded(ring(GREEN,7,.1*i,.3,note(s),1,False),.08,.3)),at)
    t=np.arange(n)/sr; g=np.zeros(n); ph=0; 
    for at,l,s in ((9,3,0),(12.2,1.6,3),(14,3.4,2),(18,2.6,-2),(20.8,4.5,0)):
        i=int(at*sr); m=int(l*sr); u=np.arange(m)/sr; f=433.3*note(s)*(1+.0035*np.sin(2*np.pi*4.3*u)*np.minimum(1,u/1.2)); w=ss.square(2*np.pi*np.cumsum(f)/sr)*np.sin(np.pi*np.arange(m)/m)**.6; g[i:i+m]+=w
    g=ss.sosfilt(ss.butter(6,3000,'high',fs=sr,output='sos'),g); g=ss.sosfilt(ss.butter(2,9000,fs=sr,output='sos'),g); y+=room(np.stack([g,g],1),3.5,.8)[:n]*.10
    save('9 Desert, all together',room(y,5,.3),2)
