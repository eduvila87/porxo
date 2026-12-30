import sys;sys.path.insert(0,'smp');sys.path.insert(0,'smp/fluid')
import os;cw=os.getcwd();os.chdir('smp/fluid');import sf as FL;os.chdir(cw)
from prep import *
src=open('bank.py').read();exec(src[src.index('IDX='):src.index("G=B+")])
R=16000;h=open('bank3.h','w');tot=0
def pit(x,sr):
    s=x[len(x)//2-8192:len(x)//2+8192] if len(x)>16384 else np.pad(x,(0,16384-len(x)));X=np.fft.rfft((s-s.mean())*np.hanning(len(s)),131072);ac=np.fft.irfft(abs(X)**2)[:2000];ac/=ac[0]
    a=int(sr/1200);m=ac[a:int(sr/85)].max()
    for k in range(a,int(sr/85)+1):
        if ac[k]>.85*m and ac[k]>=ac[k-1] and ac[k]>ac[k+1]:break
    p,q,r=ac[k-1:k+2];return 69+12*np.log2(sr/(k+.5*(p-r)/(p-2*q+r))/440)
def rs(x,sr):
    from math import gcd;g=gcd(sr,R);return resample_poly(x,R//g,sr//g)
if len(sys.argv)>1:
    for k in list(range(832,846,2))+list(range(1225,1255,2)):
        n=FL.SH[k];x=FL.get(k)+FL.get(k+1);print(n[0],'%.2f'%pit(x,n[5]),n[5]);
    sys.exit()
for name,ks in [('ooh',[844,842,840,838,836]),('aah',[1247,1243,1239,1235,1231])]:
    ent=[]
    for i,k in enumerate(ks):
        n=FL.SH[k];x=.5*(FL.get(k)+FL.get(k+1));sr=n[5];m=pit(x,sr)-(12 if k==1239 else 0);ls,le=n[3],n[4]
        L=le-ls; mx=int(1.15*sr)
        x=x[:le].copy()
        # escurça inici i bucle: tria el punt amb millor correlació i fos amb crossfade
        W=int(.05*sr);xf=int(.12*sr);best=(-9,0,0)
        for e in range(min(le,int(2.0*sr))-W-1,int(min(1.55*sr,min(le,2*sr)-.3*sr)),-int(sr/250)):
            if e+W>len(x):continue
            a=x[e:e+W]
            for l in range(int(.45*sr),int(1.0*sr),max(3,sr//4000)):
                s=e-l
                if s<xf+int(.2*sr):continue
                b=x[s:s+W];c=(a@b)/np.sqrt((a@a)*(b@b)+1e-12)
                if c>best[0]:best=(c,s,e)
        c,s,e=best;w=np.linspace(0,1,xf);x[e-xf:e]=x[e-xf:e]*np.cos(w*np.pi/2)+x[s-xf:s]*np.sin(w*np.pi/2) if c<.8 else x[e-xf:e]*(1-w)+x[s-xf:s]*w
        x=x[:e];
        # resample conservant bucle: allarga amb una volta
        y=np.concatenate([x,x[s:e]]);y=rs(y,sr);N=round(e*R/sr);LS=round(s*R/sr);y=y[:N];y=y/abs(y).max()*26000;z=adpcm(y);tot+=len(z)//2
        print(name,n[0],'%.2f'%m,'%.2fs'%(N/R),'loop %.2f'%((N-LS)/R),'corr %.2f'%c,'snr %.0f'%(10*np.log10((y**2).sum()/((y-z)**2).sum())))
        h.write(f'static const short {name}{i}[]={{{",".join(map(str,z))}}};\n');ent.append(f'{{{name}{i},{len(z)},{LS},{m:.3f}f}}')
    h.write(f'static const SMP B_{name}[]={{{",".join(ent)}}};\n#define N_{name} {len(ent)}\n')
print('KB',tot/1024)
