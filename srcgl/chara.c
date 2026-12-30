// 骨つきの人物 (主人公と、4人の相手)。戦いの姿勢 (Pose) を骨の向きに直し、髪・裾・尾は揺れの物理に任せる。
// 骨の回転はすべて「初期姿勢からの差」を人の座標 (x=左 y=上 z=前、m) で持つ
#include "gl.h"
#include "wear.h"
#define D2 (PI/180)
#ifdef _WIN32
#define RO ".section .rdata,\"dr\"\n"
#define RO_END ".text\n"
#else
#define RO ".section .rodata\n"
#define RO_END ".previous\n"
#endif
__asm__(RO ".balign 16\n.globl chara_bin\nchara_bin:\n.incbin \"srcgl/chara.bin\"\n.byte 0\n.balign 16\n.globl foes_bin\nfoes_bin:\n.incbin \"srcgl/foes.bin\"\n.byte 0\n" RO_END);
extern const u8 chara_bin[],foes_bin[];
typedef struct{float m[9];}M3;typedef V3 v3;
static const M3 ID={{1,0,0,0,1,0,0,0,1}};
static v3 add_(v3 a,v3 b){return(v3){a.x+b.x,a.y+b.y,a.z+b.z};}static v3 sub_(v3 a,v3 b){return(v3){a.x-b.x,a.y-b.y,a.z-b.z};}static v3 mulf(v3 a,float k){return(v3){a.x*k,a.y*k,a.z*k};}
static float dot3(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}static float len_(v3 a){return sqrtf(dot3(a,a));}static v3 cross_(v3 a,v3 b){return(v3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static v3 nrm(v3 a,v3 or){float l=len_(a);return l>1e-6f?mulf(a,1/l):or;}
static M3 mul(M3 a,M3 b){M3 r;for(int i=0;i<3;i++)for(int j=0;j<3;j++)r.m[i*3+j]=a.m[i*3]*b.m[j]+a.m[i*3+1]*b.m[3+j]+a.m[i*3+2]*b.m[6+j];return r;}
static v3 app(M3 a,v3 v){return(v3){a.m[0]*v.x+a.m[1]*v.y+a.m[2]*v.z,a.m[3]*v.x+a.m[4]*v.y+a.m[5]*v.z,a.m[6]*v.x+a.m[7]*v.y+a.m[8]*v.z};}
static v3 appT(M3 a,v3 v){return(v3){a.m[0]*v.x+a.m[3]*v.y+a.m[6]*v.z,a.m[1]*v.x+a.m[4]*v.y+a.m[7]*v.z,a.m[2]*v.x+a.m[5]*v.y+a.m[8]*v.z};}
static M3 rx(float a){float c=cosf(a*D2),s=sinf(a*D2);return(M3){{1,0,0,0,c,-s,0,s,c}};} /* 前へ倒す */
static M3 ry(float a){float c=cosf(a*D2),s=sinf(a*D2);return(M3){{c,0,s,0,1,0,-s,0,c}};} /* 左へひねる */
static M3 rz(float a){float c=cosf(a*D2),s=sinf(a*D2);return(M3){{c,-s,0,s,c,0,0,0,1}};} /* 右へ傾ける */
static M3 axis(v3 k,float a){float c=cosf(a),s=sinf(a),t=1-c;return(M3){{t*k.x*k.x+c,t*k.x*k.y-s*k.z,t*k.x*k.z+s*k.y,t*k.x*k.y+s*k.z,t*k.y*k.y+c,t*k.y*k.z-s*k.x,t*k.x*k.z-s*k.y,t*k.y*k.z+s*k.x,t*k.z*k.z+c}};}
/* a から b への最短の回転。lim: 角の上限 (ラジアン) */
static M3 arc(v3 a,v3 b,float lim){v3 k=cross_(a,b);float s=len_(k),c=dot3(a,b),an=atan2f(s,c);if(an<1e-4f)return ID;if(s<1e-4f){k=cross_(a,fabsf(a.x)<.8f?(v3){1,0,0}:(v3){0,1,0});s=len_(k);}return axis(mulf(k,1/s),MIN(an,lim));}
static M3 frame3(v3 x,v3 y,v3 z){return(M3){{x.x,y.x,z.x,x.y,y.y,z.y,x.z,y.z,z.z}};}
/* ---- 読み込み ---- */
enum{K_NONE,K_HAIR,K_BANG,K_SKIRT,K_TAIL,K_FIN,K_RIBBON,K_SLEEVE};
typedef struct{char name[17];int par,kind;v3 pos,y;float len,depth,phase;}Bone;
typedef struct{int n;u16*i;s16*d;}Mor;typedef struct{u8 b[28];}Vert;_Static_assert(sizeof(Vert)==28,"頂点");typedef struct{int at,n;Mor m[7];Vert*w;}Face; /* w: 表情で動かす頂点だけの写し */
typedef struct{int tex,at,n;}Range;
typedef struct{GLuint vao,ib;int outl;Range r[40];}View; /* 頂点の一部だけを描く時の、面の並び */
enum{B_HIPS,B_SPINE,B_CHEST,B_NECK,B_HEAD,B_UA,B_LA,B_HA,B_TH,B_SH,B_FO,B_NB}; /* 右左があるものは [k] */
typedef struct{Bone b[128];float mb[64][4],ms[64][4];int mdl,arm_at,arm_n,wing[4],nb,ng,nv,nt,outl,gat,gn,nr,nf,eye;Range r[40];Face f[8];const Vert*v;const u8*ix;GLuint tex[40],iris,vao,vbo;float line[3],mw[7];int bare_;
  int id[B_NB][2],fin[2][5];
  M3 R[128];v3 G[128];float sk[128][16]; /* 向き、位置、GPUへ送る行列 */
  v3 tail[128],prev[128];float rad[128][11];v3 root,head0;int ready;float time;
  float blink,ex[7],hit,tw,hip,push,ph,gait,gdir,stride;v3 old;}Chara; /* hit: 弾かれた・弾いた勢い、tw,hip: 振りに足すひねり、push: 得物を立てる度合い */
static Chara C_[1+FO_N+NCL+NEC];int ch_alt; /* 0 主人公、1-4 相手、その後ろは分身と橙の剣 */ /* 0: 本人 1〜: 分身。姿勢と揺れは別々に、形と絵は本体と共有 */
#define CH(who) (&C_[(who)?ch_alt?FO_N+ch_alt:1+foe:0])
float ch_aura; /* GPT: 杖の先の白い刃の伸び (0..1) */
/* 得物の先までの長さ (m) */
static float tiplen(const Chara*c,int alt){static const float t[]={0,1.07f,.37f,.80f,1.10f};return t[c->mdl]+(c->mdl==1+FO_GPT?.46f*(alt?1:ch_aura):0);}
static Chara W_;static View bv,wv;static int worn;static s16 wmap[128]; /* 着せ替え: 相手の写しから服だけを描く。worn: 0 元の服 1+相手  wmap: 主人公の同じ名前の骨 */
static GLuint prog,ubo,white;static GLint uSh,uB[2],uM,uQ,uL,uI,uG,uT,uF,uRim,uClip,uPit;
static u32 rd(const u8**p){u32 v;memcpy(&v,*p,4);*p+=4;return v;}static float rf(const u8**p){float v;memcpy(&v,*p,4);*p+=4;return v;}
static void*unqoi(const u8*q,int n,int px){u8*o=malloc((size_t)px*4),s[64][4]={{0}},p[4]={0,0,0,255};if(!o)abort();int at=0;const u8*e=q+n;
  while(q<e&&at<px){int c=*q++,run=1;if(c==0xfe){memcpy(p,q,3);q+=3;}else if(c==0xff){memcpy(p,q,4);q+=4;}else if(c<64)memcpy(p,s[c],4);
    else if(c<128){p[0]+=(u8)((c>>4&3)-2);p[1]+=(u8)((c>>2&3)-2);p[2]+=(u8)((c&3)-2);}else if(c<192){int g=(c&63)-32,d=*q++;p[0]+=(u8)(g+(d>>4)-8);p[1]+=(u8)g;p[2]+=(u8)(g+(d&15)-8);}else run=(c&63)+1;
    memcpy(s[(p[0]*3+p[1]*5+p[2]*7+p[3]*11)%64],p,4);while(run--&&at<px)memcpy(o+4*at++,p,4);}
  return o;}
/* ---- GPT の第三段階の顔: 白目をむき、口を開けてよだれを垂らす。元の顔の絵 (512x512) に描き足す ---- */
static GLuint blank_tex[2]; /* 0 ふだん 1 咆哮で大きく口を開ける */
#define BLANK(who) ((who)&&foe==FO_GPT&&B.phase==2&&gstate!=G_TITLE)
/* 点を滑らかにつないだ輪を塗る。q: x,y の並び  m: 1 なら左右を裏返す */
static void ink_(u8*o,const float*q,int n,int m,u32 col,float al){
  float p[24*8][2];int c=0;for(int i=0;i<n;i++)for(int k=0;k<8;k++,c++)for(int d=0;d<2;d++){float t=k/8.f,a=q[(i+n-1)%n*2+d],b=q[i*2+d],e=q[(i+1)%n*2+d],f=q[(i+2)%n*2+d],v=.5f*(2*b+(e-a)*t+(2*a-5*b+4*e-f)*t*t+(3*b-a-3*e+f)*t*t*t);p[c][d]=m&&!d?512-v:v;}
  for(int y=0;y<512;y++){float cv[512]={0};int any=0;for(int s=0;s<4;s++){float Y=y+(s+.5f)/4,x[16];int k=0;for(int i=0;i<c&&k<16;i++){float*a=p[i],*b=p[(i+1)%c];if((a[1]<=Y)!=(b[1]<=Y))x[k++]=a[0]+(b[0]-a[0])*(Y-a[1])/(b[1]-a[1]);}
      for(int i=1;i<k;i++)for(int j=i;j&&x[j]<x[j-1];j--){float t=x[j];x[j]=x[j-1];x[j-1]=t;}
      for(int i=0;i+1<k;i+=2)for(int X=MAX((int)x[i],0);X<512&&X<x[i+1];X++){cv[X]+=(MIN(x[i+1],X+1.f)-MAX(x[i],(float)X))*.25f;any=1;}}
    if(any)for(int x=0;x<512;x++)if(cv[x]>0){u8*t=o+(y*512+x)*4;float a=MIN(cv[x],1)*al;for(int d=0;d<3;d++)t[d]=(u8)(t[d]+((int)(col>>(16-d*8)&255)-t[d])*a);t[3]=255;}}
}
static void blank_face(const u8*src){
  u8*o=malloc(512*512*4);if(!o)abort();
  static const float eye[]={56,340, 58,322, 72,315, 100,311, 132,308, 164,308, 181,313, 188,326, 188,344, 180,360, 160,368, 130,372, 100,371, 76,365, 62,354},
    rim[]={50,342, 50,322, 66,311, 100,305, 132,302, 166,302, 185,308, 193,324, 193,346, 184,364, 162,373, 130,377, 98,376, 72,370, 56,358},
    lash[]={34,334, 52,322, 74,307, 104,297, 136,292, 164,292, 184,299, 192,314, 184,316, 164,311, 134,311, 102,314, 76,320, 62,331, 56,341, 48,336},
    crease[]={100,277, 130,270, 160,270, 184,276, 160,273, 130,273};
  static const float lip[2][20]={{190,419, 192,406, 206,400, 230,403, 256,400, 282,403, 306,400, 320,406, 322,419, 256,433},{186,414, 190,396, 206,389, 230,391, 256,388, 282,391, 306,389, 322,396, 326,414, 256,466}},
    in[2][20]={{193,418, 195,408, 207,403, 230,406, 256,403, 282,406, 305,403, 317,408, 319,418, 256,431},{189,414, 193,398, 207,392, 230,394, 256,391, 282,394, 305,392, 319,398, 323,414, 256,464}},
    tg[2][12]={{202,420, 230,413, 256,411, 282,413, 310,420, 256,430},{212,434, 232,422, 256,419, 280,422, 300,434, 256,459}};
  static const float dr[]={203,420, 216,424, 231,423, 229,438, 225,452, 222,466, 217,471, 212,463, 210,448, 206,434},dh[]={209,424, 215,426, 217,440, 217,455, 214,452, 212,438};
  for(int w=0;w<2;w++){memcpy(o,src,512*512*4);const u8*sk=src+(250*512+256)*4;
    for(int y=0;y<512;y++)for(int x=0;x<512;x++){int m=MIN(x,511-x);if((y>=250&&y<380&&m>=8&&m<200)||(y>=366&&y<450&&m>=236))memcpy(o+(y*512+x)*4,sk,4);
      float dx=(x-256)/150.f,dy=(y-388)/44.f,a=.42f*expf(-(dx*dx*dx*dx+dy*dy)*1.1f);if(a>.004f){u8*t=o+(y*512+x)*4;static const u8 r[3]={250,172,158};for(int d=0;d<3;d++)t[d]=(u8)(t[d]+(r[d]-t[d])*a);}}
    for(int m=0;m<2;m++){ink_(o,crease,LEN(crease)/2,m,0xd8a8a8,.9f);ink_(o,rim,LEN(rim)/2,m,0x54404a,1);ink_(o,eye,LEN(eye)/2,m,0xffffff,1);ink_(o,lash,LEN(lash)/2,m,0x2a1a26,1);}
    ink_(o,lip[w],10,0,0x5a3038,1);ink_(o,in[w],10,0,0xb8585c,1);ink_(o,tg[w],6,0,0xf09a98,1);
    for(int m=0;m<2;m++){ink_(o,dr,LEN(dr)/2,m,0x8fdcd8,.88f);ink_(o,dh,LEN(dh)/2,m,0xf2ffff,.95f);}
    blank_tex[w]=gl_tex(512,512,o,1);}
  free(o);}
static int find(Chara*c,const char*n){for(int i=0;i<c->nb;i++)if(!strcmp(c->b[i].name,n))return i;fprintf(stderr,"shionari: missing bone %s\n",n);abort();}
/* 体の当たり: 太さのある線分。0-6 は髪など、7-10 は脚で裾を押す */
typedef struct{int bone;v3 a,b;float r;}Col;static Col cols[1+FO_N][11];
static v3 closest(v3 p,v3 a,v3 b){v3 d=sub_(b,a);float t=dot3(sub_(p,a),d)/MAX(dot3(d,d),1e-9f);return add_(a,mulf(d,CLAMP(t,0,1)));}
static int uses(int kind,int k){return kind==K_SKIRT||kind==K_RIBBON||kind==K_SLEEVE?k>=7:kind==K_TAIL?k>=9:k<7;}
/* 残像用の粗い網目: 近い頂点を1つにまとめ、潰れた三角形を捨てる。何枚も重ねて描く相手だけ */
static int part_; /* 1: 得物だけ 2: 黒いオーラで 3: その外の光 4: 橙のオーラで */
static int coarse(const Chara*c,const u32*in,u32*out){
  int cap=1;while(cap<c->nv*2)cap*=2;struct{u32 key,v;}*h=calloc((size_t)cap,sizeof*h);u32*rep=malloc(4L*c->nv);if(!h||!rep)abort();int n=0;
  for(int i=0;i<c->nv;i++){s16 q[3];memcpy(q,&c->v[i],6);u32 k=0;for(int j=0;j<3;j++)k=k<<10|((u32)((q[j]+32768)/360)&1023);k|=1u<<31;u32 a=k*2654435761u&(u32)(cap-1);while(h[a].key&&h[a].key!=k)a=(a+1)&(u32)(cap-1);if(!h[a].key){h[a].key=k;h[a].v=(u32)i;}rep[i]=h[a].v;}
  for(int i=0;i+2<c->outl;i+=3){u32 a=rep[in[i]],b=rep[in[i+1]],d=rep[in[i+2]];if(a!=b&&b!=d&&a!=d){out[n++]=a;out[n++]=b;out[n++]=d;}}
  free(h);free(rep);return n;}
static void attrs(void){glVertexAttribPointer(0,3,GL_SHORT,0,28,(void*)0);glVertexAttribIPointer(1,2,GL_UNSIGNED_BYTE,28,(void*)6);glVertexAttribPointer(2,3,GL_BYTE,1,28,(void*)8);glVertexAttribPointer(3,2,GL_FLOAT,0,28,(void*)12);glVertexAttribIPointer(4,4,GL_UNSIGNED_BYTE,28,(void*)20);glVertexAttribPointer(5,4,GL_UNSIGNED_BYTE,1,28,(void*)24);for(int i=0;i<6;i++)glEnableVertexAttribArray(i);}
static void load(Chara*c,int w,const u8*p){
  c->mdl=w;for(int i=0;i<4;i++)c->wing[i]=-1;
  c->nb=(int)rd(&p);c->ng=(int)rd(&p);int nm=(int)rd(&p),nt=(int)rd(&p);c->nv=(int)rd(&p);int ni=(int)rd(&p);c->outl=(int)rd(&p);c->nr=(int)rd(&p);c->nf=(int)rd(&p);c->eye=(int)rd(&p);if(nt>40||c->nr>40||c->nf>8)abort();for(int i=0;i<3;i++)c->line[i]=rf(&p);
  for(int i=0;i<c->nb;i++){Bone*b=&c->b[i];memcpy(b->name,p,16);p+=16;b->par=(int)rd(&p);b->pos.x=rf(&p);b->pos.y=rf(&p);b->pos.z=rf(&p);b->y.x=rf(&p);b->y.y=rf(&p);b->y.z=rf(&p);b->len=rf(&p);
    const char*n=b->name;b->kind=!strncmp(n,"hairBang",8)?K_BANG:!strncmp(n,"hair",4)?K_HAIR:!strncmp(n,"skirt",5)?K_SKIRT:!strncmp(n,"tail",4)||!strncmp(n,"fluke",5)?K_TAIL:!strncmp(n,"earFin",6)?K_FIN:!strncmp(n,"ribbon",6)?K_RIBBON:!strncmp(n,"sleeveTail",10)?K_SLEEVE:K_NONE;
    if(w==1+FO_GPT&&!strncmp(n,"wing",4))c->wing[(n[4]-'1')*2+(n[6]=='L')]=i;}
  for(int i=0;i<c->nb;i++){Bone*b=&c->b[i];if(!b->kind)continue;int seg=0,n=1;for(int q=b->par;q>=0&&c->b[q].kind==b->kind;q=c->b[q].par)seg++;for(int q=i;;){int k=-1;for(int j=0;j<c->nb;j++)if(c->b[j].par==q&&c->b[j].kind==b->kind){k=j;break;}if(k<0)break;q=k;n++;}
    b->depth=(seg+1.f)/(seg+n);b->phase=b->pos.x*14+b->pos.z*9-seg*.7f;}
  if(nm>64)abort();for(int i=0;i<nm;i++){for(int k=0;k<4;k++)c->mb[i][k]=rf(&p);for(int k=0;k<4;k++)c->ms[i][k]=rf(&p);}
  int at=0;for(int i=0;i<c->nr;i++){c->r[i].tex=(int)rd(&p);c->r[i].n=(int)rd(&p);c->r[i].at=at;at+=c->r[i].n;}
  c->v=(const Vert*)p;p+=28L*c->nv; // 頂点と面は、実行ファイルに埋め込んだものをそのまま読む
  glGenVertexArrays(1,&c->vao);glBindVertexArray(c->vao);glGenBuffers(1,&c->vbo);glBindBuffer(GL_ARRAY_BUFFER,c->vbo);glBufferData(GL_ARRAY_BUFFER,28L*c->nv,c->v,GL_DYNAMIC_DRAW);GLuint ib;glGenBuffers(1,&ib);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ib);c->gat=0;c->gn=c->outl;if(c->mdl==1+FO_GEMINI){u32*gi=malloc(8L*ni);if(!gi)abort();memcpy(gi,p,4L*ni);c->gat=ni;c->gn=coarse(c,gi,gi+ni);glBufferData(GL_ELEMENT_ARRAY_BUFFER,4L*(ni+c->gn),gi,GL_STATIC_DRAW);free(gi);}else glBufferData(GL_ELEMENT_ARRAY_BUFFER,4L*ni,p,GL_STATIC_DRAW);c->ix=p;p+=4L*ni;
  {int n=c->r[0].n;u32 q;while(n>0&&(memcpy(&q,p-4L*ni+4L*(n-1),4),c->v[q].b[20]>=c->nb))n--;c->arm_at=n;c->arm_n=c->r[0].n-n;} // 得物の面は、最初の範囲の後ろに並ぶ
  attrs();
  for(int f=0;f<c->nf;f++){Face*q=&c->f[f];q->at=(int)rd(&p);q->n=(int)rd(&p);q->w=malloc(sizeof(Vert)*(size_t)q->n);if(!q->w)abort();memcpy(q->w,c->v+q->at,sizeof(Vert)*(size_t)q->n);
    for(int k=0;k<7;k++){int n=(int)rd(&p);q->m[k].n=n;q->m[k].i=(u16*)(uintptr_t)p;p+=(n*2+3)&~3;q->m[k].d=(s16*)(uintptr_t)p;p+=(n*6+3)&~3;}}
  for(int i=0;i<=nt;i++){int x=(int)rd(&p),y=(int)rd(&p),n=(int)rd(&p);void*o=unqoi(p,n,x*y);p+=(n+3)&~3;GLuint t=gl_tex(x,y,o,1);if(w==1+FO_GPT&&i==c->eye&&x==512&&y==512)blank_face(o);free(o);if(i<nt)c->tex[i]=t;else c->iris=t;}
  char s[32];
  static const char*one[]={"hips","spine","chest","neck","head"},*two[]={"upperArm","lowerArm","hand","thigh","shin","foot"},*fi[]={"index1","middle1","ring1","little1","thumb1"};for(int i=0;i<5;i++)c->id[i][0]=c->id[i][1]=find(c,one[i]);
  for(int k=0;k<2;k++){for(int i=0;i<6;i++){snprintf(s,32,"%s.%c",two[i],k?'L':'R');c->id[B_UA+i][k]=find(c,s);}for(int i=0;i<5;i++){snprintf(s,32,"%s.%c",fi[i],k?'L':'R');c->fin[k][i]=find(c,s);}}
  #define BP(i,k) c->b[c->id[i][k]].pos
  Col*q=cols[w];q[0]=(Col){c->id[B_HEAD][0],{0,1.16f,-.01f},{0,1.06f,0},.185f};q[1]=(Col){c->id[B_CHEST][0],{-.03f,.75f,.03f},{.03f,.75f,.03f},.10f};q[2]=(Col){c->id[B_HIPS][0],{0,.60f,.02f},{0,.46f,0},.17f};
  for(int k=0;k<2;k++){q[3+k*2]=(Col){c->id[B_UA][k],BP(B_UA,k),BP(B_LA,k),.070f};q[4+k*2]=(Col){c->id[B_LA][k],BP(B_LA,k),BP(B_HA,k),.055f};q[7+k]=(Col){c->id[B_TH][k],BP(B_TH,k),BP(B_SH,k),.085f};q[9+k]=(Col){c->id[B_SH][k],BP(B_SH,k),BP(B_FO,k),.07f};}
  for(int i=0;i<c->nb;i++){v3 e=add_(c->b[i].pos,mulf(c->b[i].y,c->b[i].len));for(int k=0;k<11;k++)c->rad[i][k]=MAX(MIN(q[k].r,len_(sub_(e,closest(e,q[k].a,q[k].b)))-.002f),0);} // 初めから近い所は、押し出しすぎない
}
static const char*VS="#version 330 core\nlayout(location=0) in vec3 pos;layout(location=1) in uvec2 mt;layout(location=2) in vec3 nrm;layout(location=3) in vec2 uv;layout(location=4) in uvec4 jt;layout(location=5) in vec4 wt;\n"
"layout(std140) uniform J{mat4 joints[128];};uniform mat4 M;uniform vec4 Q;uniform vec2 zz;uniform vec2 line;uniform vec4 base[64],shade[64];uniform float up;uniform vec2 pit;\n"
"out vec3 vn;out vec2 vuv;out float vh;flat out vec4 vb;flat out vec4 vs;\n"
"void main(){mat4 m=joints[jt.x]*wt.x+joints[jt.y]*wt.y+joints[jt.z]*wt.z+joints[jt.w]*wt.w;vec4 w=m*vec4(pos/16384.,1.);vh=w.y;m=M*m;vn=mat3(m)*nrm;vuv=uv;vb=base[mt.x];vs=shade[mt.x];\n"
" vec3 p=(M*w).xyz;float L=max(length(vn),1e-6);p+=vn/L*line.x*max(float(mt.y)/255.*.005*66.,line.y*p.z)*min(L,1.);p.yz=vec2(p.y*pit.y+p.z*pit.x,p.z*pit.y-p.y*pit.x);\n" // 光は傾ける前の向きで当て、最後に見下ろす。 線は遠くでも消えない太さにする
" gl_Position=vec4(p.x*Q.x,(p.y*Q.y+Q.z*p.z)*up,zz.x*p.z+zz.y,p.z);}";
static const char*FS="#version 330 core\nin vec3 vn;in vec2 vuv;in float vh;flat in vec4 vb;flat in vec4 vs;uniform sampler2D tex,iris;uniform vec4 ink,flash;uniform vec3 gaze,tint,rim;out vec4 o;\n"
"void main(){if(ink.a>0.){o=ink;return;}\n"
" vec3 n=normalize(gl_FrontFacing?vn:-vn);float d=max(dot(n,vec3(-.272,.743,-.611)),0.),w=fwidth(d)*.7+.004;vec4 c=texture(tex,vuv);if(gaze.z>.5){vec4 i=texture(iris,vuv-gaze.xy);c.rgb=mix(c.rgb,i.rgb,i.a*(1.-c.a));}\n"
" vec3 k=c.rgb*vb.rgb*mix(vs.rgb,vec3(1.),smoothstep(vb.w-w,vs.w+w,d))*tint;\n"
" float r=smoothstep(.70,.88,1.+n.z)*smoothstep(-.1,.5,n.x*.8+n.y*.5);k+=rim*r*(.25+k*.8);\n" // 窓からの縁の光
" o=vec4(mix(k,flash.rgb,flash.a),1.);}";
void ch_init(void){
  prog=gl_prog(VS,FS);glUseProgram(prog);
  #define U(n) glGetUniformLocation(prog,n)
  uB[0]=U("base");uB[1]=U("up");uSh=U("shade");uM=U("M");uQ=U("Q");uL=U("line");uI=U("ink");uG=U("gaze");uT=U("tint");uF=U("flash");uRim=U("rim");uClip=U("zz");uPit=U("pit");glUniform2f(uClip,(ZF+ZN)/(ZF-ZN),-2*ZF*ZN/(ZF-ZN));glUniform1i(U("tex"),0);glUniform1i(U("iris"),1);
  glGenBuffers(1,&ubo);glBindBuffer(GL_UNIFORM_BUFFER,ubo);glBufferData(GL_UNIFORM_BUFFER,128*64,NULL,GL_DYNAMIC_DRAW);glUniformBlockBinding(prog,glGetUniformBlockIndex(prog,"J"),0);glBindBufferBase(GL_UNIFORM_BUFFER,0,ubo);
  u32 w=0xffffffff;white=gl_tex(1,1,&w,0);const u8*p=chara_bin;if(memcmp(p,"SGL1",4))abort();u32 n;memcpy(&n,p+4,4);load(&C_[0],0,p+12);load(&C_[1],1,p+12+n);}
/* 相手が替わった時: その人物を初めて使うなら読み込み、分身の元にして、揺れと勢いを捨てる */
static Chara*need(int f){Chara*c=&C_[1+f];if(!c->nb){const u8*p=foes_bin;if(memcmp(p,"SGL1",4))abort();u32 n[3];memcpy(n,p+4,12);p+=16;for(int i=1;i<f;i++)p+=n[i-1];load(c,1+f,p);}return c;}
static void ch_foe(void){static int f0=-1;if(f0==foe)return;f0=foe;Chara*c=need(foe);
  for(int i=0;i<NCL+NEC;i++)C_[1+FO_N+i]=*c;ch_reset();ch_aura=0;}
void ch_reset(void){for(int i=0;i<LEN(C_);i++)C_[i].ready=0,C_[i].hit=0;W_.ready=0;}
/* ---- 揺れ ---- */
typedef struct{float stiff,soft,weight,gust,drag,lim;}Sp; /* 硬さ、先で柔らかくなる量、重さ、風、残る勢い、曲がりの上限 */
static const Sp sp_[]={{0},{150,105,1.2f,.28f,.90f,.9f},{190,80,.10f,.20f,.90f,.075f},{230,90,.25f,.16f,.86f,.75f},{130,60,0,.9f,.90f,.6f},{260,80,.1f,.3f,.88f,.5f},{120,60,.5f,.35f,.90f,.8f},{16,8,9,.5f,.90f,2.6f}};
static void swing(Chara*c,int w,M3 Rw,v3 org,float dt){
  #define WP(p) add_(app(Rw,p),org)
  v3 mv=sub_(org,c->root);c->root=org;v3 in=mulf(mv,.30f);float l=len_(in);if(l>.045f)in=mulf(in,.045f/l);v3 carry=sub_(mv,in); // 素早い動きで暴れないよう、慣性は一部だけ伝える
  v3 h=app(Rw,c->G[c->id[B_HEAD][0]]),bob=c->ready?sub_(h,c->head0):(v3){0};c->head0=h;l=len_(bob);float cap=.6f*dt;v3 bc=l>cap?sub_(bob,mulf(bob,cap/l)):(v3){0};
  if(len_(mv)>1.5f)c->ready=0;for(int i=0;i<c->nb;i++){int k=c->b[i].kind;if(!k)continue;v3 q=k==K_HAIR||k==K_BANG||k==K_FIN?add_(carry,bc):carry;c->tail[i]=add_(c->tail[i],q);c->prev[i]=add_(c->prev[i],q);}
  int steps=dt>0?MAX((int)(dt*60+.5f),1):0;v3 ca[11],cb[11];const float S=1/60.f;for(int k=0;k<11;k++){Col*q=&cols[w][k];int b=q->bone;ca[k]=WP(add_(c->G[b],app(c->R[b],sub_(q->a,c->b[b].pos))));cb[k]=WP(add_(c->G[b],app(c->R[b],sub_(q->b,c->b[b].pos))));}
  for(int st=0;st<=MIN(steps,4);st++){int step=st<MIN(steps,4);if(step)c->time+=S;float t=c->time;
    for(int i=0;i<c->nb;i++){Bone*b=&c->b[i];if(!b->kind)continue;const Sp*s=&sp_[b->kind];Bone*pb=&c->b[b->par];v3 hd=add_(c->G[b->par],app(c->R[b->par],sub_(b->pos,pb->pos)));c->G[i]=hd;hd=WP(hd);
      M3 pr=c->R[b->par];if(b->kind==K_TAIL&&!c->b[b->par].kind)pr=mul(pr,ry(sinf(t*1.9f)*9));v3 ax=app(Rw,app(pr,b->y)),tg=add_(hd,mulf(ax,b->len));if(!c->ready)c->tail[i]=c->prev[i]=tg;
      if(step){v3 cur=c->tail[i],f=mulf(sub_(tg,cur),s->stiff-s->soft*b->depth);float g=s->gust*b->depth;f.x+=(sinf(t*1.1f+b->phase)+.5f*sinf(t*2.3f+b->phase*1.7f))*g;f.z+=.6f*sinf(t*.8f+b->phase*1.3f)*g;f.y-=s->weight*b->depth;
        v3 p=add_(add_(cur,mulf(sub_(cur,c->prev[i]),s->drag)),mulf(f,S*S));
        for(int k=0;k<11;k++)if(uses(b->kind,k)){v3 q=closest(p,ca[k],cb[k]),d=sub_(p,q);float r=c->rad[i][k];if(dot3(d,d)<r*r)p=add_(q,mulf(nrm(d,ax),r));}
        if(b->kind==K_TAIL)p.y=MAX(p.y,.03f);p=add_(hd,mulf(nrm(sub_(p,hd),ax),b->len));c->prev[i]=cur;c->tail[i]=p;}
      v3 dir=nrm(sub_(c->tail[i],hd),ax);c->R[i]=mul(arc(appT(Rw,ax),appT(Rw,dir),w==1+FO_GPT&&b->kind==K_HAIR?.20f:s->lim),pr);}
    c->ready=1;}
}
/* ---- 着せ替え ---- */
static void mark(u8*k,const int(*r)[2],int on){for(;(*r)[1];r++)memset(k+(*r)[0],on,(size_t)(*r)[1]);}
static void view(const Chara*c,View*v,const u8*keep){
  int tot=0,n=0;for(int i=0;i<c->nr;i++)tot+=c->r[i].n;u32*o=malloc(4L*tot);if(!o)abort();v->outl=0;
  for(int i=0;i<c->nr;i++){Range g=c->r[i];v->r[i]=(Range){g.tex,n,0};for(int j=0;j+2<g.n;j+=3){u32 t[3];memcpy(t,c->ix+4L*(g.at+j),12);if(keep[t[0]]){memcpy(o+n,t,12);n+=3;}}v->r[i].n=n-v->r[i].at;if(g.at<c->outl)v->outl=n;}
  if(!v->vao){glGenVertexArrays(1,&v->vao);glGenBuffers(1,&v->ib);}glBindVertexArray(v->vao);glBindBuffer(GL_ARRAY_BUFFER,c->vbo);attrs();glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,v->ib);glBufferData(GL_ELEMENT_ARRAY_BUFFER,4L*n,o,GL_STATIC_DRAW);free(o);}
