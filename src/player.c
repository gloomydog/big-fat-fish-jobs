// 青髪の主人公: 銀の盥で弾き、銛で突く
#include "game.h"
Player P;
#define PO(x,cr,ln,hd,a1,f1,w1,a2,f2,w2,l1,l2) {x,cr,ln,hd,a1,f1,w1,a2,f2,w2,l1,l2,0,1}
static const Pose
 idle=PO(0,0,3,0,14,62,14,38,74,-6,7,-9),guardp=PO(-1,3,7,2,-14,40,22,84,94,0,16,-16),
 pa1=PO(4,1,9,-2,-30,24,34,104,112,16,20,-20),pa2=PO(4,3,12,2,-22,30,10,66,84,-16,22,-18),
 run=PO(0,1,13,-5,-22,34,24,26,62,-14,0,0),jump=PO(0,0,6,-3,34,74,30,60,96,-16,38,-26),fall=PO(0,0,2,4,60,90,34,82,112,-10,16,-24),
 dash=PO(0,5,26,-10,-46,4,12,24,54,-22,44,-46),hurt=PO(-5,3,-20,-12,62,86,46,72,40,-40,24,10),brk=PO(-2,9,20,20,-6,8,-30,6,18,-70,34,-22),
 w1=PO(-6,2,-2,0,-58,40,4,52,84,0,-10,16),s1=PO(12,3,18,-6,84,90,0,20,46,-24,34,-30),
 w2=PO(-4,0,-8,-4,150,168,118,54,86,-4,-8,14),s2=PO(11,5,22,-4,58,64,-24,14,40,-30,34,-28),
 w3=PO(-9,5,4,0,-76,26,-8,70,92,6,-16,20),s3=PO(20,4,26,-10,92,96,6,4,24,-36,46,-40),
 aw=PO(0,0,4,6,130,150,-50,60,90,0,34,-20),as=PO(4,0,20,12,54,40,-66,20,50,-20,26,-34),
 w4=PO(-5,6,14,2,-34,-12,-112,56,80,0,18,-22),s4=PO(10,-3,-10,-8,132,148,72,-6,30,-10,34,-32),
 w5=PO(-2,2,-6,0,120,150,210,30,60,0,8,-14),s5=PO(12,4,20,-4,70,80,-150,0,30,-20,34,-34),
 drink=PO(-2,1,-9,-13,8,40,20,128,164,66,8,-8),thw=PO(-8,2,-10,-4,150,128,6,70,88,0,-14,18),ths=PO(12,3,22,-6,70,76,-4,-10,20,-40,34,-30),
 upw=PO(0,-2,-12,-10,10,40,20,158,172,82,10,-8),slam=PO(6,8,26,6,-10,20,30,58,50,-64,28,-26),
 bncp=PO(-7,4,-15,-8,142,164,128,54,70,10,-16,22),stp=PO(14,-1,-6,2,-34,20,30,60,86,-10,78,-14),dead=PO(-6,8,10,14,20,24,-14,14,20,-70,20,-20),caught=PO(0,0,-14,-14,-30,-10,-50,-20,-6,-80,12,-14);
static Pose goal;static float gk; /* 目標の姿勢と、そこへ寄る速さ */
static void to(const Pose*p,float k){goal=*p;gk=k;}
/* 0-4 地上の五連、5 空中、6 弾いた直後の「返し潮」、7 回避からの「駆け突き」。next: 次の攻撃へつながるまで */
enum{A_AIR=5,A_RIP,A_DASH};
typedef struct{const Pose*w,*s;u8 up,next,end,reach;float dmg,post,lunge,arc,a0,a1;}Atk;
static const Atk atk[8]={{&w1,&s1,8,6,22,92,8,.8f,7,0,0,0},{&w2,&s2,8,6,23,88,8,.8f,7,64,-130,50},{&w4,&s4,8,7,24,88,9,.9f,7,66,70,-110},{&w5,&s5,8,10,28,92,7,.8f,7,72,-200,150},{&w3,&s3,11,14,32,116,24,3.4f,11,0,0,0},
  {&aw,&as,8,7,22,84,9,1,0,62,-110,70},{&w2,&s2,4,8,24,112,22,2.6f,10,88,-150,60},{&w3,&s3,8,8,27,112,16,1.8f,10,0,0,0}};
