// 背景: 段階ごとに一度だけ描いて置いておき、奥行きごとに違う速さで流す。床は画面を映して揺らす。
#include "game.h"
#define FARW 560
#define MIDW 640
static u32 farb[H*FARW],midb[H*MIDW];static int cur=-1;static u32 sd;
static float r1(void){sd=sd*1664525u+1013904223u;return (sd>>8&0xffff)/65536.f;}
static u32 grad(const u32*c,int n,float t,int x,int y){t=CLAMP(t,0,.9999f)*(n-1);int i=(int)t;float f=(t-i)*8+(bayer[y&3][x&3]-7.5f)/16;return mix(c[i],c[i+1],CLAMP((int)(f+.5f),0,8)*32);}
static u32 sky(int ph,int x,int y){
  static const u32 a[]={0x2b2350,0x5a3466,0xa8445a,0xf0743c,0xffc06a},b[]={0x070a24,0x0c1640,0x16285e,0x264480,0x3e6aa8},c[]={0x0c1a44,0x16407c,0x3a78a8,0xf09a4a,0xffe09a};
  const int hz=ph==2?166:158;if(y<hz)return grad(ph==0?a:ph==1?b:c,5,(float)y/hz,x,y);
  static const u32 sa[]={0xd86a44,0x6a3458,0x2c2048},sb[]={0x34588e,0x142a5c,0x0a1434},sc[]={0xffc878,0x3a7aa0,0x143a6c};
  u32 o=grad(ph==0?sa:ph==1?sb:sc,3,(y-hz)/50.f,x,y);float gl=sinf(x*.21f+y*1.7f)+sinf(x*.07f-y*2.3f);if(gl>1.45f)o=mix(o,ph==0?0xffd890:ph==1?0xa8d0ff:0xfff0c0,130);return o;}
