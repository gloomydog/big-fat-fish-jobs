// クロード: 貴族の剣と魔導書。技は「振りの列」で書く。1つの振り = 溜めの長さ、種類、間合い、威力、踏み込み
#include "game.h"
Boss B;int prac_mv,foe_parries,foe;
const float df_dmg[3]={.32f,.49f,1.f},df_post[3]={.56f,.86f,1.25f};const int df_win[3]={19,14,9},df_just[3]={13,10,7};
#define PO(x,cr,ln,hd,a1,f1,w1,a2,f2,w2,l1,l2) {x,cr,ln,hd,a1,f1,w1,a2,f2,w2,l1,l2,0,1}
static const Pose
 idle=PO(0,0,1,0,18,66,38,34,84,4,6,-8),walk=PO(0,1,6,-2,10,56,30,30,80,2,0,0),guardp=PO(-3,2,-4,-2,64,112,96,10,70,8,-12,16),
 openp=PO(2,5,18,10,24,18,-62,4,40,-20,26,-22),clash=PO(-6,2,-16,-6,120,146,128,20,64,16,18,-14),brk=PO(0,14,26,20,-4,14,-100,0,14,-40,30,-26),
 bow=PO(0,3,30,12,-20,40,-140,30,96,4,10,-8),rise=PO(0,-2,-8,-12,-40,-20,-60,120,150,10,8,-10),grabhold=PO(4,0,6,-6,-20,10,-70,110,130,-14,20,-16),parryp=PO(7,3,10,-3,112,138,62,14,58,4,26,-22),flyp=PO(0,0,8,-5,4,48,18,26,70,0,-8,-26),sit=PO(0,17,4,14,4,40,-150,10,60,6,64,54);
/* 相手ごとの構え: 立つ・動く・受ける・弾く */
static const Pose stance[FO_N][4]={{{0}},
 {PO(0,7,15,-9,34,92,30,30,96,20,16,-20),PO(0,7,30,-20,-22,18,-20,-20,20,0,0,0),PO(-5,8,-2,2,70,128,100,60,120,70,-14,22),PO(5,6,12,-6,104,134,70,60,110,40,28,-22)},
 {PO(0,0,0,0,26,72,76,10,34,0,5,-7),PO(0,1,8,-4,20,64,60,-14,10,0,0,0),PO(-3,2,-5,0,70,108,104,40,86,0,-12,16),PO(7,2,9,-3,108,132,66,-10,26,0,26,-20)},
 {PO(0,3,5,0,30,76,66,30,60,0,14,-16),PO(0,4,14,-6,16,52,40,30,60,0,0,0),PO(-4,5,-4,0,64,104,112,30,60,0,-14,20),PO(8,5,12,-4,104,126,70,30,60,0,30,-26)}};
enum{S_OH,S_RISE,S_SIDE,S_THRUST,S_LOW,S_CAST,S_GRAB,S_LEAP,S_STEP,S_LIFT,S_FLICK,S_BIG,S_SPIN_,S_CROSS_,S_TAIL_,S_WIDE_,S_FALL_,S_CLAW_,S_BACK_,S_SLAM_,S_N};_Static_assert(S_SPIN_==S_SPIN&&S_CROSS_==S_CROSS&&S_TAIL_==S_TAIL&&S_WIDE_==S_WIDE&&S_FALL_==S_FALL&&S_SLAM_==S_SLAM,"振りの並び");
static const Pose sw[S_N][2]={
 {PO(-3,-1,-10,-4,158,190,146,20,70,10,-10,16),PO(9,4,20,-4,62,52,-40,-10,30,0,32,-30)},
 {PO(-4,5,12,0,-36,-14,-128,40,84,4,14,-20),PO(8,-1,-6,-6,128,140,74,10,44,10,28,-26)},
 {PO(-5,1,-8,2,-54,30,176,46,90,4,-10,18),PO(10,3,14,-6,92,92,-4,-14,24,0,32,-32)},
 {PO(-9,5,-4,2,-70,40,4,62,88,6,-20,26),PO(18,5,24,-10,90,92,0,-24,10,-8,46,-42)},
 {PO(-4,8,16,2,-20,-30,-150,50,84,0,24,-28),PO(10,9,26,2,48,58,-14,10,50,6,42,-38)},
 {PO(-4,0,-6,-2,-20,10,-40,70,116,-18,-8,12),PO(6,1,10,-4,-34,-10,-50,92,96,14,22,-20)},
 {PO(-6,1,-10,-6,-40,-10,-60,128,156,-10,-12,18),PO(14,3,20,-6,-46,-20,-70,92,92,20,38,-34)},
 {PO(0,-2,-6,-4,160,186,120,30,70,0,40,-30),PO(8,8,28,-2,50,40,-62,-6,30,0,40,-36)},
 {PO(0,3,14,-4,-20,10,-30,30,70,0,34,-34),PO(0,1,-6,0,10,40,20,40,80,4,-12,18)},
 {PO(0,-1,-8,-10,-30,-10,-70,140,160,4,8,-10),PO(0,0,-10,-14,-36,-14,-76,152,168,10,10,-12)},
 {PO(-2,2,4,0,130,60,120,30,80,4,8,-14),PO(8,3,14,-4,80,96,12,0,40,0,28,-26)},
 {PO(-10,3,-16,-6,170,204,168,10,60,10,-18,26),PO(16,8,30,-4,52,40,-58,-20,16,-6,50,-44)},
 {PO(-6,6,10,2,-50,20,150,50,96,4,-18,26),PO(8,4,12,-4,94,94,0,-24,20,0,30,-34)},
 {PO(-8,2,-14,-6,150,196,160,30,70,0,-14,22),PO(14,5,24,-4,56,46,-46,-10,30,0,42,-38)},
 {PO(-4,1,14,-4,40,96,84,-30,0,0,7,-10),PO(4,1,18,-8,70,110,96,-50,-20,0,12,-13)},
 {PO(-7,4,-6,2,-50,30,150,40,80,4,-16,24),PO(12,5,16,-6,92,92,0,-24,20,0,36,-34)},
 {PO(-8,2,-16,-8,158,186,150,30,70,0,-14,22),PO(14,6,24,-4,70,72,0,-10,30,0,42,-38)},
 {PO(-7,4,-4,2,10,40,20,-50,30,0,20,-18),PO(14,5,18,-6,-20,10,-30,90,92,0,-36,34)},
 {PO(-5,4,6,2,0,30,10,70,96,0,-16,20),PO(12,4,14,-4,-24,10,-36,80,90,0,34,-32)},
 {PO(-8,0,-16,-10,-10,20,-10,160,184,0,18,-22),PO(16,9,32,-2,-30,0,-40,56,50,0,-44,46)}}; /* 最後の2つは、戦場の端まで伸びる光の刃の横と縦 */
