#!/usr/bin/env python3
"""models/characters の character.glb を shionari-gl 用のファイルに詰める。元の .glb は読むだけ。
srcgl/chara.bin: ディープシークとクロード  srcgl/foes.bin: ジェミニ・GPT・グロック
使い方: python3 tools/mkglb.py chara|foes [モデルの場所]
        python3 tools/mkglb.py wear  相手の服の範囲を srcgl/wear.h に書き出す (主人公の着せ替え用。頂点と絵は foes.bin などのものを使う)
        python3 tools/mkglb.py gear   体はそのまま、武器だけを差し替える (クロードの本だけは、元の .glb から取る)
小物 (Props) は捨て、武器 (tools/arms.py) を足す。クロードの本は、元のモデルの開いた本 (propOpen) を使う。骨は「初期位置」と「親」だけを使う (回転は初期姿勢からの差で扱う)。"""
import sys,json,struct,io,os,re
import numpy as np
from PIL import Image
from arms import GM,FINE,sword,harpoon,tub,paddle,shield,ohitsu,helm,dagger,staff,aura,axe
SRC=os.path.expanduser(sys.argv[2] if len(sys.argv)>2 else os.path.join(os.path.dirname(os.path.abspath(__file__)),'../models/characters'))
OUT=os.path.join(os.path.dirname(__file__),'..','srcgl')
CT={5120:np.int8,5121:np.uint8,5122:np.int16,5123:np.uint16,5125:np.uint32,5126:np.float32};NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
QP=16384.  # 位置の量子化 (±2m)

def srgb(c): return c*12.92 if c<=.0031308 else 1.055*c**(1/2.4)-.055
def lin(h): return [((h>>s&255)/255.) for s in (16,8,0)]
def qoi(a):
    """QOI 形式 (展開が数十行で済む)"""
    h,w=a.shape[:2];px=a.reshape(-1,4).tolist();o=bytearray();seen=[[0]*4]*64;p=[0,0,0,255];run=0
    for c in px:
        if c==p:
            run+=1
            if run==62:o.append(0xc0|61);run=0
            continue
        if run:o.append(0xc0|run-1);run=0
        i=(c[0]*3+c[1]*5+c[2]*7+c[3]*11)%64
        if seen[i]==c:o.append(i)
        else:
            seen[i]=c
            if c[3]==p[3]:
                r,g,b=[((c[k]-p[k]+128)&255)-128 for k in range(3)];rg=r-g;bg=b-g
                if -3<r<2 and -3<g<2 and -3<b<2:o.append(0x40|r+2<<4|g+2<<2|b+2)
                elif -33<g<32 and -9<rg<8 and -9<bg<8:o+=bytes((0x80|g+32,rg+8<<4|bg+8))
                else:o+=bytes((0xfe,c[0],c[1],c[2]))
            else:o+=bytes((0xff,*c))
        p=c
    if run:o.append(0xc0|run-1)
    return bytes(o)

class Glb:
    def __init__(s,p):
        b=open(p,'rb').read();n=struct.unpack('<I',b[12:16])[0];s.g=json.loads(b[20:20+n]);s.b=b[28+n:]
    def acc(s,i):
        a=s.g['accessors'][i];t=np.dtype(CT[a['componentType']]);c=NC[a['type']]
        def view(k,t,n,c,off):
            v=s.g['bufferViews'][k];st=v.get('byteStride',0) or t.itemsize*c
            return np.ndarray((n,c),t,s.b,v.get('byteOffset',0)+off,(st,t.itemsize)).copy()
        r=view(a['bufferView'],t,a['count'],c,a.get('byteOffset',0)) if 'bufferView' in a else np.zeros((a['count'],c),t)
        if 'sparse' in a:
            q=a['sparse'];i_=q['indices'];ix=view(i_['bufferView'],np.dtype(CT[i_['componentType']]),q['count'],1,i_.get('byteOffset',0))[:,0]
            r[ix]=view(q['values']['bufferView'],t,q['count'],c,q['values'].get('byteOffset',0))
        return r.astype(np.float32)/np.iinfo(t).max if a.get('normalized') else r
    def img(s,tex):
        i=s.g['images'][s.g['textures'][tex]['source']];v=s.g['bufferViews'][i['bufferView']];o=v.get('byteOffset',0)
        return Image.open(io.BytesIO(s.b[o:o+v['byteLength']])).convert('RGBA')

