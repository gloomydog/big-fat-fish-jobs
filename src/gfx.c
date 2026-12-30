// ソフトウェアレンダラ: 論理480x270を等倍の画素で描く。輪郭はぼかさず、陰影は3階調 (ドット絵)。
#include "game.h"
#include "font.h"
static u32 fbmem[FW*FH];
Surf scr={fbmem,FW,FH,0,0},*T=&scr;
int ga=256,shade=0;
#define GLW 240
#define GLH 135
static u16 gb[GLH][GLW*4];      /* 光彩の加算バッファ (1/4解像度) */
u32 mix(u32 a,u32 b,int t){
  u32 rb=((a&0xff00ff)*(u32)(256-t)+(b&0xff00ff)*(u32)t)>>8,g=((a&0xff00)*(u32)(256-t)+(b&0xff00)*(u32)t)>>8;
  return 0xff000000|(rb&0xff00ff)|(g&0xff00);
}
static inline void put(u32*d,u32 c,int a){ // a:0..256 乗算済みα合成
  if(a>=256){*d=c|0xff000000;return;}
  u32 s=*d,ia=(u32)(256-a);
  u32 rb=((c&0xff00ff)*(u32)a+(s&0xff00ff)*ia)>>8,g=((c&0xff00)*(u32)a+(s&0xff00)*ia)>>8,al=((u32)a*255+(s>>24)*ia)>>8;
  *d=(al<<24)|(rb&0xff00ff)|(g&0xff00);
}
const u8 bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
static inline u32 lit(u32 c,float l){ // 3階調: 影は青紫、光は暖色へ寄せる
  return l>.5f?mix(c,0xfff0d0,52):l<-.32f?mix(c,0x180c34,96):c;
}
void rectf(float x,float y,float w,float h,u32 c){
  int x0=(int)floorf(x+.5f)-T->ox,y0=(int)floorf(y+.5f)-T->oy,x1=x0+MAX((int)(w+.5f),1),y1=y0+MAX((int)(h+.5f),1);
  x0=MAX(x0,0);y0=MAX(y0,0);x1=MIN(x1,T->w);y1=MIN(y1,T->h);
  for(int j=y0;j<y1;j++){u32*p=T->p+j*T->w;for(int i=x0;i<x1;i++)put(p+i,c,ga);}
}
void recta(float x,float y,float w,float h,u32 c,int a){int o=ga;ga=CLAMP(a,0,256);rectf(x,y,w,h,c);ga=o;}
void frame(float x,float y,float w,float h,u32 c){x=floorf(x+.5f);y=floorf(y+.5f);w=floorf(w+.5f);h=floorf(h+.5f);rectf(x,y,w,1,c);rectf(x,y+h-1,w,1,c);rectf(x,y+1,1,h-2,c);rectf(x+w-1,y+1,1,h-2,c);}
void px(float x,float y,u32 c){rectf(floorf(x),floorf(y),1,1,c);}
void ell(float cx,float cy,float rx,float ry,u32 c){
  if(rx<=0||ry<=0)return;
  if(rx<.8f&&ry<.8f){px(cx,cy,c);return;}
  cx-=T->ox;cy-=T->oy;rx=MAX(rx,.6f);ry=MAX(ry,.6f);
  int x0=(int)floorf(cx-rx),x1=(int)ceilf(cx+rx),y0=(int)floorf(cy-ry),y1=(int)ceilf(cy+ry);
  x0=MAX(x0,0);y0=MAX(y0,0);x1=MIN(x1,T->w-1);y1=MIN(y1,T->h-1);
  for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
    float nx=(i+.5f-cx)/rx,ny=(j+.5f-cy)/ry,q=nx*nx+ny*ny;if(q>1)continue;
    put(T->p+j*T->w+i,shade&&rx>1.4f?lit(c,(-nx*.5f-ny*.86f)*1.05f):c,ga);
  }
}
void limb(float x0,float y0,float r0,float x1,float y1,float r1,u32 c){
  x0-=T->ox;y0-=T->oy;x1-=T->ox;y1-=T->oy;r0=MAX(r0,.55f);r1=MAX(r1,.55f);float R=MAX(r0,r1);
  int ax=(int)floorf(MIN(x0,x1)-R-1),bx=(int)ceilf(MAX(x0,x1)+R+1),ay=(int)floorf(MIN(y0,y1)-R-1),by=(int)ceilf(MAX(y0,y1)+R+1);
  ax=MAX(ax,0);ay=MAX(ay,0);bx=MIN(bx,T->w-1);by=MIN(by,T->h-1);
  float dx=x1-x0,dy=y1-y0,L=dx*dx+dy*dy,iL=L>.01f?1/L:0;
  for(int j=ay;j<=by;j++){u32*p=T->p+j*T->w;float py=j+.5f-y0;
    for(int i=ax;i<=bx;i++){float qx=i+.5f-x0,t=(qx*dx+py*dy)*iL;t=CLAMP(t,0,1);float ex=qx-dx*t,ey=py-dy*t,r=r0+(r1-r0)*t,d2=ex*ex+ey*ey;
      if(d2>r*r)continue;
      put(p+i,shade&&r>1.2f?lit(c,(-ex*.5f-ey*.86f)/r*1.05f):c,ga);}}
}
void line(float x0,float y0,float x1,float y1,float th,u32 c){int o=shade;shade=0;limb(x0,y0,th/2,x1,y1,th/2,c);shade=o;}
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,u32 c){
  float X[4]={x0-T->ox,x1-T->ox,x2-T->ox,x3-T->ox},Y[4]={y0-T->oy,y1-T->oy,y2-T->oy,y3-T->oy},A=0;
  float lx=1e9f,ly=1e9f,hx=-1e9f,hy=-1e9f;for(int i=0;i<4;i++){int j=(i+1)&3;A+=X[i]*Y[j]-X[j]*Y[i];lx=MIN(lx,X[i]);hx=MAX(hx,X[i]);ly=MIN(ly,Y[i]);hy=MAX(hy,Y[i]);}
  float s=A<0?-1:1,nx[4],ny[4],k[4];int n=0;
  for(int i=0;i<4;i++){int j=(i+1)&3;float ex=X[j]-X[i],ey=Y[j]-Y[i],l=sqrtf(ex*ex+ey*ey);if(l<.01f)continue;nx[n]=s*ey/l;ny[n]=-s*ex/l;k[n]=nx[n]*X[i]+ny[n]*Y[i];n++;}
  int ax=(int)floorf(lx-1),bx=(int)ceilf(hx+1),ay=(int)floorf(ly-1),by=(int)ceilf(hy+1);
  ax=MAX(ax,0);ay=MAX(ay,0);bx=MIN(bx,T->w-1);by=MIN(by,T->h-1);float ih=1/(hy-ly+.01f);
  for(int j=ay;j<=by;j++)for(int i=ax;i<=bx;i++){
    float d=-1e9f;int e=0;for(int q=0;q<n;q++){float v=nx[q]*(i+.5f)+ny[q]*(j+.5f)-k[q];if(v>d){d=v;e=q;}}
    if(d>.02f)continue;
    u32 q=c;if(shade&&hy-ly>4){float l=.2f-.4f*(j-ly)*ih;if(d>-1.1f)l+=(-nx[e]*.5f-ny[e]*.86f)*.75f;q=lit(c,l);}
    put(T->p+j*T->w+i,q,ga);
  }
}
void tri(float x0,float y0,float x1,float y1,float x2,float y2,u32 c){quad(x0,y0,x1,y1,x2,y2,x2,y2,c);}
static inline void addp(int x,int y,u32 c,int a){
  if((unsigned)x>=FW||(unsigned)y>=FH)return;
  u32 d=fbmem[y*FW+x];int r=(int)((d>>16)&255)+((int)((c>>16)&255)*a>>8),g=(int)((d>>8)&255)+((int)((c>>8)&255)*a>>8),b=(int)(d&255)+((int)(c&255)*a>>8);
  fbmem[y*FW+x]=(d&0xff000000)|((u32)MIN(r,255)<<16)|((u32)MIN(g,255)<<8)|(u32)MIN(b,255);
}
void dot(float x,float y,float r,u32 c,int a){
  if(r<1.3f){addp((int)floorf(x),(int)floorf(y),c,a);return;}
  for(int j=(int)floorf(y-r);j<=y+r;j++)for(int i=(int)floorf(x-r);i<=x+r;i++){float d=((i+.5f-x)*(i+.5f-x)+(j+.5f-y)*(j+.5f-y))/(r*r);if(d<1)addp(i,j,c,d<.35f?a:a*2/5);}
}
void spark(float x0,float y0,float x1,float y1,u32 c,int a){
  float dx=x1-x0,dy=y1-y0;int n=(int)MAX(fabsf(dx),fabsf(dy))+1;for(int i=0;i<=n;i++){float k=(float)i/n;addp((int)floorf(x0+dx*k),(int)floorf(y0+dy*k),c,k<.4f?a:k<.75f?a*3/5:a/4);}
}
void glow(float x,float y,float r,u32 c,int a){
  x*=.5f;y*=.5f;r*=.5f;if(r<.5f)return;
  int x0=MAX((int)(x-r),0),x1=MIN((int)(x+r)+1,GLW-1),y0=MAX((int)(y-r),0),y1=MIN((int)(y+r)+1,GLH-1);float ir=1/(r*r);int R=(int)((c>>16)&255),G=(int)((c>>8)&255),B=(int)(c&255);
  for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){float d=1-((i-x)*(i-x)+(j-y)*(j-y))*ir;if(d<=0)continue;int k=(int)(d*d*a);u16*p=&gb[j][i*4];p[0]=(u16)MIN(p[0]+(B*k>>8),2000);p[1]=(u16)MIN(p[1]+(G*k>>8),2000);p[2]=(u16)MIN(p[2]+(R*k>>8),2000);}
}
void ring(float cx,float cy,float r,float th,u32 c,int a){
  float r1=r+MAX(th*.6f,1);int y0=MAX((int)(cy-r1),0),y1=MIN((int)(cy+r1),FH-1);
  for(int y=y0;y<=y1;y++){float dy=y+.5f-cy,o=r1*r1-dy*dy;if(o<0)continue;o=sqrtf(o);float in=r*r-dy*dy;in=in>0?sqrtf(in):0;
    for(int s=-1;s<=1;s+=2)for(float q=in;q<o;q++)if(s>0||q>0)addp((int)floorf(cx+s*q),y,c,a);}
}
/* ---- 文字 ---- */
static int utf(const char**s){
  const u8*p=(const u8*)*s;int c=*p++;
  if(c>=0xe0){c=(c&15)<<12;if(*p){c|=(*p++&63)<<6;if(*p)c|=*p++&63;}}
  else if(c>=0xc0){c=(c&31)<<6;if(*p)c|=*p++&63;}
  *s=(const char*)p;return c;
}
static int gidx(int c){int l=0,h=FONT_N-1;while(l<=h){int m=(l+h)/2;if(font_cp[m]==c)return m;if(font_cp[m]<c)l=m+1;else h=m-1;}return -1;}
static const unsigned short*glyph(int c){int g=c==' '?-1:gidx(c);return g<0?0:font_bits[g];}
static int adv(int u){return u<128?6:12;}
float text(float x,float y,const char*s,u32 c){
  s=tr(s);int X=(int)floorf(x+.5f),Y=(int)floorf(y+.5f),x0=X;
  while(*s){
    int u=utf(&s);if(u=='\n'){X=x0;Y+=15;continue;}
    const unsigned short*g=glyph(u);
    if(g)for(int j=0;j<GH;j++){int yy=Y+j,b=g[j];if((unsigned)yy>=(unsigned)T->h)continue;for(int i=0;b;i++,b>>=1)if((b&1)&&(unsigned)(X+i)<(unsigned)T->w)put(T->p+yy*T->w+X+i,c,ga);}
    X+=adv(u);
  }
  return (float)X;
}
float texts(float x,float y,const char*s,u32 c){text(x+1,y,s,0x0a0612);text(x,y+1,s,0x0a0612);text(x-1,y,s,0x0a0612);text(x,y-1,s,0x0a0612);return text(x,y,s,c);}
float textw(const char*s){s=tr(s);int w=0,m=0;while(*s){int u=utf(&s);if(u=='\n'){m=MAX(m,w);w=0;}else w+=adv(u);}return (float)MAX(m,w);}
void textc(float x,float y,const char*s,u32 c){texts(floorf(x-textw(s)/2),y,s,c);}
void textbig(float cx,float y,const char*s,float k,u32 c,int a){ // 整数倍の拡大文字
  s=tr(s);int z=k>1.3f?2:1,X=(int)(cx-textw(s)*z/2),Y=(int)y,o=ga;ga=CLAMP(a,0,256);
  while(*s){int u=utf(&s);const unsigned short*g=glyph(u);
    if(g)for(int q=0;q<2;q++)for(int j=0;j<GH;j++){int b=g[j];for(int i=0;b;i++,b>>=1)if(b&1)rectf((float)(X+i*z+(q?0:1)),(float)(Y+j*z+(q?0:1)),(float)z,(float)z,q?(j<GH/2?mix(c,0xffffff,70):c):0x0a0612);}
    X+=adv(u)*z;}
  ga=o;
}