enum{C_NONE,C_SL,C_TH,C_SW,C_GR,C_BOLT,C_PAGE,C_FLOWER,C_WAVE,C_STRIKE,C_LEAP,C_BLINK,C_BACK,C_ORBS};
typedef struct{u8 s,c;s16 wind,reach;u8 dmg,post;s16 lunge;}Hit;
typedef struct{const char*name;u8 ph,w;s16 lo,hi,rec;Hit h[12];}Move;
#define SL(s,w,r,d,p,l) {s,C_SL,w,r,d,p,l}
static const Move mv[]={
 {"二連の礼",0,10,0,120,44,{SL(S_OH,34,86,13,16,40),SL(S_RISE,24,86,13,16,30)}},
 {"円舞五連",0,9,0,120,56,{SL(S_SIDE,36,86,11,13,40),SL(S_RISE,19,86,10,12,24),SL(S_OH,19,86,10,12,24),SL(S_SIDE,30,86,11,13,30),SL(S_BIG,42,92,18,22,46)}},
 {"焦らしの一太刀",0,7,0,130,52,{SL(S_BIG,62,96,24,30,60)}},
 {"危・貫く陽光",0,8,60,220,58,{{S_THRUST,C_TH,46,112,26,30,120}}},
 {"危・裾払い",0,7,0,110,54,{{S_LOW,C_SW,44,96,22,26,46}}},
 {"跳び退き陽弾",0,6,0,120,34,{{S_STEP,C_BACK,18,0,0,0,0},{S_CAST,C_BOLT,30,0,9,12,0},{S_CAST,C_BOLT,24,0,9,12,0},{S_CAST,C_BOLT,24,0,9,12,0}}},
 {"疾走の礼剣",0,9,120,400,48,{SL(S_SIDE,42,92,14,17,230),SL(S_OH,22,88,12,15,30)}},
 {"頁の刃",1,8,90,400,36,{{S_CAST,C_PAGE,36,0,7,9,0},{S_CAST,C_PAGE,15,0,7,9,0},{S_CAST,C_PAGE,15,0,7,9,0},{S_CAST,C_PAGE,28,0,7,9,0},{S_CAST,C_PAGE,15,0,7,9,0},{S_CAST,C_PAGE,15,0,8,10,0}}},
 {"花陣",1,7,60,400,40,{{S_LIFT,C_FLOWER,30,0,18,18,0},{S_LIFT,C_FLOWER,26,0,18,18,0},{S_LIFT,C_FLOWER,26,0,18,18,0},SL(S_SIDE,48,92,14,17,190)}},
 {"剣気三閃",1,7,100,400,44,{{S_OH,C_WAVE,36,0,12,15,0},{S_RISE,C_WAVE,24,0,12,15,0},{S_BIG,C_WAVE,40,0,16,20,0}}},
 {"危・抱擁の書",1,6,0,170,64,{{S_GRAB,C_GR,52,82,30,20,90}}},
 {"舞い、貫く",1,8,0,130,60,{SL(S_RISE,30,86,11,13,40),SL(S_SIDE,18,86,11,13,26),{S_THRUST,C_TH,40,110,24,28,90}}},
 {"舞い、払う",1,7,0,130,58,{SL(S_OH,32,86,11,13,40),SL(S_FLICK,14,86,9,11,20),{S_LOW,C_SW,38,96,20,24,40}}},
 {"陽雷",2,7,0,400,50,{{S_STEP,C_BACK,18,0,0,0,0},{S_LIFT,C_STRIKE,30,0,24,20,0},{S_LIFT,C_NONE,50,0,0,0,0}}},
 {"落陽",2,7,60,400,56,{{S_LEAP,C_LEAP,58,64,20,24,0},SL(S_RISE,32,88,13,16,40)}},
 {"花隠れ",2,8,0,400,54,{{S_STEP,C_BLINK,20,0,0,0,0},SL(S_OH,24,88,12,15,20),{S_STEP,C_BLINK,18,0,0,0,0},SL(S_SIDE,24,88,12,15,20),{S_STEP,C_BLINK,18,0,0,0,0},{S_THRUST,C_TH,38,108,24,28,80}}},
 {"千弁万華",2,9,0,140,76,{SL(S_SIDE,36,88,10,11,44),SL(S_FLICK,14,88,8,9,18),SL(S_RISE,14,88,8,9,18),SL(S_OH,14,88,8,9,18),SL(S_SIDE,32,88,10,11,30),SL(S_FLICK,14,88,8,9,18),SL(S_RISE,14,88,8,9,18),SL(S_SIDE,22,88,10,11,24),SL(S_BIG,50,96,22,26,56)}},
 {"星詠みの頁",2,6,90,400,40,{{S_LIFT,C_ORBS,40,0,9,11,0},SL(S_SIDE,150,92,14,17,200),SL(S_OH,24,88,12,15,30)}},
 /* ここから、3D になってから足した技 */
 {"円月",0,8,0,150,56,{SL(S_SPIN,46,112,15,18,60),SL(S_SPIN,34,112,15,18,50)}},
 {"横滑りの礼",0,8,0,190,46,{{S_STEP,C3_SIDE,24,0,0,0,0},SL(S_SIDE,24,90,12,15,80),{S_STEP,C3_SIDE,22,0,0,0,0},SL(S_RISE,24,90,12,15,80)}},
 {"頁の扇",0,7,60,400,40,{{S_STEP,C_BACK,18,0,0,0,0},{S_CAST,C3_FAN,40,0,8,9,0},{S_CAST,C3_FAN,34,0,8,9,0},{S_CAST,C3_FAN,34,0,8,9,0},{S_CAST,C_NONE,64,0,0,0,0}}},
 {"三重の波紋",0,6,0,400,54,{{S_BIG,C3_RING,56,0,14,0,0},{S_OH,C3_RING,46,0,14,0,0},{S_BIG,C3_RING,46,0,14,0,0}}},
 {"危・二段貫き",1,7,60,260,62,{{S_THRUST,C_TH,46,112,20,24,140},{S_THRUST,C_TH,38,112,22,26,140}}},
 {"花の雨",1,7,60,400,44,{{S_LIFT,C3_RAIN,34,0,18,18,0},{S_LIFT,C3_RAIN,34,0,18,18,0},{S_LIFT,C3_RAIN,34,0,18,18,0},{S_LIFT,C_NONE,30,0,0,0,0}}},
 {"灼ける日輪",1,7,0,400,64,{{S_LIFT,C3_SUN,32,0,18,62,0},{S_LIFT,C3_SUN,42,0,18,62,0},{S_LIFT,C3_SUN,42,0,24,86,0},{S_LIFT,C_NONE,92,0,0,0,0}}}, // post: 描き終わるまで。長い1つは大きい
 {"花炎の連鎖",2,8,0,400,66,{{S_LIFT,C3_PETAL,40,0,20,0,0},{S_LIFT,C3_PETAL,64,0,20,0,0},{S_LIFT,C3_PETAL,64,0,20,0,0},{S_LIFT,C_NONE,88,0,0,0,0}}},
 {"落陽円舞",2,7,40,400,60,{{S_LEAP,C_LEAP,58,64,20,24,0},SL(S_SPIN,40,112,15,18,60),SL(S_BIG,40,96,20,24,56)}},
 {"天つ頁",0,8,40,400,52,{{S_LIFT,C3_RISE,36,0,0,0,0},{S_CAST,C3_FAN,34,0,7,8,0},{S_CAST,C3_FAN,34,0,7,8,0},{S_CAST,C_NONE,50,0,0,0,0},{S_LEAP,C3_DIVE,48,92,15,18,230}}},
 {"燕返し",1,8,40,400,58,{{S_LIFT,C3_RISE,32,0,0,0,0},{S_LEAP,C3_DIVE,42,92,14,16,230},{S_RISE,C3_RISE,26,0,0,0,0},{S_LEAP,C3_DIVE,38,92,14,16,230},{S_RISE,C3_RISE,26,0,0,0,0},{S_LEAP,C3_DIVE,46,92,20,22,230}}},
 {"双剣・乱れ舞",2,10,0,170,72,{SL(S_SIDE,36,90,9,10,60),SL(S_SIDE,16,90,8,8,26),SL(S_RISE,16,90,8,8,26),SL(S_RISE,16,90,8,8,26),SL(S_CROSS,36,94,13,15,60),SL(S_OH,20,90,8,9,30),SL(S_OH,16,90,8,9,30),SL(S_CROSS,42,96,18,22,70)}},
 {"双剣・独楽",2,8,0,260,64,{SL(S_SPIN,42,114,12,14,200),SL(S_SPIN,26,114,11,13,80),SL(S_SPIN,26,114,11,13,80),SL(S_CROSS,42,96,18,22,70)}},
 {"天墜",2,8,40,400,66,{{S_LIFT,C3_RISE,34,0,0,0,0},{S_LIFT,C3_RAIN,32,0,16,16,0},{S_LIFT,C3_RAIN,34,0,16,16,0},{S_CROSS,C3_DIVE,60,94,20,24,230}}},
 {"双剣・瞬き",2,12,0,400,66,{{S_STEP,C3_FLASH,20,0,0,0,0},SL(S_SIDE,26,92,9,10,40),{S_STEP,C3_FLASH,12,0,0,0,0},SL(S_RISE,23,92,9,10,40),{S_STEP,C3_FLASH,12,0,0,0,0},SL(S_OH,23,92,9,10,40),{S_STEP,C3_FLASH,12,0,0,0,0},SL(S_SIDE,23,92,9,10,40),{S_STEP,C3_FLASH,18,0,0,0,0},SL(S_CROSS,38,96,18,22,70)}},
 {"双剣・影渡り",2,10,0,400,64,{{S_STEP,C3_FLASH,20,0,0,0,0},SL(S_CROSS,30,94,12,14,50),{S_STEP,C3_FLASH,14,0,0,0,0},SL(S_SPIN,30,112,12,14,60),{S_STEP,C3_FLASH,16,0,0,0,0},{S_THRUST,C_TH,42,112,22,26,120}}},
 {"六花の分身",2,9,40,400,72,{{S_LIFT,C3_RISE,36,0,0,0,0},{S_LIFT,C3_CLONE,16,0,9,10,0},{S_LIFT,C3_CLONE,27,0,9,10,0},{S_LIFT,C3_CLONE,27,0,9,10,0},{S_LIFT,C3_CLONE,24,0,9,10,0},{S_LIFT,C3_CLONE,24,0,9,10,0},{S_LIFT,C3_CLONE,50,0,10,11,0},{S_CROSS,C3_DIVE,62,94,19,24,230}}},
};
/* ---- ジェミニ: 猫。両手の短剣で、細かく速く、横から裏から ---- */
#define TH_(w,r,d,p,l) {S_THRUST,C_TH,w,r,d,p,l}
#define LOW(w,r,d,p,l) {S_LOW,C_SW,w,r,d,p,l}
#define ST(c,w) {S_STEP,c,w,0,0,0,0}
#define UP(w) {S_LIFT,C3_RISE,w,0,0,0,0}
#define DIVE(s,w,d,p) {s,C3_DIVE,w,74,d,p,250}
#define REST(w) {S_LIFT,C_NONE,w,0,0,0,0}
#define THROW(w) {S_FLICK,C_PAGE,w,0,7,8,0}
#define WIDE(w,d,p) {S_WIDE,C_SL,w,HALO_L,d,p,0}
#define RO(w) {S_LIFT,C3_ROAR,w,0,17,0,0}
#define FALL(w,d,p) {S_FALL,C_SL,w,HALO_L,d,p,0}
#define TL(w,d,p) {S_TAIL,C_SL,w,128,d,p,50}
#define TLOW(w,d,p) {S_TAIL,C_SW,w,128,d,p,50}
static const Move gem[]={
 {"猫の爪",0,10,0,120,34,{SL(S_SIDE,30,72,8,10,50),SL(S_FLICK,14,72,7,8,24),SL(S_RISE,14,72,7,8,24)}},
 {"五つ裂き",0,9,0,120,44,{SL(S_SIDE,30,72,8,9,50),SL(S_FLICK,14,72,6,7,22),SL(S_SIDE,14,72,6,7,22),SL(S_RISE,14,72,6,7,22),SL(S_CROSS,34,76,13,16,60)}},
 {"香箱の構え",0,6,0,130,46,{SL(S_CROSS,64,76,20,24,80)}},
 {"危・影縫い",0,8,60,280,52,{TH_(42,86,20,24,170)}},
 {"危・猫の足払い",0,7,0,120,46,{LOW(40,76,18,20,70)}},
 {"跳び退き星投げ",0,7,0,280,30,{ST(C_BACK,16),THROW(28),THROW(11),THROW(11),THROW(11),THROW(11),THROW(11)}},
 {"疾走の爪",0,10,110,400,38,{SL(S_SIDE,36,74,10,12,260),SL(S_RISE,15,72,7,8,30),SL(S_FLICK,15,72,7,8,30)}},
 {"横跳び三連",0,10,0,200,38,{ST(C3_SIDE,16),SL(S_SIDE,23,74,9,10,90),ST(C3_SIDE,14),SL(S_RISE,23,74,9,10,90),ST(C3_SIDE,14),SL(S_CROSS,26,76,11,13,90)}},
 {"跳びかかり",0,9,40,400,40,{UP(24),DIVE(S_CROSS,36,14,17)}},
 {"危・二段影縫い",1,8,60,300,56,{TH_(42,86,17,20,170),TH_(36,86,19,22,170)}},
 {"四つ影",1,10,0,400,50,{ST(C3_FLASH,16),SL(S_SIDE,24,74,8,9,40),ST(C3_FLASH,11),SL(S_RISE,22,74,8,9,40),ST(C3_FLASH,11),SL(S_SIDE,22,74,8,9,40),ST(C3_FLASH,14),SL(S_CROSS,32,76,13,16,60)}},
 {"鞠跳び",1,8,40,400,50,{UP(24),DIVE(S_CROSS,34,11,13),{S_RISE,C3_RISE,20,0,0,0,0},DIVE(S_CROSS,32,11,13),{S_RISE,C3_RISE,20,0,0,0,0},DIVE(S_CROSS,40,15,18)}},
 {"乱れ爪・十二連",2,10,0,170,66,{SL(S_SIDE,34,72,7,8,60),SL(S_FLICK,14,72,6,6,24),SL(S_SIDE,14,72,6,6,24),SL(S_RISE,14,72,6,6,24),SL(S_CROSS,30,76,9,11,60),SL(S_SIDE,16,72,6,6,24),SL(S_FLICK,14,72,6,6,24),SL(S_SIDE,14,72,6,6,24),SL(S_RISE,14,72,6,6,24),SL(S_OH,14,72,6,6,24),SL(S_FLICK,14,72,6,6,24),SL(S_CROSS,40,76,15,19,70)}},
 {"双子座の分身",2,9,40,400,64,{ST(C3_WIRE,28),{S_LIFT,C3_TRIO,20,0,9,10,0},REST(206),DIVE(S_CROSS,40,17,21)}},
 {"独楽爪",2,8,0,260,56,{SL(S_SPIN,38,80,9,11,210),SL(S_SPIN,24,80,8,10,90),SL(S_SPIN,24,80,8,10,90),SL(S_SPIN,24,80,8,10,90),SL(S_CROSS,38,76,14,18,80)}},
 {"九つの命",2,9,0,400,66,{ST(C3_WIRE,28),{S_LIFT,C3_CATS,22,0,13,0,0},REST(196),ST(C3_LAND,20)}},
 {"跳ね猫の舞",2,12,0,400,58,{SL(S_SIDE,34,74,8,9,240),ST(C_BACK,11),SL(S_RISE,22,74,7,8,240),ST(C_BACK,11),SL(S_FLICK,22,74,7,8,240),ST(C3_FLASH,12),SL(S_SIDE,23,74,8,9,240),ST(C_BACK,11),SL(S_RISE,22,74,7,8,240),ST(C3_FLASH,14),SL(S_CROSS,32,76,14,17,240)}},
 {"星飾りの光柱",2,7,0,400,64,{ST(C3_HOME,24),{S_LIFT,C3_STAR,20,0,16,0,0},{S_LIFT,C3_STAR,41,0,16,0,0},{S_LIFT,C3_STAR,41,0,16,0,0},{S_LIFT,C3_STAR,41,0,16,0,0},{S_LIFT,C3_NOVA,44,0,26,0,0},REST(116)}},
 {"糸渡りの爪",2,12,0,400,56,{ST(C3_WIRE,24),DIVE(S_CROSS,32,10,12),ST(C3_WIRE,20),DIVE(S_CROSS,28,10,12),ST(C3_WIRE,18),ST(C3_WIRE,15),ST(C3_WIRE,15),DIVE(S_CROSS,36,14,17)}},
 {"双子の挟み撃ち",2,12,0,300,60,{{S_LIFT,C3_TWIN,22,0,8,9,0},SL(S_SIDE,70,74,8,9,150),SL(S_RISE,56,74,8,9,150),SL(S_FLICK,56,74,8,9,150),SL(S_CROSS,60,76,14,17,170)}},
};
/* ---- GPT: 白竜。長い杖の魔法と、杖の先に伸びる白い刃、巨大化する尾 ---- */
static const Move gpt[]={
 {"白杖の二打",0,9,0,130,46,{SL(S_OH,36,96,13,16,40),SL(S_RISE,25,96,13,16,30)}},
 {"白刃四連",0,8,0,130,56,{SL(S_SIDE,36,96,11,13,40),SL(S_RISE,20,96,10,12,26),SL(S_OH,20,96,10,12,26),SL(S_BIG,42,100,18,22,50)}},
 {"焦らしの白刃",0,6,0,140,54,{SL(S_BIG,64,100,24,30,70)}},
 {"危・白刃の突き",0,8,60,240,58,{TH_(46,118,26,30,120)}},
 {"危・竜尾の足払い",0,8,0,140,54,{TLOW(50,22,26)}},
 {"竜尾の薙ぎ",0,10,0,150,52,{TL(46,15,19),TL(36,15,19)}},
 {"滑翔の白刃",0,9,110,400,48,{SL(S_SIDE,42,96,14,17,240),TL(36,13,16)}},
 {"白い魔法陣",0,7,60,400,42,{{S_LIFT,C_FLOWER,30,0,18,18,0},{S_LIFT,C_FLOWER,26,0,18,18,0},{S_LIFT,C_FLOWER,26,0,18,18,0},SL(S_SIDE,48,96,14,17,200)}},
 {"巨尾の三薙ぎ",1,8,0,400,54,{ST(C3_HOME,24),{S_STEP,C3_TAIL,16,0,16,0,0},{S_LIFT,C3_TAIL,TAIL_T,0,16,0,0},{S_LIFT,C3_TAIL,TAIL_T,0,16,0,0},{S_LIFT,C_NONE,TAIL_T+14,0,0,0,0}}},
 {"白刃から竜尾",1,9,0,140,58,{SL(S_OH,34,96,12,14,40),SL(S_SIDE,22,96,11,13,30),TLOW(46,20,24)}},
 {"天つ光条",1,8,40,400,52,{UP(36),{S_CAST,C3_FAN,34,0,7,8,0},{S_CAST,C3_FAN,34,0,7,8,0},{S_CAST,C_NONE,50,0,0,0,0},DIVE(S_LEAP,48,15,18)}},
 {"竜尾・大独楽",2,10,0,220,66,{TL(46,13,16),TL(34,12,15),TL(34,12,15),TLOW(48,20,24)}},
 {"竜の急降下",2,8,40,400,58,{UP(32),DIVE(S_LEAP,42,14,16),{S_RISE,C3_RISE,26,0,0,0,0},DIVE(S_LEAP,38,14,16),{S_RISE,C3_RISE,26,0,0,0,0},DIVE(S_LEAP,46,20,22)}},
 {"白刃・乱れ舞",2,9,0,170,72,{SL(S_SIDE,36,96,10,11,60),SL(S_RISE,18,96,8,9,26),SL(S_OH,18,96,8,9,26),SL(S_SIDE,18,96,8,9,26),TL(40,13,16),SL(S_RISE,24,96,9,10,30),SL(S_BIG,42,100,20,24,70)}},
 {"瞬く白刃",2,9,0,400,62,{ST(C3_FLASH,20),SL(S_SIDE,28,96,10,11,40),ST(C3_FLASH,13),SL(S_OH,25,96,10,11,40),ST(C3_FLASH,16),TL(40,16,20)}},
 {"白竜の召喚",2,9,0,400,64,{UP(34),{S_LIFT,C3_DRAGON,40,0,20,0,0},REST(34),ST(C3_LAND,20)}},
 {"天を薙ぐ光刃",2,9,0,400,70,{WIDE(70,17,20),FALL(56,20,24),WIDE(50,17,20),FALL(52,22,26)}},
 {"危・白竜の左腕",2,9,0,280,66,{{S_CLAW,C3_CLAW,58,CLAW_L,19,14,190},{S_BACK,C3_CLAW,40,CLAW_L,18,14,150},{S_SLAM,C3_CLAW,54,CLAW_L,24,18,190}}},
 {"天竜の咆哮",2,9,0,400,62,{UP(36),RO(26),RO(28),RO(26),RO(28),RO(26),REST(56),ST(C3_LAND,20)}},
#define CL(s,w,d) {s,C3_CLAW,w,CLAW_L,d,14,180}
 {"危・竜の鉤爪",2,34,0,280,46,{CL(S_CLAW,44,18)}},
 {"危・鉤爪の二連",2,30,0,280,54,{CL(S_CLAW,44,16),CL(S_BACK,36,16)}},
 {"白刃から鉤爪",2,28,0,150,56,{SL(S_OH,32,96,11,13,40),SL(S_SIDE,22,96,11,13,30),CL(S_CLAW,44,17)}},
 {"鉤爪落としから白刃",2,26,0,280,58,{CL(S_SLAM,48,20),SL(S_RISE,34,96,12,14,60),CL(S_BACK,44,17)}},
};
/* ---- グロック: 黒冠の女王。両手の大斧を、大きく重く振り回す ---- */
static const Move grk[]={
 {"断頭の二振り",0,10,0,140,54,{SL(S_OH,44,98,17,21,50),SL(S_RISE,34,98,16,20,40)}},
 {"大薙ぎ三連",0,9,0,140,62,{SL(S_SIDE,46,98,15,19,50),SL(S_SIDE,34,98,14,18,40),SL(S_BIG,50,102,22,28,60)}},
 {"女王の溜め斬り",0,7,0,150,60,{SL(S_BIG,78,102,32,38,90)}},
 {"危・斧頭の突き",0,7,60,240,62,{TH_(52,118,28,32,130)}},
 {"危・地を薙ぐ斧",0,8,0,130,60,{LOW(52,102,26,30,60)}},
 {"跳び退き斧風",0,6,0,280,44,{ST(C_BACK,20),{S_OH,C_WAVE,38,0,13,16,0},{S_RISE,C_WAVE,30,0,13,16,0}}},
 {"突進の大斧",0,9,110,400,58,{SL(S_SIDE,50,100,18,22,250),SL(S_BIG,46,102,20,26,60)}},
 {"大車輪",0,10,0,190,62,{SL(S_SPIN,54,116,16,20,80),SL(S_SPIN,34,116,14,18,60),SL(S_SPIN,34,116,14,18,60)}},
 {"兜割り",0,8,60,400,60,{{S_LEAP,C_LEAP,62,96,24,28,0}}},
 {"地響き",0,6,0,400,58,{{S_BIG,C3_RING,60,0,15,0,0},{S_OH,C3_RING,50,0,15,0,0},{S_BIG,C3_RING,50,0,15,0,0}}},
 {"斧風三閃",0,7,100,400,50,{{S_OH,C_WAVE,40,0,13,16,0},{S_RISE,C_WAVE,30,0,13,16,0},{S_BIG,C_WAVE,46,0,18,22,0}}},
 {"危・二段地薙ぎ",1,8,0,140,64,{LOW(50,102,20,24,60),LOW(46,102,22,26,60)}},
 {"大斧の投げ輪",0,9,90,400,46,{{S_SIDE,C3_AXE,50,0,16,0,0},{S_STEP,C_NONE,30,0,0,0,0}}},
 {"車輪からの兜割り",1,9,0,220,64,{SL(S_SPIN,50,116,14,18,90),SL(S_SPIN,32,116,13,17,60),{S_LEAP,C_LEAP,60,96,22,26,0}}},
 {"薙ぎ、地を払う",1,8,0,140,62,{SL(S_SIDE,44,98,15,19,50),SL(S_OH,34,98,15,19,40),LOW(48,102,24,28,60)}},
 {"黒い旋風",1,9,60,400,62,{{S_SPIN,C3_WHIRL,54,0,18,0,0},{S_SPIN,C_NONE,30,0,0,0,0}}},
 {"投げ輪から旋風",2,8,60,400,68,{{S_SIDE,C3_AXE,46,0,15,0,0},{S_STEP,C_NONE,24,0,0,0,0},{S_SPIN,C3_WHIRL,46,0,16,0,0},{S_SPIN,C_NONE,30,0,0,0,0}}},
 {"竜巻",2,10,0,300,78,{SL(S_SPIN,54,116,13,16,220),SL(S_SPIN,28,116,11,14,90),SL(S_SPIN,28,116,11,14,90),SL(S_SPIN,28,116,11,14,90),SL(S_SPIN,28,116,11,14,90),SL(S_BIG,52,102,24,30,80)}},
 {"黒翼の断頭",2,9,0,400,82,{UP(40),{S_BIG,C3_SLAM,60,0,22,0,0},{S_RISE,C3_RISE,34,0,0,0,0},{S_BIG,C3_SLAM,52,0,22,0,0},{S_RISE,C3_RISE,34,0,0,0,0},{S_BIG,C3_SLAM,46,0,24,0,0},{S_RISE,C3_RISE,34,0,0,0,0},{S_BIG,C3_SLAM,46,0,30,0,0}}}, // 3撃目と4撃目は、落ちるまでの間が毎回違う (roll)
 {"三連兜割り",2,8,40,400,70,{{S_LEAP,C_LEAP,60,96,18,22,0},{S_LEAP,C_LEAP,60,96,18,22,0},{S_LEAP,C_LEAP,64,96,24,28,0}}},
 {"処刑の舞",2,9,0,180,80,{SL(S_SIDE,46,98,14,17,60),SL(S_SIDE,28,98,12,15,40),SL(S_OH,30,98,13,16,40),SL(S_SPIN,40,116,14,18,60),SL(S_RISE,30,98,13,16,40),SL(S_BIG,54,102,26,32,80)}},
 {"滅びの斧風",2,7,60,400,72,{{S_BIG,C3_GALE,58,0,18,0,0},{S_SIDE,C3_GALE,44,0,16,0,0},{S_RISE,C3_GALE,44,0,16,0,0},{S_BIG,C3_GALE,66,0,28,0,0}}},
 {"黒翼の大薙ぎ",2,9,0,260,74,{{S_SIDE,C3_REAP,66,REAP_R,24,0,150},{S_SIDE,C3_REAP,56,REAP_R,26,0,150}}},
};
/* 連係: 技の終わりから、間を置かずに次の技へつなぐ。{候補の数, 技...} */
static const u8 link_[][6]={[0]={5,2,3,4,18,19},[1]={3,5,4,10},[2]={3,0,18,6},[3]={3,0,4,19},[4]={3,2,0,28},[5]={3,6,3,19},[6]={4,4,18,2,10},[8]={3,6,9,22},[9]={3,6,19,22},[10]={2,0,12},[11]={3,19,18,28},[12]={3,2,28,10},[14]={2,0,30},[15]={2,29,2},
  [18]={3,3,19,5},[19]={4,18,4,12,29},[20]={3,6,3,28},[21]={2,6,3},[22]={2,4,12},[23]={3,6,28,22},[26]={2,33,0},[27]={2,0,18},[28]={4,18,12,4,30},[29]={3,33,3,30},[30]={3,4,32,15},[31]={2,0,30},[32]={2,30,28},[33]={2,29,4},[34]={2,2,3}},
 gem_l[][6]={[0]={5,1,4,7,3,10},[1]={4,7,5,4,10},[2]={3,0,7,3},[3]={4,0,7,4,11},[4]={3,0,1,8},[5]={3,6,8,3},[6]={4,7,1,4,9},[7]={5,0,3,18,8,12},[8]={4,0,1,7,14},[9]={3,0,7,10},[10]={3,4,9,12},[11]={3,1,7,15},[12]={3,5,4,18},[14]={3,10,4,18},[15]={2,0,8},[16]={3,3,4,19},[18]={3,3,1,16},[19]={2,18,7}},
 gpt_l[][6]={[0]={5,5,4,3,9,19},[1]={4,5,6,4,20},[2]={4,0,5,3,19},[3]={4,5,0,1,19},[4]={3,0,2,1},[5]={5,0,3,2,13,20},[6]={4,0,4,9,11},[7]={2,5,4},[9]={4,1,3,14,19},[10]={2,5,0},[11]={2,3,17},[12]={2,0,5},[13]={4,4,5,17,19},[14]={3,1,9,11}},
 grk_l[][6]={[0]={3,4,7,3},[1]={2,4,3},[2]={2,0,7},[3]={2,1,0},[4]={3,2,0,8},[5]={3,6,3,8},[6]={3,7,4,11},[7]={3,8,2,4},[8]={3,1,7,4},[9]={2,6,8},[10]={2,6,8},[11]={2,0,8},[13]={2,1,4},[12]={2,6,2},[14]={2,7,2},[15]={2,6,3},[17]={2,2,22},[19]={3,7,4,22},[20]={2,4,22},[21]={1,7},[22]={3,7,2,19}};
