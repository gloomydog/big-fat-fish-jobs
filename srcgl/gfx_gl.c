// 2D の描画関数 (円・線・光・文字) の GPU 版。座標は 480x270 のまま、描く細かさは画面に合わせる。
// 奥行きは直前の proj() の値を使うので、呼ぶ側 (fx3.c, cast3.c, ui.c) は元のままでよい
#include "gl.h"
#include "../src/font.h"
#ifdef _WIN32
#define X(n,t) PFNGL##t##PROC p_gl##n;
GLFN(X)
#undef X
int gl_load(void){
#define X(n,t) if(!(p_gl##n=(PFNGL##t##PROC)(void*)SDL_GL_GetProcAddress("gl" #n)))return 0;
GLFN(X)
#undef X
  return 1;}
#else
int gl_load(void){return 1;}
#endif
void sw_rectf(float,float,float,float,u32);void sw_ell(float,float,float,float,u32);void sw_limb(float,float,float,float,float,float,u32);void sw_line(float,float,float,float,float,u32);void sw_quad(float,float,float,float,float,float,float,float,u32);void sw_px(float,float,u32);void sw_glow(float,float,float,u32,int);
typedef struct{float x,y,z,u,v;u8 c[4];float k,a,b;}Vx;
#define NV_ 60000
static Vx vb[NV_];static int nv,zon,zoff=6;float gx_z=100;static GLuint prog,vao,vbo,ftex;static GLint uz;
static const char*VS="#version 330 core\nlayout(location=0) in vec3 p;layout(location=1) in vec2 uv;layout(location=2) in vec4 c;layout(location=3) in vec3 k;uniform vec2 zz;out vec2 vuv;out vec4 vc;flat out vec3 vk;\n"
"void main(){vuv=uv;vc=c;vk=k;gl_Position=vec4((p.x/240.-1.)*p.z,(1.-p.y/135.)*p.z,zz.x*p.z+zz.y,p.z);}";
/* 種類 0:塗り 1:光 2:円 3:文字 4:輪 5:両端の丸い線 */
static const char*FS="#version 330 core\nin vec2 vuv;in vec4 vc;flat in vec3 vk;uniform sampler2D font;out vec4 o;\n"
"void main(){float a=1.;int k=int(vk.x+.5);float r=length(vuv),w=fwidth(r)+1e-5;\n"
" if(k==1){a=max(1.-r*r,0.);a*=a;}else if(k==2)a=1.-smoothstep(1.-w,1.+w*.2,r);\n"
" else if(k==3){float t=texture(font,vuv).r,q=max(fwidth(t),.02);a=smoothstep(.5-q*.7,.5+q*.7,t);}\n"
" else if(k==4){a=smoothstep(vk.y-w,vk.y+w,r)*(1.-smoothstep(1.-w,1.,r));}\n"
" else if(k==5){vec2 q=vec2(max(max(-vuv.x,vuv.x-vk.y),0.),vuv.y);float d=length(q),e=fwidth(vuv.y)+1e-5;a=clamp((vk.z-d)/e+.5,0.,1.);}\n"
" if(a<=.002)discard;o=vc*a;}";
void gx_init(void){
  prog=gl_prog(VS,FS);glUseProgram(prog);uz=glGetUniformLocation(prog,"zz");glUniform1i(glGetUniformLocation(prog,"font"),0);glUniform2f(uz,(ZF+ZN)/(ZF-ZN),-2*ZF*ZN/(ZF-ZN));
  glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  static const int n[]={3,2,4,3},of[]={0,12,20,24};for(int i=0;i<4;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,n[i],i==2?GL_UNSIGNED_BYTE:GL_FLOAT,i==2,sizeof(Vx),(void*)(size_t)of[i]);}
  _Static_assert((FONT_N+31)/32*18<=1024,"字の絵に入りきらない");u8*a=calloc(512,1024);if(!a)abort();for(int g=0;g<FONT_N;g++){int X=(g%32)*16+2,Y=(g/32)*18+2;for(int j=0;j<GH;j++)for(int i=0;i<GW+4;i++)if(font_bits[g][j]>>i&1)a[(Y+j)*512+X+i]=255;} // 1字 16x18 の升目
  glGenTextures(1,&ftex);glBindTexture(GL_TEXTURE_2D,ftex);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_R8,512,1024,0,GL_RED,GL_UNSIGNED_BYTE,a);free(a);glPixelStorei(GL_UNPACK_ALIGNMENT,4);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);}