VT=np.dtype([('p','<i2',3),('m','u1'),('l','u1'),('n','i1',4),('u','<f4',2),('j','u1',4),('w','u1',4)])
def pack(P_,Nn,U,Jt,Wt,mi,ln):
    n=len(P_);a=np.zeros(n,VT);a['p']=np.round(P_*QP);a['m']=mi;a['l']=min(round(ln/.005*255),255)
    a['n'][:,:3]=np.round(Nn*127);a['u']=U;a['j']=Jt;w=np.round(Wt*255).astype(int);w[np.arange(n),w.argmax(1)]+=255-w.sum(1);a['w']=w;return a
def texmats(g): return [i for i,m in enumerate(g['materials']) if 'baseColorTexture' in m['pbrMetallicRoughness']] # 絵の番号の順
def mat(m,k): c=m['pbrMetallicRoughness'].get('baseColorFactor',[1,1,1,1]);e=m['extras'];return [[srgb(x) for x in c[:3]]+[e['edge'][0]],[srgb(x) for x in e['shade']]+[e['edge'][1]],k,m['name']]
class Prop:
    """元のモデルの小物のうち、骨 bone に付くもの。原点は骨の位置"""
    def __init__(s,path,bone):s.path=path;s.bone=bone
    def mesh(s,j_,mats):
        G=Glb(s.path);g=G.g;sk=g['skins'][0];J=[g['nodes'][j]['name'] for j in sk['joints']].index(s.bone);o=np.linalg.inv(G.acc(sk['inverseBindMatrices'])[J].reshape(4,4).T)[:3,3];out=[];tx=texmats(g)
        m=next(m for m in g['meshes'] if m['name']=='Props')
        for q in m['primitives']:
            A=q['attributes'];k=G.acc(A['JOINTS_0'])[:,0]==J
            if not k.any():continue
            mi=q['material'];t=tx.index(mi) if mi in tx else -1;n=int(k.sum());at=np.cumsum(k)-1;ix=G.acc(q['indices']).reshape(-1,3).astype(int);ix=at[ix[k[ix].all(1)]].reshape(-1).astype(np.uint32);j=np.zeros((n,4),int);j[:,0]=j_;w=np.zeros((n,4));w[:,0]=1
            out.append((pack(G.acc(A['POSITION'])[k]-o,G.acc(A['NORMAL'])[k],G.acc(A['TEXCOORD_0'])[k],j,w,len(mats),m['extras']['ol']),ix,t));mats.append(mat(g['materials'][mi],t))
        return out
def gear_mesh(gear,nb,mats):
    """武器の (頂点, 面, 絵) を返し、材質を mats へ足す。面ごとに頂点を分け、角度の近い面の法線だけを混ぜる"""
    out=[];at={}
    for k,s in enumerate(gear):
        if isinstance(s,Prop):out+=s.mesh(nb+k,mats);continue
        v=np.array(s.v);f=np.array(s.f);a,b,c=v[f[:,0]],v[f[:,1]],v[f[:,2]];fn=np.cross(b-a,c-a);ar=np.linalg.norm(fn,axis=1);ok=ar>1e-12;f=f[ok];fn=fn[ok]/ar[ok,None];ar=ar[ok];ms=[m for m,o in zip(s.m,ok) if o]
        key={};pid=np.array([key.setdefault(tuple(np.round(p,5)),len(key)) for p in v]);inc={}
        for t in range(len(f)):
            for i in f[t]:inc.setdefault(pid[i],[]).append(t)
        for mn in dict.fromkeys(ms):
            P_=[];Nn=[]
            for t in [t for t in range(len(f)) if ms[t]==mn]:
                for i in f[t]:
                    w=sum(fn[o]*ar[o] for o in inc[pid[i]] if ms[o]==mn and fn[o]@fn[t]>.72);P_.append(v[i]);Nn.append(w/np.linalg.norm(w))
            if mn not in at:h,sh,ed=GM[mn];at[mn]=len(mats);mats.append([lin(h)+[ed[0]],list(sh)+[ed[1]],-1,mn])
            n=len(P_);j=np.zeros((n,4),int);j[:,0]=nb+k;w=np.zeros((n,4));w[:,0]=1;out.append((pack(np.array(P_),np.array(Nn),np.zeros((n,2)),j,w,at[mn],FINE.get(mn,.0022)),np.arange(n,dtype=np.uint32),-1))
    return out