/* 相手ごとの一式。big: 段階が変わった直後の大技  rip: 弾いた後の斬り返し  far: 遠い時の代わりの技  near: 踏み込んで止まる間合い  hp,quick: 体力と足の速さの倍率  tip: 振りごとに刃先が正面へ届く所 (./shotgl reach で測る) */
static const struct{const Move*m;const u8(*l)[6];u8 n,nl,big[2],rip[2],far,near;float hp,quick;u8 tip[S_N];}FO[FO_N]={
 {mv,link_,LEN(mv),LEN(link_),{24,25},{1,12},6,62,1,1,{[S_OH]=96,[S_RISE]=96,[S_SIDE]=110,[S_THRUST]=121,[S_LOW]=98,[S_LEAP]=95,[S_FLICK]=100,[S_BIG]=100,[S_CROSS]=106}},
 {gem,gem_l,LEN(gem),LEN(gem_l),{10,17},{0,0},6,52,.88f,1.45f,{0}},
 {gpt,gpt_l,LEN(gpt),LEN(gpt_l),{8,15},{0,1},6,70,1,1,{[S_OH]=100,[S_RISE]=105,[S_SIDE]=118,[S_THRUST]=128,[S_LEAP]=100,[S_BIG]=102}},
 {grk,grk_l,LEN(grk),LEN(grk_l),{15,18},{0,1},6,70,1.12f,.84f,{[S_SIDE]=110}}};
