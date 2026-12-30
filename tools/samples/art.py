from PIL import Image,ImageDraw,ImageFont
import math,random,glob
W=120 # dibuix a 120 i x2 = 240 real
G={'P':["11110","10001","10001","11110","10000","10000","10000"],'O':["01110","10001","10001","10001","10001","10001","01110"],'R':["11110","10001","10001","11110","10100","10010","10001"],'X':["10001","01010","00100","00100","00100","01010","10001"]}
SKY=(18,16,34);SKY2=(34,24,48);WOOD=(74,38,30);WOOD2=(98,50,36);DK=(30,17,22);OR=(238,92,40);CR=(255,222,160);GR=(58,92,62)
random.seed(4);ST=[(random.randrange(120),random.randrange(8,58)) for _ in range(22)]
def mix(a,b,t):return tuple(int(a[i]+(b[i]-a[i])*t) for i in range(3))
def word(d,x,y,s,c,k=99):
    for i,ch in enumerate("PORXO"[:k]):
        for r,row in enumerate(G[ch]):
            for q,b in enumerate(row):
                if b=='1':d.rectangle([x+(i*6+q)*s,y+r*s,x+(i*6+q)*s+s-1,y+r*s+s-1],fill=c)
def boot(f,on,k=5):
    im=Image.new('RGB',(W,W),SKY);d=ImageDraw.Draw(im)
    d.rectangle([0,40,120,75],fill=SKY2)
    for i,(x,y) in enumerate(ST):
        if (f//3+i)%7:d.point((x,y),fill=(190,180,200))
    d.ellipse([84,36,95,47],fill=(236,226,196));d.ellipse([88,34,99,45],fill=SKY2)
    d.polygon([(0,74),(25,64),(55,72),(90,62),(120,70),(120,90),(0,90)],fill=(22,20,32))
    # llum
    bx,by=60,33;px=im.load()
    if on>0:
        for y in range(28,102):
            for x in range(8,112):
                r=math.hypot(x-bx,(y-by)*.85);t=max(0,1-r/62)*on
                t=int(t*6)/6*.62
                if t>0:px[x,y]=mix(px[x,y],(214,128,58),t*.75)
    # terra de fusta
    for y in range(90,120):
        t=max(0,1-abs(y-92)/40)*on
        for x in range(120):
            b=WOOD2 if (y-90)%6 else DK
            px[x,y]=mix(b,OR,max(0,t-abs(x-60)/90)*.45) if (y-90)%6 else b
    # teulada i columnes
    d.polygon([(0,12),(60,0),(120,12),(120,20),(0,20)],fill=DK);d.rectangle([0,20,120,24],fill=WOOD)
    for x in (6,107):d.rectangle([x,24,x+6,90],fill=WOOD);d.rectangle([x+(5 if x<60 else 0),24,x+(6 if x<60 else 1),90],fill=mix(WOOD,OR,.5*on))
    d.rectangle([13,70,30,72],fill=WOOD);d.rectangle([90,70,107,72],fill=WOOD)
    for x in list(range(16,30,5))+list(range(92,107,5)):d.rectangle([x,73,x+1,90],fill=WOOD)
    # bombeta
    d.line([60,24,60,29],fill=(10,8,12));d.rectangle([59,29,61,30],fill=(120,110,100));d.ellipse([57,30,63,37],fill=mix((70,60,56),(255,240,190),on))
    if on>.5:
        a=f*.7;mx,my=int(60+9*math.cos(a)),int(35+5*math.sin(a*1.7));d.point([(mx,my),(mx+1,my-1),(mx-1,my-1)],fill=CR)
    # banjo recolzat
    c=mix((150,120,96),(250,226,180),on);n=mix(DK,(60,30,20),on)
    d.line([(38,78),(47,48)],fill=n,width=3);d.rectangle([45,43,50,49],fill=n)
    d.ellipse([28,74,47,93],fill=n);d.ellipse([30,76,45,91],fill=c);d.line([(37,86),(47,50)],fill=(110,80,60));d.line([(34,86),(39,87)],fill=n)
    # ampli trencat amb llum vermella
    d.rectangle([66,70,90,92],fill=DK);d.rectangle([68,76,88,90],fill=mix((56,44,40),(120,86,60),on*.6));
    for y in range(77,90,2):d.line([68,y,88,y],fill=mix((44,34,32),(92,64,46),on*.6))
    d.line([(74,78),(78,84),(75,89)],fill=DK);d.point([(69,73),(73,73),(77,73)],fill=(170,150,130));d.rectangle([85,72,86,73],fill=(255,50,40) if f%8<6 else (110,20,20))
    # cactus
    d.rectangle([95,80,100,90],fill=GR);d.rectangle([92,82,93,86],fill=GR);d.point([(94,86),(97,79)],fill=GR);d.rectangle([94,89,101,94],fill=(176,78,44))
    # nom
    if k:word(d,16,96,3,(12,8,14),k);word(d,15,95,3,CR if on>.3 else (150,110,86),k)
    return im.resize((240,240),0)
seq=[0,0,0,.8,0,0,1,.3,1,0,0,.9,1,1,1,1,1,1,.55,1,1,1,1,1,1,1,1,.7,1,1,1,1,1,1]
fr=[boot(i,o,max(0,min(5,(i-11)))) for i,o in enumerate(seq)]
def F(s):
    p=glob.glob('/usr/share/fonts/**/DejaVuSans-Bold.ttf',recursive=True);return ImageFont.truetype(p[0],s) if p else ImageFont.load_default(s)
def play():
    im=Image.new('RGB',(240,240),(20,14,20));d=ImageDraw.Draw(im)
    d.rectangle([0,0,240,26],fill=WOOD);d.text((10,5),"PORXO",font=F(13),fill=CR);d.text((230,5),"SOL  84",font=F(13),fill=CR,anchor='ra')
    d.text((12,38),"10",font=F(15),fill=OR);d.text((12,56),"Violí aspre",font=F(29),fill=CR)
    # cordes
    for i in range(4):
        y=110+i*11;pts=[(x,y+(6*math.sin((x-12)/216*math.pi)*math.sin(x*.16) if i==2 else 0)) for x in range(12,229,2)];d.line(pts,fill=OR if i==2 else (120,84,66),width=2 if i==2 else 1)
    for i,(n,v) in enumerate([("BRUT",.55),("ARC",.7),("ECO",.2),("SALA",.45)]):
        x=34+i*57;y=176;d.arc([x-15,y-15,x+15,y+15],135,405,fill=(82,54,50),width=5);d.arc([x-15,y-15,x+15,y+15],135,135+270*v,fill=OR,width=5);d.text((x,y+22),n,font=F(11),fill=(206,170,136),anchor='ma')
    d.rectangle([0,218,240,240],fill=DK);d.polygon([(12,223),(12,235),(21,229)],fill=(120,200,120));d.text((28,222),"Escombretes, tren",font=F(12),fill=CR)
    for i in range(4):d.rectangle([184+i*12,225,192+i*12,233],fill=OR if i==1 else (82,54,50))
    return im
p=play()
B=(236,82,36)
def pair(a,b):
    im=Image.new('RGB',(1120,600),B);d=ImageDraw.Draw(im)
    for x,s in ((40,a),(600,b)):
        d.rounded_rectangle([x,60,x+480,540],36,fill=(16,13,15));im.paste(s.resize((432,432),0),(x+24,84))
    return im
fs=[pair(f,p) for f in fr];pal=fs[20].quantize(128)
q=[f.quantize(palette=pal,dither=0) for f in fs]
q[0].save('Pantalles PORXO.gif',save_all=True,append_images=q[1:],duration=[110]*33+[1800],loop=0)
fs[22].save('prev.png')
