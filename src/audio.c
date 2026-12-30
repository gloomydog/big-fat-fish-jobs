// 効果音も曲も全部その場で合成する。サンプルデータなし。
#include "game.h"
#include <SDL.h>
#define SR 22050
int vol_sfx=7,vol_mus=5,snd_kind;
static volatile SDL_AudioDeviceID dev;static SDL_atomic_t busy;
typedef struct{u8 on,wave;float f,df,vol,dec,ph,lp;int t,len,delay;}Voice;
#define NV 20
static Voice v[NV];
static u32 ns=12345;
static float noise(void){ns=ns*1103515245u+12345u;return ((ns>>16)&0x7fff)/16384.f-1;}
enum{SQ,SI,NO,TR,SW,CR};
static float pk=1;
static void add(int w,float f,float f1,float vol,int ms,int delay){
  f*=pk;f1*=pk;
  int b=0;for(int i=0;i<NV;i++){if(!v[i].on){b=i;break;}if(v[i].t>v[b].t)b=i;}
  if(snd_kind==1){float k=w==NO?.55f:f>1500?.62f:.78f;f*=k;f1*=k;ms=ms*14/10;vol*=w==NO?1.15f:1.05f;} // 重厚: 低く長く
  else if(snd_kind==2){if(w==SI||w==TR){w=SQ;vol*=.42f;}else if(w==NO)w=CR;ms=ms*8/10;f=f>4200?4200:f;} // 電子: 矩形波と粗い雑音
  int len=ms*SR/1000;
  v[b]=(Voice){1,(u8)w,f,(f1-f)/len,vol,0,0,0,0,len,delay*SR/1000};
}
void sfx(int id){
  if(!dev||!vol_sfx)return;
  SDL_LockAudioDevice(dev);
  switch(id){
  case SF_SWING:add(NO,3000,900,.16f,110,0);break;
  case SF_HEAVY:add(NO,4200,700,.18f,130,0);add(NO,1600,300,.24f,200,0);add(SI,120,60,.2f,160,0);break;
  case SF_HIT:add(SI,150,45,.42f,130,0);add(NO,2500,300,.35f,90,0);add(SQ,190,70,.16f,90,0);break;
  case SF_PARRY:add(SI,170,60,.34f,120,0);add(SI,2093,2080,.32f,520,0);add(SI,3136,3120,.2f,420,0);add(SI,4699,4650,.12f,300,0);add(SI,523,515,.22f,700,0);add(SI,1409,1400,.12f,640,0);add(NO,8000,3000,.3f,50,0);break; /* 剣の高い音に、盥の「ごーん」を重ねる */
  case SF_CLASH:add(SI,2637,2600,.2f,300,0);add(SI,3951,3900,.12f,240,0);add(NO,8000,3000,.22f,40,0);break;
  case SF_BLOCK:add(SI,330,300,.24f,200,0);add(SQ,320,180,.1f,80,0);add(NO,1800,500,.24f,80,0);break;
  case SF_HURT:add(SW,300,90,.26f,170,0);add(NO,1200,200,.3f,120,0);break;
  case SF_JUMP:add(SI,260,520,.13f,90,0);break;
  case SF_DASH:add(NO,900,3600,.16f,130,0);break;
  case SF_BOLT:add(SI,880,1500,.14f,160,0);add(NO,3000,900,.14f,140,0);break;
  case SF_PAGE:add(NO,6500,2500,.2f,90,0);add(NO,5000,2000,.12f,70,50);break;
  case SF_FIRE:add(NO,700,1800,.32f,300,0);add(SW,90,60,.18f,260,0);break;
  case SF_WATER:add(SI,420,900,.2f,120,0);add(SI,700,300,.18f,180,60);add(NO,1300,600,.13f,220,0);break;
  case SF_WHALE:add(SI,180,420,.3f,700,0);add(SI,270,630,.16f,700,60);add(NO,900,2400,.36f,520,120);add(SI,90,45,.34f,600,120);break;
  case SF_ELEC:add(SW,1700,300,.18f,130,0);add(NO,7000,4000,.3f,260,0);add(SI,90,40,.35f,320,0);break;
  case SF_PERIL:add(SQ,622,622,.12f,120,0);add(SQ,659,659,.12f,300,0);add(SI,1318,1300,.2f,380,0);break;
  case SF_CUE:add(SI,2349,2349,.07f,70,0);break;
  case SF_BREAK:add(SQ,880,110,.2f,320,0);add(NO,5000,300,.38f,320,0);add(SI,1568,1500,.2f,500,40);break;
  case SF_KILL:add(NO,3500,150,.5f,300,0);add(SW,220,40,.34f,420,0);add(SI,1046,1046,.18f,620,40);add(SI,65,40,.4f,900,0);break;
  case SF_STOMP:add(NO,900,60,.6f,260,0);add(SI,140,50,.42f,260,0);add(SI,1568,1568,.14f,300,30);break;
  case SF_CRASH:add(NO,900,60,.6f,460,0);add(SI,100,34,.42f,420,0);add(NO,4000,600,.24f,180,0);break;
  case SF_MENU:add(TR,660,660,.12f,35,0);break;
  case SF_OK:add(TR,660,660,.14f,50,0);add(TR,990,990,.14f,90,50);break;
  case SF_NO:add(SQ,170,130,.12f,130,0);break;
  case SF_HEAL:add(SI,523,1046,.16f,260,0);add(SI,784,1568,.1f,260,90);break;
  case SF_DEATH:add(SW,196,49,.26f,1500,0);add(SI,98,49,.34f,1800,0);break;
  case SF_RISE:add(SI,392,392,.17f,900,0);add(SI,587,587,.14f,900,150);add(SI,784,784,.12f,1000,300);break;
  case SF_WIN:for(int i=0;i<4;i++)add(TR,(float[]){523,659,784,1046}[i],(float[]){523,659,784,1046}[i],.2f,300+i*120,i*110);break;
  case SF_BLINK:add(SI,1760,440,.12f,160,0);add(NO,5000,1200,.16f,160,0);break;
  case SF_CHARGE:add(SI,240,1500,.16f,560,0);add(TR,480,3000,.06f,560,0);add(NO,500,3800,.08f,560,0);break;
  case SF_LASER:add(SW,1500,190,.2f,420,0);add(SI,2600,320,.18f,300,0);add(NO,6500,1400,.32f,460,0);add(SI,84,42,.38f,420,0);break;
  case SF_STEP:add(NO,600,300,.05f,30,0);break;
  }
  SDL_UnlockAudioDevice(dev);
}
void sfxk(int id,float k){pk=k;sfx(id);pk=1;}
/* ---- 自動作曲: 場面ごとの音階・和音・密度 (題・一・二・三・勝ち) ---- */
typedef struct{float bpm;u8 scale[7],ch[4],lead,drum;float root;}Tune;
static const Tune tune[5]={
  {60,{0,2,3,5,7,9,10},{0,3,5,4},55,0,98.f},{138,{0,2,3,5,7,8,11},{0,5,3,4},75,2,110.f},{150,{0,1,3,5,7,8,11},{0,5,1,4},80,2,103.8f},
  {162,{0,2,3,5,7,8,10},{0,5,6,4},95,2,92.5f},{72,{0,2,4,5,7,9,11},{0,4,5,3},65,0,130.8f}};
