import porxo as p,re
from PIL import Image
a=p.boot(20,1,0).resize((120,120),0);b=p.boot(20,0,0).resize((120,120),0)
j=Image.new('RGB',(240,120));j.paste(a,(0,0));j.paste(b,(120,0));q=j.quantize(32,dither=0);pal=q.getpalette()[:96]
def enc(x0):
    v=[q.getpixel((x0+x,y)) for y in range(120) for x in range(120)];o=[];i=0
    while i<len(v):
        n=1
        while i+n<len(v) and v[i+n]==v[i] and n<255:n+=1
        if n<8:o.append(v[i]|(n<<5))
        else:o+=[v[i],n]
        i+=n
    return o
A,B=enc(0),enc(120)
open('app/art.h','w').write('static const uint16_t ART_PAL[32]={%s};\nstatic const uint8_t ART_ON[]={%s};\nstatic const uint8_t ART_OFF[]={%s};\n'%(','.join('RGB(%d,%d,%d)'%tuple(pal[i*3:i*3+3]) for i in range(32)),','.join(map(str,A)),','.join(map(str,B))));print('art',len(A),len(B))
