// 紹介動画の1カットを撮る。戦いは本物、操作は検証用の自動操作 (tests/test3.c の brain)、音もゲームの合成
//   shoot 出力 キー=値 ...   出力.mp4 と 出力.wav を作る。SIM を付けて作った方は描かず、何コマ目に何が起きたかだけを出す
#include "../../srcgl/gl.h"
#define SR 22050
enum{SL=1,TH,SW,GR,WAVE=8,LEAP=10};
#define DOWN(c) ((c)==LEAP||(c)==C3_DIVE)
void audio_on(void);void audio_pull(short*,int);
void apply_settings(void){}void apply_lang(void){}
void force_mv(int);extern int no_hud;extern V3 ax;
static void watch(void){}
#include "brain.h"
#ifdef SIM
Cam cam;float zb[W*H];int rw,rh;void scene_make(int p){(void)p;}void ribbon_tick(Body*b,int on,u32 c){(void)b;(void)on;(void)c;}
int proj(V3 p,float*sx,float*sy,float*z){float dx=p.x-cam.x,dz=p.z-cam.z,rx=dx*cam.c-dz*cam.s,h_=dx*cam.s+dz*cam.c,dy=p.y-cam.y,rz=h_*cam.pc-dy*cam.ps;*z=rz;if(rz<8){*sx=*sy=-999;return 0;}*sx=W/2+cam.f*rx/rz;*sy=cam.hor-cam.f*(dy*cam.pc+h_*cam.ps)/rz;return 1;}
void stage_draw(Body*b,int s){(void)b;(void)s;}
#endif
static FILE*wav,*vid;static int ns_;
static void sound(int keep){int n=367+(ns_++&1);s16 b[368];audio_pull(b,n);if(keep&&wav)fwrite(b,2,(size_t)n,wav);}
static void head(FILE*f,u32 n){u32 h[11]={0x46464952,36+n,0x45564157,0x20746d66,16,0x00010001,SR,SR*2,0x00100002,0x61746164,n};fseek(f,0,SEEK_SET);fwrite(h,4,11,f);}
static float num(int ac,char**av,const char*k,float d){size_t l=strlen(k);for(int i=2;i<ac;i++)if(!strncmp(av[i],k,l)&&av[i][l]=='=')return (float)atof(av[i]+l+1);return d;}
static const char*str(int ac,char**av,const char*k){size_t l=strlen(k);for(int i=2;i<ac;i++)if(!strncmp(av[i],k,l)&&av[i][l]=='=')return av[i]+l+1;return "";}
#define N(k,d) num(ac,av,k,d)
int main(int ac,char**av){
  if(ac<2)return 1;char t[600];snprintf(t,sizeof t,"%s.cfg",av[1]);setenv("XDG_DATA_HOME",t,1);
  cfg_load();audio_on();foe=(int)N("foe",0);sv.lang=(u8)N("lang",0);sv.diff=(u8)N("diff",1);sv.wear=(u8)N("wear",0);sv.weap=sv.shield=(u8)N("tri",0);sv.hat=(u8)N("hat",0);sv.got=15;vol_mus=(int)N("mus",0);vol_sfx=8;sv.shake=1;
  int from=(int)N("from",0),len=(int)N("len",600),title=(int)N("title",0),ph=(int)N("ph",2),tune_=(int)N("tune",-1),cine=(int)N("cine",0),intro=(int)N("intro",0);no_hud=(int)N("nohud",0);const char*mv=str(ac,av,"mv");
#ifndef SIM
  if(SDL_Init(SDL_INIT_VIDEO)){puts(SDL_GetError());return 1;}SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_Window*w=SDL_CreateWindow("shoot",0,0,64,64,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);if(!w||!SDL_GL_CreateContext(w)){puts(SDL_GetError());return 1;}SDL_GL_SetSwapInterval(0);rw=1920;rh=1080;gl_start();
  if(tune_<0){char c[900];snprintf(c,sizeof c,"ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 60 -i - -vf vflip -c:v libx264 -preset ultrafast -crf 8 -pix_fmt yuv420p '%s.mp4'",av[1]);vid=popen(c,"w");if(!vid)return 1;}
  snprintf(t,sizeof t,"%s.wav",av[1]);wav=fopen(t,"wb");if(!wav)return 1;char z[44]={0};fwrite(z,1,44,wav);
#endif
  if(tune_>=0){ /* 曲だけ。at=秒 で題の曲から切り替え、end=秒 で勝ちの曲へ */
    vol_mus=10;int a=(int)(N("at",0)*60),e=(int)(N("end",9999)*60);music(a?0:tune_);for(int i=0;i<len;i++){if(i==a)music(tune_);if(i==e)music(4);sound(1);}goto end;}
  rng=(u32)N("seed",1)*7919u+13;
  if(title){gstate=G_TITLE;frameno=(u32)N("clock",0);}
  else{run_i=(int)N("run",0);fight_start(0);if(ph){boss_init(ph);bg_make(ph);scene_make(ph);}P.revive=0;float gap=N("gap",0);if(!intro){B.st=BS_IDLE;B.cool=30;if(gap>0){P.x=ARENA/2-gap/2;B.x=ARENA/2+gap/2;bp.p.z=-gap/2;bb.p.z=gap/2;}B.r.p.lean=0;}B.life=(int)N("life",3-ph);}
  {float hp=N("bhp",-1),po=N("post",-1);int dfl=0,hu=0,ju=0,st=-1,ps=-1,mv_=-1,atk=(int)N("atk",1);u32*px=malloc(1920*1080*4);
  for(int i=0;i<from+len;i++){
    if(!title){if(*mv&&B.st==BS_IDLE&&B.t>(int)N("rest",6)){force_mv(atoi(mv));mv=strchr(mv,',');mv=mv?mv+1:"";}
      if(hp>=0&&i==(int)N("bat",0)){B.hp=B.ghost=B.hpmax*hp;if(po>=0)B.post=po;}
      P.hp=MAX(P.hp,60);u32 h=0,p=intro?0:brain(N("err",.6f),1,0,&h);if(!atk&&p==B_ATK&&B.st!=BS_BREAK)p=0;go(h,p);}
    else game_tick();
    sound(i>=from);
#ifdef SIM
    if(!title){if(deflects>dfl)printf("%d弾 ",i-from);if(hurts>hu)printf("[%d被弾] ",i-from);if(justs>ju)printf("%d寸前 ",i-from);if(B.st!=st||(B.st==BS_ATK&&B.mv!=mv_)){static const char*const n[]={"出会い","構え","技","隙","","崩れ","とどめ","段階","終わり","捕"};printf("\n %d<%s%s%s> ",i-from,n[B.st],B.st==BS_ATK?" ":"",B.st==BS_ATK?boss_mvname(B.mv):"");}if(P.st!=ps&&P.st==PS_KILL)printf("%d<刺す> ",i-from);dfl=deflects;hu=hurts;ju=justs;st=B.st;ps=P.st;mv_=B.mv;}
#else
    (void)dfl;(void)hu;(void)ju;(void)st;(void)ps;(void)mv_;
    if(cine){ /* 低い所から、ゆっくり回り込む */
      Cam o=cam;float k=(i-from)/(float)len,a=atan2f(ax.x,ax.z)+N("yaw",1.2f)+N("spin",.5f)*k,r=N("dist",210)+N("zoom",0)*k,y=N("high",50),f=N("fov",300),bl=N("on",.5f),mx=bp.p.x+(bb.p.x-bp.p.x)*bl,mz=bp.p.z+(bb.p.z-bp.p.z)*bl,q=shake_>.4f?shake_:0;static float sx,sz,sa;if(i==from){sx=mx;sz=mz;sa=a;}float da=a-sa;while(da>PI)da-=2*PI;while(da<-PI)da+=2*PI;sx+=(mx-sx)*.12f;sz+=(mz-sz)*.12f;sa+=da*.06f;
      cam=(Cam){sx-sinf(sa)*r+sinf(frameno*2.3f)*q*.4f,y+cosf(frameno*2.9f)*q*.3f,sz-cosf(sa)*r,sa,sinf(sa),cosf(sa),f,N("hor",135),sinf(N("pit",.06f)),cosf(N("pit",.06f))};if(i>=from){{u32 g=rng;game_draw();rng=g;}gl_read(px);fwrite(px,4,1920*1080,vid);}cam=o;}
    else if(i>=from){{u32 g=rng;game_draw();rng=g;}gl_read(px);fwrite(px,4,1920*1080,vid);}
#endif
  }free(px);}
end:
#ifndef SIM
  if(vid&&pclose(vid))return 1;
  {u32 n=(u32)ftell(wav)-44;head(wav,n);fclose(wav);}
#else
  (void)head;(void)cine;puts("");
#endif
  return 0;}