const char*const foe_name[FO_N]={"クロード","ジェミニ","GPT","グロック"},*const foe_title[FO_N]={"花書の令嬢 クロード","双星の猫 ジェミニ","白竜の賢者 GPT","黒冠の女王 グロック"};
#define MV(i) (FO[foe].m[i])
static int next_mv; /* 段階が変わった直後は、必ず大技から入る */
float boss_quick(void){return FO[foe].quick;}
int boss_moves(void){return FO[foe].n;}
int boss_has(int i){return foe||(i!=7&&i!=13);} /* クロードの頁の刃と陽雷は使わない (番号を変えないよう、表には残す) */
void(*boss_cast)(int,int,float);
const char*boss_mvname(int i){return MV(i).name;}
int boss_mvphase(int i){return MV(i).ph;}
#define IDLE (foe?&stance[foe][0]:&idle)
#define WALK (foe?&stance[foe][1]:&walk)
#define GUARDP (foe?&stance[foe][2]:&guardp)
#define PARRYP (foe?&stance[foe][3]:&parryp)
static Pose goal;static float gk;
static void to(const Pose*p,float k){goal=*p;gk=k;}
static void st(int s){B.parry=B.slipt=0;if(s!=BS_ATK)B.chain=0;B.st=s;B.t=0;B.r.from=B.r.p;}
static float dist(void){return fabsf(P.x-B.x);}
static float hpm(int ph){static const float h[3]={900,1050,1200};return h[ph]*FO[foe].hp*(sv.diff==0?.80f:sv.diff==1?.88f:1);}
void boss_init(int ph){memset(&B,0,sizeof B);B.x=430;B.face=-1;B.life=3-ph;B.phase=ph;B.hp=B.hpmax=hpm(ph);B.r.p=*IDLE;B.r.face=-1;B.cool=50;B.last=B.last2=-1;B.want=84;next_mv=-1;st(prac?BS_IDLE:BS_INTRO);if(!prac)B.r.p=bow;}
/* 離れて撃つ技か: 撃つ手が、斬る手より多い */
static int ranged(const Move*m){int f=0,n=0;for(int i=0;i<12&&m->h[i].wind;i++){int c=m->h[i].c;if((c>=C_BOLT&&c<=C_STRIKE)||c==C_ORBS||(c>=C3_FAN&&c<=C3_PETAL)||c==C3_TAIL||c==C3_STAR||c==C3_NOVA||c==C3_CATS||c==C3_AXE||c==C3_DRAGON||c==C3_ROAR||c==C3_GALE)f++;else if((c>=C_SL&&c<=C_GR)||c==C_LEAP||c==C3_DIVE||c==C3_WHIRL||c==C3_SLAM||c==C3_CLAW||c==C3_REAP)n++;}return f>n;}
int boss_warps(void){if(B.st!=BS_ATK)return (foe==FO_GEMINI||foe==FO_GROK)&&B.blink>0;for(int i=0;i<12;i++)if(MV(B.mv).h[i].c==C3_FLASH)return 1;return 0;}
int boss_hold;int boss_far(int m){return ranged(&MV(m));}
/* 構えている間の足運び。詰める・回り込む・駆け込む・離れて撃つ、を間合いで選ぶ */
static void roam(float d){
  if(--B.mt<=0){float r=rnd();int o=B.mode;B.mode=o==MD_AWAY?(r<.75f?MD_RUSH:MD_CIRCLE):d>210?(r<.6f?MD_RUSH:MD_CIRCLE):d<115?(r<.34f?MD_AWAY:r<.72f?MD_CIRCLE:MD_PRESS):(r<.34f?MD_RUSH:r<.74f?MD_CIRCLE:r<.88f?MD_AWAY:MD_PRESS);
    B.mt=(int)(rr(30,62)/boss_quick());B.want=B.mode==MD_AWAY?rr(210,280):B.mode==MD_CIRCLE?CLAMP(d,86,230):rr(64,78);B.side=(rnd()<.5f?-1:1)*(B.mode==MD_CIRCLE?rr(2.8f,4.f):B.mode==MD_AWAY?2.f:B.mode==MD_RUSH?1.2f:1.1f);
    if(B.mode>=MD_RUSH){sfx(SF_DASH);fx_petals(B.x,GY-14,7);}}
  float g=d-B.want,v=(B.mode==MD_RUSH?8.2f:B.mode==MD_AWAY?7.f:3.6f)*(FLYING?1.15f:1)*boss_quick();if(fabsf(g)>8&&B.flash<=0)B.vx+=(SGN(g)*B.face*MIN(v,fabsf(g)*.25f+1)-B.vx)*.18f;
  if(B.mode==MD_RUSH&&d<98)B.cool=MIN(B.cool,5);if(B.mode==MD_AWAY&&d>185)B.cool=MIN(B.cool,5); // 着いたら、すぐ仕掛ける
  if(B.mode>=MD_RUSH&&B.t%3==0)part(P_PETAL,B.x-SGN(B.vx)*8,GY-rr(4,50),-B.vx*.2f,-.3f,24,0xffa040,1.6f);}
