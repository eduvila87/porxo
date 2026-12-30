import re,numpy as np,sys,io,contextlib
ALL=[]
ENC='''
def adpcm(x):
    p=0;k=0;o=np.zeros(len(x),np.int16);cs=np.zeros(len(x)+1,np.uint8);P=np.zeros(len(x)+1,np.int32);K=np.zeros(len(x)+1,np.int32)
    for n,v in enumerate(x):
        P[n]=p;K[n]=k
        s=ST[k];d=int(v)-p;c=0
        if d<0:c=8;d=-d
        q=s>>3
        if d>=s:c|=4;d-=s;q+=s
        if d>=s>>1:c|=2;d-=s>>1;q+=s>>1
        if d>=s>>2:c|=1;q+=s>>2
        p=max(-32768,min(32767,p-q if c&8 else p+q));k=max(0,min(88,k+IDX[c&7]));o[n]=p;cs[n]=c
    ALL.append((cs,P,K,len(x)));return o
'''
def run(f):
    s=re.sub(r"open\('(bank\w*\.h)'",r"open('/tmp/x_\1'",open(f).read())
    g={'ALL':ALL,'np':np,'__name__':'x'}
    if 'def adpcm(x):' in s:
        i=s.index('def adpcm(x):');j=s.index('return o\n',i)+9;s=s[:i]+ENC.strip()+'\n'+s[j:]
    else: # bank3 agafa l'encoder de bank.py
        s=s.replace("R=16000;",ENC.strip()+"\nR=16000;",1)
    exec(compile(s,f,'exec'),g);g['h'].close()
    h=open('/tmp/x_'+re.search(r"/tmp/x_(bank\w*\.h)",s)[1]).read()
    return re.findall(r'\{(\w+?\d+),(\d+),(-?\d+),([\d.]+)f\}',h),re.findall(r'static const SMP B_(\w+)\[\]=\{(.*?)\};',h)
sys.argv=['x'];out=io.StringIO();names=[];banks=[]
for f in ['bank_v2.py','bank2.py','bank3.py','bank4.py']:
    e,b=run(f);names+=e;banks+=b
assert len(names)==len(ALL),(len(names),len(ALL))
tot=0;H=['/* PORXO: gravacions en ADPCM de 4 bits (generat per pack.py; fonts i llicencies: CREDITS.md) */','typedef struct{uint16_t at;int16_t pred;uint8_t idx;}ent_t;','typedef struct{const uint8_t*d;uint16_t n;int32_t ls;float m;ent_t e[4],lp;}smp_t;'];M={}
for (nm,n,ls,m),(cs,P,K,N) in zip(names,ALL):
    if nm.startswith('piz'):continue
    n=int(n);ls=int(ls);assert n==N and n<65536
    b=[int(cs[i])|(int(cs[i+1])<<4 if i+1<n else 0) for i in range(0,n,2)];tot+=len(b)
    H.append(f'static const uint8_t d_{nm}[{len(b)}]={{{",".join(map(str,b))}}};')
    en=','.join(f'{{{a},{P[a]},{K[a]}}}' for a in [0]+[min(a,n//2)&~1 for a in (300,900,6000)])
    l=max(ls,0);M[nm]=f'{{d_{nm},{n},{ls},{m}f,{{{en}}},{{{l},{P[l]},{K[l]}}}}}'
banks=[(b,x) for b,x in banks if b!='piz']
for b,body in banks:
    ks=re.findall(r'\{(\w+?\d+),',body);H.append(f'static const smp_t B_{b}[{len(ks)}]={{{",".join(M[k] for k in ks)}}};\n#define N_{b} {len(ks)}')
open('app/samples.h','w').write('\n'.join(H)+'\n');print(len(names),'mostres',round(tot/1024),'KB')
