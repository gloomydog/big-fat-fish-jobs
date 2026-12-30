// 題の絵。サムネ1枚を、場所ごとの地図 (tools/mktitle.py) に沿って少しずつずらし、髪・尾・しゃもじ・影の敵・炎・雲・水を別々に動かす
#include "gl.h"
#ifdef _WIN32
#define RO ".section .rdata,\"dr\"\n"
#define RO_END ".text\n"
#else
#define RO ".section .rodata\n"
#define RO_END ".previous\n"
#endif
__asm__(RO ".balign 16\n.globl title_bin\ntitle_bin:\n.incbin \"srcgl/title.bin\"\n.byte 0\n" RO_END);
extern const u8 title_bin[];
#define MIPS 4
#define PET 9 /* 花びら */
static GLuint pr,tx[5],va;static GLint ut,ul,up,ur;
static const char*VS="#version 330 core\nout vec2 v;void main(){v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(v*2.-1.,0.,1.);}";
static const char*FS="#version 330 core\nin vec2 v;out vec4 o;uniform sampler2D art,lg,m0,m1,ns;uniform float t;uniform vec4 pa[9],pb[9];uniform vec3 L;\n" /* L: 前の言葉、今の言葉 (0 英 1 中 2 日)、替わり具合 */
"float h(vec2 p){p=fract(p*vec2(.1031,.1030));p+=dot(p,p.yx+33.33);return fract((p.x+p.y)*p.x);}\n"
"float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return textureLod(ns,(i+f+.5)/64.,0.).r;}\n"
"float n2(vec2 p){return n(p)*.65+n(p*2.1+7.)*.35;}\n"
"float box(vec2 q,vec2 a,vec2 b,float e){vec2 s=smoothstep(a,a+e,q)*(1.-smoothstep(b-e,b,q));return s.x*s.y;}\n"
/* 題字の所だけ、言葉ごとの絵に差し替える。縁は土台の絵へなじませる */
"vec3 word(vec3 c,vec2 q,float l,vec2 dx,vec2 dy){if(l>1.5)return c;vec2 u=vec2(q.x/1024.,(clamp(q.y,8.,328.)+336.*l)/672.);return mix(c,textureGrad(lg,u,dx/vec2(1024,672),dy/vec2(1024,672)).rgb,box(q,vec2(4,2),vec2(1010,330),22.));}\n"
"void main(){vec2 p=vec2(v.x,1.-v.y),z=vec2(sin(t*.23)*.006,cos(t*.19)*.005);p=(p-.5)*.972+.5+z;vec2 q=p*vec2(2048,1152);vec4 a=texture(m0,p),b=texture(m1,p);vec2 d=vec2(0);\n"
/* 主人公は、手前にいるぶん背景と逆へ少し動く。足は止めて、息で上下する */
" float up=clamp((1060.-q.y)/760.,0.,1.);d+=a.a*(z*vec2(-1500,-700)*up+vec2(0,sin(t*1.7)*4.5*up));\n"
" float w=q.x*.011+q.y*.006;d+=a.r*vec2(sin(t*2.1+w)*7.,sin(t*2.6+w*1.4)*13.+sin(t*4.3+w*2.3)*4.);\n"
" d+=a.g*vec2(sin(t*1.3)*12.,sin(t*1.3+q.x*.009)*15.);\n"
" {float r=(sin(t*1.7+.7)*.022+sin(t*3.1)*.007)*a.b;vec2 e=q-vec2(290,740);d+=vec2(-e.y,e.x)*r;}\n"
/* 影の敵は、横の位置で拍がずれて浮き沈みする */
" d+=b.g*vec2(sin(t*.9+q.y*.012+q.x*.004)*4.5,sin(t*1.15+q.x*.0085)*7.);\n"
" if(b.a>.004)d+=b.a*vec2((n(vec2(q.x*.006,q.y*.045-t*.9))-.5)*26.,(n(vec2(q.x*.012+t*.5,q.y*.03))-.5)*9.);\n"
" {vec2 c=q-vec2(205,262);d+=vec2(sin(t*.9)*5.,sin(t*1.3+c.x*.012)*6.)*exp(-dot(c*vec2(.0085,.014),c*vec2(.0085,.014)));}\n"
" q+=d;vec2 dx=dFdx(q),dy=dFdy(q),k=1./vec2(2048,1152);vec3 c=textureGrad(art,q*k,dx*k,dy*k).rgb;\n"
/* 炎と煙は上へ、雲は横へ。半周期ずらした2枚を混ぜて、途切れずに流す */
" float fl=max(b.r,b.b);if(fl>.004){float s=n(q*.004)+t*(b.r>b.b?.42:.07);vec2 f=(b.r*vec2((n2(q*.006+vec2(0,t*.35))-.5)*70.,95.)+b.b*vec2(-110.,8.));vec3 g=vec3(0);for(int i=0;i<2;i++){float u=fract(s+float(i)*.5);g+=textureGrad(art,(q+f*(u-.5)*fl)*k,dx*k,dy*k).rgb*(1.-abs(u*2.-1.));}c=mix(c,g,smoothstep(0.,.25,fl));}\n"
" if(b.r>.004){float hot=clamp((c.r-max(c.g,c.b))*2.6,0.,1.);c*=1.+hot*b.r*(n2(vec2(q.x*.008,q.y*.008+t*1.5))*1.7-.62);\n"
" c+=vec3(.20,.035,.03)*b.r*(1.-b.g)*pow(n2(vec2(q.x*.005+t*.1,q.y*.006+t*.6)),2.);}\n"
" if(b.a>.004)c+=vec3(.25,.34,.42)*b.a*pow(n(vec2(q.x*.010+t*.3,q.y*.085-t*.7)),6.)*1.1;\n"
/* 題字。替わる時は、左から水が拭うように */
" if(q.x<1024.&&q.y<336.){float e=L.z*1500.-160.+(n(q*.012+t)-.5)*190.;vec3 y=word(c,q,L.y,dx,dy);if(L.z<1.){float s=smoothstep(-26.,26.,e-q.x);y=mix(word(c,q,L.x,dx,dy),y,s);y+=vec3(.30,.72,1.)*exp(-pow((e-q.x)/46.,2.))*box(q,vec2(20,16),vec2(1010,320),60.)*(.45+.75*n(q*.03+t*3.));}\n"
"  float lu=smoothstep(.55,.85,min(y.r,y.g)),sw=mod(t*.19,1.)*3400.-500.;y+=vec3(.20,.28,.34)*lu*exp(-pow((q.x+q.y*.7-sw)/75.,2.));c=y;}\n"
/* 盥を光が走る */
" if(abs(q.x-903.)<200.&&abs(q.y-806.)<215.){vec2 e=mat2(.982,-.19,.19,.982)*(q-vec2(903,806));float r=length(e/vec2(140,186)),s=mod(t*.23+.4,1.)*2300.-700.;c+=vec3(.34,.33,.30)*(1.-smoothstep(.93,1.,r))*(exp(-pow((e.x+e.y*.45-s)/34.,2.))+.5*exp(-pow((e.x+e.y*.45-s+88.)/13.,2.)));}\n"
/* 赤い目。それぞれ別の拍で強まる */
" const vec4 E[4]=vec4[](vec4(1063,632,1098,629),vec4(1262,621,1307,621),vec4(1469,461,1517,461),vec4(1686,349,1728,347));\n"
" if(q.x>900.&&q.x<1900.&&q.y>180.&&q.y<800.)for(int i=0;i<4;i++){float g=.42+.38*sin(t*(1.25+float(i)*.17)+float(i)*2.1)+.12*n(vec2(t*7.,float(i)*9.));g=max(g,0.);for(int j=0;j<2;j++){vec2 e=q-(j==0?E[i].xy:E[i].zw);float r=dot(e,e);c+=vec3(1.,.07,.045)*g*(.70*exp(-r/380.)+.17*exp(-r/3600.)+.26*exp(-abs(e.y)/3.2-abs(e.x)/46.));}}\n"
/* 舞い上がる火の粉 (右) と、流れる花びら */
" vec2 s=p*vec2(1.7778,1.);if(p.x>.42)for(int i=0;i<3;i++){float f=float(i),S=11.+f*6.;vec2 u=s*S+vec2(sin(t*.5+s.y*4.+f)*.35+t*.22,t*(1.15+f*.32)),ce=floor(u);float r=h(ce+f*17.);if(r<.30){vec2 g=fract(u)-.5-vec2(h(ce+3.)-.5,h(ce+8.)-.5)*.6;float al=smoothstep(.42,.75,p.x)*smoothstep(0.,.25,p.y);c+=vec3(1.,.42,.12)*al*(.6+.4*sin(t*9.+r*90.))*(exp(-dot(g,g)*900.)*1.1+exp(-dot(g,g)*90.)*.22);}}\n"
" for(int i=0;i<9;i++){vec2 e=s-pa[i].xy;if(dot(e,e)>.0007)continue;e=mat2(pa[i].z,-pa[i].w,pa[i].w,pa[i].z)*e/pb[i].x;e.y/=pb[i].y;float D=length(vec2(e.x,e.y+.35*e.x*e.x-.15));c=mix(c,mix(vec3(.93,.52,.60),vec3(1.,.78,.80),clamp(e.x+.5,0.,1.)),(1.-smoothstep(.75,1.05,D))*.88);}\n"
/* 項目の並ぶ右下と、操作を出す下端を沈める */
" float sh=.70*smoothstep(.66,.77,v.x)*smoothstep(.56,.45,v.y);sh=max(sh,.70*smoothstep(.115,.05,v.y));o=vec4(c*(1.-sh)+(h(gl_FragCoord.xy+t)-.5)/255.,1.);}\n";
/* DXT1 を読めない GPU のために、ふつうの色へほどく */
static void undxt(const u8*s,int w,int h,u8*o){for(int y=0;y<h;y+=4)for(int x=0;x<w;x+=4,s+=8){const u32 c[2]={(u32)(s[0]|s[1]<<8),(u32)(s[2]|s[3]<<8)};int p[4][3];for(int i=0;i<2;i++){const u32 r=c[i]>>11,g=c[i]>>5&63,b=c[i]&31;p[i][0]=(int)(r<<3|r>>2);p[i][1]=(int)(g<<2|g>>4);p[i][2]=(int)(b<<3|b>>2);}for(int k=0;k<3;k++){const int A=p[0][k],B=p[1][k];if(c[0]>c[1]){p[2][k]=(2*A+B)/3;p[3][k]=(A+2*B)/3;}else{p[2][k]=(A+B)/2;p[3][k]=0;}}
    for(int i=0;i<16;i++){const int k=s[4+i/4]>>(i%4*2)&3;u8*q=o+((y+i/4)*w+x+i%4)*4;for(int j=0;j<3;j++)q[j]=(u8)p[k][j];q[3]=255;}}}