void gx_begin(void){nv=0;zon=0;}
void gx_flush(void){
  if(!nv)return;glUseProgram(prog);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)(sizeof(Vx)*(size_t)nv),vb,GL_STREAM_DRAW);
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,ftex);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(0);if(zon)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
  glDrawArrays(GL_TRIANGLES,0,nv);glDepthMask(1);glDisable(GL_BLEND);nv=0;}
void gx_depth(int on){if(on!=zon){gx_flush();zon=on;}}
/* add 1: 足し算の光、0: 普通の重ね塗り */
static void col(u8*o,u32 c,float a,float add){a=MAX(a,0);float m=MIN(a,1);for(int i=0;i<3;i++){float v=(float)((c>>(16-i*8))&255)*(add>.5f?a:m);o[i]=(u8)MIN(v,255);}o[3]=(u8)(255*m*(1-add));}
static float zz_(void){return zon?MAX(gx_z-zoff,ZN+1):100;}
static void four(const float*X,const float*Y,const float*U,const float*V,u32 c,float a,float add,float k,float pa,float pb){
  if(nv+6>NV_)gx_flush();Vx q[4];float z=zz_();for(int i=0;i<4;i++){q[i]=(Vx){X[i],Y[i],z,U[i],V[i],{0},k,pa,pb};col(q[i].c,c,a,add);}
  static const int t[]={0,1,2,0,2,3};for(int i=0;i<6;i++)vb[nv++]=q[t[i]];}
static void disc(float x,float y,float rx,float ry,u32 c,float a,float add,float k,float pa){float m=k==1?1:1.04f;float X[4]={x-rx*m,x+rx*m,x+rx*m,x-rx*m},Y[4]={y-ry*m,y-ry*m,y+ry*m,y+ry*m},U[4]={-m,m,m,-m},V[4]={-m,-m,m,m};four(X,Y,U,V,c,a,add,k,pa,0);}
void gx_tri3(const V3*p,const u32*c,const float*a,float add){
  if(nv+3>NV_)gx_flush();Vx q[3];for(int i=0;i<3;i++){float x,y,z;if(!proj(p[i],&x,&y,&z)||z<ZN+2)return;q[i]=(Vx){x,y,zon?z:100,0,0,{0},0,0,0};col(q[i].c,c[i],a[i],add);}for(int i=0;i<3;i++)vb[nv++]=q[i];}
#define SW(call) if(T!=&scr){call;return;}
void rectf(float x,float y,float w,float h,u32 c){SW(sw_rectf(x,y,w,h,c))float X[4]={x,x+w,x+w,x},Y[4]={y,y,y+h,y+h},o[4]={0};four(X,Y,o,o,c,ga/256.f,0,0,0,0);}
void recta(float x,float y,float w,float h,u32 c,int a){int o=ga;ga=CLAMP(a,0,256);rectf(x,y,w,h,c);ga=o;}
void frame(float x,float y,float w,float h,u32 c){rectf(x,y,w,1,c);rectf(x,y+h-1,w,1,c);rectf(x,y+1,1,h-2,c);rectf(x+w-1,y+1,1,h-2,c);}
void px(float x,float y,u32 c){rectf(floorf(x),floorf(y),1,1,c);}
void ell(float x,float y,float rx,float ry,u32 c){SW(sw_ell(x,y,rx,ry,c))if(rx<=0||ry<=0)return;disc(x,y,MAX(rx,.4f),MAX(ry,.4f),c,ga/256.f,0,2,0);}
static void cap(float x0,float y0,float x1,float y1,float r,u32 c,float a,float add){float dx=x1-x0,dy=y1-y0,L=sqrtf(dx*dx+dy*dy);if(L<.01f){dx=1;dy=0;}else{dx/=L;dy/=L;}float m=r+.6f,X[4],Y[4],U[4]={-m,L+m,L+m,-m},V[4]={-m,-m,m,m};for(int i=0;i<4;i++){X[i]=x0+dx*U[i]-dy*V[i];Y[i]=y0+dy*U[i]+dx*V[i];}four(X,Y,U,V,c,a,add,5,L,r);}
void limb(float x0,float y0,float r0,float x1,float y1,float r1,u32 c){SW(sw_limb(x0,y0,r0,x1,y1,r1,c))cap(x0,y0,x1,y1,(r0+r1)/2,c,ga/256.f,0);}
void line(float x0,float y0,float x1,float y1,float th,u32 c){SW(sw_line(x0,y0,x1,y1,th,c))cap(x0,y0,x1,y1,MAX(th/2,.35f),c,ga/256.f,0);}
void quad(float x0,float y0,float x1,float y1,float x2,float y2,float x3,float y3,u32 c){SW(sw_quad(x0,y0,x1,y1,x2,y2,x3,y3,c))float X[4]={x0,x1,x2,x3},Y[4]={y0,y1,y2,y3},o[4]={0};four(X,Y,o,o,c,ga/256.f,0,0,0,0);}
void tri(float x0,float y0,float x1,float y1,float x2,float y2,u32 c){quad(x0,y0,x1,y1,x2,y2,x2,y2,c);}
void dot(float x,float y,float r,u32 c,int a){disc(x,y,MAX(r,.7f)*1.5f,MAX(r,.7f)*1.5f,c,a/256.f*1.5f,1,1,0);}
void spark(float x0,float y0,float x1,float y1,u32 c,int a){ // 先が細く消える火花
  float dx=x1-x0,dy=y1-y0,L=sqrtf(dx*dx+dy*dy)+.01f,nx=-dy/L*.9f,ny=dx/L*.9f;if(nv+3>NV_)gx_flush();float z=zz_();Vx q[3]={{x0+nx,y0+ny,z,0,0,{0},0,0,0},{x0-nx,y0-ny,z,0,0,{0},0,0,0},{x1,y1,z,0,0,{0},0,0,0}};col(q[0].c,c,a/256.f,1);col(q[1].c,c,a/256.f,1);col(q[2].c,c,a/1000.f,1);for(int i=0;i<3;i++)vb[nv++]=q[i];disc(x0,y0,1.6f,1.6f,c,a/256.f,1,1,0);}
