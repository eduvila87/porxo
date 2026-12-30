import sys;sys.path.insert(0,'smp')
from prep import *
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
G=B+'ganjo/Common/Banjo_Common - ';S=V+'Strings/Solo Violin/';C=V+'Woodwinds/Clarinet/susLong/DCClar_susLong_'
A=B+'karoryfer.shinyguitar/Samples/acoustic/';D=B+'virtuosity_drums/Samples/lofi/';W=B+'karoryfer.swirly-drums/Samples/'
sets=[('aco',[(A+n+'_vl3_rr1_1.wav',1.28,2) for n in ['e2','a2','eb3','gb3','c4','gb4','a4','c5']]),
('drm',[(D+'kick/lofi_kick_snon_vl4_rr2.flac',.4,0),(D+'snare/lofi_snare_center_vl31.flac',.4,0),(D+'snare/lofi_snare_center_vl8.flac',.25,0),(D+'snare/lofi_snare_crossstick_vl11.flac',.22,0),(D+'hh/lofi_hh_closed_vl3_rr1.flac',.16,0),(D+'hh/lofi_hh_half_vl3_rr1.flac',.6,0),(D+'crash/lofi_crash_crash_vl2_rr1.flac',1.9,0),(D+'ltom/lofi_ltom_center_vl13.flac',.6,0),
(W+'kick_buzz/buzz_kick_with_snare_buzz_vl5_rr4.wav',.35,0),(W+'snare_main/snare_hit_vl8_rr3_top.wav',.4,0),(W+'snare_main/snare_hit_vl4_rr1_top.wav',.25,0),(W+'snare_stir/stir_dl1_rr1.wav',.9,0),(W+'hat_tight/hh_tight_vl5_rr3.wav',.18,0),(W+'ride/ride_vl6_rr3.wav',1.2,0)])]
h=open('bank2.h','w');tot=0
for name,L in sets:
    ent=[]
    for i,(f,dur,lp) in enumerate(L):
        x=load(f);
        if name=='vln':x=x[int(.05*44100):]
        m=pitch(x,30,90) if name!='drm' else 60.;x=resample_poly(x,1,2);n=int(dur*22050);x=x[:n].copy();n=len(x);ls=-1
        if lp==1:
            W=900;xf=1800;best=(-9,0,0);per=22050/(440*2**((m-69)/12));
            for e in range(n-W-2,n-W-2000,-37):
                a=x[e:e+W];
                for l in range(int(.72*22050),int(1.02*22050),7):
                    s=e-l
                    if s<xf+3000:continue
                    b=x[s:s+W];c=(a@b)/np.sqrt((a@a)*(b@b)+1e-12)
                    if c>best[0]:best=(c,s,e)
            c,s,e=best
            # afina el punt exacte
            for l2 in range(s-7,s+8):
                a=x[e:e+W];b=x[l2:l2+W];cc=(a@b)/np.sqrt((a@a)*(b@b));
                if cc>c:c=cc;s=l2
            w=np.linspace(0,1,xf);x[e-xf:e]=x[e-xf:e]*np.sqrt(1-w)*1+x[s-xf:s]*(1-np.sqrt(1-w)) if c>.8 else x[e-xf:e]*np.cos(w*1.5708)+x[s-xf:s]*np.sin(w*1.5708)
            x=x[:e];ls=s
        elif lp==2:
            k=int(max(1,round(.16*440*2**((m-69)/12)))*22050/(440*2**((m-69)/12))+.5);e=n;s=n-k;xf=min(1500,k//1);w=np.linspace(0,1,xf);x[e-xf:e]=x[e-xf:e]*(1-w)+x[s-xf:s]*w;ls=s;c=1
        else:
            F=int(.25*22050);F=min(F,len(x)//3);x[-F:]*=np.linspace(1,0,F)**1.5;c=0
        x=x/abs(x).max()*26000;y=adpcm(x);snr=10*np.log10((x**2).sum()/((x-y)**2).sum());tot+=len(y)//2
        print(name,os.path.basename(f)[:-4],'%.2f'%m,'s %.2f'%(len(y)/22050),'loop',ls,'corr %.2f'%c,'snr %.0f'%snr)
        h.write(f'static const short {name}{i}[]={{{",".join(map(str,y))}}};\n');ent.append(f'{{{name}{i},{len(y)},{ls},{m:.3f}f}}')
    h.write(f'static const SMP B_{name}[]={{{",".join(ent)}}};\n#define N_{name} {len(ent)}\n')
print('total KB',tot/1024)
