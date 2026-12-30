#!/usr/bin/env python3
"""ゲームで使う武器と小物を、1つずつ models/weapons/*.glb に書き出す。  python3 tools/mkweapons.py
形は tools/arms.py、クロードの本だけは models/characters/claude-chan の小物 (propOpen) から取る。
原点は握る所、+Y が刃先 (arms.py の +Z) で、単位は m。ゲームの影の色と輪郭の太さは材質の extras に入れる。"""
import io,json,os,struct,sys
import numpy as np
from PIL import Image
import arms
from mkglb import Prop,Glb,gear_mesh,QP,SRC,texmats
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','models','weapons')
LIST=[('rice-paddle',arms.paddle),('washtub',arms.tub),('trident',arms.harpoon),('whale-shield',arms.shield),('rice-tub-hat',arms.ohitsu),('whale-helm',arms.helm),
      ('claude-sword',arms.sword),('claude-book',lambda:Prop(f'{SRC}/claude-chan/character.glb','propOpen')),('gemini-dagger',arms.dagger),('gpt-staff',arms.staff),('gpt-aura-blade',arms.aura),('grok-axe',arms.axe)]
def lin(c):return [x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4 for x in c]
def save(name,shape):
    mats=[];parts=gear_mesh([shape],0,mats);prop=isinstance(shape,Prop);b=bytearray();V=[];A=[];P=[]
    def put(a,kind,ct,target,mm=False):
        while len(b)%4:b.append(0)
        V.append({'buffer':0,'byteOffset':len(b),'byteLength':a.nbytes,'target':target});b.extend(a.tobytes());d={'bufferView':len(V)-1,'componentType':ct,'count':len(a),'type':kind}
        if mm:d.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        A.append(d);return len(A)-1
    turn=lambda v:np.stack([v[:,0],v[:,2],-v[:,1]],1) # +Z の刃先を、glTF の上 (+Y) へ
    G=Glb(shape.path) if prop else None;img=[];tex={}
    for a,ix,t in parts:
        p=a['p'].astype('<f4')/QP;n=a['n'][:,:3].astype('<f4');n/=np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-6)
        if not prop:p,n=turn(p),turn(n)
        u,k=np.unique(np.concatenate([p,n,a['u']],1).astype('<f4'),axis=0,return_inverse=True);k=k.reshape(-1);at={'POSITION':put(u[:,:3],'VEC3',5126,34962,True),'NORMAL':put(u[:,3:6],'VEC3',5126,34962)}
        if t>=0:
            at['TEXCOORD_0']=put(u[:,6:8],'VEC2',5126,34962)
            if t not in tex:
                m=G.g['materials'][texmats(G.g)[t]];o=io.BytesIO();G.img(m['pbrMetallicRoughness']['baseColorTexture']['index']).save(o,'PNG',optimize=True);tex[t]=len(img);img.append(o.getvalue())
        P.append({'attributes':at,'indices':put(k[ix].astype('<u4').reshape(-1,1),'SCALAR',5125,34963),'material':int(a['m'][0]),'_t':t})
    M=[]
    for i,m in enumerate(mats):
        t=next((p['_t'] for p in P if p['material']==i),-1);r={'baseColorFactor':lin(m[0][:3])+[1],'metallicFactor':0,'roughnessFactor':.8}
        if t>=0:r['baseColorTexture']={'index':tex[t]}
        M.append({'name':m[3].strip('_'),'pbrMetallicRoughness':r,'doubleSided':True,'extras':{'shade':list(m[1][:3]),'edge':[m[0][3],m[1][3]]}})
    for p in P:del p['_t']
    for q in img:
        while len(b)%4:b.append(0)
        V.append({'buffer':0,'byteOffset':len(b),'byteLength':len(q)});b.extend(q)
    while len(b)%4:b.append(0)
    g={'asset':{'version':'2.0','generator':'big-fat-fish-jobs mkweapons.py'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':name,'mesh':0}],'meshes':[{'name':name,'primitives':P}],'materials':M,'accessors':A,'bufferViews':V,'buffers':[{'byteLength':len(b)}]}
    if img:g['images']=[{'bufferView':len(V)-len(img)+i,'mimeType':'image/png'} for i in range(len(img))];g['textures']=[{'source':i} for i in range(len(img))]
    j=json.dumps(g,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
    with open(f'{OUT}/{name}.glb','wb') as f:f.write(struct.pack('<4sII',b'glTF',2,28+len(j)+len(b))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(b),b'BIN\0')+b)
    print(f'{name}.glb  三角形 {sum(A[p["indices"]]["count"] for p in P)//3}  {(28+len(j)+len(b))/1e3:.0f} KB')
if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True)
    for n,f in LIST:
        if len(sys.argv)<2 or n in sys.argv[1:]:save(n,f())