int player_swing(void){return (P.st==PS_ATK&&P.t>=atk[P.combo].up-3&&P.t<=atk[P.combo].up+2)||(P.st==PS_KILL&&P.t>13&&P.t<24);}
int player_combo(void){return P.combo;}
static void st(int s){P.st=s;P.t=0;P.r.from=P.r.p;P.hitdone=0;}
void player_init(void){memset(&P,0,sizeof P);P.x=210;P.chain=0;P.hp=HPMAX;P.face=1;P.flasks=3;P.revive=1;P.pt=99;P.r.p=idle;P.r.face=1;P.tide=20;}
void player_reset_phase(void){P.post=0;P.flasks=MIN(P.flasks+1,3);P.revive=MAX(P.revive,0);}
int parry_free; /* 橙の剣が出ている間は、続けて弾いても受付を短くしない */
static int win(void){return MAX(df_win[sv.diff]-P.spam*4,2);}
static float dist(void){return fabsf(B.x-P.x);}
static void breakg(void){P.post=POMAX;st(PS_BREAK);P.guard=0;P.vx=-P.face*3.2f;sfx(SF_BREAK);quake(7);fx_burst(P.x+P.face*14,P.y+GY-44,0xc8dcff,24);popup(P.x,GY-110,"体幹が崩れた",0xff8060);}
/* 危の技を引きつけて回避した: 相手が怯み、続く攻撃は返し潮になる */
static int just(void){P.inv=22;P.rip=40;P.tide=MIN(P.tide+12,60);justs++;return R_JUST;}
/* 受けた攻撃の判定。kind ごとに、弾けるもの・跳ぶもの・避けるものが違う */
int player_struck(int kind,float dmg,float post,float x){
  if(P.st==PS_KILL||P.st==PS_DEAD||P.st==PS_CAUGHT||P.st==PS_RISE||P.stomp>0)return R_MISS;
  int side=x>=P.x?1:-1,front=side==P.face||fabsf(x-P.x)<6;
  if(P.st==PS_DODGE&&P.t<=14&&kind!=K_SWEEP&&kind!=K_LOW){if(kind==K_THRUST&&P.dir==side&&P.t<=12){P.st=PS_MOVE;P.stomp=30;P.vx=0;P.inv=20;P.tide=MIN(P.tide+15,60);deflects++;return R_STOMP;}
    if((kind==K_THRUST||kind==K_GRAB)&&P.t<=df_just[sv.diff])return just();return R_EVADE;}
  if(P.st==PS_DODGE&&kind==K_SWEEP&&P.t<=df_just[sv.diff])return just(); // 足払いは、引きつけた時だけ避けられる
  if(P.inv>0)return R_MISS;
  if(kind==K_LOW&&P.y<-8)return R_EVADE;
  if(kind==K_SWEEP&&P.y<-8){P.over=60;return R_EVADE;}
  if(kind==K_GRAB&&P.y<-24)return R_EVADE;
  if(kind==K_FIRE&&P.y<-14&&post<0)return R_EVADE; // post<0: 床を走る衝撃波
  if(kind==K_BOLT_&&P.air&&(P.guard||P.pt<=win()+6)){P.charge=1;P.pt=0;P.inv=20;P.tide=MIN(P.tide+15,60);deflects++;sfx(SF_PARRY);sfx(SF_ELEC);fx_parry(P.x,P.y+GY-52,1);stop_(8);punch(.10f);popup(P.x,P.y+GY-110,"雷を盥に受けた",0xffe890);return R_PARRY;}
  int can=kind!=K_SWEEP&&kind!=K_GRAB&&kind!=K_FIRE&&kind!=K_BOLT_&&kind!=K_LOW&&front&&(P.st==PS_MOVE||P.st==PS_ATK);
  if(can&&P.pt<=P.pwin){P.post=MIN(P.post+post*.18f*df_post[sv.diff],POMAX-1);P.spam=MAX(P.spam-2,0);P.alt^=1;P.r.from=P.r.p;P.inv=5;P.tide=MIN(P.tide+6,60);P.vx=-P.face*(kind==K_SHOT?.8f:1.7f);P.recoil=0;deflects++;P.st=PS_MOVE;P.combo=0;P.chain=0;P.rip=30;rig_kick(&P.r,-3.4f,-5,.05f);return R_PARRY;}
  if(can&&P.guard&&kind!=K_THRUST){P.post+=post*1.5f*df_post[sv.diff];P.vx=-P.face*3;P.recoil=9;rig_kick(&P.r,-3,-6,-.05f);if(P.post>=POMAX)breakg();return R_GUARD;}
  if(prac&&can){if(P.pt<=P.pwin+16)popup(P.x,GY-112,"早い",0xffb070);else P.late=12;}
  hurts++;P.combo=0;P.guard=0;dmg*=df_dmg[sv.diff]*DEF_K;P.hp-=dmg;if(prac)P.hp=MAX(P.hp,1);P.post=MIN(P.post+post*.5f,POMAX-1);P.r.fl=1;P.vx=-side*(dmg>18?6.5f:4.2f);rig_kick(&P.r,-5,-11,-.08f);
  if(kind==K_GRAB){st(PS_CAUGHT);P.vx=0;}
  else{st(PS_HURT);P.inv=34;}
  if(P.hp<=0){P.hp=0;st(PS_DEAD);sfx(SF_DEATH);slowmo=50;quake(8);}
  return R_HIT;
}
static void begin_atk(void){
  if(P.air)P.combo=A_AIR;else if(P.rip>0){P.combo=A_RIP;P.rip=0;P.chain=1;}else if(P.st==PS_DODGE){P.combo=A_DASH;P.chain=1;}else{P.combo=P.chain%5;P.chain=P.combo+1;}
  P.r.trn=0;st(PS_ATK);P.guard=0;P.face=SGN(B.x-P.x);}