def regear(b,gear):
    """詰めたファイルの武器だけを入れ替える。体の頂点・材質・絵は1バイトも変えない"""
    h=list(struct.unpack('<10i',b[:40]));nb,ng,nm,_,nv,ni,no,nr=h[:8];q=52+nb*48;M=b[q:q+nm*32];q+=nm*32;R=[list(struct.unpack('<2i',b[q+8*i:q+8*i+8])) for i in range(nr)];q+=nr*8
    V=np.frombuffer(b,VT,nv,q);q+=nv*VT.itemsize;q+=-q%4;I=np.frombuffer(b,'<u4',ni,q);q+=ni*4;own=V['j'][:,0]>=nb;v0=int(own.argmax());assert own[v0:].all() and R[0][0]==-1
    m0=int(V['m'][v0:].min());assert V['m'][:v0].max()<m0;mats=[None]*m0;G=gear_mesh(gear,nb,mats);assert len(mats)<=64;nv=v0;add={}
    for a,ix,t in G:add.setdefault(t,[]).append(ix+nv);nv+=len(a)
    F_=[];at=0;no2=0 # 範囲ごとに、古い武器の面を抜いて、新しい面を後ろに足す。輪郭のある範囲が先に並ぶ
    for t,n in R:
        old=I[at:at+n];x=[old[old<v0]]+(add.pop(t,[]) if at<no else []);x=np.concatenate(x).astype('<u4');F_.append([t,x,at<no]);at+=n
    for t,x in add.items():F_.append([t,np.concatenate(x).astype('<u4'),True])
    F_=sorted([f for f in F_ if len(f[1])],key=lambda f:(not f[2],f[0]));assert F_[0][0]==-1;h[1]=len(gear);h[2]=len(mats);h[4]=nv;h[5]=sum(len(f[1]) for f in F_);h[6]=sum(len(f[1]) for f in F_ if f[2]);h[7]=len(F_)
    r=struct.pack('<10i',*h)+b[40:52+nb*48]+M[:m0*32]+b''.join(np.asarray(x[0]+x[1],'<f4').tobytes() for x in mats[m0:])+b''.join(struct.pack('<2i',t,len(x)) for t,x,_ in F_)+V[:v0].tobytes()+b''.join(a.tobytes() for a,_,_ in G)
    r+=b'\0'*(-len(r)%4);print(f'武器 {len(gear)} 頂点 {nv-v0} 材質 {len(mats)}');return r+b''.join(x.tobytes() for _,x,_ in F_)+b[q:]