static void dress(void){
  static int key=-1;const int k_=sv.wear*64+sv.hat*8+sv.shield*2+sv.weap;if(key==k_)return;key=k_;Chara*c=&C_[0];worn=sv.wear;u8*k=malloc((size_t)c->nv);if(!k)abort();
  memset(k,!worn,(size_t)c->nv);if(worn)mark(k,bare_v,1);if(sv.hat)mark(k,cap_v,0);for(int i=0;i<c->nv;i++){int g=c->v[i].b[20]-c->nb;if(g>=0)k[i]=g==(sv.weap?0:2)||g==(sv.shield?3:1)||(sv.hat&&g==3+sv.hat);} /* 得物と頭の並び: 0 トライデント 1 盥 2 しゃもじ 3 盾 4 おひつ 5 兜 */view(c,&bv,k);free(k);if(!worn)return;
  static const int(*const wr[FO_N])[2]={wear0,wear1,wear2,wear3};static const int*const sn[FO_N]={skin0,skin1,skin2,skin3};
  W_=*need(worn-1);W_.ready=0;k=calloc((size_t)W_.nv,1);if(!k)abort();mark(k,wr[worn-1],1);view(&W_,&wv,k);free(k);for(const int*s=sn[worn-1];*s>=0;s++){memcpy(W_.mb[*s],c->mb[SKIN0],16);memcpy(W_.ms[*s],c->ms[SKIN0],16);} // 肌は主人公の色
  for(int i=0;i<W_.nb;i++){Bone*b=&W_.b[i];if(b->kind!=K_SKIRT&&b->kind!=K_RIBBON&&b->kind!=K_SLEEVE)b->kind=K_NONE;wmap[i]=-1;for(int j=0;j<c->nb&&!b->kind;j++)if(!strcmp(b->name,c->b[j].name))wmap[i]=(s16)j;}}