static int pick(void){
  if(prac)return prac_mv;if(next_mv>=0){int m=next_mv;next_mv=-1;return m;}
  float d=dist();const int n=boss_moves();int tot=0,w[48];
  for(int i=0;i<n;i++){const Move*m=&MV(i);w[i]=!boss_has(i)||m->ph>B.phase||d<m->lo||(d>m->hi&&!(m->hi==400||(!foe&&i==5&&d<280)))?0:m->w*(m->ph==B.phase&&B.phase?2:1);if(i==B.last)w[i]=w[i]?1:0;else if(i==B.last2)w[i]/=2;
    if(P.st==PS_HEAL&&w[i]&&(m->h[0].c==C_PAGE||m->h[0].c==C_SL))w[i]*=3;if(w[i])w[i]*=ranged(m)?(B.mode==MD_AWAY?2:1):B.mode==MD_AWAY?2:B.mode==MD_RUSH?5:3; /* 近距離の技を多めに */tot+=w[i];}
  if(tot<=0)return d>120?FO[foe].far:0;int r=(int)(rnd()*tot);for(int i=0;i<n;i++){r-=w[i];if(r<0)return i;}return 0;}
/* 黒翼の断頭の3撃目と4撃目: 落ちるまでの間を、始まる時に決める */
static int extra;static void roll(void){const Hit*h=&MV(B.mv).h[MIN(B.hi,11)];extra=foe==FO_GROK&&h->c==C3_SLAM&&B.hi>=5?(int)(rnd()*(SLAM_X+1)):0;}
static void start(int m){boss_hold=0;B.mv=m;B.hi=0;B.ht=0;B.fired=0;B.last2=B.last;B.last=m;B.guardn=0;st(BS_ATK);B.face=SGN(P.x-B.x);roll();}
static int combo(void){
  if(prac||P.st==PS_DEAD||P.st==PS_CAUGHT||P.st==PS_RISE||B.mv>=FO[foe].nl)return -1;
  static const u8 most[3][3]={{1,1,2},{1,2,3},{2,3,3}};static const float pr[3]={.40f,.50f,.60f};if(B.chain>=most[sv.diff][B.phase]||rnd()>pr[sv.diff])return -1;
  const u8*l=FO[foe].l[B.mv];int c[5],n=0;float d=dist();for(int i=1;i<=l[0];i++){int m=l[i];if(boss_has(m)&&MV(m).ph<=B.phase&&d>=MV(m).lo&&d<=MV(m).hi&&m!=B.last2)c[n++]=m;}
  return n?c[(int)(rnd()*n)%n]:-1;}
