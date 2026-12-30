import struct,re,sys,os,numpy as np
d=np.memmap('x/usr/share/sounds/sf2/FluidR3_GM.sf2','u1','r');b=d.tobytes
raw=open('x/usr/share/sounds/sf2/FluidR3_GM.sf2','rb').read()
def ch(p,e):
    while p<e:
        i=raw[p:p+4];n=struct.unpack('<I',raw[p+4:p+8])[0];yield i,p+8,n;p+=8+n+(n&1)
C={}
for i,p,n in ch(12,len(raw)):
    if i==b'LIST':
        for j,q,m in ch(p+4,p+n):C[j]=(q,m)
q,m=C[b'shdr'];SH=[]
for k in range(q,q+m,46):
    nm,s,e,ls,le,sr,key,cor,lk,ty=struct.unpack('<20s5IBbHH',raw[k:k+46]);SH.append((nm.split(b'\0')[0].decode('latin1'),s,e,ls-s,le-s,sr,key,cor,ty,lk))
smpl=C[b'smpl'][0]
def get(k):n,s,e,*_=SH[k];return np.frombuffer(raw[smpl+2*s:smpl+2*e],'<i2').astype(float)/32768
if __name__=='__main__':
    for k,s in enumerate(SH):
        if re.search(r'choir|ooh|aah|ahh|voice|vox|voc|banj|male|sop|tenor',s[0],re.I):print(k,s[0],'%.1fs'%((s[2]-s[1])/s[5]),'loop',s[3],s[4],s[5],'key',s[6],s[7],'ty',s[8])
