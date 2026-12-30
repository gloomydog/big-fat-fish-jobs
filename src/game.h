// 大肥魚のお仕事: 全体で共有する型と関数
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef int8_t s8;typedef int16_t s16;
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define CLAMP(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
#define LEN(a) ((int)(sizeof(a)/sizeof*(a)))
#define PI 3.14159265f
#define W 480
#define H 270
#define FW W
#define FH H
#define GY 216          /* 床の高さ */
#ifndef ARENA
#define ARENA 1200      /* 戦場の幅 */
#endif
#define SGN(v) ((v)<0?-1:1)
/* ---- gfx.c ---- */
typedef struct{u32*p;int w,h,ox,oy;}Surf;
extern Surf scr,*T;extern int ga,shade;extern const u8 bayer[4][4];
u32 mix(u32,u32,int);void rectf(float,float,float,float,u32);void recta(float,float,float,float,u32,int);void frame(float,float,float,float,u32);void px(float,float,u32);
void ell(float,float,float,float,u32);void limb(float,float,float,float,float,float,u32);void line(float,float,float,float,float,u32);void quad(float,float,float,float,float,float,float,float,u32);void tri(float,float,float,float,float,float,u32);
void dot(float,float,float,u32,int);void spark(float,float,float,float,u32,int);void glow(float,float,float,u32,int);void ring(float,float,float,float,u32,int);
float text(float,float,const char*,u32);float texts(float,float,const char*,u32);float textw(const char*);void textc(float,float,const char*,u32);void textbig(float,float,const char*,float,u32,int);
/* ---- audio.c ---- */
enum{SF_SWING,SF_HEAVY,SF_HIT,SF_PARRY,SF_CLASH,SF_BLOCK,SF_HURT,SF_JUMP,SF_DASH,SF_BOLT,SF_PAGE,SF_FIRE,SF_WATER,SF_WHALE,SF_ELEC,SF_PERIL,SF_CUE,SF_BREAK,SF_KILL,SF_STOMP,SF_CRASH,SF_MENU,SF_OK,SF_NO,SF_HEAL,SF_DEATH,SF_RISE,SF_WIN,SF_BLINK,SF_STEP,SF_CHARGE,SF_LASER};
extern int vol_sfx,vol_mus,snd_kind; /* snd_kind: 0 標準 1 重厚 2 電子 */void sfx(int);void sfxk(int,float);void music(int);void audio_init(void);int audio_quit(void);
/* ---- lang.c ---- */
const char*tr(const char*ja); /* いまの言葉に訳す。文字を描く関数は中で通すので、書式の文と、文に埋め込む語だけ、自分で通す */
/* ---- keys.c ---- */
enum{B_L=1,B_R=2,B_U=4,B_D=8,B_JUMP=16,B_ATK=32,B_PARRY=64,B_DODGE=128,B_HEAL=256,B_SKILL=512,B_MENU=1024,B_OK=2048,B_BACK=4096};
enum{KA_JUMP,KA_ATK,KA_PARRY,KA_DODGE,KA_HEAL,KA_SKILL,KA_MENU,KA_L,KA_R,KA_U,KA_D,KA_N};
#define PAD_L2 100
#define PAD_R2 101
#define PAD_N 102
enum{PT_PS5,PT_PS4,PT_XB,PT_SW,PT_GEN,PT_N};
extern u8 kbind[KA_N],pbind[KA_N];extern int key_cap,pad_auto,use_pad;extern float stick_x,stick_y;extern int stick_c; /* 右スティック (-1..1) と、その押し込み */extern const char*const ka_name[KA_N];
void keys_reset(int);u32 key_bits(int);u32 pad_bits(int);int key_capture(int,int);const char*bind_name(int,int);
/* ---- game.c ---- */
enum{G_TITLE,G_PLAY,G_PAUSE,G_SET,G_KEYS,G_PRAC,G_FOE,G_STAGE,G_GEAR,G_DEAD,G_NEXT,G_WIN}; /* G_FOE: 稽古の相手選び  G_STAGE: その相手と、何をするか  G_GEAR: 装備  G_NEXT: 勝ち抜きの、次の相手へ移る間 */
typedef struct{u32 magic;u8 full,diff,shake,sfx,mus;u8 kb[KA_N],pb[KA_N];u32 best[3];u8 cleared,preset,snd,lang,rsv[12];u32 best2[3][3];u8 foe,cleared2[3];u32 run[4];u8 inf,lite,got,wear,weap,hat,shield,rsv2;}Cfg; enum{LANG_EN,LANG_ZH,LANG_JA,LANG_N}; /* lang: 言葉。前の設定では 0 なので、既定の英語になる */
/* best2 から後ろは best2,cleared2: ジェミニ・GPT・グロックの記録、foe: 稽古の相手、run: 勝ち抜きの最速 (難易度ごと)、inf: インフェルノ、lite: 軽量モード、got: 手に入れた服 (相手ごとのビット)、wear: 着ている服 (0 元の服、1+相手)、weap: 0 しゃもじ 1 トライデント、hat: 1 おひつ 2 兜、shield: 0 盥 1 盾 */
#define CFG_OLD 48 /* 相手を選べるようになる前の長さ */
_Static_assert(sizeof(Cfg)==124&&__builtin_offsetof(Cfg,lang)==47,"保存した設定と記録が読めなくなる");
extern Cfg sv;extern int gstate,quit_flag;extern u32 in_held,in_press,frameno,rng;extern float camx,camy;
extern int hitstop,slowmo;extern float shake_;
extern const char*const app_dir,*const app_title;void project(float x,float y,float*sx,float*sy);float rnd(void);float rr(float,float);
void game_tick(void);void game_draw(void);void apply_settings(void);void apply_lang(void);void cfg_load(void);void cfg_save(void);
void fight_start(int prac);void quake(float);void stop_(int);void punch(float zoom);
/* 勝ち抜き。run_i: 何人目か (0-3、-1 は勝ち抜きでない)  run_lv: 戦いの間で一番低かった難易度。3 (インフェルノ) なら、倒しても回復しない */
#define LV (sv.inf?3:sv.diff)
extern int run_i,run_lv,run_df,run_hu;extern u32 run_t;extern const u8 run_ord[4];void run_start(void);void run_retry(void);
/* 装備。小物は勝ち抜きの記録があれば持っている: おひつ=やさしい トライデント=ノーマル 盾=ハード 兜=インフェルノ */
#define OWN_WEAR(w) (!(w)||(sv.got>>((w)-1)&1))
#define OWN_WEAP(w) (!(w)||sv.run[1]!=0)
#define OWN_SHIELD(s) (!(s)||sv.run[2]!=0)
#define OWN_HAT(h) (!(h)||sv.run[(h)==2?3:0]!=0)
#define ATK_K (1+(sv.weap?.10f:0)+(sv.hat==2?.05f:0))
#define DEF_K (1-(sv.hat?.05f:0)-(sv.shield?.05f:0))
enum{GOT_HAT=16,GOT_TRI=32,GOT_SHIELD=64,GOT_HELM=128};extern int run_got; /* 直前の戦いで手に入れたもの。下の4ビットは服、上は難易度の順 */
extern int prac,justs;extern u32 ftime;extern int deflects,hurts;
/* ---- rig.c: 部品を関節で動かす ---- */
/* 角度は度。腕: 0=下 90=前 180=上。武器: 0=前 90=上 -90=下。lean/head: +で前へ */
typedef struct{float x,cr,lean,head,a1,f1,w1,a2,f2,w2,l1,l2,turn,sq;}Pose;
#define PN ((int)(sizeof(Pose)/4))
Pose plerp(Pose,Pose,float);float ein(float),eout(float),esm(float);
typedef struct{Pose p,from;float hair,hairv,step,fl,kx,kxv,kl,klv,ks,ksv;int flc,face;struct{float x0,y0,x1,y1;}tr[12];int trn;float hx1,hy1,hx2,hy2,tx,ty;}Rig;
Pose pover(Pose,Pose,float);void rig_tick(Rig*,float vx,float vy);void rig_kick(Rig*,float x,float lean,float sq);
/* ---- fx.c ---- */
enum{P_SPARK,P_DROP,P_PETAL,P_PAGE,P_GLOW,P_RING,P_LINE,P_SMOKE,P_SLASH};
void part(int,float x,float y,float vx,float vy,int life,u32 c,float r);
void fx_parry(float,float,int);void fx_block(float,float);void fx_slash(float x,float y,float r,float a0,float a1,int life,u32 c);void fx_hit(float,float,int);void fx_splash(float,float,int);void fx_petals(float,float,int);void fx_burst(float,float,u32,int);
void fx_tick(void);void fx_draw(int layer);void fx_clear(void);void say(const char*who,const char*s,int);void popup(float,float,const char*,u32);
enum{J_NONE,J_BOLT,J_PAGE,J_WAVE,J_FLOWER,J_STRIKE,J_RING,J_ORB,J_HARP,J_BACK,J_SPOUT,J_DARK};
typedef struct{u8 k,own;float x,y,vx,vy;int t,life,dmg;float post,a;}Shot;
#define NSH 48
extern Shot sh[NSH];Shot*shot(int,float,float,float,float,int life,int dmg,float post);
/* ---- player.c ---- */
enum{PS_MOVE,PS_ATK,PS_DODGE,PS_HURT,PS_BREAK,PS_HEAL,PS_THROW,PS_SPOUT,PS_KILL,PS_DEAD,PS_CAUGHT,PS_RISE};
typedef struct{float x,y,vx,vy,hp,post;int st,t,face,combo,inv,pt,pwin,guard,spam,buf,buft,flasks,tide,revive,air,over,charge,hitdone,recoil,alt,late,dir,stomp,rip,chain,dj,flip,dcd,bnc;float ghost;Rig r;}Player;
extern Player P;
enum{K_NORM,K_THRUST,K_SWEEP,K_GRAB,K_SHOT,K_FIRE,K_BOLT_,K_WAVE_,K_LOW};/* K_LOW: 跳ぶ以外に答えの無い、床すれすれの投げ斧 */
enum{R_MISS,R_HIT,R_GUARD,R_PARRY,R_EVADE,R_STOMP,R_JUST};
void player_init(void);void player_tick(void);int player_struck(int kind,float dmg,float post,float x);void player_reset_phase(void);
#define HPMAX 100.f
#define POMAX 100.f
/* ---- boss.c ---- */
enum{BS_INTRO,BS_IDLE,BS_ATK,BS_OPEN,BS_CLASH,BS_BREAK,BS_KILLED,BS_PHASE,BS_END,BS_CAUGHT};
typedef struct{float x,y,vx,vy,hp,hpmax,post;int st,t,face,life,phase,mv,hi,ht,len,guardn,open,calm,cool,last,last2,flash,danger,blink,hits,hot,tx;float ghost,want;Rig r;u8 fired,hover,airhit,mode;int mt;float side;int parry,chain,slip,slipt;}Boss; /* slip,slipt: 身をかわす向きと残り (ジェミニ) */ /* hover: 宙に浮いている */
extern Boss B;
void boss_init(int);void boss_tick(void);void boss_poke(float dmg,float post,int heavy);void boss_parried(float post);void boss_deflect_shot(float);void boss_break(void);void boss_killed(void);extern int long_sword; /* 長い剣: 当たり判定も刃先まで届く */int boss_far(int m);int boss_has(int);extern int foe_parries; /* 敵に弾かれた回数 */int boss_warps(void);extern int stage_sel; /* 稽古で1つの段階だけを戦う: 1-3、0 は三段階の通し */int boss_moves(void);const char*boss_mvname(int);int boss_mvphase(int);
/* 立体の技。boss_cast を通して 3D 側 (src3/cast3.c) が形にする */
enum{C3_FAN=14,C3_RAIN,C3_RING,C3_SUN,C3_PETAL,C3_HOME,C3_SIDE,C3_RISE,C3_DIVE,C3_LASER,C3_FLASH,C3_CLONE,C3_TAIL,C3_STAR,C3_NOVA,C3_FADE,C3_WIRE,C3_LAND,C3_CATS,C3_TWIN,C3_AXE,C3_WHIRL,C3_DARK,C3_SLAM,C3_BATS,C3_TRIO,C3_DRAGON,C3_CLAW,C3_ROAR,C3_ECHO,C3_GALE,C3_REAP};extern int echo_reach,echo_arc; /* C3_ECHO: 橙の剣。なぞる振りの、届く距離と幅 */extern int boss_hold; /* 投げた斧が戻る・旋風が止むまで、技を先へ進めない */
enum{MD_PRESS,MD_CIRCLE,MD_RUSH,MD_AWAY}; /* 構え中の動き: 詰める・回り込む・駆け込む・離れる */
#define S_CROSS 13 /* 二刀の十字 */
#define S_TAIL 14 /* 巨大化した尾で一周払う */
#define S_WIDE 15 /* 戦場の端まで伸ばした光の刃 (GPT) の横薙ぎ */
#define S_FALL 16 /* 同じ刃の縦薙ぎ */
#define S_CLAW 17 /* 竜の左腕で横から薙ぐ */
#define S_BACK 18 /* 逆へ払い返す */
#define S_SLAM 19 /* 上から叩きつける */
#define CLAW_L 150 /* 竜の左腕の長さ */
#define HALO_L 1000 /* 光の刃の長さ */
#define STAR_V 12.5f /* 星投げの速さ */
void boss_fall(void);
#define TAIL_W 28 /* 戦場を払う巨大な尾: 引いて溜めてから振り始めるまで */
#define TAIL_S 24 /* 端から端まで振り抜く長さ。真ん中で主人公を通る */
#define TAIL_T (TAIL_W+TAIL_S)
/* 戦う相手。技・武器・色・台詞が変わる */
enum{FO_CLAUDE,FO_GEMINI,FO_GPT,FO_GROK,FO_N};
extern int foe;extern const char*const foe_name[FO_N],*const foe_title[FO_N];
/* 光や粒の橙を、相手の色に置き換える。青 (主人公) と、危の赤はそのまま */
static inline u32 tone(u32 c){int r=c>>16&255,g=c>>8&255,b=c&255;if(!foe||r<=b+16||(r>=250&&g<0x78))return c;
  static const u32 lo[FO_N]={0,0x8a5cff,0xb49cf4,0xc87808},hi[FO_N]={0,0x62d0ff,0xf0eaff,0xffe04a};u32 a=0,l=lo[foe],h=hi[foe];int t=CLAMP((g-0x60)*256/0x80,0,256),w=b*200/MAX(r,1);
  for(int s=0;s<24;s+=8){int x=(int)(l>>s&255),y=(int)(h>>s&255);x+=(y-x)*t/256;x+=(255-x)*w/256;a|=(u32)(x*r/255)<<s;}return a;}
extern float perch_h;float boss_quick(void); /* 足の速さの倍率 */
#define FLYING (B.phase==2&&(foe==FO_CLAUDE||foe==FO_GPT)) /* 第三段階: 歩かずに宙を滑る */
extern int parry_free;
#define REAP_R 214 /* 黒い大斧の横薙ぎが届く距離 */
#define REAP_D 1 /* 横薙ぎの向き */
#define SLAM_X 54 /* 黒翼の断頭の3・4撃目に足す間の、長い方の端 (フレーム) */
#define DODGE_GAP 33 /* 回避を出してから、次の回避を出せるまで (フレーム) */
#define WALK3 1.6f /* 歩く速さ */
#define S_SPIN 12 /* 一回転の薙ぎ */
Pose boss_swing(int s,int t,int w); /* 分身の姿勢 */
extern void(*boss_cast)(int c,int dmg,float post);
extern int prac_mv;extern float(*boss_aim)(void);extern int(*boss_halo)(int s);int boss_sw(void);int boss_red(void);int boss_trail(void);int boss_next(int*,int*);int player_swing(void);int player_combo(void);extern const float df_dmg[3],df_post[3];extern const int df_win[3],df_just[3];
/* ---- bg.c / ui.c ---- */
void bg_make(int);u32 bg_tex(int x,int y);
void ui_tick(void);void ui_draw(void);void ui_pause(void);void hud_draw(void);void ui_open(int);
