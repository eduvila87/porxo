import sys;sys.path.insert(0,'smp')
from prep import *
import soundfile as sf
IDX=[-1,-1,-1,-1,2,4,6,8];ST=[7]
while ST[-1]<32767 and len(ST)<89: ST.append(min(32767,ST[-1]+max(1,ST[-1]//10) if len(ST)<11 else int(7*1.1**len(ST))))
ST=[int(7*1.1**i+.5) for i in range(88)]+[32767]
def adpcm(x):   # IMA 4 bits: codifica i retorna el que sonarà a l'aparell
    p=0;k=0;o=np.zeros(len(x),np.int16)
    for n,v in enumerate(x):
        s=ST[k];d=int(v)-p;c=0
        if d<0:c=8;d=-d
        q=s>>3
        if d>=s:c|=4;d-=s;q+=s
        if d>=s>>1:c|=2;d-=s>>1;q+=s>>1
        if d>=s>>2:c|=1;q+=s>>2
        p=max(-32768,min(32767,p-q if c&8 else p+q));k=max(0,min(88,k+IDX[c&7]));o[n]=p
    return o

R=16000;h=open('bank4.h','w');ent=[];tot=0
for i,(nm,m,dur) in enumerate([('gb1_vl4',30.07,1.3),('a1_vl4',33.03,1.3),('c2_vl4',35.91,1.3),('eb2_vl4',39.15,1.3),('gb2_vl4',41.96,1.25),('c3_vl4',48.07,1.1),('gb3_vl4',54.0,.8)]):
    x,sr=sf.read('smp/karoryfer.meatbass/Samples/pizz/'+nm+'_rr1.wav',always_2d=True);x=x.mean(1);x=sosfiltfilt(butter(2,26,'hp',fs=sr,output='sos'),x)
    t=np.argmax(abs(x)>.02*abs(x).max());x=x[max(0,t-30):];x=resample_poly(x,160,441);n=int(dur*R);y=x[:n+200].copy()
    # el bucle: el tros final amb l'envolupant aplanada; el motor ja fa caure la nota
    per=R/(440*2**((m-69)/12));L0=int(round(int(.32*R/per)*per));s0=n-L0;W=1200;w=1500
    rm=lambda a:np.sqrt((y[a-600:a+600]**2).mean());k=np.log(rm(s0)/rm(n-600))/(n-600-s0);k=min(max(k,0),1/(.12*R))
    g=np.ones(len(y));t0=s0-w;g[t0:]=np.exp(k*np.arange(len(y)-t0));y=y*g
    best=(-9,0)
    for l in range(L0-int(per),L0+int(per)):
        a=y[n-W:n];b=y[n-l-W:n-l];c=(a@b)/np.sqrt((a@a)*(b@b)+1e-12)
        if c>best[0]:best=(c,l)
    c,l=best;s=n-l;f=np.linspace(0,1,w);y[n-w:n]=y[n-w:n]*(1-f)+y[s-w:s]*f;y=y[:n];y=y/abs(y).max()*27000;z=adpcm(y);tot+=n//2
    print('bas',nm,'bucle %.2fs corr %.2f caiguda %.2fs snr %.0f'%(l/R,c,1/(k*R) if k else 9,10*np.log10((y**2).sum()/((y-z)**2).sum())))
    h.write(f'static const short bas{i}[]={{{",".join(map(str,z))}}};\n');ent.append(f'{{bas{i},{len(z)},{s},{m:.3f}f}}')
h.write(f'static const SMP B_bas[]={{{",".join(ent)}}};\n#define N_bas {len(ent)}\n');print('KB',tot/1024)