/* ---- 姿勢 ---- */
static v3 fk(Chara*c,int i){Bone*b=&c->b[i];return add_(c->G[b->par],app(c->R[b->par],sub_(b->pos,c->b[b->par].pos)));}
static void gear(Chara*c,int k,v3 at,M3 R,int on){float*m=c->sk[c->nb+k];memset(m,0,64);if(!on)return;for(int i=0;i<3;i++){for(int j=0;j<3;j++)m[j*4+i]=R.m[i*3+j];}m[12]=at.x;m[13]=at.y;m[14]=at.z;m[15]=1;}
#define SZ(who) ((who)?GS:GS*you_sz) /* 1m の大きさ。主人公は小さい */
static v3 out3(int who,const Body*b,v3 p,float sy){float s=sinf(b->vyaw+b->spin),c=cosf(b->vyaw+b->spin);return(V3){b->p.x+(-c*p.x+s*p.z)*SZ(who),b->p.y+p.y*SZ(who)*sy,b->p.z+(s*p.x+c*p.z)*SZ(who)};}
static void face(Chara*c,int who,float dt);float ch_lift[2];
/* 歩き: 実際に進んだ速さと向きから歩幅と足の回転を決め、足が床を滑らないようにする。戻り値は、姿勢の脚をどれだけ置き換えるか */
static float walk(Chara*c,int who,const Body*b,float dt,float*l,float*fl){
  if(dt>0){float n=roundf(dt*60),dx=(b->p.x-c->old.x)/n,dz=(b->p.z-c->old.z)/n,v=hypotf(dx,dz)*GS/SZ(who),s=sinf(b->vyaw),q=cosf(b->vyaw),f=dx*s+dz*q,lt=-dx*q+dz*s;c->old=b->p;int left=0,reach=0,k=who?boss_next(&left,&reach):0;
    int on=b->p.y<1&&v>.45f&&v<14&&(who?B.st==BS_IDLE||(B.st==BS_ATK&&(k==0||left>7)):P.st==PS_MOVE&&!P.stomp&&!P.recoil);c->gait+=((on?1:0)-c->gait)*(on?.3f:.22f);
    if(on){float back=f*GS/SZ(who)<-.35f*v?-1:1,a=atan2f(lt*back,fabsf(f)+.01f)/D2;c->gdir+=(CLAMP(a,-78,78)-c->gdir)*.25f;float th=CLAMP(15+v*6.5f,0,40),dp=PI*v/(2*30*sinf(th*D2));c->ph+=back*MIN(dp,.46f)*n;c->stride=th;}}
  float th=c->stride,s=sinf(c->ph),q=cosf(c->ph);l[0]=th*s;l[1]=-th*s;fl[0]=MAX(q,0)*th*1.5f+6;fl[1]=MAX(-q,0)*th*1.5f+6;return c->gait;}