/* 二段ジャンプ: 空中で一度だけ。水を蹴って宙返りする */
static int air_jump(void){
  if(!P.air||P.dj)return 0;int d=in_held&B_L?-1:in_held&B_R?1:0;P.dj=1;P.flip=20;P.vy=-7.f;if(d)P.vx=d*3.f;P.buf=0;sfxk(SF_JUMP,1.25f);sfx(SF_WATER);
  part(P_RING,P.x,P.y+GY-4,0,0,12,0x9cdcff,24);fx_splash(P.x,P.y+GY-6,12);rig_kick(&P.r,0,0,.08f);return 1;}
static void do_actions(u32 b){
  if(b&B_ATK){
    if(B.st==BS_BREAK&&dist()<92&&!P.air){st(PS_KILL);P.face=SGN(B.x-P.x);P.inv=140;P.vx=0;B.t=0;return;}
    if(P.over&&P.air&&dist()<84){P.over=0;P.dj=0;P.vy=-5.4f;P.vx=-P.face*1.2f;P.stomp=14;P.inv=14;boss_parried(13);boss_poke(14,0,1);sfx(SF_STOMP);fx_hit(B.x,GY-70,1);stop_(8);punch(.07f);popup(B.x,GY-116,"踏みつけ",0x9ce0ff);return;}
    begin_atk();return;}
  if(b&B_DODGE){P.dcd=DODGE_GAP;int d=in_held&B_L?-1:in_held&B_R?1:-P.face;st(PS_DODGE);P.dir=d;P.vx=d*7.28f;P.guard=0;P.chain=0;sfx(SF_DASH);rig_kick(&P.r,0,0,-.10f);for(int i=0;i<6;i++)part(P_DROP,P.x,GY-3,-d*rr(0,3),rr(-2,0),20,0xa8dcff,1);return;}
  if(b&B_HEAL&&!P.air){if(P.flasks>0){st(PS_HEAL);P.guard=0;}else{sfx(SF_NO);popup(P.x,GY-108,"水がない",0x9fb4d8);}return;}
  if(b&B_SKILL&&!P.air){int up=!!(in_held&B_U),c=up?40:20;if(P.tide<c){sfx(SF_NO);popup(P.x,GY-108,"潮が足りない",0x9fb4d8);return;}P.tide-=c;P.guard=0;st(up?PS_SPOUT:PS_THROW);return;}
}
void player_tick(void){
  P.t++;if(P.inv>0)P.inv--;if(P.recoil>0)P.recoil--;if(P.bnc>0)P.bnc--;if(P.over>0)P.over--;if(P.stomp>0)P.stomp--;if(P.rip>0)P.rip--;if(P.st==PS_MOVE&&P.t>16)P.chain=0;if(P.pt<999)P.pt++;if(P.r.fl>0)P.r.fl=MAX(P.r.fl-.09f,0);
  if(P.spam&&P.pt>38)P.spam=0;
  P.ghost+=(P.hp-P.ghost)*(P.ghost>P.hp?.035f:1);
  u32 ac=B_ATK|B_DODGE|B_HEAL|B_JUMP;if(in_press&ac){P.buf=(int)(in_press&ac);P.buft=11;}else if(P.buft>0&&--P.buft==0)P.buf=0;
  int keep=0;if(P.dcd>0&&--P.dcd>0&&P.buf&B_DODGE){keep=1;P.buf&=~B_DODGE;} // 次の回避はまだ出せない。間際の入力は覚えておく
  int dx=in_held&B_L?-1:in_held&B_R?1:0,busy=P.st!=PS_MOVE;if((in_held&(B_L|B_R))==(B_L|B_R))dx=0;
  if(B.st==BS_INTRO||B.st==BS_END){P.buf=0;dx=0;in_press=0;in_held=0;}
  /* 弾き: 攻撃の出始め以外はいつでも出せる。連打すると猶予が縮む */
  if(in_press&B_PARRY){int ok=P.st==PS_MOVE||(P.st==PS_ATK)||(P.st==PS_DODGE&&P.t>9)||(P.st==PS_HEAL&&P.t<24);
    if(P.late>0){popup(P.x,GY-112,"遅い",0x9fc8ff);P.late=0;}
    if(ok){if(P.st!=PS_MOVE)st(PS_MOVE);if(parry_free)P.spam=0;else if(P.pt<30)P.spam++;P.pwin=win();P.pt=0;P.alt^=1;P.r.from=P.r.p;sfxk(SF_SWING,.7f);}}
  if(P.late>0)P.late--;
  P.guard=P.st==PS_MOVE&&(in_held&B_PARRY)&&!P.stomp;
  if(!P.guard&&P.st==PS_MOVE)P.post=MAX(P.post-.16f*(.35f+.65f*P.hp/HPMAX),0);else if(P.guard)P.post=MAX(P.post-.30f*(.35f+.65f*P.hp/HPMAX)*(P.pt>30),0); // 構えている間は早く戻る
  float fr=P.air?.985f:.72f;
  switch(P.st){
  case PS_MOVE:
    if(!P.stomp)P.face=SGN(B.x-P.x);
    if(P.recoil||P.stomp)P.vx*=.88f;else{float sp=P.guard?1.05f:WALK3;if(dx)P.vx+=(dx*sp-P.vx)*(P.air?.16f:.42f);else P.vx*=fr;}
    if(P.buf&&!P.stomp&&!P.bnc){int b=P.buf;
      if(b&B_JUMP){if(!P.air){P.buf=0;P.vy=-7.5f;P.air=1;sfx(SF_JUMP);rig_kick(&P.r,0,0,.11f);fx_splash(P.x,GY-2,4);}
        else if(P.over&&dist()<84){P.buf=0;do_actions(B_ATK);}else air_jump();}
      else{P.buf=0;do_actions((u32)b);}
      if(P.st!=PS_MOVE)break;}
    if(P.stomp)to(P.stomp>12&&!P.air?&stp:&jump,.45f);
    else if(P.pt<13)to(P.alt?&pa1:&pa2,.62f);
    else if(P.guard)to(&guardp,.35f);else if(P.bnc>6)to(&bncp,.5f); // 弾かれて得物が跳ね上がる。盥で弾くことはできる
    else if(P.air)to(P.vy<0?&jump:&fall,.22f);
    else if(fabsf(P.vx)>.6f){to(&run,.25f);float f=P.vx*P.face;if(f<0){goal.lean=-3;goal.head=2;}}
    else to(&idle,.18f);
    if(!P.air&&fabsf(P.vx)>.6f&&!P.stomp){float a=fabsf(P.vx)>1.25f?44:22;goal.l1=sinf(P.r.step*1.25f)*a;goal.l2=-goal.l1;gk=.5f;goal.cr+=fabsf(sinf(P.r.step*1.25f))*1.6f;if((int)(P.r.step*1.25f/PI)!=(int)((P.r.step-fabsf(P.vx)*.085f)*1.25f/PI))sfx(SF_STEP);}
    break;
  case PS_ATK:{const Atk*a=&atk[P.combo];int c=P.combo,big=c==4||c==A_RIP,sw=MIN(a->up-2,4);
    if(P.t==a->up-sw+1){sfxk(big||c==A_DASH?SF_HEAVY:SF_SWING,big?1.1f:.95f+.07f*(c%5));if(c!=A_AIR){float g=dist()-64;P.vx=P.face*CLAMP(g*.34f,big?1.5f:.8f,a->lunge);if(g>40)part(P_GLOW,P.x,P.y+GY-40,0,0,8,0x3a70d0,30);}} // 届く所まで吸い付くように踏み込む
    if(c!=A_AIR)P.vx*=P.t>a->up?.70f:.93f;
    if(P.t==a->up-1&&a->arc>0){int f=P.face;fx_slash(P.x+f*14,P.y+GY-46,a->arc,f>0?a->a0:180-a->a0,f>0?a->a1:180-a->a1,big?16:11,big?0x5cc0ff:0x9cdcff);}
    if(P.t==a->up-1)rig_kick(&P.r,big?5:2.6f,big?7:3.5f,big?-.07f:-.03f);
    if(P.t==a->up&&c==4){for(int i=0;i<12;i++)part(P_LINE,P.x+P.face*(30+i*6),GY-48+rr(-9,9),P.face*rr(4,9),0,12,0x9cdcff,1);part(P_RING,P.x+P.face*70,GY-48,0,0,12,0xbce8ff,34);}
    if(P.t==a->up&&c==A_RIP)fx_splash(P.x+P.face*40,GY-44,26);
    if(P.t==a->up||(c==3&&P.t==a->up+5)){P.hitdone=1;if(dist()<=a->reach&&SGN(B.x-P.x)==P.face&&P.y-B.y>-86&&!(B.hover&&P.y-B.y>46)){boss_poke(a->dmg,a->post,c==4?1:c==A_RIP?3:0);if(c==A_AIR)P.vy=MIN(P.vy,-2.2f);}} // 空中は、当てれば浮く
    int w=a->up-sw;if(P.t<=w)P.r.p=plerp(P.r.from,*a->w,eout((float)P.t/w));
    else if(P.t<=a->up)P.r.p=pover(*a->w,*a->s,1.12f*esm((float)(P.t-w)/sw)); // 行き過ぎてから戻る
    else P.r.p=plerp(P.r.p,*a->s,.22f);
    gk=0;if(P.t>a->up+a->next){to(P.air?&fall:&idle,.13f);}
    if(P.hitdone&&P.t>a->up&&P.buf){int q=P.buf;
      if(q&B_ATK){if(P.t>=a->up+a->next){P.buf=0;do_actions(B_ATK);break;}}
      else if(q&B_JUMP){if(!P.air){P.buf=0;st(PS_MOVE);P.vy=-7.5f;P.air=1;sfx(SF_JUMP);rig_kick(&P.r,0,0,.11f);break;}else if(air_jump()){st(PS_MOVE);break;}}
      else{P.buf=0;do_actions((u32)q);break;}}
    if(P.t>=a->end||(P.t>a->up+a->next&&(in_held&(B_L|B_R)))||(c==A_AIR&&!P.air&&P.t>a->up))st(PS_MOVE);
    break;}
  case PS_DODGE:if(P.t>6)P.vx*=.78f;to(&dash,.55f);if(P.t%3==0)part(P_GLOW,P.x,P.y+GY-40,0,0,8,0x3a70d0,26);if(P.t>9&&P.buf&B_ATK&&!P.air){P.buf=0;do_actions(B_ATK);break;}if(P.t>=17||(P.t>11&&P.buf))st(PS_MOVE);break;
  case PS_HURT:to(&hurt,.4f);P.vx*=.9f;if(P.t>=24&&!P.air)st(PS_MOVE);break;
  case PS_BREAK:to(&brk,.2f);P.vx*=.88f;P.post=POMAX*(1-P.t/84.f);if(P.t>=78){P.post=20;st(PS_MOVE);P.inv=12;}break;
  case PS_HEAL:P.vx=dx*.5f;to(&drink,.2f);
    if(P.t==26){P.flasks-=!prac;P.hp=MIN(P.hp+48,HPMAX);P.ghost=P.hp;sfx(SF_HEAL);for(int i=0;i<18;i++)part(P_SPARK,P.x+rr(-16,16),P.y+GY-rr(4,80),0,rr(-1.6f,-.4f),40,0x8ce8ff,1);part(P_RING,P.x,GY-46,0,0,20,0x8ce8ff,44);}
    if(P.t>=44)st(PS_MOVE);break;
  case PS_THROW:P.vx*=.8f;if(P.t<13)P.r.p=plerp(P.r.from,thw,eout(P.t/12.f));else P.r.p=plerp(P.r.p,ths,.5f);gk=0;
    if(P.t==14){Shot*s=shot(J_HARP,P.x+P.face*34,GY-46,P.face*11.f,0,80,16,4);s->own=1;sfx(SF_HEAVY);P.hitdone=1;}
    if(P.hitdone){int f=0;for(int i=0;i<NSH;i++)f|=sh[i].k==J_HARP;P.r.p.w1=f?-999:-4;if(!f&&P.t>22){P.r.p.w1=20;st(PS_MOVE);}}break;
  case PS_SPOUT:P.vx*=.8f;P.inv=6;to(P.t<20?&upw:&slam,P.t<20?.2f:.5f);if(P.t==6)sfx(SF_WATER);if(P.t<20&&P.t%2)part(P_DROP,P.x+P.face*8+rr(-10,10),GY-92,rr(-.5f,.5f),rr(-2,0),24,0x8cd8ff,1);
    if(P.t==22){for(int i=0;i<3;i++){Shot*s=shot(J_SPOUT,CLAMP(P.x+P.face*(54+i*46),20,ARENA-20),GY,0,0,52+i*9,26,9);s->own=1;s->t=-i*9;}sfx(SF_WHALE);quake(9);stop_(4);}
    if(P.t>=50)st(PS_MOVE);break;
  case PS_KILL:{float tx=B.x-P.face*50;if(P.t<14){P.x+=(tx-P.x)*.22f;to(&w3,.3f);}
    else if(P.t==20){sfx(SF_KILL);quake(12);stop_(12);slowmo=30;punch(.26f);fx_slash(B.x-P.face*30,GY-46,110,P.face>0?-150:-30,P.face>0?40:-220,22,0x9cdcff);fx_hit(B.x-P.face*6,GY-46,0);fx_hit(B.x,GY-46,1);fx_petals(B.x,GY-46,60);fx_splash(B.x,GY-46,40);part(P_RING,B.x,GY-46,0,0,30,0xffffff,120);boss_killed();P.r.p=s3;P.r.trn=0;gk=0;}
    else if(P.t>20&&P.t<52){to(&s3,.6f);}
    else if(P.t>=20){to(&idle,.12f);P.vx=-P.face*1.6f;if(P.t>74)st(PS_MOVE);}
    if(P.t<14)P.x+=(tx-P.x)*.1f;
    break;}
  case PS_CAUGHT:to(&caught,.2f);P.vx=0;if(P.t<34)P.y+=(-26-P.y)*.12f;if(P.t>=40){st(PS_HURT);P.air=1;P.vy=-3;P.vx=-P.face*5;P.inv=50;sfx(SF_CRASH);quake(8);fx_burst(P.x,GY-60,0xffb050,30);}break;
  case PS_DEAD:to(&dead,.08f);goal.turn=P.t>16||gstate==G_DEAD?-84:0;P.vx*=.9f;break;
  case PS_RISE:to(P.t<30?&dead:&idle,.1f);goal.turn=0;P.vx=0;P.inv=60;if(P.t%2)part(P_DROP,P.x+rr(-22,22),GY-2,0,rr(-5,-2),36,0x8ce0ff,1);if(P.t>58)st(PS_MOVE);break;
  }
  (void)busy;if(keep&&!P.buf&&P.buft>0)P.buf=B_DODGE;
  if(gk>0)P.r.p=plerp(P.r.p,goal,gk);
  if(P.flip>0){P.flip--;P.r.p.turn=P.st==PS_MOVE||P.st==PS_ATK?360*esm(1-P.flip/20.f):0;if(P.flip==0)P.r.p.turn=0;}
  if(P.st!=PS_CAUGHT){if(P.air){P.vy+=.44f;P.y+=P.vy;if(P.y>=0){rig_kick(&P.r,0,0,-MIN(P.vy*.018f,.14f));P.y=0;P.vy=0;P.air=0;P.over=0;P.dj=0;P.flip=0;if(P.st!=PS_DEAD)fx_splash(P.x,GY-2,3);
        if(P.charge){P.charge=0;Shot*s=shot(J_BACK,P.x+P.face*20,GY-50,SGN(B.x-P.x)*12.f,0,90,46,26);s->own=2;sfx(SF_ELEC);quake(6);st(PS_ATK);P.combo=0;P.hitdone=1;P.t=9;P.r.p=s1;}}}
    else if(P.y<0)P.air=1;}
  P.x+=P.vx;
  if(P.st!=PS_DODGE&&P.st!=PS_KILL&&!P.air&&B.y>-30&&B.st!=BS_KILLED){float d=B.x-P.x;if(fabsf(d)<50)P.x-=SGN(d)*(50-fabsf(d))*.3f;}
  P.x=CLAMP(P.x,40,ARENA-40);P.r.face=P.face;rig_tick(&P.r,P.vx,P.vy);
}