static int cur=-1,want=-1,step;static float gain,stepT;
static struct{float f,ph,env;}pad[3],lead,bass;
static float kick,hat,kph;static s16 echo[SR*3/10];static int ep;static u32 mseed=7;static int deg=7;
static float note(const Tune*t,int d,int oct){int o=oct+d/7;return t->root*powf(2,o+t->scale[d%7]/12.f);}
static void mstep(void){
  const Tune*t=&tune[cur];int bar=(step/16)%4,s=step%16;step++;
  mseed=mseed*1664525u+1013904223u;u32 r=mseed>>16;
  int c=t->ch[bar];
  if(s==0){for(int i=0;i<3;i++){pad[i].f=note(t,c+i*2,1);pad[i].env=1;}}
  if(s%(t->drum==2?2:8)==0){bass.f=note(t,c,0);bass.env=1;}
  if(s%2==0&&(int)(r%100)<t->lead){
    deg+=(int)((r>>8)%5)-2;deg=CLAMP(deg,4,15);
    if(s==0||s==8){int best=deg;for(int k=-1;k<=1;k++)if(((deg+k-c)%7+7)%7%2==0){best=deg+k;break;}deg=best;}
    lead.f=note(t,deg,2);lead.env=1;
  }
  if(t->drum){if(s%8==0||(t->drum==2&&s==6)){kick=1;kph=0;}if(t->drum==2?s%2==0:s%4==2)hat=1;}
}
static void cb(void*u,Uint8*out,int len){
  (void)u;s16*o=(s16*)out;int n=len/2;
  float mv=vol_mus/10.f*.5f,sv_=vol_sfx/10.f;
  for(int i=0;i<n;i++){
    if(cur!=want){gain-=1.f/(SR*.8f);if(gain<=0){gain=0;cur=want;step=0;stepT=0;for(int k=0;k<3;k++)pad[k].env=0;lead.env=bass.env=0;}}
    else if(gain<1)gain+=1.f/(SR*1.2f);
    float m=0;
    if(cur>=0&&vol_mus){
      stepT-=1;if(stepT<=0){mstep();stepT+=SR*60/tune[cur].bpm/4;}
      for(int k=0;k<3;k++){pad[k].ph+=pad[k].f/SR;if(pad[k].ph>1)pad[k].ph-=1;float x=pad[k].ph;m+=(fabsf(x*4-2)-1)*.10f*pad[k].env;pad[k].env*=.999985f;}
      bass.ph+=bass.f/SR;if(bass.ph>1)bass.ph-=1;m+=sinf(bass.ph*2*PI)*.26f*bass.env;bass.env*=tune[cur].drum==2?.9996f:.99992f;
      lead.ph+=lead.f/SR;if(lead.ph>1)lead.ph-=1;float l=(sinf(lead.ph*2*PI)+.3f*sinf(lead.ph*4*PI))*.17f*lead.env;lead.env*=.9998f;
      float e=echo[ep]/32768.f;echo[ep]=(s16)(CLAMP(l+e*.45f,-1,1)*32767);if(++ep>=LEN(echo))ep=0;
      m+=l+e*.6f;
      if(kick>.01f){kph+=(45+90*kick*kick)/SR;m+=sinf(kph*2*PI)*.4f*kick;kick*=.9994f;}
      if(hat>.01f){m+=noise()*.05f*hat;hat*=.9975f;}
      m*=gain*mv;
    }
    float s=0;
    for(int k=0;k<NV;k++){Voice*q=&v[k];if(!q->on)continue;
      if(q->delay>0){q->delay--;continue;}
      float x,env=1-(float)q->t/q->len;env*=env;
      q->ph+=q->f/SR;if(q->ph>1)q->ph-=(int)q->ph;
      switch(q->wave){case SQ:x=q->ph<.5f?1:-1;break;case SI:x=sinf(q->ph*2*PI);break;case TR:x=fabsf(q->ph*4-2)-1;break;case SW:x=q->ph*2-1;break;case CR:if(q->t%MAX((int)(SR/MAX(q->f*2,60)),1)==0)q->lp=noise();x=q->lp*.7f;break;
        default:{float a=MIN(q->f*4/SR,1);q->lp+=(noise()-q->lp)*a;x=q->lp*1.4f;}}
      s+=x*q->vol*env;q->f+=q->df;if(++q->t>=q->len)q->on=0;
    }
    if(snd_kind==1){static float rv[SR*9/100];static int rp;float e=rv[rp];s+=e*.5f;rv[rp]=CLAMP(s,-2,2)*.55f;if(++rp>=LEN(rv))rp=0;} // 広間の響き
    float y=m+s*sv_;y=y/(1+fabsf(y)*.35f);
    o[i]=(s16)(CLAMP(y,-1,1)*32000);
  }
}
/* 音声サーバーの返事を待つ間も画面を止めないよう、別スレッドで開く */
static int opener(void*u){(void)u;
  SDL_AudioSpec w={0},g;w.freq=SR;w.format=AUDIO_S16SYS;w.channels=1;w.samples=512;w.callback=cb;
  if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){SDL_AudioDeviceID d=SDL_OpenAudioDevice(NULL,0,&w,&g,0);if(d){SDL_PauseAudioDevice(d,0);dev=d;}}
  SDL_AtomicSet(&busy,0);return 0;
}
void audio_init(void){SDL_AtomicSet(&busy,1);SDL_Thread*t=SDL_CreateThread(opener,"shionari-audio",NULL);if(t)SDL_DetachThread(t);else SDL_AtomicSet(&busy,0);}
int audio_quit(void){if(SDL_AtomicGet(&busy))return 0;if(dev)SDL_CloseAudioDevice(dev);dev=0;return 1;} /* 0=まだ開いている最中 */
void music(int a){want=a;}