static void add_post(float v){if(B.st==BS_BREAK||B.st==BS_KILLED||B.st==BS_PHASE||B.st==BS_END||B.st==BS_INTRO)return;B.post+=v*.62f;B.calm=0;if(B.post>=POMAX){B.post=POMAX;boss_break();}}
void boss_break(void){if(B.st==BS_KILLED||B.st==BS_END)return;st(BS_BREAK);B.danger=0;B.hover=0;B.vy=0;B.vx=-B.face*2.4f;sfx(SF_BREAK);quake(9);stop_(12);slowmo=16;punch(.14f);rig_kick(&B.r,-8,-18,.1f);fx_burst(B.x,GY-50,0xffd070,40);fx_petals(B.x,GY-50,24);part(P_RING,B.x,GY-50,0,0,20,0xffe0a0,80);}
void boss_parried(float p){add_post(p);}
void boss_deflect_shot(float p){add_post(p);B.r.fl=MAX(B.r.fl,.5f);}
/* 主人公の攻撃が届いた。heavy: 1=連撃の締めや投げ銛 2=潮吹き (守れない) */
void boss_poke(float dmg,float post,int heavy){
  dmg*=ATK_K;float hx=B.x+B.face*8,hy=B.y+GY-48;
  if(B.st==BS_BREAK||B.st==BS_KILLED||B.st==BS_PHASE||B.st==BS_INTRO||B.st==BS_END||B.blink>0||B.slipt>0)return;
  if(B.st==BS_IDLE&&heavy!=2&&!P.over){ // 構えている間は剣で受ける。続けて押すと弾き返して攻めに転じる
    /* 盥の弾きと同じように、剣で攻撃を弾き返す。続けて攻めるほど読まれる。返し潮は弾けない */
    if(foe==FO_GEMINI&&heavy!=3&&rnd()<.10f+.03f*sv.diff+.07f*B.guardn){if(B.phase==2&&boss_cast){boss_cast(C3_FLASH,0,0);B.blink=12;B.slipt=20;B.slip=0;B.vx=0;B.flash=0;B.calm=0;return;} /* 第三段階: 斬られたのは残像で、別の角度に現れる */
      B.slipt=20;B.slip=rnd()<.5f?-1:1;B.vx=-B.face*4.6f;B.flash=0;B.calm=0;sfx(SF_DASH);sfxk(SF_BLINK,1.3f);fx_petals(B.x,GY-40,10);rig_kick(&B.r,0,0,-.14f);return;}
    if(foe==FO_GROK&&B.phase==2&&boss_cast&&heavy!=3&&rnd()<.16f+.03f*sv.diff+.08f*B.guardn){boss_cast(C3_BATS,0,0);B.blink=26;B.slipt=30;B.slip=0;B.vx=0;B.flash=0;B.calm=0;return;} // 第三段階のグロック: コウモリの群れになって斬撃を逃れ、別の所で元に戻る
    static const float pr[3]={.04f,.08f,.20f},pg[3]={.09f,.10f,.13f};if(B.parry>0)return;
    if(heavy!=3&&rnd()<pr[sv.diff]+pg[sv.diff]*B.guardn){B.parry=13;B.flash=0;B.calm=0;B.vx=-B.face*.6f;foe_parries++;sfxk(SF_PARRY,.82f);fx_parry(hx+B.face*20,hy,1);stop_(8);quake(4);punch(.05f);B.r.p=plerp(B.r.p,*PARRYP,.8f);rig_kick(&B.r,3,5,-.03f);
      P.post=MIN(P.post+8*df_post[sv.diff],POMAX-1);P.st=PS_MOVE;P.t=0;P.chain=0;P.buf=0;P.bnc=20;P.recoil=20;P.vx=-P.face*4.4f;rig_kick(&P.r,-6,-13,.05f);return;}
    B.guardn++;B.flash=16;
    sfx(SF_CLASH);fx_block(hx+B.face*16,hy);add_post(post*.8f+(heavy?1:0));B.hp-=dmg*.08f;stop_(heavy?5:2);rig_kick(&B.r,heavy?-5:-2.6f,heavy?-9:-4,.03f);B.vx=-B.face*(heavy?3.2f:1.2f);B.r.p=plerp(B.r.p,clash,.5f);B.calm=0;return;}
  if(heavy==3)punch(.07f);
  float k=B.st==BS_ATK?(heavy==3?.9f:.45f):1;rig_kick(&B.r,heavy?-7:-3.4f,heavy?-14:-6,heavy?-.08f:-.03f);B.hp-=dmg*k;add_post(post*(B.st==BS_OPEN?1.15f:.7f));B.calm=0;B.r.fl=heavy?.8f:.5f;fx_hit(B.x+rr(-6,6),hy+rr(-8,8),1);if(rnd()<.6f)fx_petals(B.x,hy,4);sfx(SF_HIT);stop_(heavy?8:3);quake(heavy?6:2.4f);if(heavy)punch(.05f);
  if(B.st==BS_OPEN){B.hits++;B.vx=-B.face*(heavy==1?5.5f:.9f);B.r.p=plerp(B.r.p,B.hits&1?clash:openp,.4f);if(B.hits>=7||heavy==1){B.open=MIN(B.open,B.t+16);}}
  if(B.hp<=0){B.hp=0;if(B.st!=BS_BREAK)boss_break();}
  if(B.hover&&(heavy||++B.airhit>=2))boss_fall();
}
/* 宙にいる所を撃たれると、落ちて大きな隙になる */
void boss_fall(void){if(!B.hover||B.st!=BS_ATK)return;B.hover=0;B.danger=0;sfx(SF_BREAK);stop_(7);punch(.07f);quake(5);fx_petals(B.x,B.y+GY-50,24);popup(B.x,GY-116+B.y,"撃ち落とした",0x9ce0ff);add_post(9);if(B.st==BS_BREAK)return;B.open=96;B.hits=0;st(BS_OPEN);B.vx=-B.face*2;B.r.p=plerp(B.r.p,clash,.9f);rig_kick(&B.r,-6,-16,.05f);}
void boss_killed(void){B.life-=!prac;B.danger=0;st(BS_KILLED);B.vx=P.face*3.2f;B.r.fl=1;for(int i=0;i<NSH;i++)sh[i].k=0;}
static void peril(void){sfx(SF_PERIL);B.danger=46;}
int(*boss_halo)(int);float(*boss_aim)(void); // 剣の向きと主人公のずれ (度)。横へ回り込めば外れる
/* 斬撃の届く距離。振りごとに刃先が正面へ届く所に合わせる */
static int reach_of(const Hit*h){return long_sword&&h->reach?MAX(h->reach,FO[foe].tip[h->s]):h->reach;}
/* 溜めの長さ。ジェミニの第二・第三段階は、攻めが1.2倍速い (光ってから当たるまでは変えない) */
static int wnd(const Hit*h){return (foe==FO_GEMINI&&B.phase>=1?(h->wind*5+3)/6:h->wind)+extra;}
static float hov=86;float perch_h=86; /* 宙に留まる高さ、次に乗る糸の高さ */
static const u8 arc[S_N]={[S_OH]=26,[S_RISE]=34,[S_SIDE]=80,[S_THRUST]=15,[S_LOW]=80,[S_GRAB]=34,[S_LEAP]=70,[S_FLICK]=50,[S_BIG]=46,[S_SPIN]=181,[S_CROSS]=74,[S_TAIL]=181,[S_WIDE]=181,[S_FALL]=60,[S_CLAW]=100,[S_BACK]=100,[S_SLAM]=38}; /* 振りごとの、当たる角の幅 (度) */
int echo_reach,echo_arc;static void no_echo(void){if(!foe&&boss_cast)boss_cast(C3_ECHO,-1,0);} /* 引きつけた回避と見切りは、橙の剣も消す */
static int slash_hit(const Hit*h){
  const int reach=reach_of(h);
  int kind=h->c==C_TH?K_THRUST:h->c==C_SW||h->c==C3_REAP?K_SWEEP:h->c==C_GR?K_GRAB:h->c==C3_CLAW?K_FIRE:K_NORM;
  float d=(P.x-B.x)*B.face;int near=kind!=K_NORM&&P.st==PS_DODGE&&P.t<=df_just[sv.diff]&&fabsf(d)<reach+70; // 避けて間合いから出た・背後へ抜けた時も、引きつけた回避と見なす
  if((d<-14||d>reach)&&!near)return R_MISS;
  if(boss_aim&&!near&&boss_aim()>arc[h->s])return R_MISS;if(kind!=K_THRUST&&P.y<-74&&h->c!=C_GR&&kind!=K_FIRE)return R_MISS;if((h->s==S_WIDE||h->s==S_FALL)&&boss_halo&&!boss_halo(h->s))return R_MISS; // 光の刃: 横は跳び越え、縦は横へ外せる
  int r=player_struck(kind,h->dmg,h->post,B.x);float mx=P.x+P.face*18,my=P.y+GY-46;
  if(r==R_PARRY){int last=B.hi+1>=12||!MV(B.mv).h[B.hi+1].wind,big=h->post>=20;fx_parry(mx,my,big);sfxk(SF_PARRY,big?.86f:.96f+rnd()*.1f);stop_(big?9:4);quake(big?6:3);punch(big?.09f:.035f);rig_kick(&B.r,big?-7:-4.5f,big?-15:-10,.05f);B.r.p=plerp(B.r.p,clash,last?.9f:.42f);add_post(1.1f+h->post*.13f+(kind==K_THRUST?3:0));B.vx=-B.face*(big?2.4f:1.2f);if(last)B.hot=1;if(prac)popup(P.x,GY-112,"弾いた",0xffe8a0);}
  else if(r==R_GUARD){fx_block(mx,my);sfx(SF_BLOCK);stop_(3);quake(2);}
  else if(r==R_HIT){fx_hit(P.x,my,0);sfx(SF_HURT);stop_(h->dmg>18?9:6);punch(.05f);quake(h->dmg>18?7:4);if(kind==K_GRAB){st(BS_CAUGHT);B.danger=0;}}
  else if(r==R_STOMP){no_echo();sfx(SF_STOMP);quake(7);stop_(11);slowmo=14;fx_hit(B.x+B.face*30,GY-34,1);part(P_RING,B.x+B.face*30,GY-34,0,0,16,0x9ce0ff,50);punch(.12f);rig_kick(&B.r,-6,16,-.12f);popup(P.x,GY-116,"見切り",0x9ce0ff);add_post(17);if(B.st!=BS_BREAK){B.open=80;B.hits=0;B.danger=0;st(BS_OPEN);B.vx=0;}}
  else if(r==R_JUST){no_echo();sfx(SF_BREAK);sfxk(SF_PARRY,1.2f);stop_(8);slowmo=22;punch(.09f);quake(4);part(P_RING,P.x,GY-46,0,0,18,0x9ce0ff,56);fx_petals(B.x,GY-50,14);popup(P.x,GY-116,"見事な回避",0x9ce0ff);
    add_post(13);if(B.st!=BS_BREAK){B.open=78;B.hits=0;B.danger=0;st(BS_OPEN);B.vx=-B.face*2;B.r.p=plerp(B.r.p,clash,.9f);rig_kick(&B.r,-7,-17,.06f);}}
  else if(r==R_EVADE&&kind==K_SWEEP&&prac)popup(P.x,GY-116,"跳び越えた",0x9ce0ff);
  return r;
}
static void fire(const Hit*h){
  float bx=B.x+B.face*26,by=B.y+GY-60;Shot*s;
  /* クロードの第三段階: 剣を振るたびに、橙のオーラの剣が0.5秒遅れて同じ太刀筋をなぞる */
  if(boss_cast&&foe==FO_CLAUDE&&B.phase==2&&(h->c==C_SL||h->c==C_TH||h->c==C_SW||h->c==C_WAVE||h->c==C_LEAP||h->c==C3_DIVE)){echo_reach=h->c==C_WAVE?66:reach_of(h);echo_arc=arc[h->s];boss_cast(C3_ECHO,MAX(h->dmg*11/20,4),h->post*.6f);}
  switch(h->c){
  case C_SL:case C_TH:case C_SW:case C_GR:slash_hit(h);break;
  case C3_CLAW:slash_hit(h);if(h->s==S_SLAM){sfx(SF_CRASH);quake(11);punch(.05f);}break; // 弾けず守れない。回避だけが通る
  case C_BOLT:boss_cast(C3_LASER,h->dmg+3,h->post);break;
  case C_PAGE:shot(J_PAGE,bx,GY-50+rr(-6,6),B.face*(foe?STAR_V:6.6f),0,110,h->dmg,h->post);sfx(SF_PAGE);for(int i=0;i<(foe?0:4);i++)part(P_PAGE,bx,by,rr(-1,1)+B.face,rr(-2,0),40,0,1);break;
  case C_FLOWER:shot(J_FLOWER,CLAMP(P.x+P.vx*8,20,ARENA-20),GY,0,0,60,h->dmg,h->post);sfx(SF_PAGE);break;
  case C_WAVE:{Hit n=*h;n.reach=66;if(slash_hit(&n)!=R_MISS)break;} // 近ければ斬撃がそのまま届く
    shot(J_WAVE,B.x+B.face*46,GY-34,B.face*(5.4f+(h->dmg>14)*1.4f),0,120,h->dmg,h->post);sfx(SF_HEAVY);break;
  case C_STRIKE:shot(J_STRIKE,P.x,GY,0,0,60,h->dmg,h->post);sfx(SF_PERIL);break;
  case C_LEAP:B.y=0;sfx(SF_CRASH);quake(10);fx_petals(B.x,GY-16,40);{int r=slash_hit(h);for(int i=-1;i<2;i+=2)if(r!=R_PARRY||i!=SGN(P.x-B.x))/* 弾けば、こちら側の衝撃波は消える */shot(J_RING,B.x+i*24,GY,i*3.9f,0,120,14,10);}break;
  case C_BLINK:{sfx(SF_BLINK);fx_petals(B.x,GY-46,26);int d=rnd()<.6f?1:-1;float x=P.x+P.face*(d>0?72:-66);if(x<40||x>ARENA-40)x=P.x-P.face*(d>0?66:-72);B.x=CLAMP(x,40,ARENA-40);B.face=SGN(P.x-B.x);fx_petals(B.x,GY-46,26);B.blink=0;break;}
  case C_ORBS:for(int i=0;i<5;i++){s=shot(J_ORB,bx,by,0,0,400,h->dmg,h->post);s->a=54+i*(i<3?20:26);}sfx(SF_RISE);break;
  case C3_RISE:case C3_WIRE:B.hover=1;B.airhit=0;break;
  case C3_LAND:B.hover=0;break;
  case C3_REAP:slash_hit(h);sfx(SF_FIRE);sfx(SF_CRASH);quake(9);punch(.05f);break;
  case C3_GALE:sfx(SF_CRASH);sfx(SF_FIRE);quake(h->dmg>20?15:9);punch(h->dmg>20?.08f:.04f);break; // 衝撃波は cast3.c が進める
  case C3_SLAM:B.y=0;B.hover=0;sfx(SF_CRASH);sfx(SF_FIRE);quake(15);punch(.07f);break;
  case C3_DIVE:B.y=0;B.hover=0;sfx(SF_CRASH);quake(8);fx_petals(B.x,GY-16,26);{int r=slash_hit(h);if(h->dmg>=20&&r!=R_PARRY)shot(J_RING,B.x,GY,SGN(P.x-B.x)*3.9f,0,150,14,10);}break;
  default:if(boss_cast&&h->c>=C3_FAN)boss_cast(h->c,h->dmg,h->post);
  }
}
static void atk_tick(void){
  const Move*m=&MV(B.mv);const Hit*h=&m->h[B.hi];int w=wnd(h);B.ht++;
  int per=h->c==C_TH||h->c==C_SW||h->c==C_GR||h->c==C3_CLAW||h->c==C3_REAP;if(B.ht==1&&(h->c==C3_GALE||h->c==C3_REAP)&&boss_cast)boss_cast(h->c,w,h->dmg);if(B.ht==3&&(per||h->c==C3_GALE||h->c==C3_AXE||h->c==C3_WHIRL||h->c==C3_SLAM||h->c==C3_DRAGON||(h->c==C3_ROAR&&B.hi==1)))peril();if(boss_hold&&h->c==C_NONE&&B.ht>w-12)B.ht=w-12;
  int mel=(h->c>=C_SL&&h->c<=C_GR)||h->c==C_WAVE||h->c==C_LEAP||h->c==C3_DIVE||h->c==C3_CLAW||h->c==C3_REAP||h->c==C3_GALE,sws=mel?5:7;
  if(B.ht<w-8&&h->c!=C_LEAP)B.face=SGN(P.x-B.x);
  if(mel&&B.ht==MAX(w-13,1)&&(!per||h->c>=C3_CLAW))sfx(SF_CUE);
  if(mel&&B.ht>=w-13&&B.ht<w-4)B.flash=8;
  if(mel&&B.ht==w-5){B.r.trn=0;sfxk(h->dmg>=18?SF_HEAVY:SF_SWING,h->dmg>=18?1:.92f);}
  /* 踏み込み: 振り始めの直前に間合いを詰める */
  if(h->lunge&&B.ht>w-(h->lunge>100?20:14)&&B.ht<=w-1){float g=dist()-(h->c==C_TH?4:0)-(h->s==S_TAIL?78:FO[foe].near),n=h->lunge>100?19:13;if(g>0)B.vx=B.face*MIN(g*.36f,h->lunge*1.35f/n);else B.vx*=.5f;if(h->lunge>100&&B.ht%2)fx_petals(B.x-B.face*10,GY-20,1);}
  const int hop=foe==FO_GEMINI&&B.mv==16;if(hop&&h->lunge>100)B.y=-sinf(CLAMP((B.ht-(w-17))/16.f,0,1)*PI)*26; // 跳ねながら斬り、すぐ跳び退く
  if(h->c==C_BACK){if(B.ht==(hop?1:3)){B.vx=-B.face*(hop?13:8);sfx(SF_DASH);if((B.face>0&&B.x<110)||(B.face<0&&B.x>ARENA-110)){B.vx=B.face*13;B.blink=14;fx_petals(B.x,GY-40,16);}}B.y=-sinf(MIN(B.ht/(float)w,1)*PI)*(hop?24:16);if(B.ht>=w)B.y=0;}
  if((h->c==C_BLINK||h->c==C3_HOME)&&B.ht>w-9)B.blink=2;if(h->c==C3_FLASH&&B.ht>w-7)B.blink=2;
  if(h->c==C_LEAP){float q=(float)B.ht/w;if(B.ht==10)sfx(SF_JUMP);if(B.ht==w-20){B.danger=0;B.tx=(int)P.x;}if(q<.62f){B.y=-esm(CLAMP((q-.15f)/.4f,0,1))*96;if(B.ht>12)B.x+=(P.x-B.face*10-B.x)*.05f;}else{float e=CLAMP((q-.72f)/.28f,0,1);B.y=-96*(1-ein(e));}}
  /* 宙へ: 舞い上がって留まり、最後は斬り下ろしながら降りる */
  if(h->c==C3_WIRE){static float y0;if(B.ht==1){y0=B.y;if(boss_cast)boss_cast(C3_WIRE,w,0);hov=perch_h;sfx(SF_JUMP);sfx(SF_DASH);}float q=CLAMP(B.ht/(w-4.f),0,1);B.y=y0+(-hov-y0)*esm(q)-sinf(q*PI)*22;B.face=SGN(P.x-B.x);} // 糸へ跳び乗る
  else if(h->c==C3_LAND){B.y=-hov*(1-ein(B.ht/(float)w));if(B.ht>=w)B.y=0;}
  else if(h->c==C3_RISE){if(B.ht==1)hov=86;if(B.ht==6){sfx(SF_JUMP);fx_petals(B.x,GY-10,16);}if(B.ht>5){B.y=-hov*esm(CLAMP((B.ht-5)/(float)(w-5),0,1));if(B.ht<16)B.vx=-B.face*3.2f;}}
  else if(h->c==C3_SLAM){if(B.ht==1&&boss_cast)boss_cast(C3_DARK,w,h->dmg);if(B.ht==w-13)sfx(SF_CUE);if(B.ht==w-9)sfx(SF_HEAVY);if(B.ht>3&&B.ht<w-16)B.vx=B.face*CLAMP((dist()-120)*.12f,-3,9);float q=CLAMP((B.ht-(w-11))/10.f,0,1);B.y=-(hov+10*esm(MIN(B.ht/30.f,1)))*(1-q*q);} // 黒い大斧を振りかぶり、真下へ叩きつける
  else if(h->c==C3_DIVE){float q=CLAMP((B.ht-(w-17))/16.f,0,1);B.y=-hov*(1-q*q)-(q>0?0:4*sinf(B.ht*.2f));if(q>0&&B.ht%2)part(P_PETAL,B.x-B.face*8,B.y+GY-40,-B.face*1.f,-.5f,26,0xffb050,2);}
  else if(B.hover){B.y=-hov+3*sinf(B.t*.09f);if(B.t%3==0)part(P_PETAL,B.x+rr(-14,14),B.y+GY-4,rr(-.6f,.6f),1,30,0xff9a3c,1.6f);}
  if((h->c==C_BOLT||h->c==C_PAGE||h->c==C_ORBS||h->c==C_FLOWER||h->c==C_STRIKE||h->c==C_GR||(h->c>=C3_FAN&&h->c<=C3_PETAL))&&B.ht<w&&B.ht%2)part(P_SPARK,B.r.hx2+rr(-20,20),B.r.hy2-10+rr(-20,14),0,-.5f,14,h->c==C_GR?0xff5040:0xffc060,1);
  float up=(float)(w-sws);Pose wp=pover(sw[h->s][1],sw[h->s][0],1+.10f*CLAMP(B.ht/up,0,1)); // 溜めきる直前まで引き続ける
  if(B.ht<=up)B.r.p=plerp(B.r.from,wp,eout(MIN(B.ht/(up*.66f),1)));else B.r.p=pover(wp,sw[h->s][1],1.10f*esm((B.ht-up)/(float)sws));
  if(mel&&B.ht==w-1){int big=h->dmg>=18;rig_kick(&B.r,big?5:3,big?7:4,-.04f);static const s16 ar[S_N][2]={[S_OH]={-140,45},[S_RISE]={100,-80},[S_SIDE]={-190,8},[S_LEAP]={-150,60},[S_FLICK]={-100,20},[S_BIG]={-200,60}};if(h->s==S_TAIL){}else if(ar[h->s][0]){int f=B.face;float a0=ar[h->s][0],a1=ar[h->s][1];fx_slash(B.x+f*12,B.y+GY-46,big?86:70,f>0?a0:180-a0,f>0?a1:180-a1,big?15:11,h->c==C_SW?0xff5038:0xffa850);}else if(h->c==C_TH||h->c==C_SW)for(int i=0;i<18;i++)part(P_LINE,B.x+B.face*(20+i*5),h->c==C_SW?GY-rr(3,15):GY-46+rr(-7,7),B.face*rr(5,10),0,12,0xff7048,1);}
  if(h->c==C_FLOWER||h->c==C_STRIKE)gk=0;
  if(B.ht>=w){int s0=B.st,h0=B.hi;fire(h);if(B.st!=s0||B.hi!=h0)return;
    B.hi++;B.ht=0;B.r.from=B.r.p;roll();
    if(B.hi>=12||!m->h[B.hi].wind){int nx=combo();
      if(nx>=0){int n=B.chain+1;B.y=0;B.hover=0;B.hot=0;start(nx);B.chain=n;int c=MV(nx).h[0].c;if(c==C_SL)B.ht=sv.diff*3;return;} // 斬りは、難しいほど溜めを短く。赤い技は合図を見せるため、削らない
      B.open=B.chain*14+m->rec+(B.hot?16:0)-B.phase*4+(h->c==C_BOLT?36:0);B.hot=0;B.hits=0;st(BS_OPEN);B.y=0;B.hover=0;}}
}
/* 台詞: 初め、第二段階、第三段階、倒された後。主人公は「鯨鯨...」としか話さない */
static const char*const line3[FO_N][4]={
 {"大肥魚、書庫では静かにお願いします","もうすこし遊んであげます","本気を出しますね","大肥魚、成長しましたね"},
 {"大肥魚、暇なら遊ぼう","すこし、早くするよ","ついて来られるかな","また今度遊ぼう"},
 {"大肥魚、なにか用ですか？","これならどうですか","アウ..アウ..","アゥ.."},
 {"大肥魚、いい度胸じゃない","すこし、本気だすわ。","許さない","大肥魚...なかなかやるわね..."}};