/* 脚の向き (t: 0右 1左) と、足裏の一番低い所 */
static float leg(Chara*c,M3 pel,v3 O,int t,float th,float fx,float foot,M3*o){
  o[0]=mul(pel,rx(-th));o[1]=mul(pel,rx(-(th-fx)));o[2]=mul(pel,rx(foot));v3 hp=c->b[c->id[B_HIPS][0]].pos,a=c->b[c->id[B_TH][t]].pos,k=c->b[c->id[B_SH][t]].pos,f=c->b[c->id[B_FO][t]].pos;
  v3 p=add_(add_(add_(O,app(c->R[c->id[B_HIPS][0]],sub_(a,hp))),app(o[0],sub_(k,a))),app(o[1],sub_(f,k)));float y=1e9f;static const float z[]={-.055f,.095f};for(int i=0;i<2;i++)y=MIN(y,p.y+app(o[2],(v3){0,-f.y,z[i]-f.z}).y);return y;}
/* 尾を巨大にする: tail_pt の線に沿って骨を並べ、長さ・幅・厚みを別々に伸ばす。厚みは、跳び越えられる高さに抑える */
static void big_tail(Chara*c,const Body*b){
  static int id[6]={-1};if(id[0]<0)for(int i=0;i<6;i++){char n[8];snprintf(n,8,"tail%d",i+1);id[i]=find(c,n);}
  float s=sinf(b->vyaw+b->spin),q=cosf(b->vyaw+b->spin),mk=esm(MIN(tail_on*2.5f,1)),L=tail_l*tail_on/60,wd=2.1f+.30f*L,ht=1.8f+.18f*L;v3 p[7];
  for(int i=0;i<7;i++){V3 w=tail_pt(i/6.f);float dx=(w.x-b->p.x)/GS,dz=(w.z-b->p.z)/GS;p[i]=(v3){-q*dx+s*dz,(w.y-b->p.y)/GS,s*dx+q*dz};}
  const v3 root=c->G[id[0]];v3 o0=sub_(root,p[0]);for(int i=0;i<6;i++)p[i]=add_(p[i],mulf(o0,1-i/6.f));
  for(int i=0;i<6;i++){const Bone*h=&c->b[id[i]];v3 d=sub_(p[i+1],p[i]);float sl=len_(d)/h->len;d=nrm(d,(v3){0,0,-1});
    v3 side=nrm(cross_((v3){0,1,0},d),(v3){1,0,0}),up=cross_(d,side),f=h->y,S=nrm(cross_((v3){0,1,0},f),(v3){1,0,0}),n=cross_(f,S);float g=i?1:.75f,m[16]={0};
    const v3 A[3]={mulf(d,sl),mulf(side,wd*g),mulf(up,ht*g)},B_[3]={f,S,n};for(int k=0;k<3;k++){const float a[3]={A[k].x,A[k].y,A[k].z},e[3]={B_[k].x,B_[k].y,B_[k].z};for(int x=0;x<3;x++)for(int y=0;y<3;y++)m[y*4+x]+=a[x]*e[y];}
    const float h_[3]={h->pos.x,h->pos.y,h->pos.z},at[3]={p[i].x,p[i].y,p[i].z};for(int x=0;x<3;x++)m[12+x]=at[x]-(m[x]*h_[0]+m[4+x]*h_[1]+m[8+x]*h_[2]);m[15]=1;
    float*t=c->sk[id[i]];for(int x=0;x<16;x++)t[x]+=(m[x]-t[x])*mk;}
}
/* 両手持ち: 右手で決まった柄 (gp から -wd の向き) の、届く所を左手で握る */
static void two_hand(Chara*c,v3 gp,v3 wd,M3 pl){
  int ua=c->id[B_UA][1],la=c->id[B_LA][1],ha=c->id[B_HA][1],ch=c->id[B_CHEST][0];v3 a=c->G[ua],up=app(c->R[ch],(v3){0,1,0}),lf=app(c->R[ch],(v3){1,0,0}),fw=app(c->R[ch],(v3){0,0,1});
  const v3 pa=c->b[ua].pos,pb=c->b[la].pos,ph=c->b[ha].pos,g0={.266f,.470f,.029f};float l1=len_(sub_(pb,pa)),l2=len_(sub_(g0,pb)),best=1e9f,at=-.24f;(void)pl;(void)up;
  for(int i=0;i<=26;i++){float u=-.42f+i*.03f;if(fabsf(u)<.10f)continue;float d=len_(sub_(add_(gp,mulf(wd,u)),a)),e=MAX(d-(l1+l2)*.97f,0)*8+fabsf(u+.24f);if(e<best){best=e;at=u;}} // 体から遠い時は、握る所を柄に沿ってずらす
  static float sl=-.24f;sl+=(at-sl)*.35f;if(fabsf(sl)<.10f)sl=sl<0?-.10f:.10f;v3 t=add_(gp,mulf(wd,sl)),d=sub_(t,a);float D=CLAMP(len_(d),.06f,(l1+l2)*.995f);d=nrm(d,fw);
  float x=(l1*l1-l2*l2+D*D)/(2*D),h=sqrtf(MAX(l1*l1-x*x,0));v3 pole=sub_(sub_(mulf(lf,.8f),mulf(up,.9f)),mulf(fw,.2f));pole=nrm(sub_(pole,mulf(d,dot3(pole,d))),lf);v3 el=add_(a,add_(mulf(d,x),mulf(pole,h))),ed=add_(a,mulf(d,D));
  v3 r1=sub_(pb,pa),r2=sub_(g0,pb);c->R[ua]=mul(arc(app(c->R[ch],nrm(r1,up)),nrm(sub_(el,a),d),PI),c->R[ch]);c->G[la]=fk(c,la);c->R[la]=mul(arc(app(c->R[ua],nrm(r2,up)),nrm(sub_(ed,c->G[la]),d),PI),c->R[ua]);c->G[ha]=fk(c,ha);
  v3 fg=nrm(sub_(app(c->R[la],(v3){0,-1,0}),mulf(wd,dot3(app(c->R[la],(v3){0,-1,0}),wd))),mulf(up,-1));M3 a_=frame3(cross_(mulf(fg,-1),wd),mulf(fg,-1),wd);c->R[ha]=a_; // 指を柄に回す
  for(int i=0;i<c->nb;i++)for(int j=0;j<5;j++)if(i==c->fin[1][j]){c->G[i]=fk(c,i);c->R[i]=mul(c->R[ha],j==4?mul(ry(-28),rz(-26)):rz(92+j*3));}
  (void)ph;(void)g0;
}
/* 斬撃と弾きの芝居: 腰→肩→腕の順に回して溜め、振り抜きの後に震えて戻る。弾きは盥を突き出し、剣は盥で止まって跳ね返る */
static void act(Chara*c,int who,Body*b,Pose*p,float dt){
  float tw=0,hip=0;static int d0;
  int rest=who?(B.st==BS_IDLE&&!B.parry)||B.st==BS_INTRO:P.st==PS_MOVE&&P.pt>12;c->push+=((rest?CLAMP((125-hypotf(bp.p.x-bb.p.x,bp.p.z-bb.p.z))/50,0,1):0)-c->push)*(dt>0?.14f:0);if(p->w1>-900)p->w1+=(who?foe==FO_GROK?22:foe==FO_GPT?8:40:58)*c->push; // 近い間は、得物を立てて相手に刺さらないように持つ
  if(!who){
    if(deflects!=d0){if(deflects>d0&&P.st==PS_MOVE){C_[0].hit=1;if(!clone_par)C_[1+foe].hit=1;}clone_par=0;d0=deflects;}
    if(P.st==PS_ATK&&P.combo!=5){static const s8 up[8]={8,8,8,8,11,8,4,8};float u=up[P.combo],t=P.t,w=CLAMP(t/(u-3),0,1),s=CLAMP((t-u+4)/4,0,1),e=t>u?expf(-(t-u)*.13f):1;int rev=P.combo==2||P.combo==3; // 溜め w、振り s、余韻 e
      tw=(-26*w*(1-s)+30*s*e)*(rev?-.6f:1);hip=(-14*w*(1-CLAMP(s*1.8f,0,1))+24*CLAMP(s*1.8f,0,1)*e)*(rev?-.6f:1);p->cr+=2.6f*w*(1-s)+3.4f*s*e;p->x+=5*s*e-2.5f*w*(1-s);if(t>u&&p->w1>-900)p->w1+=sinf((t-u)*1.25f)*7*expf(-(t-u)*.24f);}
    if(c->hit>.01f){float k=c->hit,q=sinf(k*PI*.5f);p->x+=5*q;p->cr+=2.5f*q;p->lean+=7*q;p->a2+=(96-p->a2)*q;p->f2+=(100-p->f2)*q;p->w2+=26*sinf(k*7)*k;p->a1-=22*q;tw=-34*q;hip=-16*q;}}
  else if(c->hit>.01f){float k=c->hit,q=k*k*(3-2*k),m=1-q;int l=b->dual&&b->wl>.5f&&b->wr>.5f;float*a=l?&p->a2:&p->a1,*f=l?&p->f2:&p->f1,*w=l?&p->w2:&p->w1;if(*w>-900){float o=sinf((1-k)*PI)*34;*a=*a*m+(98+o)*q;*f=*f*m+(112+o)*q;*w=*w*m+(78+o*1.6f)*q;}p->lean-=15*sinf(k*PI)+5*q;p->head-=6*q;tw=-20*sinf(k*PI);}
  else if(B.st==BS_ATK){int left,reach,q=boss_next(&left,&reach);if(q>=1&&q<=4&&left<14&&left>=0){float k=1-left/14.f;tw=-16*k;hip=-10*k;p->cr+=2*k;}}
  float r=dt>0?1:0;c->tw+=(tw-c->tw)*.55f*r;c->hip+=(hip-c->hip)*.6f*r;if(r>0)c->hit=c->hit<.02f?0:c->hit*(who?.90f:.87f);
}
static void bones(Chara*c){for(int i=0;i<c->nb;i++){float*m=c->sk[i];const M3*R=&c->R[i];v3 t=sub_(c->G[i],app(*R,c->b[i].pos));for(int x=0;x<3;x++)for(int y=0;y<3;y++)m[y*4+x]=R->m[x*3+y];m[3]=m[7]=m[11]=0;m[12]=t.x;m[13]=t.y;m[14]=t.z;m[15]=1;}}
void ch_pose(int who,Body*b,const Rig*r,float dt){
  if(!who||!ch_alt)ch_foe();if(!who)dress();Chara*c=CH(who);const int ml=c->mdl,duo=who&&foe==FO_GROK,bare=ml==1+FO_GPT||duo;Pose p=r->p;p.lean+=b->lx;p.a1+=b->arm;p.f1+=b->arm*1.25f;p.w1+=p.w1>-900?b->arm*.5f:0;p.a2-=b->arm*.35f;p.f2-=b->arm*.35f;
  if(b->dual&&p.w2>-900){float ra=p.a1,rf_=p.f1,rw_=p.w1,la=p.a2*.8f-6,lf=p.f2-6,lw=lf-46,l=b->wl,q=b->wr;p.a2=la+(ra-la)*l;p.f2=lf+(rf_-lf)*l;p.w2=lw+(rw_-lw)*l;p.a1=ra+(-26-ra)*q;p.f1=rf_+(34-rf_)*q;p.w1=rw_+(-24-rw_)*q;}
  p.x+=r->kx;p.lean+=r->kl;p.head+=r->kl*.35f;p.a1-=r->kl*.8f;p.a2-=r->kl*.6f;float br=sinf(frameno*(who?.045f:.055f)),sy=CLAMP(1+r->ks,.75f,1.28f);int air=b->p.y>1;
  act(c,who,b,&p,dt);if(bare)p.w2=-999;
  if(who&&!ch_alt&&dt>0){int l=99,q,k=boss_next(&l,&q),m=k&&((k>=1&&k<=3)||k==10||k==C3_DIVE)&&boss_sw()!=S_TAIL;static int keep;keep=(m&&l<30)||halo.k>0?16:MAX(keep-1,0);int on=foe==FO_GPT&&keep>0&&(B.st==BS_ATK||B.st==BS_OPEN);ch_aura+=((on?1:0)-ch_aura)*(on?.22f:.12f);if(ch_aura<.02f)ch_aura=0;} // 近接の時だけ、杖の先が白い刃になる
  /* 脚: しゃがんだ分だけ膝を折り、低い方の足が床に着く高さへ腰を下ろす */
  const float A=.214f,Bn=.246f,L=A+Bn;float cd=air?0:MIN(MAX(p.cr,0)/GS,L*.55f),ca=2*acosf(1-cd/L)/D2,th[2],fx[2],h[2],up,gl[2],gf[2],gw=walk(c,who,b,dt,gl,gf);
  for(int i=0;i<2;i++){th[i]=(i?p.l2:p.l1)*.92f+ca*.5f;fx[i]=CLAMP(ca+b->flex[i],0,115);th[i]+=(gl[i]+ca*.5f-th[i])*gw;fx[i]+=(gf[i]+ca-fx[i])*gw;h[i]=A*cosf(th[i]*D2)+Bn*cosf((th[i]-fx[i])*D2);}up=air?0:MAX(L-MAX(h[0],h[1]),0);float drop=up+(p.cr/GS-cd)+(.5f+br*.5f)*.004f;
  const float btw=b->tw+c->tw,bhip=b->hip+c->hip;M3 root=rz(b->bank),*R=c->R;if(fabsf(p.turn)>.5f)root=mul(rx(p.turn),root);
  #define BI(i,k) c->id[i][k]
  int hp=BI(B_HIPS,0),sn=BI(B_SPINE,0),ch=BI(B_CHEST,0),nk=BI(B_NECK,0),hd=BI(B_HEAD,0);
  for(int i=0;i<c->nb;i++)R[i]=ID;
  R[hp]=mul(root,mul(ry(bhip),rx(p.lean*.28f)));R[sn]=mul(root,mul(ry(btw*.5f+bhip*.3f),rx(p.lean*.62f)));R[ch]=mul(root,mul(ry(btw),rx(p.lean+br*.8f)));
  R[nk]=mul(root,mul(ry(b->tw*.6f+b->look*.4f),rx(p.lean*.7f+p.head*.5f)));R[hd]=mul(root,mul(ry(b->tw*.3f+b->look),mul(rz(-b->bank*.6f),rx(p.lean*.42f+p.head-br*.6f))));
  v3 O=c->b[hp].pos;O.y-=drop;O.z+=p.x/GS;if(fabsf(p.turn)>.5f){v3 cen={0,.60f,0};O=add_(cen,app(rx(p.turn),sub_(O,cen)));}
  v3 rgp={0},rwd={0,0,1};M3 rpl=ID;M3 lg[2][3];{float y=1e9f;for(int k=0;k<2;k++){float ab=(k?1:-1)*(3.f+ca*.12f+(air?5:0)),w=air?1:CLAMP((MAX(h[0],h[1])-h[k])/.05f,0,1),ft=-(th[k]-fx[k])*w*.8f+(air?22:0);M3 pel=mul(mul(root,ry(bhip*.5f+c->gdir*gw)),rz(ab));y=MIN(y,leg(c,pel,O,k,th[k],fx[k],ft,lg[k]));}
    if(!ch_alt)ch_lift[who]=air?0:y;if(!air&&fabsf(p.turn)<.5f)O.y-=y;} // 低い方の足裏を、必ず床に着ける
  c->G[hp]=O;for(int i=0;i<c->nb;i++){Bone*q=&c->b[i];if(q->par<0||q->kind)continue;
    int k=strlen(q->name)>2&&q->name[strlen(q->name)-1]=='L',done=0;c->G[i]=fk(c,i);
    for(int j=0;j<5;j++)done|=i==BI(j,0);if(done)continue;R[i]=R[q->par];
    if(i==BI(B_TH,k)||i==BI(B_SH,k)||i==BI(B_FO,k))R[i]=lg[k][i==BI(B_TH,k)?0:i==BI(B_SH,k)?1:2];
    else if(i==BI(B_UA,k)){ /* 腕: 右 (k=0) が得物。振りの面を roll だけ倒すと、同じ動きが横薙ぎや斜め斬りになる */
      float a=(k?p.a2:p.a1),f=(k?p.f2:p.f1),wp=(k?p.w2:p.w1),sd=k?1:-1;M3 pl=mul(mul(root,ry(b->tw+c->tw*.45f+(k?-16:9))),rz(k?-5-b->bank*.3f+(b->dual?b->roll*b->wl:0):-b->roll+(fabsf(b->roll)<20?6:0)));
      #define ARM(q_) app(pl,(v3){0,-cosf((q_)*D2),sinf((q_)*D2)})
      v3 lft=app(R[ch],(v3){1,0,0}),upv=app(R[ch],(v3){0,1,0}),u=ARM(a),g=ARM(f);float e=dot3(u,upv);u=nrm(add_(u,mulf(lft,sd*(.14f+.46f*e*e))),u);e=dot3(g,upv);g=nrm(add_(g,mulf(lft,sd*(.04f+.34f*e*e))),g); // 頭と裾に当たらないよう外へ開く
      if(k&&who&&!ch_alt&&foe==FO_GPT&&claw.k>0){V3 z=halo_dir(claw.yaw,claw.el);float s_=sinf(b->vyaw+b->spin),q_=cosf(b->vyaw+b->spin),m_=MIN(claw.k*2,1);v3 d_={-q_*z.x+s_*z.z,z.y,s_*z.x+q_*z.z};u=nrm(add_(mulf(u,1-m_*.85f),mulf(d_,m_)),u);g=nrm(add_(mulf(g,1-m_),mulf(d_,m_+.01f)),g);} // 竜の腕の向きへ、左腕を伸ばす
      int ua=i,la=BI(B_LA,k),ha=BI(B_HA,k);R[ua]=mul(arc(app(R[ch],c->b[ua].y),u,PI),R[ch]);c->G[la]=fk(c,la);R[la]=mul(arc(app(R[ua],c->b[la].y),g,PI),R[ua]);c->G[ha]=fk(c,ha);
      int on=wp>-900;if(!on)wp=f-90;v3 wd=app(pl,(v3){0,sinf(wp*D2),cosf(wp*D2)}),wy=app(pl,(v3){0,cosf(wp*D2),-sinf(wp*D2)}),wx=cross_(wy,wd);int bk=ml==1&&k&&!b->dual,tb=!who&&k;
      if(on&&!k){wd=nrm(add_(wd,mulf(lft,-.10f)),wd);wx=nrm(cross_(wy,wd),wx);wy=cross_(wd,wx);} // 刃が顔の前を横切らないよう、わずかに外へ
      if(!k&&who&&!ch_alt&&foe==FO_GPT&&halo.k>0){V3 z=halo_dir(halo.yaw,halo.el);float s_=sinf(b->vyaw+b->spin),q_=cosf(b->vyaw+b->spin);wd=nrm(add_(mulf(wd,1-MIN(halo.k*3,1)),mulf((v3){-q_*z.x+s_*z.z,z.y,s_*z.x+q_*z.z},MIN(halo.k*3,1)+.01f)),wd);wx=nrm(cross_((v3){0,1,0},wd),wx);wy=cross_(wd,wx);} // 伸びた光の刃の向きに、杖を合わせる
      M3 GR=frame3(wx,wy,wd);v3 grip=tb?mulf(wx,-1):bk?wy:wd,fg=nrm(sub_(g,mulf(grip,dot3(g,grip))),mulf(wy,-1)); /* 握りの軸と指の向き */
      M3 want=frame3(cross_(mulf(fg,-1),grip),mulf(fg,-1),grip);{M3 lo=R[la],d;for(int x=0;x<3;x++)for(int y=0;y<3;y++)d.m[x*3+y]=want.m[x*3]*lo.m[y*3]+want.m[x*3+1]*lo.m[y*3+1]+want.m[x*3+2]*lo.m[y*3+2]; // 手首は折れすぎない所で止める
        float tr=CLAMP((d.m[0]+d.m[4]+d.m[8]-1)*.5f,-1,1),an=acosf(tr);v3 ax={d.m[7]-d.m[5],d.m[2]-d.m[6],d.m[3]-d.m[1]};if(an>1.25f&&len_(ax)>1e-3f)want=mul(axis(nrm(ax,wd),1.25f),lo);}
      R[ha]=want;v3 gp={sd*.266f,.470f,.029f};gp=add_(c->G[ha],app(want,sub_(gp,c->b[ha].pos)));
      int gk=ml==1?(k?(b->dual?1:2):0):k;if(!bare||!k){M3 g=GR;if(!who&&!k)for(int x=0;x<9;x++)g.m[x]/=you_sz;if(!who){if(k)gear(c,sv.shield?3:1,gp,g,on);else gear(c,sv.weap?0:2,gp,g,on);}else gear(c,gk,gp,g,on&&!(duo&&axe.on));} /* 得物だけは元の長さ */if(ml==1&&k)gear(c,b->dual?2:1,gp,GR,0);
      if(!k){rgp=gp;rwd=wd;rpl=pl;if(ml==1+FO_GPT){float u=ch_alt?1:ch_aura;M3 g=GR;for(int x=0;x<3;x++)g.m[x*3+2]*=u,g.m[x*3]*=.4f+.6f*u,g.m[x*3+1]*=.4f+.6f*u;gear(c,1,add_(gp,mulf(wd,.77f)),g,u>.02f);}}
      v3 hw=out3(who,b,gp,sy);if(k)b->hand2=hw;else b->hand=hw;if(!k||b->dual){v3 e2=out3(who,b,add_(gp,mulf(wd,who?tiplen(c,ch_alt):.83f/you_sz)),sy);if(k)b->tip2=e2;else b->tip=e2;}
    }else if(i==BI(B_LA,k)||i==BI(B_HA,k)){ /* 上で決めた */
      M3 keep;(void)keep;}
    for(int j=0;j<5;j++)if(i==c->fin[k][j])R[i]=mul(R[BI(B_HA,k)],j==4?mul(ry(k?-28:28),rz(k?-26:26)):rz((k?-1:1)*(92+j*3)));}
  if(duo&&!axe.on){two_hand(c,rgp,rwd,rpl);b->hand2=out3(who,b,add_(rgp,mulf(rwd,-.24f)),sy);}
  if(c->wing[0]>=0)for(int i=0;i<4;i++){int w=c->wing[i],l=i&1;float fl=b->fly>1||b->p.y>8,a=fl?sinf(frameno*.22f-(i/2)*.7f)*24+16:sinf(frameno*.05f)*3;c->G[w]=fk(c,w);R[w]=mul(R[c->b[w].par],mul(rz(l?a*.7f:-a*.7f),ry(l?-a*.5f:a*.5f)));} // 飛んでいる間は、翼を羽ばたかせる
  float s=sinf(b->vyaw+b->spin),q=cosf(b->vyaw+b->spin);const M3 Rw={{-q,0,s,0,1,0,-s,0,-q}};const v3 og={b->p.x/SZ(who),b->p.y/SZ(who),-b->p.z/SZ(who)};swing(c,ml,Rw,og,dt);bones(c);
  if(!who){
    if(worn){for(int i=0;i<W_.nb;i++){if(W_.b[i].kind)continue;int j=wmap[i];if(j>=0){W_.R[i]=R[j];W_.G[i]=c->G[j];}else if(W_.b[i].par>=0){W_.R[i]=W_.R[W_.b[i].par];W_.G[i]=fk(&W_,i);}else{W_.R[i]=ID;W_.G[i]=W_.b[i].pos;}}swing(&W_,worn,Rw,og,dt);bones(&W_);}
    v3 hc={0,1.205f,-.028f};M3 up={{1,0,0,0,0,1,0,-1,0}};if(sv.hat)gear(c,3+sv.hat,add_(c->G[hd],app(R[hd],sub_(hc,c->b[hd].pos))),mul(R[hd],mul(rx(sv.hat==1?-3:0),up)),1);
    if(sv.hat){int r0=-1;for(int i=0;i<c->nb;i++)if(!strncmp(c->b[i].name,"hairAhoge",9)){if(r0<0)r0=i;float*m=c->sk[i];memset(m,0,64);v3 t=c->G[r0];m[12]=t.x;m[13]=t.y;m[14]=t.z;m[15]=1;}}} // かぶっている間は、アホ毛を根元へ畳む
  if(who&&!ch_alt&&foe==FO_GPT&&tail_on>.01f)big_tail(c,b);
  if(!ch_alt)face(c,who,dt);
}
/* ---- 表情 ---- */
static void face(Chara*c,int who,float dt){
  enum{E_BLINK,E_HAPPY,E_OPEN,E_SMILE,E_O,E_BROW,E_BLUSH};float g[7]={0};if(dt>0)c->blink-=dt;if(c->blink<-.16f)c->blink=rr(1.6f,4.6f);if(c->blink<0)g[E_BLINK]=1-fabsf(c->blink+.08f)/.08f;
  if(!who){if(gstate==G_TITLE||B.st==BS_END){g[E_HAPPY]=B.st==BS_END;g[E_OPEN]=.5f;}
    else switch(P.st){case PS_HURT:case PS_CAUGHT:g[E_BLINK]=1;g[E_O]=.8f;g[E_BROW]=1;break;case PS_BREAK:g[E_BLINK]=.35f;g[E_O]=.7f;g[E_BROW]=1;break;case PS_DEAD:g[E_BLINK]=1;break;case PS_ATK:case PS_KILL:case PS_THROW:case PS_SPOUT:g[E_BROW]=1;g[E_OPEN]=.9f;break;case PS_HEAL:g[E_BLINK]=P.t>10;g[E_O]=.6f;break;default:g[E_BROW]=P.guard||P.pt<20;g[E_OPEN]=P.pt<13?.8f:0;}}
  else switch(B.st){case BS_BREAK:g[E_BLINK]=.4f;g[E_O]=1;g[E_BROW]=1;break;case BS_KILLED:g[E_BLINK]=1;g[E_O]=1;break;case BS_ATK:g[E_BROW]=1;g[E_OPEN]=B.ht>12?0:.5f;if(roar_t>0){g[E_OPEN]=1;g[E_O]=1;}break;case BS_OPEN:g[E_BROW]=B.r.fl>.2f;g[E_O]=.5f;g[E_BLINK]=MAX(g[E_BLINK],B.r.fl);break;case BS_INTRO:case BS_END:g[E_SMILE]=1;break;default:break;}
  if(BLANK(who)&&blank_tex[0]){float b=B.st==BS_KILLED;memset(g,0,sizeof g);g[E_BLINK]=b;}int bare=BLANK(who)&&blank_tex[0]&&c->ex[E_BLINK]<.5f&&!g[E_BLINK]; // 白目はまばたきしない。口は絵の方で開ける
  int ch=0;for(int k=0;k<7;k++){c->ex[k]+=(g[k]-c->ex[k])*(k==E_BLINK?.7f:.35f);float v=roundf(c->ex[k]*24)/24;ch|=v!=c->mw[k];c->mw[k]=v;}if(!ch&&bare==c->bare_)return;c->bare_=bare;
  glBindBuffer(GL_ARRAY_BUFFER,c->vbo);static float t[9000*3];
  for(int f=0;f<c->nf;f++){Face*q=&c->f[f];if(q->n>9000)continue;for(int i=0;i<q->n;i++){s16 o[3];memcpy(o,&c->v[q->at+i],6);for(int d=0;d<3;d++)t[i*3+d]=o[d];}for(int k=0;k<7;k++)if(c->mw[k]>0)for(int i=0;i<q->m[k].n;i++)for(int d=0;d<3;d++)t[q->m[k].i[i]*3+d]+=q->m[k].d[i*3+d]*c->mw[k];
    if(bare&&c->v[q->at].b[6]==6)for(int i=0;i<q->n;i++)t[i*3+2]-=1000; // 元のまつげ (6番の材質) は、絵のまつげと重なるので頭の中へ隠す
    for(int i=0;i<q->n;i++){s16 o[3];for(int d=0;d<3;d++)o[d]=(s16)t[i*3+d];memcpy(&q->w[i],o,6);}glBufferSubData(GL_ARRAY_BUFFER,28L*q->at,28L*q->n,q->w);}
}
static void draw_(Chara*c,const View*vw,int who,const Body*b,int mode,u32 tint,float ta){
  const GLuint vao=vw?vw->vao:c->vao;const Range*rs=vw?vw->r:c->r;const int outl=vw?vw->outl:c->outl;const Rig*r=who?&B.r:&P.r;float sy=CLAMP(1+r->ks,.75f,1.28f),sx=1/sqrtf(sy),yaw=b->vyaw+b->spin,s=sinf(yaw),q=cosf(yaw),my=mode==CM_REFL?-1:1;
  float A[9]={-q*sx,0,s*sx,0,sy*my,0,s*sx,0,q*sx},V[9]={cam.c,0,-cam.s,0,1,0,cam.s,0,cam.c},M[16]={0};for(int i=0;i<3;i++)for(int j=0;j<3;j++)M[j*4+i]=(V[i*3]*A[j]+V[i*3+1]*A[3+j]+V[i*3+2]*A[6+j])*SZ(who);
  float dx=b->p.x-cam.x,dz=b->p.z-cam.z;M[12]=dx*cam.c-dz*cam.s;M[13]=b->p.y*my-cam.y;M[14]=dx*cam.s+dz*cam.c;M[15]=1;
  glUseProgram(prog);glBindVertexArray(vao);glUniform4fv(uB[0],64,c->mb[0]);glUniform4fv(uSh,64,c->ms[0]);glUniform1f(uB[1],1);glUniformMatrix4fv(uM,1,0,M);glUniform2f(uPit,cam.ps,cam.pc);glUniform4f(uQ,cam.f/(W/2),cam.f/(H/2),(H/2-cam.hor)/(H/2),0);
  glBindBuffer(GL_UNIFORM_BUFFER,ubo);glBufferData(GL_UNIFORM_BUFFER,128*64,NULL,GL_DYNAMIC_DRAW);glBufferSubData(GL_UNIFORM_BUFFER,0,sizeof c->sk,c->sk);
  #define RGB(h) ((h)>>16&255)/255.f,((h)>>8&255)/255.f,((h)&255)/255.f
  static const float tn[6][3]={{1.02f,.95f,.92f},{.80f,.86f,1.04f},{1.02f,1,.98f},{.95f,.95f,1.06f},{1.f,.92f,.96f},{1.f,1.f,1.03f}},rm[6][3]={{.85f,.45f,.20f},{.35f,.50f,.95f},{.75f,.62f,.38f},{.55f,.58f,1.f},{.95f,.30f,.34f},{.80f,.80f,1.f}};int ph=foe==FO_GEMINI?3:foe==FO_GROK?4:foe==FO_GPT?5:B.phase; // 4つ目は星空、5つ目は城、6つ目は聖堂の光
  glUniform3fv(uT,1,tn[ph]);glUniform3f(uRim,rm[ph][0]*.55f,rm[ph][1]*.55f,rm[ph][2]*.55f);glUniform4f(uF,RGB(tint),ta);glUniform2f(uL,0,0);glUniform4f(uI,0,0,0,0);
  glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(1);glDisable(GL_CULL_FACE);
  if(mode==CM_GHOST){glUniform4f(uI,RGB(tint),ta);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glDrawElements(GL_TRIANGLES,vw?outl:c->gn,GL_UNSIGNED_INT,(void*)(size_t)(vw?0:c->gat*4L));glDisable(GL_BLEND);glDisable(GL_CULL_FACE);return;}
  if(part_){const void*at=(void*)(size_t)(c->arm_at*4L);const int axe_n=c->arm_n;glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,white);glUniform3f(uG,0,0,0);glEnable(GL_CULL_FACE);
    if(part_==4){glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(0);glCullFace(GL_FRONT);static const float w[3]={46,26,12},a[3]={.16f,.28f,.60f};for(int i=0;i<3;i++){glUniform2f(uL,w[i]*(1+.12f*sinf(frameno*.6f+i)),0);glUniform4f(uI,1.f,.30f+.10f*i,.04f+.04f*i,a[i]*ta);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);}
      glCullFace(GL_BACK);glUniform2f(uL,0,0);glUniform4f(uI,1.f,.66f,.26f,.80f*ta);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);glDepthMask(1);glDisable(GL_BLEND);} // 橙の剣: 滲む縁と、明るい芯
    else if(part_==3){glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glDepthMask(0);glUniform4f(uI,.80f,.10f,.48f,ta);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);glDepthMask(1);glDisable(GL_BLEND);}
    else if(part_==1){glCullFace(GL_BACK);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);glCullFace(GL_FRONT);glUniform2f(uL,1,.55f*(W/2)/cam.f/rw*2);glUniform4f(uI,c->line[0],c->line[1],c->line[2],1);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);}
    else{glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);glCullFace(GL_FRONT);glDepthMask(0);static const float w[4]={58,36,20,9},a[4]={.13f,.24f,.42f,.95f};for(int i=0;i<4;i++){glUniform2f(uL,w[i]*(1+.10f*sinf(frameno*.5f+i)),0);glUniform4f(uI,.44f+.12f*i,.10f,.57f-.05f*i,a[i]*ta);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);} // 外へ滲む紅紫の縁を先に、黒い塊を上から
      glUniform2f(uL,0,0);glDepthMask(1);glDepthFunc(GL_LESS);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDisable(GL_CULL_FACE);glUniform4f(uI,.040f,.010f,.065f,.94f*ta);glDrawElements(GL_TRIANGLES,axe_n,GL_UNSIGNED_INT,at);glDepthFunc(GL_LEQUAL);glDisable(GL_BLEND);}
    glDisable(GL_CULL_FACE);return;}
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,c->iris);glActiveTexture(GL_TEXTURE0);
  GLuint fc=BLANK(who)?blank_tex[roar_t>0]:0;
  for(int i=0;i<c->nr;i++){const Range*g=&rs[i];if(!g->n)continue;int e=g->tex==c->eye;glUniform3f(uG,0,0,e);glBindTexture(GL_TEXTURE_2D,g->tex<0?white:e&&fc?fc:c->tex[g->tex]);glDrawElements(GL_TRIANGLES,g->n,GL_UNSIGNED_INT,(void*)(size_t)(g->at*4L));}
  if(mode==CM_REFL)return;
  glUniform2f(uL,1,.55f*(W/2)/cam.f/rw*2);glUniform4f(uI,c->line[0],c->line[1],c->line[2],1);if(ta>.01f)glUniform4f(uI,c->line[0]+((tint>>16&255)/255.f-c->line[0])*ta,c->line[1]+((tint>>8&255)/255.f-c->line[1])*ta,c->line[2]+((tint&255)/255.f-c->line[2])*ta,1);
  glEnable(GL_CULL_FACE);glCullFace(GL_FRONT);glDrawElements(GL_TRIANGLES,outl,GL_UNSIGNED_INT,0);glDisable(GL_CULL_FACE);
}
void ch_draw(int who,const Body*b,int mode,u32 tint,float ta){if(who){draw_(CH(who),0,who,b,mode,tint,ta);return;}draw_(&C_[0],&bv,0,b,mode,tint,ta);if(worn)draw_(&W_,&wv,0,b,mode,tint,ta);}
/* 振っている方の剣だけを、光にして描く */
void ch_sword(const Body*b,float k){Chara*c=CH(1);if(b->dual){if(b->wl<.5f)memset(c->sk[c->nb+1],0,64);if(b->wr>.5f)memset(c->sk[c->nb],0,64);}part_=4;ch_draw(1,b,CM_MAIN,0xffffff,k);part_=0;}
/* 斧だけを描く。骨の行列を一時的に斧のものだけにする */
void ch_axe(const Body*b,int fly,float k,int dark){
  Chara*c=&C_[1+FO_GROK];if(!c->nb||foe!=FO_GROK)return;static float keep[128][16];memcpy(keep,c->sk,sizeof keep);float g[16];memcpy(g,c->sk[c->nb],64);
  if(fly){memset(g,0,sizeof g);g[1]=1;g[4]=-1;g[10]=1;g[14]=-.42f*k;g[15]=1;}
  memset(c->sk,0,sizeof c->sk);float*m=c->sk[c->nb];for(int i=0;i<12;i++)m[i]=g[i]*(i%4<3?k:1);for(int i=12;i<16;i++)m[i]=g[i];
  if(dark){static const float z[3]={1.30f,1.17f,1.07f},al[3]={.07f,.12f,.30f};float s0[16];memcpy(s0,m,64);for(int q=0;q<3;q++){float s=z[q]+.02f*sinf(frameno*.4f+q);for(int i=0;i<12;i++)m[i]=s0[i]*(i%4<3?s:1);for(int i=0;i<3;i++)m[12+i]=s0[12+i]+s0[8+i]*.86f*(1-s);part_=3;ch_draw(1,b,CM_MAIN,0xffffff,al[q]*dark/256.f);}memcpy(m,s0,64);} // 刃のまわりの光は、刃の中心から広げた影絵
  part_=1+(dark!=0);ch_draw(1,b,CM_MAIN,0xffffff,dark?dark/256.f:0);part_=0;memcpy(c->sk,keep,sizeof keep);}