static const u8*dxt(GLuint t,const u8*s,int w,int h,int ok){
  u8*o=ok?NULL:malloc((size_t)w*(size_t)h*4);if(!ok&&!o)abort();glBindTexture(GL_TEXTURE_2D,t);
  for(int i=0;i<MIPS;i++,w/=2,h/=2){const int n=w*h/2;if(ok)glCompressedTexImage2D(GL_TEXTURE_2D,i,GL_COMPRESSED_RGB_S3TC_DXT1_EXT,w,h,0,n,s);else{undxt(s,w,h,o);glTexImage2D(GL_TEXTURE_2D,i,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,o);}s+=n;}
  free(o);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,MIPS-1);return s;}
static void make(void){
  if(memcmp(title_bin,"STT1",4))abort();const u8*s=title_bin+16;int ok=SDL_GL_ExtensionSupported("GL_EXT_texture_compression_s3tc");
#ifdef NO_S3TC
  ok=0;
#endif
  glGenTextures(5,tx);glGenVertexArrays(1,&va);glActiveTexture(GL_TEXTURE0);s=dxt(tx[0],s,2048,1152,ok);s=dxt(tx[1],s,1024,672,ok);
  for(int i=2;i<4;i++,s+=256*144*4){glBindTexture(GL_TEXTURE_2D,tx[i]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,256,144,0,GL_RGBA,GL_UNSIGNED_BYTE,s);}
  {u8 z[4096];u32 r=2463534242u;for(int i=0;i<4096;i++){r^=r<<13;r^=r>>17;r^=r<<5;z[i]=(u8)(r>>11);}glBindTexture(GL_TEXTURE_2D,tx[4]);glTexImage2D(GL_TEXTURE_2D,0,GL_R8,64,64,0,GL_RED,GL_UNSIGNED_BYTE,z);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);} // 乱れの元。繰り返して使う
  for(int i=0;i<4;i++){glBindTexture(GL_TEXTURE_2D,tx[i]);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,i<2?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);}
  pr=gl_prog(VS,FS);glUseProgram(pr);static const char*const n[5]={"art","lg","m0","m1","ns"};for(int i=0;i<5;i++)glUniform1i(glGetUniformLocation(pr,n[i]),i);ut=glGetUniformLocation(pr,"t");ul=glGetUniformLocation(pr,"L");up=glGetUniformLocation(pr,"pa");ur=glGetUniformLocation(pr,"pb");}