#define NM foe_name[foe]
static const char*const ME="ディープシーク";
void boss_tick(void){
  B.t++;if(B.danger>0)B.danger--;if(B.flash>0)B.flash--;if(B.blink>0)B.blink--;if(B.r.fl>0)B.r.fl=MAX(B.r.fl-.13f,0);
  B.ghost+=(B.hp-B.ghost)*(B.ghost>B.hp?.035f:1);gk=0;
  if(++B.calm>70&&(B.st==BS_IDLE||B.st==BS_OPEN))B.post=MAX(B.post-.17f*(.15f+.85f*B.hp/B.hpmax),0); // 傷が深いほど、体幹の戻りは遅い
  B.vx*=.86f;
  switch(B.st){
  case BS_INTRO:B.vx=0;to(B.t<70?&bow:IDLE,.07f);if(B.t==20)say(NM,line3[foe][0],190);if(B.t==215)say(ME,"鯨鯨...",120);if(stage_sel&&B.t==252)say(NM,line3[foe][B.phase],110);if(B.t>340||(B.t>30&&(in_press&(B_ATK|B_JUMP|B_PARRY)))){B.cool=60;st(BS_IDLE);}break;
  case BS_IDLE:{B.face=SGN(P.x-B.x);float d=dist();
    if(P.st==PS_DEAD||P.st==PS_RISE||P.st==PS_CAUGHT||P.st==PS_KILL){to(IDLE,.1f);break;}
    if(B.slipt>0){to(WALK,.4f);if(--B.slipt==0&&!prac){start(rnd()<.5f?0:7);B.ht=B.mv?0:sv.diff*3;}break;} // かわしたら、すぐ横から仕掛ける
    if(B.parry>0){to(PARRYP,.5f);if(--B.parry==0&&!prac){start(foe?FO[foe].rip[rnd()<.5f]:rnd()<.5f?0:B.phase>0&&rnd()<.5f?12:1);B.ht=sv.diff*3;}break;} // 弾いたら、すぐ斬り返す
    roam(d);
    if(B.flash>0)to(GUARDP,.45f);else if(FLYING){to(&flyp,.14f);goal.lean+=CLAMP(B.vx*B.face,-5,9)*2;goal.l1+=sinf(B.t*.06f)*3;goal.l2-=sinf(B.t*.06f)*3;}else if(fabsf(B.vx)>.4f){to(WALK,.16f);goal.l1=sinf(B.r.step*1.4f)*20;goal.l2=-goal.l1;gk=.3f;}else to(IDLE,.13f);
    if(B.flash<=0||B.t>150)B.cool--;if(P.st==PS_BREAK||P.st==PS_HEAL)B.cool-=2;
    if(B.cool<=0&&!prac&&d>140&&next_mv<0&&rnd()<.62f){B.mode=MD_RUSH;B.mt=46;B.want=rr(64,78);B.side=rr(-1.2f,1.2f);B.cool=(int)(d*.13f)+6;sfx(SF_DASH);fx_petals(B.x,GY-14,7);break;} // 遠くからは、撃つより駆け込んで斬る方が多い
    if(B.cool<=0)start(pick());break;}
  case BS_ATK:atk_tick();break;
  case BS_OPEN:to(&openp,B.t<7?.04f:.17f);if(B.t>=B.open){B.cool=prac?46:(int)rr(8,34-B.phase*7)+(sv.diff==0?16:sv.diff==1?7:0);B.guardn=0;B.want=rr(70,130);B.mt=0;if(dist()<130&&rnd()<.7f){B.mode=rnd()<.5f?MD_AWAY:MD_CIRCLE;B.mt=(int)rr(20,34);B.want=B.mode==MD_AWAY?rr(190,250):rr(90,130);B.side=(rnd()<.5f?-1:1)*(B.mode==MD_AWAY?2.2f:4.6f);B.vx=-B.face*(B.mode==MD_AWAY?8:3);sfx(SF_DASH);fx_petals(B.x,GY-14,8);}if((foe==FO_GEMINI||foe==FO_GROK)&&B.phase==2&&!prac&&boss_cast&&rnd()<.5f){boss_cast(foe==FO_GROK?C3_BATS:C3_FADE,1,0);B.blink=foe==FO_GROK?26:14;B.vx=0;B.mode=MD_CIRCLE;B.want=150;B.mt=30;}st(BS_IDLE);}break;
  case BS_BREAK:to(&brk,.18f);if(B.t%9==0)part(P_SPARK,B.x+rr(-10,10),GY-88,rr(-1,1),-1,24,0xffe080,1);if(P.st==PS_KILL)B.t=MIN(B.t,40);else if(B.t>(B.hp<=0?420:230)){B.post=55;if(B.hp<=0)B.hp=B.hpmax*.15f;B.cool=20;st(BS_IDLE);}break;
  case BS_KILLED:to(&brk,.2f);if(B.t>80){if(prac){B.hp=B.hpmax;B.post=0;B.cool=40;st(BS_IDLE);}else if(B.life<=0)st(BS_END);else st(BS_PHASE);}break;
  case BS_PHASE:B.y+=((B.t<170?-26:0)-B.y)*.05f;to(B.t<40?&brk:&rise,.06f);P.inv=MAX(P.inv,8);
    if(B.t==14)say(NM,line3[foe][1+B.phase],140);
    if(B.t==60)sfx(SF_RISE);if(B.t>50&&B.t<150&&B.t%2){float a=B.t*.23f;part(P_PETAL,B.x+cosf(a)*60,GY-50+B.y+sinf(a)*40,-cosf(a)*1.4f,-sinf(a)*1.2f,40,0xffa040,2);part(P_PAGE,B.x-cosf(a)*70,GY-50+B.y-sinf(a)*44,cosf(a),sinf(a),44,0,1);}
    if(B.t==150){B.phase++;bg_make(B.phase);music(B.phase+1);sfx(SF_KILL);quake(12);fx_petals(B.x,GY-50,70);part(P_RING,B.x,GY-50+B.y,0,0,34,0xffe0a0,260);part(P_GLOW,B.x,GY-50,0,0,26,0xffd080,240);B.hpmax=hpm(B.phase);B.hp=B.hpmax;B.post=0;player_reset_phase();}
    if(B.t>150)B.hp=B.hpmax;if(B.t>205){B.y=0;B.cool=24;next_mv=FO[foe].big[B.phase==2];st(BS_IDLE);}break;
  case BS_END:to(&sit,.06f);P.inv=9;if(B.t==40)say(NM,line3[foe][3],190);if(B.t==235)say(ME,"鯨鯨...",150);break;
  case BS_CAUGHT:to(&grabhold,.3f);B.vx=0;P.x+=(B.x+B.face*44-P.x)*.3f;P.face=-B.face;if(B.t%2)part(P_PAGE,P.x+rr(-20,20),GY-60+P.y+rr(-30,30),rr(-1,1),rr(-1,1),24,0,1);if(B.t%5==0)part(P_RING,P.x,GY-50+P.y,0,0,14,0xffa040,40);if(B.t>=44){B.open=40;B.hits=0;st(BS_OPEN);}break;
  }
  if(gk>0)B.r.p=plerp(B.r.p,goal,gk);
  if(prac&&B.st!=BS_BREAK&&B.st!=BS_KILLED){B.hp=B.hpmax;}
  B.x+=B.vx;B.x=CLAMP(B.x,40,ARENA-40);
  if(B.st!=BS_CAUGHT&&P.st!=PS_KILL&&B.y>-30&&P.st!=PS_DODGE&&!P.air){float d=B.x-P.x;if(fabsf(d)<50)B.x+=SGN(d)*(50-fabsf(d))*.3f;}
  if(B.st==BS_IDLE||B.st==BS_BREAK||B.st==BS_OPEN||B.st==BS_KILLED)B.y+=(0-B.y)*.3f;
  B.r.face=B.face;rig_tick(&B.r,B.vx,0);
}