void glow(float x,float y,float r,u32 c,int a){SW(sw_glow(x,y,r,c,a))disc(x,y,r,r,c,MIN(a/620.f,.52f),1,1,0);}
void ring(float x,float y,float r,float th,u32 c,int a){float R=r+MAX(th*.6f,.6f);disc(x,y,R,R,c,a/256.f,1,4,r/R);}
/* ---- 文字 ---- */
static int utf(const char**s){const u8*p=(const u8*)*s;int c=*p++;if(c>=0xe0){c=(c&15)<<12;if(*p){c|=(*p++&63)<<6;if(*p)c|=*p++&63;}}else if(c>=0xc0){c=(c&31)<<6;if(*p)c|=*p++&63;}*s=(const char*)p;return c;}
static int gidx(int c){int l=0,h=FONT_N-1;while(l<=h){int m=(l+h)/2;if(font_cp[m]==c)return m;if(font_cp[m]<c)l=m+1;else h=m-1;}return -1;}
static int adv(int u){return u<128?6:12;}
static void letter(int u,float x,float y,float z,u32 c,float a){int g=u==' '?-1:gidx(u);if(g<0)return;float gx=(float)((g%32)*16+1),gy=(float)((g/32)*18+1),X[4]={x-z,x+15*z,x+15*z,x-z},Y[4]={y-z,y-z,y+(GH+1)*z,y+(GH+1)*z},U[4]={gx/512,(gx+16)/512,(gx+16)/512,gx/512},V[4]={gy/1024,gy/1024,(gy+GH+2)/1024,(gy+GH+2)/1024};X[1]=X[2]=x+14*z;U[1]=U[2]=(gx+15)/512;four(X,Y,U,V,c,a,0,3,0,0);}
float text(float x,float y,const char*s,u32 c){s=tr(s);float x0=x=floorf(x+.5f);y=floorf(y+.5f);while(*s){int u=utf(&s);if(u=='\n'){x=x0;y+=15;continue;}letter(u,x,y,1,c,ga/256.f);x+=(float)adv(u);}return x;}
float texts(float x,float y,const char*s,u32 c){s=tr(s);static const s8 o[8][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};for(int i=0;i<8;i++){const char*q=s;float X=floorf(x+.5f),Y=floorf(y+.5f),x0=X;while(*q){int u=utf(&q);if(u=='\n'){X=x0;Y+=15;continue;}letter(u,X+o[i][0]*.8f,Y+o[i][1]*.8f,1,0x0a0612,ga/256.f*.8f);X+=(float)adv(u);}}return text(x,y,s,c);}

void textc(float x,float y,const char*s,u32 c){texts(floorf(x-textw(s)/2),y,s,c);}
void textbig(float cx,float y,const char*s,float k,u32 c,int a){s=tr(s);float z=k>1.3f?2:1,X=cx-textw(s)*z/2,A=CLAMP(a,0,256)/256.f;while(*s){int u=utf(&s);letter(u,X+1.2f,y+1.2f,z,0x0a0612,A);letter(u,X,y,z,c,A);X+=adv(u)*z;}}
