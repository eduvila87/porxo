import numpy as np,soundfile as sf,glob,re,os
from scipy.signal import resample_poly,butter,sosfiltfilt
B='smp/';V=B+'VSCO-2-CE/'
def load(p):
    x,sr=sf.read(p,always_2d=True);x=x.mean(1);
    if sr!=44100:
        from math import gcd;g=gcd(sr,44100);x=resample_poly(x,44100//g,sr//g)
    x=sosfiltfilt(butter(2,45,'hp',fs=44100,output='sos'),x);e=abs(x);t=np.argmax(e>.03*e.max());return x[max(0,t-40):]
def pitch(x,lo=30,hi=100):
    s=x[4000:4000+16384];
    if len(s)<16384:s=np.pad(s,(0,16384-len(s)))
    X=np.fft.rfft((s-s.mean())*np.hanning(16384),131072);ac=np.fft.irfft(abs(X)**2)[:3000];ac/=ac[0]
    a=int(44100/(440*2**((hi-69)/12)));b=int(44100/(440*2**((lo-69)/12)));m=ac[a:b].max()
    for k in range(a,min(b,2998)):
        if ac[k]>.88*m and ac[k]>=ac[k-1] and ac[k]>ac[k+1]:break
    p,q,r=ac[k-1:k+2];k=k+.5*(p-r)/(p-2*q+r);return 69+12*np.log2(44100/k/440)
if __name__=='__main__':
    for f in sorted(glob.glob(B+'ganjo/Common/*.wav')):
        x=load(f);r=lambda a:np.sqrt((x[int(a*44100):int(a*44100)+4000]**2).mean())+1e-9
        print(os.path.basename(f)[15:-4],'%.2f'%pitch(x),'dur %.1f'%(len(x)/44100),'pk %.2f'%abs(x).max(),'dB@.5s %.0f'%(20*np.log10(r(.5)/r(.02))),end=' | ')
    print()
    for g in ['Strings/Solo Violin/Arco Vib/*_f.wav','Strings/Solo Violin/Arco Vib/*_p.wav','Strings/Solo Violin/Pizz/*_f_RR1.wav','Keys/Upright Nr1/*mf_RR1.wav','Woodwinds/Clarinet/**/*.wav']:
        for f in sorted(glob.glob(V+g,recursive=True))[:26]:
            x=load(f);print(os.path.basename(f)[:-4],'%.2f'%pitch(x,30,103),'%.1fs'%(len(x)/44100),end=' | ')
        print()
