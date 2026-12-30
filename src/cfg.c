// 乱数と、設定・記録の保存 
#include "game.h"
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(p,m) _mkdir(p)
#define BASE getenv("APPDATA")
#define SUB ""
__declspec(dllimport) int __stdcall MoveFileExA(const char*,const char*,unsigned long);
static int put(const char*a,const char*b){return MoveFileExA(a,b,1);} /* Windows の rename は、ある物を置き換えられない */
#else
#define BASE getenv("HOME")
#define SUB "/.local/share"
#define put rename
#endif
Cfg sv;u32 rng=2463534242u;
float rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return (rng>>8)/16777216.f;}
float rr(float a,float b){return a+(b-a)*rnd();}
static void path(char*o,size_t n){const char*x=getenv("XDG_DATA_HOME"),*h=BASE;if(x&&*x)snprintf(o,n,"%s/%s",x,app_dir);else snprintf(o,n,"%s" SUB "/%s",h?h:".",app_dir);}
#define MAGIC 0x53484f31u
void cfg_load(void){
  char p[600],q[640];path(p,sizeof p);snprintf(q,sizeof q,"%s/config",p);keys_reset(0);keys_reset(2);Cfg c;memset(&c,0,sizeof c);FILE*f=fopen(q,"rb");int ok=f&&fread(&c,1,sizeof c,f)>=CFG_OLD&&c.magic==MAGIC;if(f)fclose(f);
  if(ok){sv=c;sv.full=!!sv.full;sv.shake=!!sv.shake;sv.preset&=1;for(int i=0;i<KA_N;i++)if(!sv.kb[i]){memcpy(sv.kb,kbind,KA_N);memcpy(sv.pb,pbind,KA_N);} /* 壊れた割り当ては既定へ */sv.diff=MIN(sv.diff,2);sv.sfx=MIN(sv.sfx,10);sv.mus=MIN(sv.mus,10);sv.inf&=1;sv.lite&=1;sv.lang=sv.lang<LANG_N?sv.lang:0;sv.got&=15;for(int i=0;i<4;i++)if(sv.run[i])sv.got=15;if(sv.wear>FO_N||!OWN_WEAR(sv.wear))sv.wear=0;if(sv.weap>1)sv.weap=1;if(!OWN_WEAP(sv.weap))sv.weap=0;if(sv.shield>1||!OWN_SHIELD(sv.shield))sv.shield=0;if(sv.hat>2||!OWN_HAT(sv.hat))sv.hat=0;memcpy(kbind,sv.kb,KA_N);memcpy(pbind,sv.pb,KA_N);}
  else{memset(&sv,0,sizeof sv);sv.magic=MAGIC;sv.diff=1;sv.shake=1;sv.sfx=7;sv.mus=5;memcpy(sv.kb,kbind,KA_N);memcpy(sv.pb,pbind,KA_N);}
  vol_sfx=sv.sfx;vol_mus=sv.mus;snd_kind=sv.snd=sv.snd>2?0:sv.snd;if(sv.foe>=FO_N)sv.foe=0;foe=sv.foe;}
void cfg_save(void){
  char p[600],q[640],t[650];path(p,sizeof p);for(char*s=p+1;*s;s++)if(*s=='/'){*s=0;mkdir(p,0755);*s='/';}mkdir(p,0755);snprintf(q,sizeof q,"%s/config",p);snprintf(t,sizeof t,"%s.tmp",q);
  FILE*f=fopen(t,"wb");if(!f)return;int ok=fwrite(&sv,sizeof sv,1,f)==1;if(fclose(f))ok=0;if(ok)put(t,q);else remove(t);}