static void sunp(int ph){
  if(ph==0){for(int k=3;k>0;k--){ga=50;ell(292,150,18+k*9,18+k*9,0xffd080);}ga=256;ell(292,150,19,19,0xffeeb8);}
  if(ph==1){ga=36;ell(150,62,34,34,0x9cc4ff);ell(150,62,26,26,0x9cc4ff);ga=256;ell(150,62,17,17,0xe8f0ff);ell(156,58,3,3,0xc4d2ee);ell(146,68,4,3,0xc4d2ee);}
  if(ph==2){ // 陽の大輪: 太陽そのものが花になる
    const float cx=280,cy=112;ga=40;for(int k=0;k<4;k++)ell(cx,cy,74+k*13,74+k*13,0xffc060);ga=256;
    for(int l=0;l<2;l++)for(int i=0;i<16;i++){float a=(i+l*.5f)*PI/8,R=l?64:78,c=cosf(a),n=sinf(a),w=l?8:9;u32 q=l?0xffa63c:0xe8722a;
      quad(cx+c*26,cy+n*26,cx+c*R*.68f-n*w,cy+n*R*.68f+c*w,cx+c*R,cy+n*R,cx+c*R*.68f+n*w,cy+n*R*.68f-c*w,q);line(cx+c*30,cy+n*30,cx+c*R*.86f,cy+n*R*.86f,1,l?0xffd890:0xb84c1c);}
    ell(cx,cy,31,31,0xc85a20);ell(cx,cy,28,28,0xffd27a);ell(cx-3,cy-4,20,20,0xffeab0);ell(cx-6,cy-7,9,9,0xffffff);}
}
static void shelf(int x,int w,int top,int ph){
  static const u32 bk[]={0x8a3a34,0xb8683a,0x3a5a7c,0x4e6a4a,0xc8a058,0x6a4468,0xd8c8a8,0x2e3e6a};int bot=GY-10;
  rectf(x,top,w,bot-top,0x2a1820);rectf(x,top,2,bot-top,0x5c3828);rectf(x+w-2,top,2,bot-top,0x1c1018);rectf(x-3,top-5,w+6,5,0x6a4230);rectf(x-3,top-5,w+6,1,0xa06a40);rectf(x-2,bot-6,w+4,6,0x4a2c24);
  for(int y=top+20;y<=bot-6;y+=20){rectf(x+2,y,w-4,3,0x5c3828);rectf(x+2,y,w-4,1,0x8a5838);
    for(int q=x+3;q<x+w-5;){int bw=2+(int)(r1()*4),bh=10+(int)(r1()*6);if(r1()<.08f){q+=5;continue;}u32 c=mix(bk[(int)(r1()*8)],ph==1?0x0c1434:0x2a1428,90);if(r1()<.09f){quad(q,y,q+3,y,q+8,y-13,q+5,y-14,c);q+=9;continue;}
      rectf(q,y-bh,bw,bh,c);rectf(q,y-bh,1,bh,mix(c,0xffffff,50));rectf(q,y-bh+2,bw,1,mix(c,0xffd890,130));if(bw>3)rectf(q,y-4,bw,1,mix(c,0xffd890,80));q+=bw+(r1()<.2f);}}
}
static void column(int x,int top,int w,u32 c){
  rectf(x,top,w,GY-10-top,c);for(int k=0;k<w;k++){float t=(float)k/w;rectf(x+k,top,1,GY-10-top,mix(c,t<.35f?0xfff0d8:0x0c0820,t<.35f?(int)((.35f-t)*160):(int)((t-.35f)*230)));}
  for(int k=3;k<w-2;k+=4)recta(x+k,top,1,GY-10-top,0x0c0820,70);
  rectf(x-3,GY-18,w+6,8,mix(c,0x0c0820,40));rectf(x-3,GY-18,w+6,1,mix(c,0xfff0d8,110));rectf(x-1,GY-22,w+2,3,0xb07a3a);
}
void bg_make(int ph){
  if(cur==ph)return;cur=ph;sd=77+(u32)ph*13;Surf F={farb,FARW,H,0,0},M={midb,MIDW,H,0,0},*o=T;int os=shade;shade=0;ga=256;
  T=&F;for(int y=0;y<H;y++)for(int x=0;x<FARW;x++)farb[y*FARW+x]=0xff000000|sky(ph,x,y);
  if(ph==1)for(int i=0;i<130;i++){float x=r1()*FARW,y=r1()*140;px(x,y,i%5?0x8aa4dc:0xffffff);if(i%23==0){px(x-1,y,0x8aa4dc);px(x+1,y,0x8aa4dc);px(x,y-1,0x8aa4dc);px(x,y+1,0x8aa4dc);}}
  for(int i=0;i<(ph==1?7:12);i++){float x=r1()*FARW,y=ph==2?18+r1()*120:70+r1()*70,w=20+r1()*46;ga=ph==2?70:90;u32 c=ph==0?0xff9a68:ph==1?0x2e4a86:0xffd8a0;for(int k=0;k<4;k++)ell(x+r1()*w-w/2,y+k*2,w*(.3f+r1()*.4f),2+r1()*2.5f,c);ga=256;}
  sunp(ph);
  if(ph==2)for(int y=167;y<215;y++)for(int k=0;k<9;k++){float w=6+(y-166)*1.3f;px(280+(r1()-.5f)*2*w,y,0xfff0c0);}
  if(ph<2){ // 壁をくり抜いた大窓
    const u32 wl=ph?0x141a3c:0x3a2434,wd=ph?0x0c1028:0x281826;
    for(int y=0;y<GY-6;y++)for(int x=0;x<FARW;x++){int u=(x+30)%140-70;float ax=fabsf(u+.5f);int top=22,in=0,ed=0;
      if(ax<44&&y<178){float ty=top+44-sqrtf(MAX(44*44-ax*ax,0));if(y>ty)in=1;float t2=top+44-sqrtf(MAX(40*40-ax*ax,0));if(ax>=40||y<t2||y>174)ed=1;}
      u32*p=farb+y*FARW+x;if(in&&!ed){int m=abs(u)<2||(y>64&&(y-64)%38<2);if(y<66){float q=sqrtf(ax*ax+(y-66.f)*(y-66));if(q>22&&q<24)m=1;}if(m)*p=0xff000000|mix(wd,ph?0x5a7ac0:0xffa060,40);continue;}
      if(ed){*p=0xff000000|mix(ph?0x3a4a86:0x8a5638,wd,u>0?90:0);continue;}
      u32 c=mix(wl,wd,y*200/GY);if((y%18)==0||((x+(y/18%2)*17)%34)==0)c=mix(c,wd,130);*p=0xff000000|c;}
    for(int i=0;i<5;i++){float x=100+i*140;ga=ph?16:26;quad(x-40,30,x+40,30,x-60,GY,x-190,GY,ph?0x7aa8ff:0xffa858);ga=256;}
  }
  memset(midb,0,sizeof midb);T=&M;
  if(ph<2){for(int i=0;i<5;i++){int x=i*150-20;shelf(x+30,108,118+(i%2)*14,ph);}
    for(int i=0;i<5;i++)column(i*150-12,0,20,ph?0x3a4678:0x8a6a62);
    for(int i=0;i<5;i++){int x=i*150+73;line(x,0,x,34,1,0x6a4a2a);ell(x,38,9,3,0xc08a3e);for(int k=-1;k<2;k++){rectf(x+k*7-1,31,2,5,0xfff0d0);}rectf(x-9,38,18,1,0xffe09a);}
  }else{static const s16 hh[]={40,120,86,30,140,64};for(int i=0;i<6;i++){int x=i*122-6,tp=hh[i];column(x,tp,20,0x7a86a8);for(int k=0;k<20;k++){int h=(int)(r1()*12);for(int y=0;y<h;y++)midb[(tp+y)*MIDW+MAX(x+k,0)]=0;}
      for(int k=0;k<7;k++){float q=x-8+r1()*36,y=tp+30+r1()*(150-tp);if(y<GY-24&&k<4){ell(q>x+10?x+19:x+1,y,3,2.4f,0x3a6a5a);ell(q>x+10?x+17:x+2,y+4,2,3,0x2c5048);}}}
    for(int i=0;i<4;i++){int x=54+i*150;quad(x,GY-10,x+34,GY-10,x+26,GY-24,x+6,GY-20,0x5a648c);line(x+6,GY-20,x+26,GY-24,1,0xc8d0e8);}}
  T=o;shade=os;
}
/* 円い壁: 横2100で一周する。窓140と柱150の両方で割り切れる */
u32 bg_tex(int x,int y){
  y=CLAMP(y,0,H-1);u32 m=midb[y*MIDW+10+x%600];if(m>>24)return m;if(cur<2)return farb[y*FARW+x%560];
  if(x<560)return farb[y*FARW+x];int u=(x-560)%300;return farb[y*FARW+(u<150?559-u:410+u-150)];} // 太陽は1つだけ