def tipsify(I,nv,C=20):
    """三角形を、GPU が直前に計算した頂点をなるべく使い回せる順に並べ替える (Sander ほか 2007)"""
    T=I.reshape(-1,3);n=len(T);u,X=np.unique(T,return_inverse=True);X=X.reshape(-1,3);nv=len(u);deg=np.bincount(X.reshape(-1),minlength=nv);off=np.concatenate([[0],np.cumsum(deg)]).tolist();adj=(np.argsort(X.reshape(-1),kind='stable')//3).tolist()
    X=X.tolist();live=deg.tolist();t=[0]*nv;s=C+1;done=bytearray(n);out=[];dead=[];f=0;cur=0
    while f>=0:
        ring=[]
        for k in range(off[f],off[f+1]):
            q=adj[k]
            if done[q]:continue
            done[q]=1;out.append(q)
            for v in X[q]:
                dead.append(v);ring.append(v);live[v]-=1
                if s-t[v]>C:t[v]=s;s+=1
        f=-1;best=-1
        for v in ring:
            if live[v]>0:
                a=s-t[v];a=a if a+2*live[v]<=C else 0
                if a>best:best=a;f=v
        if f<0:
            while dead:
                v=dead.pop()
                if live[v]>0:f=v;break
            else:
                while cur<nv and live[cur]<=0:cur+=1
                f=cur if cur<nv else -1
    return T[out].reshape(-1)
def tidy(a):
    """見た目を変えずに描画を軽くする: 同じ頂点を1つにまとめて指し、面を並べ替える。頂点の番号は変えない (wear.h と表情が番号で指すため)"""
    b,k=a;h=list(struct.unpack('<10i',b[:40]));nb,_,nm,_,nv,ni,no,nr,nf,_=h;q=52+nb*48+nm*32;R=[struct.unpack('<2i',b[q+i*8:q+i*8+8]) for i in range(nr)];q+=nr*8;V=np.frombuffer(b[q:q+nv*28],VT).copy();v0=q;q+=nv*28;q+=-q%4;I=np.frombuffer(b[q:q+ni*4],'<u4');i0=q;q+=ni*4
    F_=b[q:];e=0;face=np.zeros(nv,bool)
    for _ in range(nf):
        at,n=struct.unpack('<2i',F_[e:e+8]);e+=8;face[at:at+n]=True
        for _ in range(7):m=struct.unpack('<i',F_[e:e+4])[0];e+=4+(m*2+3&~3)+(m*6+3&~3)
    at=0
    for t,n in R:
        if t<0:V['u'][I[at:at+n]]=0 # 絵を貼らない面の uv は使わない
        at+=n
    cut=[int(x) for l in re.findall((r'bare_v|cap_v' if k==0 else r'wear%d'%(k-1))+r'\[\]\[2\]=\{(.*?)\};',open(OUT+'/wear.h').read(),re.S) for p_ in re.findall(r'\{(\d+),(\d+)\}',l) for x in (int(p_[0]),int(p_[0])+int(p_[1]))]
    seg=np.searchsorted(np.unique(cut),np.arange(nv),side='right').astype('<i4');seg[face]=-1-np.nonzero(face)[0] # 着せ替えの境目と、表情で動く頂点は、またがない
    K=np.concatenate([V.view(np.uint8).reshape(nv,28),seg.view(np.uint8).reshape(nv,4)],1).copy().view('V32').reshape(-1);_,first,inv=np.unique(K,return_index=True,return_inverse=True);J=first[inv.reshape(-1)][I]
    out=[];at=0
    for t,n in R:
        x=J[at:at+n];at+=n;g=V['j'][x[::3],0]>=nb
        for y in (x.reshape(-1,3)[~g],x.reshape(-1,3)[g]): # 武器の面は、範囲の後ろに置いたまま
            if len(y):out.append(tipsify(y.reshape(-1),nv))
    J=np.concatenate(out).astype('<u4');assert len(J)==ni;print(f'並べ替え {k}: 頂点 {len(np.unique(I))} → {len(np.unique(J))}');return b[:v0]+V.tobytes()+b[v0+nv*28:i0]+J.tobytes()+F_
def tidy_all(a,k0):
    from multiprocessing import Pool
    with Pool(min(len(a),4)) as p:return p.map(tidy,[(b,k0+i) for i,b in enumerate(a)])
def wear():
    """服だけの頂点の範囲。頭に付く飾りは、つながった塊ごと外す"""
    CL='Belt Bloomers Blouse Body Boots Bows Cloths Collar Glints Jewels Legs OverSkirt Shoes Skirt SkirtFrill SkirtInner Sleeves Top'.split();o=['// tools/mkglb.py wear が作る。相手の服の頂点の範囲 {初め,数} と、主人公の肌の色に替える材質']
    def runs(k):
        e=np.flatnonzero(np.diff(np.r_[0,k.astype(int),0]));return [(int(a),int(b-a)) for a,b in zip(e[::2],e[1::2])]
    out=lambda n,L:o.append(f'static const int {n}[][2]={{'+','.join('{%d,%d}'%x for x in L)+',{0,0}};')
    def walk(nm):
        G=Glb(f'{SRC}/{nm}/character.glb');at=0
        for m in G.g['meshes']:
            if m['name']!='Props':
                for q in m['primitives']:P=G.acc(q['attributes']['POSITION']);yield G,m['name'],G.g['materials'][q['material']]['name'],q,P,at;at+=len(P)
    for f,nm in enumerate(['claude-chan','gemini-chan','gpt-chan','grok-chan']):
        K=[]
        for G,mn,mt,q,P,at in walk(nm):
            k=np.full(len(P),mn in CL)
            if mn in CL:
                w=np.unique(np.round(P,5),axis=0,return_inverse=True)[1].reshape(-1);p=np.arange(w.max()+1)
                def root(i):
                    while p[i]!=i:p[i]=p[p[i]];i=p[i]
                    return i
                for a,b,c in w[G.acc(q['indices']).reshape(-1,3).astype(int)]:p[root(a)]=root(b);p[root(b)]=root(c)
                r=np.array([root(i) for i in w]);top=np.zeros(len(p));np.maximum.at(top,r,P[:,1]);k=top[r]<=.905
            K.append(k)
        out(f'wear{f}',runs(np.concatenate(K)));o.append(f'static const int skin{f}[]={{'+','.join(str(i) for i,m in enumerate(G.g['materials']) if m['name']=='skin')+',-1};')
    KEEP=['EarFins','Expression','Hair','HairInner','Hands','Head','Neck','Tail'];out('bare_v',runs(np.concatenate([np.full(len(P),mn in KEEP+['Headdress']) for _,mn,_,_,P,_ in walk('big-fat-fish')])));out('cap_v',runs(np.concatenate([np.full(len(P),mn=='Headdress') for _,mn,_,_,P,_ in walk('big-fat-fish')])))
    G=Glb(f'{SRC}/big-fat-fish/character.glb');o.append('#define SKIN0 %d'%[m['name'] for m in G.g['materials']].index('skin'));open(f'{OUT}/wear.h','w').write('\n'.join(o)+'\n')
EXPR=['blink','happy','mouth_open','smile','mouth_o','brow','blush']
def bake(path,line,gear):
    G=Glb(path);g=G.g;N=g['nodes'];par={c:i for i,n in enumerate(N) for c in n.get('children',[])};sk=g['skins'][0]
    ib=G.acc(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1);rest=np.linalg.inv(ib)
    names=[N[j]['name'] for j in sk['joints']];keep=[i for i,n in enumerate(names) if not n.startswith('prop')]
    order=[];node={sk['joints'][i]:i for i in keep} # 親が先に来る順
    def visit(i):
        if i in order:return
        p=par.get(sk['joints'][i]);
        if p in node:visit(node[p])
        order.append(i)
    for i in keep:visit(i)
    new={o:k for k,o in enumerate(order)};J=[]
    for o in order:
        p=par.get(sk['joints'][o]);kid=[node[c] for c in N[sk['joints'][o]].get('children',[]) if c in node];pos=rest[o][:3,3];y=rest[o][:3,1]/np.linalg.norm(rest[o][:3,1])
        L=np.linalg.norm(rest[kid[0]][:3,3]-pos) if kid else (np.linalg.norm(pos-rest[node[p]][:3,3]) if p in node else .1)
        J.append((names[o],new[node[p]] if p in node else -1,pos,y,L))
    assert len(J)+len(gear)<=128
    tex=[];mats=[];eye=None;tx=texmats(g)
    for i,m in enumerate(g['materials']):
        if i in tx:
            tex.append((m['name'],G.img(m['pbrMetallicRoughness']['baseColorTexture']['index'])))
            if 'emissiveTexture' in m:eye=(tx.index(i),G.img(m['emissiveTexture']['index']))
        mats.append(mat(m,tx.index(i) if i in tx else -1))
    V=[];groups={};faces=[];nv=0
    for m in g['meshes']:
        if m['name']=='Props':continue
        x=m.get('extras',{});ln=x.get('ol',0);tn=x.get('targetNames',[])
        for q in m['primitives']:
            A=q['attributes'];P_=G.acc(A['POSITION']);n=len(P_);jt=G.acc(A['JOINTS_0']).astype(int);wt=G.acc(A['WEIGHTS_0']).astype(float);jt=np.where(wt>0,jt,order[0])
            assert all(j in new for j in np.unique(jt)),m['name'];jt=np.vectorize(new.get)(jt)
            U=G.acc(A['TEXCOORD_0']) if 'TEXCOORD_0' in A else np.zeros((n,2));mi=q['material'];ix=G.acc(q['indices']).reshape(-1).astype(np.uint32)
            V.append(pack(P_,G.acc(A['NORMAL']),U,jt,wt,mi,ln));groups.setdefault((ln==0,mats[mi][2]),[]).append(ix+nv)
            if q.get('targets'):
                D=[]
                for nm in EXPR:
                    d=G.acc(q['targets'][tn.index(nm)]['POSITION']);d=np.round(d*QP).astype('<i2');i=np.nonzero(d.any(1))[0];D.append((i,d[i]))
                faces.append((nv,n,D))
            nv+=n
    for a,ix,t in gear_mesh(gear,len(J),mats):V.append(a);groups.setdefault((False,t),[]).append(ix+nv);nv+=len(a)
    used={k[1] for k in groups};tex=[(n,im if i in used else Image.new('RGBA',(1,1))) for i,(n,im) in enumerate(tex)] # 捨てた小物の絵は積まない (番号は変えない)
    assert len(mats)<=64
    o=[];I=lambda *a:o.append(struct.pack('<%di'%len(a),*a));F=lambda a:o.append(np.asarray(a,'<f4').tobytes())
    def al():
        n=sum(map(len,o))
        if n%4:o.append(b'\0'*(4-n%4))
    keys=sorted(groups);I(len(J),len(gear),len(mats),len(tex),nv,sum(len(x) for k in keys for x in groups[k]),sum(len(x) for k in keys if not k[0] for x in groups[k]),len(keys),len(faces),eye[0]);F(lin(line))
    for nm,p,pos,y,L in J:o.append(nm.encode().ljust(16,b'\0'));I(p);F(pos);F(y);F([L])
    for b,s,_,_ in mats:F(b);F(s)
    for k in keys:I(k[1],sum(len(x) for x in groups[k]))
    o.append(b''.join(a.tobytes() for a in V));al()
    for k in keys:o+= [x.astype('<u4').tobytes() for x in groups[k]]
    for a,n,D in faces:
        I(a,n)
        for i,d in D:I(len(i));o.append(i.astype('<u2').tobytes());al();o.append(d.tobytes());al()
    for nm,im in tex+[('iris',eye[1])]:
        while im.width*im.height>=1<<19:im=im.resize((im.width//2,im.height//2),Image.BOX)
        q=qoi(np.array(im));I(im.width,im.height,len(q));o.append(q);al()
    r=b''.join(o);print(f'{path}: 骨 {len(J)}+{len(gear)} 頂点 {nv} 三角形 {sum(len(x) for k in keys for x in groups[k])//3} 材質 {len(mats)} 絵 {len(tex)+1} → {len(r)/1e6:.1f} MB');return r
if __name__=='__main__':
    PET={'chara':[('big-fat-fish',0x232c55,[harpoon,tub,paddle,shield,ohitsu,helm]),('claude-chan',0x5b2a1a,[sword,sword,lambda:Prop(f'{SRC}/claude-chan/character.glb','propOpen')])],
         'foes':[('gemini-chan',0x2a2350,[dagger,dagger]),('gpt-chan',0x4a4260,[staff,aura]),('grok-chan',0x3a2018,[axe])]}
    kind=sys.argv[1] if len(sys.argv)>1 else ''
    if kind=='gear':
        for f,L in PET.items():
            b=open(f'{OUT}/{f}.bin','rb').read();n=struct.unpack(f'<{len(L)}I',b[4:4+4*len(L)]);o=4+4*len(L);a=[]
            for k,(_,_,g) in zip(n,L):a.append(regear(b[o:o+k],[x() for x in g]));o+=k
            a=tidy_all(a,2*(f=='foes'));open(f'{OUT}/{f}.bin','wb').write(b'SGL1'+struct.pack('<%dI'%len(a),*map(len,a))+b''.join(a))
        sys.exit()
    if kind=='wear':wear();sys.exit()
    if kind not in PET:sys.exit(__doc__)
    a=[bake(f'{SRC}/{n}/character.glb',line,[g() for g in gear]) for n,line,gear in PET[kind]]
    a=tidy_all(a,2*(kind=='foes'))
    open(f'{OUT}/{kind}.bin','wb').write(b'SGL1'+struct.pack('<%dI'%len(a),*map(len,a))+b''.join(a))
