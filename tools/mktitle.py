#!/usr/bin/env python3
"""題の絵 (サムネ3枚) から srcgl/title.bin を作る。  python3 tools/mktitle.py [動かす場所を重ねて見る.png]

3枚は題字のほかは同じ絵なので、日本語版を土台に1枚、英語と中国語は題字の所だけを持つ。
色は DXT1 (1画素4ビット) で、縮小版を4段まで持つ。最後に、どこをどれだけ動かすかの地図 256x144 が2枚。"""
import sys,os
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
W,H=2048,1152;LW,LH=1024,336;MW,MH=256,144
def pic(n):
    i=Image.open(os.path.join(R,'assets/title',n+'.webp')).convert('RGB');assert i.size==(W,H),n;return i
def q565(c):
    c=np.clip(np.rint(c*[31/255,63/255,31/255]),0,[31,63,31]).astype(np.uint32);return c[:,0]<<11|c[:,1]<<5|c[:,2]
def x565(v):
    r,g,b=v>>11,v>>5&63,v&31;return np.stack([r<<3|r>>2,g<<2|g>>4,b<<3|b>>2],1).astype(np.float64)
def dxt1(im):
    a=np.asarray(im,np.float64);h,w=a.shape[:2];b=a.reshape(h//4,4,w//4,4,3).swapaxes(1,2).reshape(-1,16,3)
    m=b.mean(1,keepdims=True);d=b-m;ax=np.linalg.eigh(d.swapaxes(1,2)@d)[1][:,:,2];t=np.einsum('nij,nj->ni',d,ax)
    lo=m[:,0]+ax*(t.min(1)*.94)[:,None];hi=m[:,0]+ax*(t.max(1)*.94)[:,None];best=None
    for k in range(4):
        c0,c1=q565(hi),q565(lo);s=c0<c1;c0,c1=np.where(s,c1,c0),np.where(s,c0,c1);A,B=x565(c0),x565(c1)
        pal=np.stack([A,B,(2*A+B)/3,(A+2*B)/3],1);e=((b[:,:,None]-pal[:,None])**2).sum(3);ix=e.argmin(2);ix[c0==c1]=0;er=np.take_along_axis(e,ix[:,:,None],2).sum((1,2))
        if best is None:best=[er,c0,c1,ix]
        else:
            g=er<best[0];best=[np.where(g,er,best[0]),np.where(g,c0,best[1]),np.where(g,c1,best[2]),np.where(g[:,None],ix,best[3])]
        # 割り当てを決めたまま、両端の色を最小二乗で引き直す
        u=np.array([1,0,2/3,1/3])[ix];v=1-u;aa,bb,ab=(u*u).sum(1),(v*v).sum(1),(u*v).sum(1);D=aa*bb-ab*ab;ok=D>1e-6;D=np.where(ok,D,1)[:,None]
        p,q=(u[:,:,None]*b).sum(1),(v[:,:,None]*b).sum(1);hi=np.where(ok[:,None],(p*bb[:,None]-q*ab[:,None])/D,A);lo=np.where(ok[:,None],(q*aa[:,None]-p*ab[:,None])/D,B)
    er,c0,c1,ix=best;bits=(ix.astype(np.uint32)<<(2*np.arange(16,dtype=np.uint32))).sum(1).astype('<u4')
    o=np.zeros(len(b),[('a','<u2'),('b','<u2'),('i','<u4')]);o['a'],o['b'],o['i']=c0,c1,bits;return o.tobytes(),er.sum()/a.size
def chain(im):
    o=b''
    for k in range(4):
        d,e=dxt1(im if not k else im.resize((im.width>>k,im.height>>k),Image.LANCZOS));o+=d
        if not k:print('DXT1 %dx%d 誤差 %.1f dB'%(im.width,im.height,10*np.log10(65025/e)))
    return o
# --- 動かす場所。座標は元の絵のまま ---
Y,X=np.mgrid[0:MH,0:MW];X=(X+.5)*W/MW;Y=(Y+.5)*H/MH
def ramp(v,a,b):return np.clip((v-a)/(b-a),0,1)
def poly(blur,*ps):
    i=Image.new('L',(W//2,H//2));d=ImageDraw.Draw(i)
    for p in ps:
        if len(p)==4 and not isinstance(p[0],tuple):d.ellipse([v/2 for v in p],fill=255)
        else:d.polygon([(x/2,y/2) for x,y in p],fill=255)
    return np.asarray(i.filter(ImageFilter.GaussianBlur(blur/2)).resize((MW,MH),Image.BOX),np.float64)/255
def maps():
    hero=poly(16,[(500,300),(620,270),(780,290),(850,400),(885,590),(1040,650),(1060,800),(1000,985),(860,960),(800,1000),(860,1130),(740,1130),(690,980),(420,1010),(330,1130),(230,1130),(240,1040),(330,960),(270,880),(290,790),(230,700),(200,480),(420,440)])
    hair=poly(14,[(560,330),(470,425),(330,455),(205,460),(212,560),(235,640),(300,680),(420,690),(500,640),(530,540)])*ramp(X,520,230)+poly(10,[(655,240),(760,240),(775,320),(690,300)])*ramp(Y,325,255)+poly(9,[(835,520),(900,560),(890,615),(840,600)])*.5*ramp(X,830,880)
    tail=poly(14,[(-40,690),(60,725),(125,745),(200,690),(230,750),(185,830),(215,880),(330,900),(330,985),(180,965),(90,860),(-40,790)])*ramp(Y,980,760)
    ladle=poly(8,[(60,490),(140,485),(215,590),(245,690),(450,870),(430,905),(230,725),(130,680),(45,580)])
    foes=poly(20,[(1040,540),(1200,560),(1215,680),(1200,870),(1050,880),(1015,700),(1005,600)],[(1220,520),(1350,520),(1410,700),(1340,890),(1240,890),(1200,650)],[(1420,370),(1570,360),(1620,560),(1650,760),(1500,810),(1410,740),(1390,560)],[(1650,260),(1800,270),(1830,430),(1800,540),(1720,600),(1640,540),(1630,400)])
    keep=np.maximum(foes,poly(14,[(1455,30),(1545,30),(1590,290),(1450,290)],[(1650,110),(1850,10),(2048,60),(2048,460),(1985,460),(1960,230),(1850,130),(1700,200)]))
    spear=poly(12,[(1870,1075),(1900,1075),(2000,680),(1975,670)],[(1995,640),(2020,640),(2060,900),(2030,900)],[(1310,380),(1350,380),(1350,520),(1320,520)])
    fire=np.clip(poly(34,[(960,560),(1200,480),(1330,250),(1600,170),(1850,120),(1960,240),(2070,480),(2070,860),(1700,900),(1300,930),(1050,920)])-1.25*keep-1.3*spear-1.2*hero,0,1)
    cloud=np.clip(poly(40,[(985,0),(1450,-40),(1700,-40),(1640,190),(1330,330),(1180,400),(960,380)])-1.3*keep-hero-fire,0,1)
    water=np.clip(poly(18,[(1010,935),(2048,935),(2048,1200),(900,1200)])*.8+poly(16,[(-40,880),(70,900),(200,1060),(260,1200),(-40,1200)],[(860,1000),(960,1000),(1000,1200),(840,1200)])-1.2*spear-hero,0,1)
    return np.stack([hair,tail,ladle,hero,fire,foes,cloud,water],2).clip(0,1)
m=maps()
if len(sys.argv)>1:
    a=np.asarray(pic('ja').resize((1024,576)),np.float64)*.45
    for k,c in enumerate([(255,255,0),(0,255,255),(255,120,0),(60,60,60),(255,0,0),(180,0,255),(0,90,255),(0,255,120)]):a+=np.asarray(Image.fromarray((m[:,:,k]*255).astype(np.uint8)).resize((1024,576),Image.BILINEAR),np.float64)[:,:,None]/255*np.array(c)*.55
    Image.fromarray(a.clip(0,255).astype(np.uint8)).save(sys.argv[1]);sys.exit()
box=(0,0,LW,LH);lg=Image.new('RGB',(LW,LH*2));lg.paste(pic('en').crop(box),(0,0));lg.paste(pic('zh').crop(box),(0,LH))
m8=np.rint(m*255).astype(np.uint8);o=b'STT1'+b'\0'*12+chain(pic('ja'))+chain(lg)+m8[:,:,:4].tobytes()+m8[:,:,4:].tobytes()
open(os.path.join(R,'srcgl/title.bin'),'wb').write(o);print('srcgl/title.bin',len(o))
