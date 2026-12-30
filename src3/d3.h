// 戦い: 世界は横X・高さY・奥Z。1単位は480x270 の画面の1ドット。戦いの計算は2人を結ぶ線の上で行う
#pragma once
#include "game.h"
#define ROUND 460.f /* 動ける円の半径 */
#define WALL 720.f
typedef struct{float x,y,z;}V3;
typedef struct{float x,y,z,yaw,s,c,f,hor,ps,pc;}Cam; /* ps,pc: 見下ろす角の sin,cos  */
extern Cam cam;extern float zb[W*H];
int proj(V3 p,float*sx,float*sy,float*z); /* 0: 後ろ */
typedef struct{V3 p;float yaw,lat,roll,rollg,tw,vyaw;V3 rh[12],rt[12];float ra[12];int rn;V3 hand,tip,hand2;u32 rc;
  float lp[2],flex[2],bank,look,swy,swv,yv,lx,arm,hip,spin;int spint;V3 tip2;float wl,wr;int dual;float fly;}Body; /* 膝の曲げ、体の傾き、首の向き、髪と裾の遅れ、前傾、腕の振り、骨盤、一回転 */
extern Body bp,bb;extern float you_sz; /* 主人公の大きさの倍率 */
void ribbon_tick(Body*,int on,u32 c);void ribbon_draw(Body*);
void scene_make(int);
V3 at_line(float x,float y); /* 線上の位置 → 世界 */
void shots_tick(void);void shots_draw(void);
void part_w(int k,V3 p,V3 v,int life,u32 c,float r);Shot*shot_at(int k,V3 p,int dmg,float post);V3 shot_pos(int i),shot_vel(int i);
/* ---- cast3.c: 床を使う技と大技 ---- */
enum{HZ_SUN=1,HZ_PETAL,HZ_LASER,HZ_TAIL,HZ_STAR,HZ_SLAM,HZ_BEAM,HZ_GALE,HZ_REAP}; /* HZ_SLAM: 黒い大斧が落ちる帯。a: 向き r1: 長さ w: 幅の半分 */
#define NHZ 32
/* HZ_GALE: 斧が放つ黒い衝撃波。wind で放たれ、a の向きへ1フレームに GALE_V 進む。w: 幅の半分  r1: 高さ  r0: もう当たった
   HZ_REAP: 黒い大斧の横薙ぎが届く所。当たりは boss.c が決め、ここは床の印と、通った跡だけ。w: 振る向き */