void title_gl(void){
  static int from=-1,now;static u32 at;if(!pr)make();if(from<0)from=now=sv.lang;if(sv.lang!=now){from=now;now=sv.lang;at=frameno;}
  const float k=from==now?1:MIN((frameno-at)/40.f,1);if(k>=1)from=now;
  glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glUseProgram(pr);glBindVertexArray(va);for(int i=4;i>=0;i--){glActiveTexture(GL_TEXTURE0+(GLenum)i);glBindTexture(GL_TEXTURE_2D,tx[i]);}
  const float t=(float)(frameno%216000)/60;float a[PET][4],b[PET][4];
  for(int i=0;i<PET;i++){const float r=fmodf(i*.618f+.13f,1),q=fmodf(i*.414f+.37f,1),v=t*(.035f+.03f*r)+q,u=v-floorf(v),an=t*(.7f+q)+i*2;a[i][0]=1.95f-u*2.15f;a[i][1]=r*.75f-.1f+u*.55f+sinf(t*(.8f+r)+i)*.035f;a[i][2]=cosf(an);a[i][3]=sinf(an);b[i][0]=.0075f+.006f*q;b[i][1]=.42f+.3f*sinf(t*1.9f+i*1.7f);b[i][2]=b[i][3]=0;}
  glUniform4fv(up,PET,a[0]);glUniform4fv(ur,PET,b[0]);glUniform1f(ut,t);glUniform3f(ul,(float)from,(float)now,k);glDrawArrays(GL_TRIANGLES,0,3);}