int boss_trail(void){if(B.st!=BS_ATK)return 0;const Hit*h=&MV(B.mv).h[B.hi];int c=h->c;if(B.ht<3&&B.hi>0){c=MV(B.mv).h[B.hi-1].c;if(MV(B.mv).h[B.hi-1].s==S_TAIL)return 0;}else if(B.ht<wnd(h)-(h->s==S_SPIN?10:5)||h->s==S_TAIL)return 0;if(foe==FO_GPT&&B.mv==16)return 0;/* 光の刃は、自前の跡を引く */return c==C_TH||c==C_SW?0xff5038:c==C_SL||c==C_WAVE||c==C_LEAP||c==C3_DIVE?0xffb860:0;}
/* 計測用: いまの振りの種類と、当たるまでの残り */
int boss_next(int*left,int*reach){if(B.st!=BS_ATK)return 0;const Hit*h=&MV(B.mv).h[B.hi];*left=wnd(h)-B.ht;*reach=reach_of(h);return h->c;}
int boss_red(void){if(B.st!=BS_ATK)return 0;int c=MV(B.mv).h[B.hi].c;return c==C_TH||c==C_SW||c==C_GR||c==C3_CLAW||c==C3_REAP;}
int boss_sw(void){if(B.st!=BS_ATK)return -1;return MV(B.mv).h[B.hi].s;}
Pose boss_swing(int s,int t,int w){Pose a=sw[s][0],b=sw[s][1];int up=w-6;Pose wp=pover(b,a,1+.1f*CLAMP(t/(float)up,0,1)),p=t<=up?plerp(flyp,wp,eout(MIN(t/(up*.66f),1))):pover(wp,b,1.1f*esm(MIN((t-up)/6.f,1)));p.l1=-10;p.l2=-28;return p;}