#define GALE_V 17.f
#define LOCK 10 /* 光線の狙いが固まってから出るまで */
/* 太陽の紋章 (HZ_SUN): 半径 r1。描き終わると燃え上がり、SUN_B の間は踏むと焼かれ、消えた後は焦げ跡だけが残る */
#define SUN_B 96
/* 花びらの道 (HZ_PETAL): 相手の足元 p から a の向きへ、w の側へ曲がりながら並ぶ。端から PT_S ごとに爆ぜる。r0!=0: 遠い端から */
#define PT_N 11
#define PT_S 4
#define PT_R 34.f
/* HZ_STAR: 髪飾りと同じ四芒星。r1: 先までの長さ a: 向き s[0].x: 音を出す1本 */
typedef struct{int k,t,wind,life,dmg;V3 p,s[3];float r0,r1,a,w;}Haz;
/* 分身: 本体から分かれ、構えてから突っ込んで斬る */
#define NCL 4
/* ジェミニの第三段階に張られる紫の糸。hit: 踏まれて揺れる残り */
#define NWI 10
typedef struct{V3 a,b;float hit;}Wire;extern Wire wire[NWI];extern float wire_on;V3 wire_pt(const Wire*,float u);
extern int perch; /* 糸に乗っている。その間は横へ流れない */V3 perch_at(void);
/* オーラの猫: 糸の上から順に飛びかかる。弾けず守れない。lock: 狙いを固めてから当たるまで */
#define NCAT 8
#define CAT_LOCK 28
typedef struct{int on,t,wind,dmg,hit;V3 from,to,p;float yaw,pitch;}Cat;extern Cat cat[NCAT];
typedef struct{int on,t,wind,s,dmg,done,twin,left,wire,stars;/* wire: 糸の上から来る  stars: 斬りかかる前に投げる星の残り  twin: 半透明でない双子。1 現れた所 2 戦っている  left: 残りの斬り */float post,side;V3 from,at;Body b;Rig r;}Clone;
extern Body mist;extern int mist_t; /* 消えた所に残る影と、薄れるまで */
#define MIST 28
/* グロック。投げた斧: leg 0 行き 1 戻りながら主人公へ 2 手元へ。past: 主人公を通り過ぎてからの長さ */
typedef struct{int on,t,leg,past,hit,cue,dmg;V3 p,v;float spin;}Axe;extern Axe axe;
#define AXE_R 32.f
#define AXE_V 8.2f
/* 斧を持って回る突進。dash: 突っ込んでいる k: 風の強さ */
typedef struct{int on,t,n,dash,done,past,dmg;float a,k;}Whirl;extern Whirl whirl;
#define WHL_R 52.f
#define WHL_V 12.5f
/* 眷属のコウモリ。ch: 黒い弾を溜めている残り */
typedef struct{V3 p;float yaw,on;int ch;}Fam;extern Fam fam[2];
/* コウモリの群れになって a から b へ渡る */
#define FLK 26
typedef struct{int t;V3 a,b;}Flock;extern Flock flock;extern float dark_k; /* 斧を包む黒いオーラの大きさ */
/* 白いオーラの竜 (GPT)。頭が飛び、体は後を追う。mode 0 舞い上がる 1 狙う所へ回る 2 睨む 3 突っ込む。fade: 消えていく残り */
#define DGN 40
#define DGL 11.f /* 体の節の間 */
#define DGR 46.f /* 頭に触れる広さ */
#define DGV 14.f
typedef struct{int on,t,n,mode,past,done,cue,dmg;V3 p,v,to,s[DGN];float k,a;}Dragon;extern Dragon dragon;
/* 杖の先から戦場の端まで伸びる光の刃。k: 伸び具合 yaw,el: 向きと仰角 tr: 通った跡 fall: 縦に落ちる向きが固まった */
#define HTR 12
typedef struct{float k,yaw,el,a;int sw,hold,s,n,lit;struct{V3 h;float yaw,el;}tr[HTR];}Halo;extern Halo halo;V3 halo_dir(float yaw,float el);
#define HALO_W 24.f /* 縦の刃の、当たる幅の半分 */
int halo_hit(int s);
/* 左腕を包む白いオーラの竜の腕 (GPT)。k: 大きさ yaw,el: 腕の向き s: 振りの種類 act: 攻めている (第三段階は、攻めていない間も小さく残る) */
#define CLAW_K .46f /* 構えている間の大きさ */
typedef struct{float k,yaw,el,a,b;int hold,s,n,act;struct{V3 h;float yaw,el;}tr[8];}Claw;extern Claw claw;
/* 口から撃つ光線 (HZ_BEAM): s[0] から s[1] へ床を焼きながら走る。w: 幅の半分 */
#define BM_W 27.f
#define BM_T 16 /* 焼き終わるまで */
extern int roar_t;extern V3 roar_at;V3 mouth(void);V3 beam_at(const Haz*h); /* 光線の先が、いま床に当たる所 */
/* 橙のオーラの剣 (クロードの第三段階)。斬った所に残り、ECHO_T の後に同じ太刀筋で斬る。弾けて、守れる */
#define NEC 5
#define ECHO_T 30
typedef struct{int on,t,s,dmg,reach,arc;float post;Body b;Rig r;}Echo;extern Echo echo_[NEC];void echo_tick(void);
extern Clone clone[NCL];extern int clone_par;void clone_tick(void);extern float cam_uy,cam_up; /* 右スティックで足したカメラの向きと見下ろし */
extern Haz haz[NHZ];extern int wide; /* 全体攻撃の間、カメラを引いておく残り */extern int warp_home;extern V3 warp_p;/* 瞬間移動の行き先 */
void cast3(int c,int dmg,float post);void haz_clear(void);void haz_tick(void);void haz_draw(void);int haz_in(const Haz*,float x,float z);V3 petal_at(const Haz*,int i);int petal_due(const Haz*,int i);int petal_ok(const Haz*,int i);int haz_live(const Haz*); /* まだ痛いか */
/* GPT の巨大化する尾。tail_on: 大きくなり具合 (0..1)、tail_l: 長さ、tail_pt: 根元 0 から先 1 までの位置 */
extern float tail_on,tail_l;V3 tail_pt(float f);extern int fx_raw; /* 1: 相手の色に置き換えない */
