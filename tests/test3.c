// 戦いの検証 (描画はしない)。FOE=0..3 で相手を選ぶ: ./bot3 0..2 = 難度  ./bot3 3 = 連打・回り込みだけで勝てないか  ./fuzz3 fuzz 種  ./fuzz3 moves
#include "d3.h"
#include <SDL.h>
enum{SL=1,TH,SW,GR,WAVE=8,LEAP=10};
#define DOWN(c) ((c)==LEAP||(c)==C3_DIVE)
void apply_settings(void){}void apply_lang(void){}
/* 描画 (srcgl/stage.c) の代わり。画面の位置の計算だけは同じ */
Cam cam;float zb[W*H];void scene_make(int p){(void)p;}void ribbon_tick(Body*b,int on,u32 c){(void)b;(void)on;(void)c;}
int proj(V3 p,float*sx,float*sy,float*z){float dx=p.x-cam.x,dz=p.z-cam.z,rx=dx*cam.c-dz*cam.s,h_=dx*cam.s+dz*cam.c,dy=p.y-cam.y,rz=h_*cam.pc-dy*cam.ps;*z=rz;if(rz<8){*sx=*sy=-999;return 0;}*sx=W/2+cam.f*rx/rz;*sy=cam.hor-cam.f*(dy*cam.pc+h_*cam.ps)/rz;return 1;}
void stage_draw(Body*b,int show){(void)b;T=&scr;ga=256;shade=0;fx_draw(0);shots_draw();haz_draw();if(gstate!=G_TITLE&&!show){hud_draw();fx_draw(1);}ui_draw();}
#define CHECK(c,...) do{if(!(c)){fprintf(stderr,"失敗 %s:%d ",__FILE__,__LINE__);fprintf(stderr,__VA_ARGS__);fputc('\n',stderr);exit(1);}}while(0)
/* -ffast-math では isfinite が常に真になるので、ビットで見る */
static int fin(float x){u32 u;memcpy(&u,&x,4);return (u>>23&255)!=255;}
static void sane(void){CHECK(fin(P.vx+P.hp+P.post+B.hp+B.post+bp.p.x+bp.p.y+bp.p.z+bb.p.x+bb.p.y+bb.p.z+bp.vyaw+bb.vyaw+cam.x+cam.y+cam.z),"数値");CHECK(hypotf(bp.p.x,bp.p.z)<ROUND+1&&hypotf(bb.p.x,bb.p.z)<ROUND+1,"場外");CHECK(hypotf(cam.x,cam.z)<WALL,"カメラが壁の外");CHECK(P.hp<=HPMAX&&P.post<=POMAX&&B.post<=POMAX&&B.hp<=B.hpmax&&P.y<=0.01f,"範囲");CHECK(gstate>=G_TITLE&&gstate<=G_WIN,"状態");}
/* カメラ: 2人の頭と足が画面に入り、相手が主人公の陰に隠れきっていないか */
static int cam_n,cam_out,cam_hid;
static void watch(void){if(gstate!=G_PLAY||B.st==BS_INTRO||P.st==PS_DEAD)return;float x[2],y0[2],y1[2],z[2],w[2];int out=0;for(int i=0;i<2;i++){const Body*b=i?&bb:&bp;V3 a=b->p,h=b->p;h.y+=84*(i?1:you_sz);if(!proj(a,&x[i],&y1[i],&z[i])||!proj(h,&x[i],&y0[i],&z[i])){out=1;continue;}w[i]=13*cam.f/z[i];out|=x[i]<w[i]||x[i]>W-w[i]||y0[i]<18||y1[i]>H-4;}cam_n++;cam_out+=out;
  cam_hid+=!out&&z[0]<z[1]&&fabsf(x[0]-x[1])<w[0]*.6f&&B.y>-20&&P.y>-20&&y0[0]-y0[1]<.4f*(y1[1]-y0[1]);} /* 見下ろす時は、上に4割以上見えていれば隠れていない */
static float gauss(void){float s=0;for(int i=0;i<12;i++)s+=rnd();return s-6;}
static u32 raw_; /* 床の技から逃げる時の、線に縛られない入力 */
static u32 m3(u32 h){if(raw_)return (h&~(u32)(B_L|B_R|B_U|B_D))|raw_;return (h&~(u32)(B_L|B_R))|(h&B_R?B_U:0)|(h&B_L?B_D:0);} /* 線の上の左右 → 前後 */
static void go(u32 h,u32 p){in_held=m3(h|p);in_press=p;game_tick();in_press=0;watch();}
/* 人のまね。err: 弾く間のばらつき (フレーム)、know: 危の技に正しく応じる割合 */
extern V3 ax;
/* 行きたい場所 → 方向キー */
static void walk(float x,float z){float dx=x-bp.p.x,dz=z-bp.p.z,l=hypotf(dx,dz)+.01f,f=(dx*ax.x+dz*ax.z)/l,r=(dx*ax.z-dz*ax.x)/l;raw_=(f>.38f?B_U:f<-.38f?B_D:0)|(r>.38f?B_R:r<-.38f?B_L:0);}
static int plan_mv,plan_hi;static float plan_e;static int plan_ok;
static u32 brain(float err,float know,int greedy,u32*held){
  static int cool;u32 p=0;*held=0;int left=99,reach=0,c=boss_next(&left,&reach);if(c==C3_REAP)c=SW;float d=fabsf(B.x-P.x);u32 fw=B.x>P.x?B_R:B_L,bk=fw==B_R?B_L:B_R;if(cool)cool--;raw_=0;
  if(c&&(plan_mv!=B.mv||plan_hi!=B.hi)){plan_mv=B.mv;plan_hi=B.hi;plan_e=4+gauss()*err;plan_ok=rnd()<know;}
  /* グロック: 投げ斧は跳ぶ。旋風と黒い大斧は、触れる寸前に回避する */
  static int gk_,gt_;{int k=axe.on?1+axe.leg:whirl.on&&whirl.dash?4+whirl.n:dragon.on?20+dragon.n:dark_k>0?8:0;if(k!=gt_){gt_=k;gk_=rnd()<know;}}
  for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_GALE){Haz*h=&haz[i];static int gw,gn;if(h->t==h->wind+1&&gn!=(int)frameno){gn=(int)frameno;gw=rnd()<know;}if(!gw||h->t<=h->wind||!haz_in(h,bp.p.x,bp.p.z))continue;float al=(bp.p.x-h->p.x)*sinf(h->a)+(bp.p.z-h->p.z)*cosf(h->a);if(al<14+GALE_V*(3+gauss()*err*.4f)&&P.st==PS_MOVE&&!P.air){*held|=B_L;return B_DODGE;}} // 黒い衝撃波
  if(gk_){if(dragon.on&&dragon.mode==3&&!dragon.past&&!dragon.done&&hypotf(dragon.p.x-bp.p.x,dragon.p.z-bp.p.z)<DGR+DGV*4&&P.st==PS_MOVE&&!P.air){*held|=fw;return B_DODGE;}if(axe.on&&axe.leg<2&&!axe.past&&hypotf(axe.p.x-bp.p.x,axe.p.z-bp.p.z)<AXE_R+AXE_V*7&&!P.air)return B_JUMP;
    if(whirl.on&&whirl.dash&&!whirl.done&&!whirl.past&&d<WHL_R+WHL_V*4&&P.st==PS_MOVE&&!P.air){*held|=fw;return B_DODGE;}
    for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_SLAM){Haz*h=&haz[i];int l=h->wind-h->t;if(l>14||l<-4||!haz_in(h,bp.p.x,bp.p.z))continue;float s_=sinf(h->a),c_=cosf(h->a),la=(bp.p.x-h->p.x)*c_-(bp.p.z-h->p.z)*s_,q=la>=0?1:-1;if(hypotf(bp.p.x+c_*q*60,bp.p.z-s_*q*60)>ROUND-8)q=-q;walk(bp.p.x+c_*q*60,bp.p.z-s_*q*60);return l<=6&&P.st==PS_MOVE&&!P.air?B_DODGE:0;}}
  for(int i=0;i<NSH;i++){Shot*s=&sh[i];if(!s->k||s->own)continue;float q=fabsf(s->x-P.x);
    if(s->k==J_DARK){V3 a=shot_pos(i),v=shot_vel(i);float x=bp.p.x-a.x,z=bp.p.z-a.z,l=hypotf(v.x,v.z)+.01f,al=(x*v.x+z*v.z)/l;if(s->t<2||al<-4||fabsf(x*v.z-z*v.x)/l>17)continue;static u32 dk;if(al<16+l*(4+gauss()*err*.5f)&&frameno-dk>7){dk=frameno;cool=7;return B_PARRY;}continue;} // 斜め上から来る黒い弾
    if(s->k==J_PAGE&&foe){V3 a=shot_pos(i),v=shot_vel(i);float x=bp.p.x-a.x,z=bp.p.z-a.z,l=hypotf(v.x,v.z)+.01f,al=(x*v.x+z*v.z)/l;if(s->t<10||al<-4||fabsf(x*v.z-z*v.x)/l>17)continue;static u32 pg;if(al<16+l*(3+gauss()*err*.4f)&&frameno-pg>5){pg=frameno;return B_PARRY;}continue;} // 投げられた星
    if(s->k==J_PAGE){V3 a=shot_pos(i),v=shot_vel(i);float l=hypotf(v.x,v.z)+.01f;if(s->t<2||fabsf((bp.p.x-a.x)*v.z-(bp.p.z-a.z)*v.x)/l>19)continue;} // 横を通り過ぎる頁は見送る
    if((s->k==J_BOLT||s->k==J_PAGE||s->k==J_ORB||s->k==J_WAVE)&&(s->vx*(P.x-s->x)>0)&&q<fabsf(s->vx)*(5+gauss()*err*.5f)+15&&!cool){cool=7;return B_PARRY;}
    if(s->k==J_RING&&q<34&&!P.air)return B_JUMP;
    if(s->k==J_STRIKE&&plan_ok){if(s->t==30)return B_JUMP;if(s->t==42)return B_PARRY;}}
  static float ce[NCL];for(int i=0;i<NCL;i++)if(clone[i].on){if(clone[i].t==1)ce[i]=4+gauss()*err;if(clone[i].wind-clone[i].t==(int)CLAMP(ce[i],-2,14))return B_PARRY;}
  static float ee[NEC];for(int i=0;i<NEC;i++)if(echo_[i].on){if(echo_[i].t==1)ee[i]=4+gauss()*err;if(ECHO_T-echo_[i].t==(int)CLAMP(ee[i],-2,14))return B_PARRY;}
  for(int i=0;i<NCAT;i++){Cat*k=&cat[i];int l=k->wind-k->t;if(!k->on||l>=CAT_LOCK||l<-3||know<.5f)continue;float x=bp.p.x-k->to.x,z=bp.p.z-k->to.z,r=hypotf(x,z);if(r>30)continue;if(r<3){x=cosf(k->yaw);z=-sinf(k->yaw);r=1;}if(hypotf(k->to.x+x/r*50,k->to.z+z/r*50)>ROUND-10){x=-k->to.x;z=-k->to.z;r=hypotf(x,z);}walk(bp.p.x+x/r*50,bp.p.z+z/r*50);if(l<=4&&r<22&&P.st==PS_MOVE&&!P.air)return B_DODGE;return 0;}
  int wait_=0;for(int i=0;i<NHZ;i++){Haz*h=&haz[i];if(!h->k)continue;if(h->k==HZ_TAIL){if(h->t==h->wind+TAIL_S/2-9&&!P.air)return B_JUMP;continue;}static int hk,hok;if(h->t<=1||hk!=h->k){hk=h->k;hok=rnd()<know;}if(!hok)continue; // 大技の答えを知っているか
    if(h->k==HZ_LASER){int l=h->wind-h->t;if(l>LOCK)continue;float a=h->a+h->w,x=bp.p.x-h->p.x,z=bp.p.z-h->p.z,al=x*sinf(a)+z*cosf(a),la=x*cosf(a)-z*sinf(a),y=h->r0-h->r1*al;if(al<8||fabsf(la)>24||fabsf(y-44)>50)continue;float q=la>=0?1:-1;walk(bp.p.x+cosf(a)*q*50,bp.p.z-sinf(a)*q*50);if(l<4&&l>-4&&fabsf(la)<11&&P.st==PS_MOVE&&!P.air)return B_DODGE;return 0;}
    if(h->k==HZ_BEAM||h->k==HZ_STAR){int so=0;for(int j=0;j<NHZ;j++)so|=j!=i&&haz[j].k==h->k&&haz[j].t>h->t&&haz[j].t<=haz[j].wind+12&&haz_in(&haz[j],bp.p.x,bp.p.z);if(so)continue;} // 重なる時は先に来る方から
    if(h->k==HZ_BEAM){if(h->t>h->wind+BM_T||!haz_in(h,bp.p.x,bp.p.z))continue;float dx=h->s[1].x-h->s[0].x,dz=h->s[1].z-h->s[0].z,l=hypotf(dx,dz)+.01f,q=((bp.p.x-h->s[0].x)*dz-(bp.p.z-h->s[0].z)*dx)/l>=0?1:-1;if(hypotf(bp.p.x+dz/l*q*50,bp.p.z-dx/l*q*50)>ROUND-8)q=-q;walk(bp.p.x+dz/l*q*50,bp.p.z-dx/l*q*50);V3 e=beam_at(h);if((h->wind-h->t<=2||hypotf(e.x-bp.p.x,e.z-bp.p.z)<90)&&h->t>=h->wind-2&&P.st==PS_MOVE&&!P.air)return B_DODGE;return 0;}
    if(h->k==HZ_STAR||h->k==HZ_SUN||h->k==HZ_PETAL){if(!haz_live(h))continue;if(!haz_in(h,bp.p.x,bp.p.z)){if(h->k!=HZ_STAR&&d>70&&haz_in(h,bp.p.x+ax.x*14,bp.p.z+ax.z*14))wait_=1;continue;} // 燃えている床へは踏み込まずに待つ
     
      int due=h->wind-h->t;if(h->k==HZ_PETAL){due=99;for(int q=0;q<PT_N;q++){V3 e=petal_at(h,q);if(petal_ok(h,q)&&petal_due(h,q)>0&&hypotf(e.x-bp.p.x,e.z-bp.p.z)<PT_R)due=MIN(due,petal_due(h,q));}}
      float best=1e9f,wx=0,wz=0;for(int a=0;a<24;a++)for(int r=12;r<220;r+=12){float x=bp.p.x+sinf(a*PI/12)*r,z=bp.p.z+cosf(a*PI/12)*r;if(r>=best||hypotf(x,z)>ROUND-12)continue;int in=0;for(int j=0;j<NHZ;j++)in|=(haz[j].k==HZ_STAR||haz[j].k==HZ_SUN||haz[j].k==HZ_PETAL)&&haz_live(&haz[j])&&haz_in(&haz[j],x,z);if(!in){best=r;wx=x;wz=z;}}if(best<1e8f)walk(wx,wz);if(due==2&&P.st==PS_MOVE&&!P.air)return B_DODGE;return 0;}
  }
  if(wait_)return 0;
  for(int i=0;i<NSH;i++)if(sh[i].k==J_FLOWER&&sh[i].t>8&&sh[i].t<58&&plan_ok){V3 q=shot_pos(i);float x=bp.p.x-q.x,z=bp.p.z-q.z,r=hypotf(x,z);if(r<36){if(r<2){x=ax.z;z=-ax.x;r=1;}walk(q.x+x/r*90,q.z+z/r*90);return 0;}}
  if(c==C3_CLAW){static int cm,ck;if(cm!=B.hi+B.mv*16){cm=B.hi+B.mv*16;ck=rnd()<know;}if(ck&&d<reach+50&&left<=6&&left>0&&P.st==PS_MOVE&&!P.air){*held|=left%2?B_L:B_R;return B_DODGE;}if(ck)return 0;}
  if(B.st==BS_BREAK){if(d>84)*held|=fw;else if(!cool){cool=10;return B_ATK;}return 0;}
  if(((c>=SL&&c<=GR)||DOWN(c)||(c==WAVE&&d<70))&&(c==WAVE||d<reach+(c==SW?90:40))){
    if(c==SL||DOWN(c)||c==WAVE||(c==TH&&!plan_ok)||((c==SW||c==GR)&&!plan_ok)){if(left==(int)CLAMP(plan_e,-2,14))return B_PARRY;}
    else if(c==TH&&left==5){*held|=fw;return B_DODGE;}
    else if(c==SW){if(left==12)return B_JUMP;if(P.over&&P.air)return B_ATK;}
    else if(c==GR&&left==6){*held|=bk;return B_DODGE;}
    if(P.rip>20&&left>16&&know>.6f)return B_ATK;
    return p;}
  if(P.hp<45&&P.flasks&&d>110&&(B.st==BS_IDLE||B.st==BS_OPEN)&&!cool){cool=50;return B_HEAL;}
  if(P.hp<35&&P.flasks&&B.st==BS_OPEN&&!cool){cool=50;return B_HEAL;}
  if(B.st==BS_OPEN||(B.st==BS_IDLE&&greedy)||(B.st==BS_IDLE&&B.guardn<2)){if(d>78)*held|=fw;else if(!cool){cool=7;return B_ATK;}}
  return p;}
static void game1(int k,float err,float know,int diff,int*win,float*sec,int*df,int*hu){
  sv.diff=(u8)diff;static int off=-1;if(off<0)off=getenv("SEED")?atoi(getenv("SEED"))*1000:0; /* SEED: 別の乱数で測り直す */rng=(u32)((k+off)*7919+13)|1;fight_start(0);int t=0;for(;t<60*600;t++){u32 h=0,p=brain(err,know,0,&h);if(gstate==G_DEAD){break;}if(gstate==G_WIN)break;if(B.st==BS_INTRO)p=B_ATK;go(h,p);sane();}
  *win=gstate==G_WIN;*sec=ftime/60.f;*df=deflects;*hu=hurts;}
static void bot(int d){
  static const struct{const char*n;float e,k;}lv[]={{"達人   ",1.2f,.98f},{"慣れた人",2.6f,.85f},{"普通   ",4.0f,.65f},{"初めて ",6.0f,.35f}};static const char*const dn[]={"やさしい","ノーマル","ハード"};
  if(d<3)for(int l=0;l<4;l++){int w=0,D=0,HU=0;float T=0,TW=0,ph=0;const int N=24;for(int i=0;i<N;i++){int q,a,b;float s;game1(i+l*100,lv[l].e,lv[l].k,d,&q,&s,&a,&b);w+=q;T+=s;if(q)TW+=s;D+=a;HU+=b;ph+=B.phase+1;}
    printf("%s %s 勝率 %3d%% (再起なし) 平均 %3.0f秒 勝ち %3.0f秒 段階 %.1f 弾き %3d 被弾 %2d\n",dn[d],lv[l].n,w*100/N,T/N,w?TW/w:0,ph/N,D/N,HU/N);}
  if(d<3)printf("カメラ %d: 画面の外 %.2f%% 相手が隠れる %.2f%%\n",d,cam_out*100./cam_n,cam_hid*100./cam_n);CHECK(cam_out*50<=cam_n&&cam_hid*20<=cam_n,"カメラが2人を収めていない");
  /* 何もしない・連打だけでは勝てないこと */
  if(d<3)return;
  int w=0;for(int i=0;i<20;i++){sv.diff=0;rng=(u32)i*991+7;fight_start(0);for(int t=0;t<60*240&&gstate==G_PLAY;t++){go(B_R,t%7==0?B_PARRY:t%9==0?B_ATK:0);sane();}w+=gstate==G_WIN;}
  int c=0;for(int i=0;i<20;i++){sv.diff=0;rng=(u32)i*991+7;fight_start(0);for(int t=0;t<60*240&&gstate==G_PLAY;t++){in_held=(t/200%2?B_L:B_R)|(hypotf(bb.p.x-bp.p.x,bb.p.z-bp.p.z)>76?B_U:0);in_press=t%9==0?B_ATK:0;in_held|=in_press;game_tick();in_press=0;sane();}c+=gstate==G_WIN;}
  printf("回り込みと攻撃だけ (やさしい) の勝ち: %d/20\n",c);
  printf("連打だけ (やさしい) の勝ち: %d/20\n",w);
}
static void fuzz(int seed){
  rng=(u32)seed*77773+5;u32 r=rng;int won=0,kills=0;const int N=60*60*3;
  for(int t=0;t<N;t++){r=r*1664525u+1013904223u;static u32 h;if(r>>28<3)h=(r>>8)&0x1fff&~(r>>30?B_MENU|B_BACK:0u);static u32 o;in_held=h;in_press=h&~o;o=h;
    if(t%900==0){prac_mv=(int)(r>>16)%boss_moves();if(t/900%2){sv.diff=(u8)(r>>13&1);fight_start(1);}else{fight_start(0);boss_init((int)(r>>20)%3);B.st=BS_IDLE;}}
    if(gstate==G_PLAY&&r>>22==5){B.post=99;kills++;}if(key_cap>=0)key_cap=-1;quit_flag=0;won+=gstate==G_WIN;
    game_tick();if(gstate==G_PLAY)sane();if(t%40==0)game_draw();}
  for(int g=0;g<=G_WIN;g++){gstate=g;game_draw();}
  printf("乱打 %d: %d フレーム 問題なし (崩し %d)\n",seed,N,kills);(void)won;
}
static void moves(int d){
  for(int m=0;m<boss_moves();m++)if(boss_has(m)){int seen=0,ends=0;sv.diff=(u8)d;prac_mv=m;rng=(u32)m*31+9;fight_start(1);
    for(int t=0;t<60*20;t++){u32 h=0,p=brain(0,1,0,&h);if(p==B_ATK&&!P.over)p=0;if(B.st==BS_BREAK)p=0;int st=B.st;go(h,p);sane();seen|=B.st==BS_ATK;ends+=st==BS_ATK&&B.st==BS_OPEN;if(B.st==BS_BREAK){B.post=0;B.st=BS_IDLE;}if(t%200==0)game_draw();}
    CHECK(seen&&ends>=2,"技が終わらない %s",boss_mvname(m));if(d==1)printf("%-24s %d回 弾き・見切り %3d 被弾 %d\n",boss_mvname(m),ends,deflects,hurts);CHECK(hurts<=ends,"正しく応じても当たる %s 難易度%d (%d/%d)",boss_mvname(m),d,hurts,ends);}
  static const int reds[FO_N][5]={{3,4,10,22},{3,4,9,9},{3,4,9,9},{3,4,14,11,22}};const int*red=reds[foe]; /* 突き、払い、抱擁など */static const u32 dir[]={B_D,B_U,B_L,B_R};for(int i=0;i<4+(foe==FO_GROK);i++)for(int f=0;f<4;f++){if(f==1&&(i==0||(i==3&&!foe)||(i>1&&foe==FO_GEMINI)))continue; // 突きへの前回避は見切り
    sv.diff=(u8)d;prac_mv=red[i];rng=77;fight_start(1);int tried=0,ok=0;for(int t=0;t<60*20;t++){int l=99,r;int c=boss_next(&l,&r);u32 k=0;float D=B.x-P.x;in_held=0;raw_=0;P.hp=HPMAX;if(!boss_red())c=0; /* 赤くない振りは数えない */if(B.st==BS_ATK&&!c)P.inv=2;if(!c&&D>90)in_held=B_U;if(c&&l==5&&D<r&&P.st==PS_MOVE&&t<60*20-20){tried++;in_held=dir[f];k=B_DODGE;}in_press=k;in_held|=k;int j=justs;game_tick();if(justs>j)ok+=B.st==BS_OPEN||B.st==BS_BREAK;sane();if(B.st==BS_BREAK){B.post=0;B.st=BS_IDLE;}}
    CHECK(tried>=3&&ok==tried,"寸前の回避で怯まない %s 向き%d 難易度%d (%d/%d)",boss_mvname(red[i]),f,d,ok,tried);}
  /* 光線: 立ち止まれば当たり、正面を狙う線が固まったら横へ歩けば当たらない (両脇だけの4本は、止まっていれば当たらない) */
  static const int ray[]={5,20};if(foe==FO_CLAUDE)for(int i=0;i<2;i++)for(int w=0;w<2;w++){sv.diff=(u8)d;prac_mv=ray[i];rng=9;fight_start(1);int n=0,was=0;for(int t=0;t<60*20;t++){in_press=0;int mid_=0;for(int j=0;j<NHZ;j++)mid_|=haz[j].k==HZ_LASER&&fabsf(haz[j].w)<.01f&&haz[j].t>=haz[j].wind-LOCK;in_held=w&&mid_?B_R:0;int h0=hurts,on=0;if(B.st==BS_IDLE){V3 m={(bp.p.x+bb.p.x)/2,0,(bp.p.z+bb.p.z)/2};bp.p.x-=m.x;bp.p.z-=m.z;bb.p.x-=m.x;bb.p.z-=m.z;} /* 壁際で歩けなくならないように */for(int j=0;j<NHZ;j++)on|=haz[j].k==HZ_LASER&&haz[j].t>=haz[j].wind-1;P.hp=HPMAX;game_tick();sane();n+=hurts>h0&&on;was+=on;}
    CHECK(was>60&&(w?n==0:n>=3),"光線 技%d %s (照射%d 被弾%d)",ray[i],w?"歩いて避けられない":"追ってこない",was,n);}
  /* 宙の相手: 地上の攻撃は届かず、二段ジャンプからの空中攻撃2回で落ちる。降りた後は床に戻る */
  for(int w=0;w<2;w++){prac_mv=foe==FO_GROK?18:foe==FO_GEMINI?13:foe==FO_GPT?10:27;rng=5;fight_start(1);sv.diff=(u8)d;int up=0,fell=0;for(int t=0;t<60*24&&!fell;t++){float hp=B.hp;int hv=B.hover&&B.y<-60;P.inv=9;P.hp=HPMAX;u32 p=0;in_held=0;
      if(w==0)p=t%20==0?B_ATK:0;else if(hv){if(B.x-P.x>70)in_held=B_R;if(!P.air)p=B_JUMP;else if(P.st==PS_MOVE&&P.y<-42&&B.x-P.x<84)p=B_ATK;else if(P.vy>0&&!P.dj)p=B_JUMP;}else if(B.x-P.x>90)in_held=B_R;
      go(in_held,p);sane();up+=B.hover;if(w==0&&hv)CHECK(B.hp>=hp,"地上の攻撃が宙に届いた");fell=hv&&B.st==BS_OPEN&&B.open>90;}
    CHECK(up>(w?20:60)&&fell==w,"撃ち落とし %d (滞空%d 落下%d)",w,up,fell);for(int i=0;i<40;i++)go(0,0);if(fell)CHECK(B.y>-3||B.st==BS_ATK,"宙に残った %.0f",B.y);}
  /* 巨大な尾: 立っていれば3回とも当たり、跳べば越えられる。守りでは防げず、崩せば止まる */
  if(foe==FO_GPT)for(int w=0;w<4;w++){sv.diff=(u8)d;prac_mv=8;rng=3;fight_start(1);int n=0,sweeps=0;for(int t=0;t<900;t++){P.hp=HPMAX;u32 p=0,h=0;int act=0;for(int j=0;j<NHZ;j++)if(haz[j].k==HZ_TAIL){act=1;if(haz[j].t==haz[j].wind)sweeps++;if(w==1&&haz[j].t==haz[j].wind+TAIL_S/2-9)p=B_JUMP;}if(w==2){h=B_PARRY;if(t%20==0)p=B_PARRY;}int h0=hurts;raw_=0;in_held=h|p;in_press=p;game_tick();in_press=0;sane();n+=hurts>h0&&act;
      if(w==3&&sweeps==2){boss_break();for(int k=0;k<60;k++)go(0,0);CHECK(tail_on==0&&fabsf(bb.spin)<.01f,"崩れても尾が残る");for(int j=0;j<NHZ;j++)CHECK(!haz[j].k,"崩れても技が残る");break;}if(sweeps==3&&B.st==BS_OPEN)break;}
    if(w<3)CHECK(sweeps==3&&n==(w==1?0:3),"巨尾の三薙ぎ %d (払い%d 被弾%d)",w,sweeps,n);}
  /* 星飾りの光柱: 立ち尽くせば当たり、盥では防げず、歩くか回避で星の外へ出れば当たらない。崩せば止まる */
  if(foe==FO_GEMINI)for(int w=0;w<4;w++){sv.diff=(u8)d;prac_mv=17;rng=11;fight_start(1);int n=0,seen=0,nova=0;for(int t=0;t<900;t++){P.hp=HPMAX;u32 h=0;int on=0;for(int j=0;j<NHZ;j++)if(haz[j].k==HZ_STAR){on=1;seen+=haz[j].t==1;nova|=haz[j].r1>200;}u32 k=w==2?brain(0,2,0,&h):0;if(w!=2)raw_=0;int h0=hurts;in_held=w==2?raw_:w==1?B_PARRY:0;in_press=w==1&&t%20==0?B_PARRY:on&&k==B_DODGE?k:0;if(!on)in_held=0;game_tick();in_press=0;sane();n+=hurts>h0&&on;
      if(w==3&&seen>8){boss_break();for(int k=0;k<20;k++)go(0,0); // 崩した瞬間の静止が解けてから
        for(int j=0;j<NHZ;j++)CHECK(!haz[j].k,"崩れても星が残る");break;}if(nova&&!on&&B.st==BS_OPEN)break;}
    if(w<3)CHECK(seen==33&&nova&&(w==2?n==0:n>=4),"星飾りの光柱 %d (星%d 被弾%d)",w,seen,n);}
  /* 九つの命: 糸に乗り、8匹の猫が順に来る。立っていれば当たり、弾けず守れず、歩くか回避で避けられる。崩せば消える */
  if(foe==FO_GEMINI)for(int w=0;w<4;w++){sv.diff=(u8)d;prac_mv=15;rng=21;fight_start(1);int n=0,seen=0,def=0,on=0,was=0;for(int t=0;t<900;t++){P.hp=HPMAX;P.post=0;u32 h=0;on=0;for(int j=0;j<NCAT;j++){on+=cat[j].on;seen+=cat[j].on&&cat[j].t==1;}u32 k=w==2&&on?brain(0,1,0,&h):0;if(!(w==2&&on))raw_=0;int h0=hurts,d0=deflects;in_held=w==2?raw_:w==1?B_PARRY:0;in_press=w==1&&on&&t%16==0?B_PARRY:k==B_DODGE?k:0;in_held|=in_press;game_tick();in_press=0;sane();n+=hurts>h0&&on;def+=deflects-d0;
      if(on&&perch)CHECK(B.y<-74&&hypotf(bb.lat,B.vx)<.01f,"糸の上に留まっていない %.0f",B.y);if(w==3&&seen==NCAT&&t>150){boss_break();for(int k_=0;k_<20;k_++)go(0,0);for(int j=0;j<NCAT;j++)CHECK(!cat[j].on,"崩れても猫が残る");break;}was|=on;if(was&&!on&&B.st==BS_OPEN)break;}
    if(w<3)CHECK(seen==NCAT&&!def&&(w==2?n==0:n>=4),"九つの命 %d (猫%d 被弾%d 弾き%d)",w,seen,n,def);}
  /* 糸はジェミニの頭より高く張られ、乗っている所は二段ジャンプで届く。撃ち落とせる */
  if(foe==FO_GEMINI){int fell=0;float top=0;for(int k=0;k<6;k++){prac_mv=15;rng=(u32)k*17+5;fight_start(1);sv.diff=(u8)d;for(int t=0;t<400;t++){int hv=B.hover&&perch&&B.y<-90;top=MAX(top,-B.y);P.inv=9;P.hp=HPMAX;u32 p=0;in_held=0;if(hv){if(B.x-P.x>60)in_held=B_R;if(B.x-P.x<110){if(!P.air)p=B_JUMP;else if(P.st==PS_MOVE&&P.y-B.y<40&&B.x-P.x<84)p=B_ATK;else if(P.vy>0&&!P.dj)p=B_JUMP;}}go(in_held,p);sane();if(hv&&B.st==BS_OPEN&&B.open>90){fell++;break;}}}CHECK(fell>=5&&top>100,"糸の上から撃ち落とせない %d/6 高さ%.0f",fell,top);}
  /* 投げ斧: 立つ・守る・歩く・転がる、では必ず当たり、跳べば当たらない */
  if(foe==FO_GROK)for(int w=0;w<6;w++){sv.diff=(u8)d;prac_mv=12;rng=7;fight_start(1);int n=0,def=0,leg=0,was=0;for(int t=0;t<700;t++){P.hp=HPMAX;P.post=0;if(w!=5&&P.inv>0&&P.st==PS_MOVE)P.inv=0;u32 k=0;in_held=0;float D=hypotf(axe.p.x-bp.p.x,axe.p.z-bp.p.z);if(axe.on){was=1;if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2)in_held=B_R;if(w==3||w==4){in_held=w==3?B_L:B_D;if(D<AXE_R+AXE_V*(d+1)*2&&!axe.past)k=B_DODGE;}if(w==5&&axe.leg<2&&!axe.past&&D<AXE_R+AXE_V*7&&!P.air)k=B_JUMP;}
      int h0=hurts,d0=deflects,l0=axe.leg;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;leg+=axe.leg!=l0&&axe.on;if(was&&!axe.on&&B.st==BS_OPEN)break;}
    CHECK(was&&leg==2&&!def&&n==(w==5?0:2),"投げ斧 %d (当たり%d 弾き%d 段%d)",w,n,def,leg);}
  /* 旋風: 弾けず、守れず、跳べず、歩いても振り切れない。触れる寸前の回避 (4方向) だけが通る */
  if(foe==FO_GROK)for(int w=0;w<8;w++){sv.diff=(u8)d;prac_mv=15;rng=7;fight_start(1);int n=0,def=0,was=0;for(int t=0;t<900;t++){P.hp=HPMAX;P.post=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;u32 k=0;in_held=0;float D=hypotf(bb.p.x-bp.p.x,bb.p.z-bp.p.z);static const u32 dir_[4]={B_U,B_L,B_R,B_D};if(whirl.on){was=1;if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2)in_held=B_R;if(w==3&&whirl.dash&&!whirl.done&&D<WHL_R+WHL_V*6&&!P.air)k=B_JUMP;if(w>3){in_held=whirl.dash?dir_[w-4]:0;if(whirl.dash&&!whirl.done&&!whirl.past&&D<WHL_R+WHL_V*4)k=B_DODGE;}}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;if(was&&!whirl.on&&B.st==BS_OPEN)break;}
    CHECK(was&&!def&&(w>3?n==0:n>=3),"旋風 %d (当たり%d 弾き%d)",w,n,def);}
  /* 黒い大斧: 弾けず、守れず、跳べない。回避なら当たらない。崩せば止まる。眷属は消えず、崩れている間は撃たない */
  if(foe==FO_GROK)for(int w=0;w<6;w++){sv.diff=(u8)d;prac_mv=18;rng=7;fight_start(1);int n=0,def=0,sl=0;for(int t=0;t<900;t++){P.hp=HPMAX;P.post=0;for(int i=0;i<NSH;i++)if(sh[i].k==J_DARK)sh[i].k=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;u32 k=0;in_held=0;int l=99;for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_SLAM)l=haz[i].wind-haz[i].t;if(l==1)sl++;if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2&&l==10)k=B_JUMP;if(w==3||w==4){in_held=l<8?(w==3?B_L:B_U):0;if(l==6)k=B_DODGE;}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;if(w==5&&sl==1&&l<40&&l>20){boss_break();for(int i=0;i<60;i++)go(0,0);for(int i=0;i<NHZ;i++)CHECK(!haz[i].k,"崩れても黒斧が残る");CHECK(dark_k==0&&fam[0].on>0&&!fam[0].ch&&!fam[1].ch,"崩れた後の眷属");sl=9;break;}if(sl&&B.st==BS_OPEN)break;}
    CHECK(w==5?sl==9:sl==4&&!def&&n==(w>2?0:4),"黒い大斧 %d (落下%d 当たり%d 弾き%d)",w,sl,n,def);}
  /* 黒翼の断頭: 2撃目までの間は同じで、3撃目と4撃目の間は毎回違う */
  if(foe==FO_GROK){int lo[4]={999,999,999,999},hi[4]={0};for(int q=0;q<12;q++){sv.diff=(u8)d;prac_mv=18;rng=(u32)q*97+3;fight_start(1);int sl=0,at=0;for(int t=0;t<1100&&sl<4;t++){P.hp=HPMAX;P.inv=9;go(0,0);if(hitstop)continue;at++;for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_SLAM&&haz[i].t==haz[i].wind){if(sl)lo[sl]=MIN(lo[sl],at),hi[sl]=MAX(hi[sl],at);at=0;sl++;}}CHECK(sl==4,"断頭の数 %d",sl);}
    CHECK(hi[1]-lo[1]<=2&&hi[2]-lo[2]>=20&&hi[3]-lo[3]>=20&&hi[3]-lo[3]<=SLAM_X+2,"断頭の間 %d-%d %d-%d %d-%d",lo[1],hi[1],lo[2],hi[2],lo[3],hi[3]);}
  /* 滅びの斧風: 弾けず、守れず、跳んでも当たる。触れる寸前の回避 (4方向) だけが通る */
  if(foe==FO_GROK)for(int w=0;w<8;w++){sv.diff=(u8)d;prac_mv=21;rng=7;fight_start(1);int n=0,def=0,ga=0;for(int t=0;t<900;t++){P.hp=HPMAX;P.post=0;for(int i=0;i<NSH;i++)if(sh[i].k==J_DARK)sh[i].k=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;u32 k=0;in_held=0;float al=999;static const u32 dir_[4]={B_U,B_L,B_R,B_D};
      for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_GALE){Haz*h=&haz[i];ga+=h->t==h->wind&&!hitstop;float a=(bp.p.x-h->p.x)*sinf(h->a)+(bp.p.z-h->p.z)*cosf(h->a);if(h->t>=h->wind-2&&a>-20)al=MIN(al,a+MAX(h->wind-h->t,0)*GALE_V);}
      if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2&&al<GALE_V*9&&!P.air)k=B_JUMP;if(w>2&&w<7&&al<GALE_V*4){in_held=dir_[w-3];k=B_DODGE;}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;if(w==7&&ga==1){boss_break();for(int i=0;i<90;i++)go(0,0);for(int i=0;i<NHZ;i++)CHECK(!haz[i].k,"崩れても黒い衝撃波が残る");ga=9;break;}if(ga&&B.st==BS_OPEN&&B.t>30)break;}
    CHECK(w==7?ga==9:ga==4&&!def&&(w>2?n==0:n>=3),"滅びの斧風 %d (放つ%d 当たり%d 弾き%d)",w,ga,n,def);}
  /* 黒翼の大薙ぎ: 弾けず守れない。跳べば越えられ、寸前の回避でも抜けられる */
  if(foe==FO_GROK)for(int w=0;w<5;w++){sv.diff=(u8)d;prac_mv=22;rng=7;fight_start(1);int n=0,def=0,sw_n=0;for(int t=0;t<600;t++){P.hp=HPMAX;P.post=0;for(int i=0;i<NSH;i++)if(sh[i].k==J_DARK)sh[i].k=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;u32 k=0;in_held=0;int l=99,r,c=boss_next(&l,&r);if(c!=C3_REAP)l=99;sw_n+=l==1&&!hitstop;if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2&&l==12)k=B_JUMP;if(w==3&&l<8){in_held=B_L;if(l==4)k=B_DODGE;}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;if(w==4&&sw_n==1){boss_break();for(int i=0;i<60;i++)go(0,0);for(int i=0;i<NHZ;i++)CHECK(!haz[i].k,"崩れても横薙ぎが残る");CHECK(dark_k==0&&fabsf(bb.spin)<.01f,"崩れた後の向き %.2f",bb.spin);sw_n=9;break;}if(sw_n&&B.st==BS_OPEN)break;}
    CHECK(w==4?sw_n==9:!def&&(w>1?n==0&&sw_n>0:n==2&&sw_n==2),"横薙ぎ %d (振り%d 当たり%d 弾き%d)",w,sw_n,n,def);}
  /* 白竜: 弾けず、守れず、歩いても跳んでも当たり、触れる寸前の回避 (4方向) だけが通る。崩せば消える */
  if(foe==FO_GPT)for(int w=0;w<9;w++){sv.diff=(u8)d;prac_mv=15;rng=7;fight_start(1);int n=0,def=0,was=0,ps=0,p0=0,m0=0;float near_=999;for(int t=0;t<1100;t++){P.hp=HPMAX;P.post=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;u32 k=0;in_held=0;float D=hypotf(dragon.p.x-bp.p.x,dragon.p.z-bp.p.z);int live=dragon.on&&dragon.mode==3&&!dragon.past&&!dragon.done;static const u32 dir_[4]={B_U,B_L,B_R,B_D};if(dragon.on){was=1;if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2)in_held=B_R;if(w==3&&live&&D<DGR+DGV*8&&!P.air)k=B_JUMP;if(w>3&&w<8){in_held=dir_[w-4];if(live&&D<DGR+DGV*4)k=B_DODGE;}}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;ps+=dragon.past>0&&!p0;p0=dragon.past;if(dragon.mode==3&&m0!=3)near_=MIN(near_,hypotf(dragon.p.x-bp.p.x,dragon.p.z-bp.p.z));m0=dragon.mode;if(w==8&&ps==1){boss_break();for(int i=0;i<60;i++)go(0,0);CHECK(!dragon.on&&dragon.k==0&&!boss_hold,"崩れても竜が残る");break;}if(was&&!dragon.on&&B.st==BS_OPEN)break;}
    if(w<8)CHECK(was&&ps==3&&!def&&(w>3?n==0:n==3)&&near_>120,"白竜 %d (突進%d 当たり%d 弾き%d 始まりの間合い%.0f)",w,ps,n,def,near_);}
  /* 光の刃: 戦場のどこに立っても4回当たり、全て弾ける。横 (1・3回目) は跳び越え、縦は横への回避で外れる */
  if(foe==FO_GPT)for(int far=0;far<2;far++)for(int w=0;w<3;w++){sv.diff=(u8)d;prac_mv=16;rng=7;fight_start(1);int n[4]={0},def=0,seen=0;for(int t=0;t<600;t++){P.hp=HPMAX;P.post=0;B.post=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;if(B.st!=BS_ATK)B.cool=1;if(B.st==BS_ATK&&B.hi==0&&B.ht<3&&far){bp.p=(V3){0,0,-430};bb.p=(V3){0,0,430};}int l=99,r,c=boss_next(&l,&r),hi=B.hi;u32 k=0;in_held=0;if(c){seen=1;if(w==1&&l==4)k=B_PARRY;if(w==2&&boss_sw()==S_WIDE&&l==10)k=B_JUMP;if(w==2&&boss_sw()==S_FALL&&l<=6){in_held=B_R;if(l==6)k=B_DODGE;}}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();if(c&&hi<4)n[hi]+=hurts>h0;def+=deflects-d0;if(seen&&B.st==BS_OPEN)break;}
    int m=n[0]+n[1]+n[2]+n[3];CHECK(seen&&(w==0?m==4&&!def:w==1?!m&&def==4:!m&&!def),"光の刃 遠さ%d %d (当たり %d%d%d%d 弾き%d)",far,w,n[0],n[1],n[2],n[3],def);}
  /* 竜の左腕: 立つ・守る・跳ぶ、では3回とも当たり、弾けない。引きつけた回避 (4方向) だけが通る。崩せば消える */
  if(foe==FO_GPT)for(int w=0;w<8;w++){sv.diff=(u8)d;prac_mv=17;rng=7;fight_start(1);int n=0,def=0,hit=0;for(int t=0;t<500;t++){P.hp=HPMAX;P.post=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;int l=99,r,c=boss_next(&l,&r);u32 k=0;in_held=0;static const u32 dir_[4]={B_U,B_L,B_R,B_D};if(c==C3_CLAW){hit+=l==1;if(w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(w==2&&(l==24||l==12))k=B_JUMP;if(w>2&&w<7){in_held=l<12?dir_[w-3]:0;if(l==5)k=B_DODGE;}}
      int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;if(w==7&&hit){boss_break();for(int i=0;i<60;i++)go(0,0);CHECK(!claw.act&&claw.k<CLAW_K+.05f&&claw.k>.2f,"崩れた後の竜の腕 %.2f",claw.k);break;}if(hit&&B.st==BS_OPEN)break;}
    if(w<7)CHECK(!def&&(w>2?n==0:n==3),"竜の左腕 %d (当たり%d 弾き%d)",w,n,def);}
  /* 咆哮: 光線は5本で、向きは毎回違う。弾けず守れず跳べず、赤い帯から歩くか回避で出れば当たらない。撃ち落とせば止まる */
  if(foe==FO_GPT)for(int w=0;w<5;w++){int n=0,def=0,all=0;float lo=9,hi=-9;for(int s=0;s<8;s++){sv.diff=(u8)d;prac_mv=18;rng=(u32)s*97+3;fight_start(1);int seen=0;for(int t=0;t<600;t++){P.hp=HPMAX;P.post=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;int on=0;for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_BEAM){on=1;if(haz[i].t==1&&!hitstop){seen++;float a=atan2f(haz[i].s[1].x-haz[i].s[0].x,haz[i].s[1].z-haz[i].s[0].z);lo=MIN(lo,a);hi=MAX(hi,a);}}u32 k=0,h=0;raw_=0;in_held=0;if(on&&w==1){in_held=B_PARRY;if(t%14==0)k=B_PARRY;}if(on&&w==2&&!P.air)k=B_JUMP;if(on&&w==3){k=brain(0,2,0,&h);if(k!=B_DODGE)k=0;in_held=raw_;}
        int h0=hurts,d0=deflects;in_press=k;in_held|=k;game_tick();in_press=0;sane();n+=hurts>h0;def+=deflects-d0;if(w==4&&seen==3){B.airhit=2;boss_fall();for(int i=0;i<30;i++)go(0,0);for(int i=0;i<NHZ;i++)CHECK(haz[i].k!=HZ_BEAM||haz[i].t>haz[i].wind+BM_T,"落ちても光線が残る");break;}if(seen&&B.st==BS_OPEN)break;}all+=seen;}
    if(w<4)CHECK(all==40&&!def&&(w==3?n==0:n>=4)&&hi-lo>3,"咆哮 %d (光線%d 当たり%d 弾き%d 向き%.1f)",w,all,n,def,hi-lo);}
  /* 星投げは6つ。双子座の分身は、糸の上の3人が、斬り3回と星6つ、最後に本体。立っていれば当たり、全て弾ける。崩せば消える */
  if(foe==FO_GEMINI){sv.diff=(u8)d;prac_mv=5;rng=5;fight_start(1);int c=0,pv[NSH]={0};float v=0;for(int t=0;t<400;t++){P.inv=9;go(0,0);for(int i=0;i<NSH;i++){int on=sh[i].k==J_PAGE&&sh[i].t<=1;c+=on&&!pv[i];pv[i]=on;if(sh[i].k==J_PAGE){V3 q=shot_vel(i);v=MAX(v,hypotf(q.x,q.z));}}if(c&&B.st==BS_OPEN)break;}CHECK(c==6&&v>12,"星投げ %d個 速さ%.1f",c,v);
    for(int w=0;w<3;w++)for(int s=0;s<3;s++){prac_mv=13;rng=(u32)s*31+5;fight_start(1);int two=0,cut=0,st=0,ds=0,q[NSH]={0},ot[2]={0};float mn=999;for(int t=0;t<700;t++){P.hp=HPMAX;P.post=0;B.post=0;u32 h=0,p=w==1?brain(0,1,0,&h):0;if(p!=B_PARRY)p=0;int d0=deflects;raw_=0;go(0,p);ds+=deflects-d0;two+=clone[0].on&&clone[1].on&&perch;for(int i=0;i<2;i++)if(clone[i].on){cut+=clone[i].t==clone[i].wind&&ot[i]!=clone[i].t;ot[i]=clone[i].t;if(clone[i].t==20)mn=MIN(mn,clone[i].b.p.y);}for(int i=0;i<NSH;i++){int on=sh[i].k==J_PAGE&&sh[i].t<=1;st+=on&&!q[i];q[i]=on;}
        if(w==2&&two==40){boss_break();for(int k=0;k<20;k++)go(0,0);CHECK(!clone[0].on&&!clone[1].on,"崩れても分身が残る");break;}if(two&&B.st==BS_OPEN)break;}
      if(w<2)CHECK(two>60&&cut==(w?cut:3)&&st==6&&mn>74&&(w?hurts==0&&ds==10:hurts>=3),"双子座の分身 %d (3人%d 斬り%d 星%d 高さ%.0f 被弾%d 弾き%d)",w,two,cut,st,mn,hurts,ds);}}
  /* 糸渡り: 着いた所が糸の上。双子: 両方の斬りが来て、全て弾ける */
  if(foe==FO_GEMINI){sv.diff=(u8)d;prac_mv=18;rng=5;fight_start(1);int n=0;for(int t=0;t<1500;t++){P.hp=HPMAX;P.inv=9;go(0,0);int l=99,r,c=boss_next(&l,&r);if(c!=C3_WIRE||l!=1)continue;float m=1e9f;for(int i=0;i<NWI;i++)for(int u=0;u<=200;u++){V3 q=wire_pt(&wire[i],u/200.f);m=MIN(m,hypotf(hypotf(q.x-bb.p.x,q.z-bb.p.z),q.y-bb.p.y));}CHECK(m<14,"糸から離れている %.1f",m);n++;}CHECK(n>=10,"糸に乗らない %d",n);
    prac_mv=19;rng=5;fight_start(1);int df=0,tw=0,q0=0,hu=0;for(int t=0;t<900;t++){P.hp=HPMAX;u32 h=0,p=brain(0,1,0,&h);if(p!=B_PARRY)p=0;int d0=deflects,h0=hurts;tw+=clone[0].on&&clone[0].twin&&clone[0].t==clone[0].wind-1;go(0,p);df+=deflects-d0;hu+=hurts-h0;if(B.st==BS_BREAK){B.post=0;B.st=BS_IDLE;}if(q0==BS_ATK&&B.st==BS_OPEN)break;q0=B.st;}CHECK(tw==4&&df>=7&&hu==0,"双子 斬り%d 弾き%d 被弾%d",tw,df,hu);
    int f[3]={0};for(int k=0;k<3;k++){prac_mv=1;rng=5;fight_start(1);B.phase=k;for(int t=0;t<400&&B.st!=BS_OPEN;t++){P.inv=9;P.hp=HPMAX;f[k]+=B.st==BS_ATK;go(0,0);}}float q=f[0]/(float)f[1];CHECK(q>1.16f&&q<1.24f&&f[1]==f[2],"第二・第三段階の速さ %.2f %d %d",q,f[1],f[2]);printf("第二・第三段階の攻めの速さ %.2f倍\n",q);}
  puts("寸前の回避 (前後左右): 問題なし\n全ての技: 問題なし");
}
/* 敵がどれだけ動くか: 1秒あたりの移動と、間合いの散らばり */
static void roamt(void){for(int d=0;d<3;d++){sv.diff=(u8)d;double go_=0,s=0,s2=0;int n=0,mel=0,far=0,was=0,ch=0,pc=0,one=0,mx=0;for(int k=0;k<6;k++){rng=(u32)k*77+5;fight_start(0);boss_init(d);scene_make(d);B.st=BS_IDLE;for(int t=0;t<60*40;t++){V3 a=bb.p;P.hp=HPMAX;u32 h=0,p=brain(2,.9f,0,&h);go(h,p);if(B.st!=BS_IDLE&&B.st!=BS_ATK)continue;double q=hypotf(bb.p.x-a.x,bb.p.z-a.z),D=hypotf(bb.p.x-bp.p.x,bb.p.z-bp.p.z);if(B.st==BS_ATK){CHECK(boss_has(B.mv),"無くした技が出た %s",boss_mvname(B.mv));if(!was)one++;if(B.chain&&(!was||B.chain!=pc)&&B.chain==1)ch++;mx=MAX(mx,B.chain+1);}if(B.st==BS_ATK&&(!was||B.chain!=pc)){if(boss_far(B.mv))far++;else mel++;}was=B.st==BS_ATK;pc=B.chain;go_+=q;s+=D;s2+=D*D;n++;}}printf("段階%d 敵の移動 %.0f/秒 間合い 平均%.0f 散らばり%.0f 近距離の技 %d%% (%d回中) 連係 %d/%d 最長%d技\n",d+1,go_/n*60,s/n,sqrt(s2/n-s/n*s/n),mel*100/MAX(mel+far,1),mel+far,ch,one,mx);CHECK(ch*5>=one&&mx>=2,"連係が出ない");}}
/* 段階選び・回避の間・飛行・投げ技が無いこと */
static void rules(void){
  for(int d=0;d<3;d++)for(int s=1;s<4;s++){sv.diff=(u8)d;sv.cleared=0;memset(sv.best,0,sizeof sv.best);memset(sv.best2,0,sizeof sv.best2);memset(sv.cleared2,0,3);stage_sel=s;fight_start(0);int mx=0,mn=9;float hi=0,lo=99;int n=0;for(int t=0;t<60*500&&gstate!=G_WIN;t++){P.hp=HPMAX;u32 h=0,p=brain(1.2f,.98f,0,&h);go(h,p);sane();if(gstate==G_PLAY){mx=MAX(mx,B.phase);mn=MIN(mn,B.phase);}CHECK(P.st!=PS_THROW&&P.st!=PS_SPOUT,"特殊技が出た");CHECK(B.st!=BS_ATK||boss_has(B.mv),"無くした技が出た");if(B.st==BS_IDLE&&B.t>40){hi=MAX(hi,bb.p.y);lo=MIN(lo,bb.p.y);n++;}}
    CHECK(gstate==G_WIN,"段階%d が終わらない",s);CHECK(mx==s-1&&mn==s-1,"段階%d なのに %d-%d",s,mn+1,mx+1);CHECK(!sv.cleared&&!sv.best[d]&&!sv.best2[0][d]&&!sv.best2[1][d]&&!sv.best2[2][d]&&!sv.cleared2[MAX(foe-1,0)],"段階選びが記録に残った");CHECK(!n||(s==3&&(foe==FO_CLAUDE||foe==FO_GPT)?lo>7&&hi<18:hi<1),"段階%d の高さ %.1f-%.1f",s,lo,hi);
    if(d==1)printf("段階%d 単独: %u秒 構え中の高さ %.1f-%.1f\n",s,ftime/60,lo,hi);for(int t=0;t<3&&gstate==G_WIN;t++){in_held=0;in_press=B_OK;game_tick();in_press=0;}CHECK(gstate==G_STAGE,"勝った後に稽古へ戻らない %d",gstate);game_draw();}
  stage_sel=0;prac_mv=0;fight_start(1);int last=-1,gap=999,n=0,pv=0;for(int t=0;t<1200;t++){B.cool=99;B.st=BS_IDLE;P.hp=HPMAX;in_held=B_L;in_press=B_DODGE;game_tick();in_press=0;int q=P.st==PS_DODGE;if(q&&!pv){if(last>=0)gap=MIN(gap,t-last);last=t;n++;}pv=q;}
  CHECK(gap>=DODGE_GAP&&gap<=DODGE_GAP+2&&n>20,"回避の間 %d (%d回)",gap,n);printf("回避の間 %d フレーム\n",gap);
  P.tide=60;P.st=PS_MOVE;P.inv=0;P.buf=0; /* 押し続けた回避の先行入力は捨てる */ for(int t=0;t<60;t++){B.cool=99;go(0,t%10==0?B_SKILL:0);CHECK(P.st==PS_MOVE&&P.tide==60,"特殊技が出た");}
  /* 剣の長さ: 離れて立つと、長い剣の横薙ぎだけが届く */
  if(!foe){int o=long_sword;for(int L=0;L<2;L++){long_sword=L;prac_mv=1;fight_start(1);int n=0,h0=0;for(int t=0;t<400&&!n;t++){int l=99,r;bp.p=(V3){0,0,-52};bb.p=(V3){0,0,52};int c=boss_next(&l,&r);h0=hurts;go(0,0);if(c==SL&&l==1){n=1;CHECK((hurts>h0)==L,"剣の届く距離 長い剣%d",L);}}CHECK(n,"横薙ぎが出ない");}long_sword=o;}
  /* 橙の剣: 第三段階だけ、斬りの30フレーム後に同じ所で斬る。立っていれば両方当たり、弾けて守れて、その場から離れれば外れる。崩せば消える */
  if(!foe)for(int w=0;w<5;w++){prac_mv=0;rng=5;fight_start(1);if(w)B.phase=2;int n=0,ec=0,def=0,gd=0,at=0,late=0;for(int t=0;t<500;t++){P.hp=HPMAX;P.post=0;B.post=0;if(P.inv>0&&P.st==PS_MOVE)P.inv=0;int e4=0,e0=0;for(int i=0;i<NEC;i++)if(echo_[i].on){e4|=echo_[i].t==ECHO_T-4;e0|=echo_[i].t==ECHO_T-1;}if(B.st!=BS_ATK&&B.st!=BS_OPEN)bp.p=(V3){0,0,-35},bb.p=(V3){0,0,35};
      int h0=hurts,d0=deflects,on=0,l=99,r,c=boss_next(&l,&r);for(int i=0;i<NEC;i++)on+=echo_[i].on;if(c==SL&&l==1&&!at)at=t;in_held=w==3&&at?B_PARRY:0;in_press=w==2&&(e4||(c==SL&&l==4))?B_PARRY:0;in_held|=in_press;if(w==4&&on)bp.p=(V3){200,0,-200};if((w==1||w==4)&&c==SL&&l<=2)P.inv=3;game_tick();in_press=0;int on2=0;for(int i=0;i<NEC;i++)on2+=echo_[i].on;ec+=on2>on;if(e0&&!late)late=t-at;if(e0||(c==SL&&l==1)){n+=hurts>h0;def+=deflects-d0;gd+=P.post>0&&hurts==h0;}if(ec>=2&&!on2)break;if(!w&&B.st==BS_OPEN)break;}
    CHECK(w==0?!ec:ec==2&&late>=ECHO_T&&(w==1?n>=1:w==2?!n&&def==4:w==3?!n&&!def&&gd>=2:!n),"橙の剣 %d (数%d 当たり%d 弾き%d 守り%d 遅れ%d)",w,ec,n,def,gd,late);if(w==1)printf("橙の剣: %dフレーム遅れ (止めを含む)\n",late);}
  if(!foe){prac_mv=16;fight_start(1);int s=0;for(int t=0;t<300&&!s;t++){P.hp=HPMAX;go(0,0);for(int i=0;i<NEC;i++)s|=echo_[i].on&&echo_[i].t>5;}CHECK(s,"橙の剣が出ない");boss_break();for(int i=0;i<30;i++)go(0,0);for(int i=0;i<NEC;i++)CHECK(!echo_[i].on,"崩れても橙の剣が残る");}
  /* 竜の鉤爪: 第三段階は、いつも出ていて、近い技の多くに混じる */
  if(foe==FO_GPT){int all=0,cl=0,was=0,mv=-1,hd=0,n=0;for(int k=0;k<12;k++){sv.diff=1;rng=(u32)k*77+5;fight_start(0);boss_init(2);scene_make(2);B.st=BS_IDLE;for(int t=0;t<60*40&&gstate==G_PLAY;t++){P.hp=HPMAX;B.hp=B.hpmax;B.life=1;u32 h=0,p=brain(2,.9f,0,&h);go(h,p);if(t>60&&B.st!=BS_KILLED){n++;hd+=claw.k>.3f;}int c=B.st==BS_ATK;if(c&&(!was||mv!=B.mv)){int q=0;for(int i=0;i<4;i++)q|=B.mv==19+i;all++;cl+=q||B.mv==17;}was=c;mv=B.mv;}}printf("竜の鉤爪: 技の %d%% (%d回中)、見えている割合 %d%%\n",cl*100/MAX(all,1),all,hd*100/MAX(n,1));CHECK(cl*100>=all*30&&hd*100>=n*98,"鉤爪が少ない");}
  /* 六花の分身: 6体の後に本体。立っていれば当たり、弾けば全部防げ、本体が崩れれば分身も消える */
  if(!foe)for(int w=0;w<3;w++){prac_mv=34;fight_start(1);int seen=0,ds=0,dv=0;for(int t=0;t<700;t++){P.hp=HPMAX;int d0=deflects,dive=B.st==BS_ATK&&B.hi==7;for(int i=0;i<NCL;i++)dive&=!clone[i].on;u32 h=0,p=w==1?brain(0,1,0,&h):0;if(p!=B_PARRY)p=0;go(0,p);if(deflects>d0){ds++;dv+=dive;}for(int i=0;i<NCL;i++)seen+=clone[i].on&&clone[i].t==1;
      if(w==2&&seen==3){boss_break();for(int k=0;k<20;k++)go(0,0); /* 止めの演出が明けるまで */for(int i=0;i<NCL;i++)CHECK(!clone[i].on,"崩れても分身が残る");break;}if(seen&&B.st==BS_OPEN)break;}
    if(w<2)CHECK(seen==6&&(w?hurts==0&&ds==7&&dv==1:hurts>=3),"六花の分身 %d (分身%d 被弾%d 弾き%d 本体%d)",w,seen,hurts,ds,dv);}
  /* 太陽の紋章と花びらの連鎖: 立っていれば当たり、弾けず守れず、歩くか回避で避けられる。紋章は燃え残り、踏み続ければまた焼かれ、焦げ跡になれば痛くない。崩せば消える */
  if(!foe)for(int m=24;m<26;m++)for(int d=0;d<3;d++)for(int w=0;w<4;w++){sv.diff=(u8)d;prac_mv=m;rng=(u32)(17+d);fight_start(1);const int k_=m==24?HZ_SUN:HZ_PETAL;int n=0,def=0,seen=0,late=0,cold=0;for(int t=0;t<700;t++){P.hp=HPMAX;P.post=0;u32 h=0,k=0;int on=0,hotin=0;for(int j=0;j<NHZ;j++)if(haz[j].k==k_){on=1;seen+=haz[j].t==1&&!hitstop;hotin|=haz_live(&haz[j])&&haz_in(&haz[j],bp.p.x,bp.p.z);late|=m==24&&haz[j].t>haz[j].wind+20&&haz_live(&haz[j]);}raw_=0;if(w==2&&on)k=brain(0,2,0,&h);
      int h0=hurts,d0=deflects;in_held=w==2?raw_:w==1&&on?B_PARRY:0;in_press=w==1&&on&&t%14==0?B_PARRY:k==B_DODGE?k:0;in_held|=in_press;game_tick();in_press=0;sane();if(hurts>h0){n++;if(!hotin)cold++;}def+=deflects-d0;
      if(w==3&&seen>1&&t>110){boss_break();for(int q=0;q<20;q++)go(0,0);for(int j=0;j<NHZ;j++)CHECK(!haz[j].k,"崩れても床の技が残る");break;}if(seen&&!on)break;if(B.st==BS_IDLE)B.cool=seen?99:1;}
    if(w<3)CHECK(seen==(m==24?3:9)&&!def&&!cold&&(w==2?n==0:n>=3)&&(m==25||late),"%s %d 難易度%d (数%d 当たり%d 弾き%d 外%d)",boss_mvname(m),w,d,seen,n,def,cold);if(d==1&&w<3)printf("%s %s: 当たり%d\n",boss_mvname(m),w==0?"立つ":w==1?"守る":"避ける",n);}
  /* 右スティック: 回しても2人が画面に入り、↑は画面の奥へ動く。押し込みで戻る */
  {int o=cam_n,oo=cam_out;prac_mv=0;fight_start(1);for(int t=0;t<900;t++){B.cool=99;P.hp=HPMAX;stick_x=t<600?.6f:0;stick_y=t<600?sinf(t*.02f):0;stick_c=t==700;if(t==600)cam_uy=PI/2;in_held=t<600?(t/90%2?B_R:B_U):0;in_press=0;V3 q=bp.p;if(t>=610&&t<640)in_held=B_U;game_tick();if(t>=620&&t<640){float f=(bp.p.x-q.x)*cam.s+(bp.p.z-q.z)*cam.c;CHECK(f>.5f,"回したカメラで上が奥にならない %.2f",f);}watch();}
    CHECK((cam_out-oo)*50<=cam_n-o,"回した時に画面から出る %d/%d",cam_out-oo,cam_n-o);CHECK(cam_uy==0&&cam_up==0,"カメラが戻らない");stick_x=stick_y=0;stick_c=0;printf("右スティック: 画面の外 %d/%d\n",cam_out-oo,cam_n-o);}
  /* 敵の弾き: 構えている敵を攻め続けると弾かれ、斬り返しは盥で弾ける */
  /* 第三段階のジェミニ: 斬ると残像を置いて消え、無傷で別の場所に現れて斬り返す */
  if(foe==FO_GEMINI){int van=0,back=0;for(int k=0;k<40;k++){rng=(u32)k*131+7;fight_start(0);boss_init(2);B.st=BS_IDLE;bp.p=(V3){0,0,-35};bb.p=(V3){0,0,35};int m=0;for(int t=0;t<400&&!m;t++){B.cool=99;P.hp=HPMAX;float hp=B.hp;V3 q=bb.p;go(0,t%8==0?B_ATK:0);if(mist_t==MIST-1||mist_t==MIST){m=1;CHECK(B.hp>=hp&&hypotf(bb.p.x-q.x,bb.p.z-q.z)>30&&B.blink>0,"消えたのに残っている");}}
      van+=m;for(int t=0;m&&t<60;t++){int l=99,r;if(boss_next(&l,&r)){back++;break;}go(0,0);}}CHECK(van>=30&&back==van,"残像で消える %d 斬り返し %d",van,back);printf("残像で消える: %d/40\n",van);}
  /* 第三段階のグロック: 斬るとコウモリになって離れ、無傷で戻って斬り返す。眷属は2匹いつも居て、黒い弾は弾ける */
  if(foe==FO_GROK){int van=0,back=0;for(int k=0;k<40;k++){rng=(u32)k*131+7;fight_start(0);boss_init(2);B.st=BS_IDLE;bp.p=(V3){0,0,-35};bb.p=(V3){0,0,35};int m=0,p0=foe_parries;for(int t=0;t<400&&!m&&foe_parries==p0;t++){B.cool=99;P.hp=HPMAX;float hp=B.hp;V3 q=bb.p;go(0,t%8==0?B_ATK:0);if(flock.t>=FLK-1){m=1;CHECK(B.hp>=hp&&hypotf(bb.p.x-q.x,bb.p.z-q.z)>30&&B.blink>0,"消えたのに残っている");}}
      van+=m;for(int t=0;m&&t<60;t++){int l=99,r;if(boss_next(&l,&r)){back++;break;}go(0,0);}}CHECK(van>=12&&van<=36&&back==van,"コウモリになって消える %d 斬り返し %d",van,back);printf("コウモリになって消える: %d/40\n",van);
    for(int d=0;d<3;d++){sv.diff=(u8)d;fight_start(0);boss_init(2);B.st=BS_IDLE;int f=0,df=0,h0=hurts,pv=0;for(int t=0;t<3600;t++){B.cool=99;B.post=0;B.hp=B.hpmax;P.hp=HPMAX;int d0=deflects;u32 h=0,p=brain(0,1,0,&h);if(p!=B_PARRY)p=0;go(0,p);df+=deflects-d0;int c=0;for(int i=0;i<NSH;i++)c+=sh[i].k==J_DARK;f+=c>pv;pv=c;if(t>80)CHECK(fam[0].on>=1&&fam[1].on>=1&&hypotf(fam[0].p.x-bb.p.x,fam[0].p.z-bb.p.z)<220,"眷属がいない");}CHECK(f>=12&&df>=f-1&&hurts==h0,"眷属の弾 %d 弾き%d 被弾%d",f,df,hurts-h0);printf("眷属の弾 難易度%d: 60秒に%d発 弾けた%d\n",d,f,df);}}
  for(int d=0;d<3;d++){sv.diff=(u8)d;int hit=0,par=0,back=0,def=0;for(int k=0;k<40;k++){rng=(u32)k*131+7;fight_start(0);B.st=BS_IDLE;B.guardn=0;bp.p=(V3){0,0,-35};bb.p=(V3){0,0,35};int p0=foe_parries,sl=0;for(int t=0;t<400&&foe_parries==p0&&!sl;t++){B.cool=99;P.hp=HPMAX;int g=B.guardn;go(0,t%8==0?B_ATK:0);hit+=B.guardn>g;if(B.slipt>0){sl=1;float h0=B.hp;P.st=PS_MOVE;for(int q=0;q<8;q++)go(0,q==0?B_ATK:0);CHECK(B.hp>=h0,"かわしている間に当たった");}B.mt=9;B.want=70;B.side=0;}
      if(foe_parries==p0&&!sl)continue;par++;CHECK(sl||(P.st==PS_MOVE&&P.bnc>0&&P.post>2),"弾かれたのに怯まない");int d0=deflects,s=0;for(int t=0;t<90;t++){int l=99,r;int c=boss_next(&l,&r);s|=c>0;go(0,c&&l==4?B_PARRY:0);}back+=s;def+=deflects>d0;}
    printf("敵の弾き 難易度%d: %d/40戦で発生 弾かれるまで平均%.1f発 斬り返し%d そのうち弾けた%d\n",d,par,1.f+hit/(float)MAX(par,1),back,def);CHECK(par>=36&&back==par&&def>=par*9/10,"敵の弾き");}
  puts("段階選び・飛行・回避・特殊技なし・敵の弾き: 問題なし");}
/* 題の画面から、勝ち抜き・インフェルノ・稽古の相手選び・設定までを、ボタンだけで通す */
static void tap(u32 p){in_held=in_press=p;game_tick();in_held=in_press=0;game_tick();}
static void win_(void){B.st=BS_END;B.t=399;ftime=600;game_tick();}
static void toplay(void){for(int i=0;i<200&&gstate==G_NEXT;i++){game_tick();if(i%30==0)game_draw();}CHECK(gstate==G_PLAY,"次の相手が始まらない %d",gstate);}
static void runt(void){
  static const int od[4]={FO_GROK,FO_GEMINI,FO_GPT,FO_CLAUDE};foe=sv.foe=FO_GPT;gstate=G_TITLE;for(int i=0;i<5;i++)game_tick();sv.diff=0;sv.inf=0;
  for(int l=0;l<4;l++){CHECK(LV==l,"難易度 %d",LV);tap(B_OK);CHECK(gstate==G_PLAY&&foe==od[0]&&run_i==0,"勝ち抜きが始まらない");
    for(int k=0;k<4;k++){CHECK(foe==od[k]&&run_i==k&&B.life==3&&B.phase==0&&B.st==BS_INTRO,"%d人目が違う",k);
      if(k==1){int f=foe;tap(B_MENU);CHECK(gstate==G_PAUSE,"止まらない");tap(B_D);tap(B_OK);CHECK(gstate==G_PLAY&&(l==3?run_i==0&&foe==od[0]&&P.hp==HPMAX&&P.flasks==3&&P.revive:run_i==1&&foe==f),"やり直し");if(l==3){win_();toplay();}}
      P.hp=37;P.flasks=1;P.revive=0;win_();
      if(k<3){CHECK(gstate==G_NEXT,"次へ移らない");CHECK(l==3?P.hp==37&&P.flasks==1&&!P.revive:P.hp==HPMAX&&P.flasks==3&&P.revive,"難易度%d 引き継ぎ %.0f %d %d",l,P.hp,P.flasks,P.revive);toplay();}}
    CHECK(gstate==G_WIN&&sv.run[l]==2400,"難易度%d 記録 %u",l,sv.run[l]);game_draw();for(int i=0;i<3;i++)game_tick();tap(B_OK);CHECK(gstate==G_TITLE&&run_i<0&&foe==FO_GPT,"題へ戻らない");tap(B_R);}
  CHECK(LV==0,"難易度が一周しない");
  /* 途中で難易度を下げたら、低い方の記録になる。上げても戻らない */
  sv.inf=1;sv.diff=2;memset(sv.run,0,16);tap(B_OK);for(int k=0;k<4;k++){if(k==1){sv.inf=0;sv.diff=1;game_tick();sv.inf=1;sv.diff=2;}win_();if(k<3)toplay();}CHECK(sv.run[1]&&!sv.run[3],"下げた難易度の記録");tap(B_OK);
  /* 稽古: 相手を選んでから、技を選ぶ */
  tap(B_D);tap(B_OK);CHECK(gstate==G_FOE&&foe==FO_GPT,"相手選び");for(int k=0;k<4;k++){tap(B_D);game_draw();}CHECK(foe==FO_GPT,"相手が一周しない");tap(B_U);CHECK(foe==FO_GEMINI,"相手");tap(B_OK);CHECK(gstate==G_STAGE&&sv.foe==FO_GEMINI,"稽古の中身");
  for(int s=0;s<4;s++){memset(sv.run,0,16);tap(B_OK);CHECK(gstate==G_PLAY&&!prac&&run_i<0&&foe==FO_GEMINI&&B.phase==(s?s-1:0)&&B.life==(s?1:3),"単体 %d",s);game_draw();win_();CHECK(gstate==G_WIN&&!sv.run[LV],"単体が勝ち抜きになった");game_draw();for(int i=0;i<3;i++)game_tick();tap(B_OK);CHECK(gstate==G_STAGE&&foe==FO_GEMINI,"単体の後に戻らない");game_draw();tap(B_D);}
  CHECK(gstate==G_STAGE,"並び");tap(B_OK);CHECK(gstate==G_PRAC,"技選び");tap(B_OK);CHECK(gstate==G_PLAY&&prac&&run_i<0&&foe==FO_GEMINI,"稽古");
  tap(B_MENU);tap(B_D);tap(B_OK);CHECK(gstate==G_PRAC,"技を選び直す");tap(B_BACK);CHECK(gstate==G_STAGE,"稽古の中身へ戻る");tap(B_BACK);CHECK(gstate==G_FOE,"相手選びへ戻る");tap(B_BACK);CHECK(gstate==G_TITLE,"題へ戻る");
  /* 設定: 保存して読み直す */
  /* 装備: 持っていないものは着けられない。服は倒した相手の、武器と頭は勝ち抜いた難易度の */
  sv.got=sv.wear=sv.weap=sv.hat=sv.shield=0;memset(sv.run,0,16);tap(B_D);tap(B_OK);CHECK(gstate==G_GEAR,"装備");for(int r=0;r<4;r++){for(int k=0;k<6;k++){tap(B_R);game_draw();CHECK(!sv.wear&&!sv.weap&&!sv.hat&&!sv.shield,"持っていないものを着けた");}tap(B_D);}
  tap(B_OK);CHECK(gstate==G_TITLE,"装備から戻る");sv.inf=sv.diff=0;tap(B_U);tap(B_U);
  static const u8 gt[4]={GOT_HAT,GOT_TRI,GOT_SHIELD,GOT_HELM};for(int l=0;l<4;l++){tap(B_OK);for(int k=0;k<4;k++){win_();CHECK(sv.got==(l?15:(1<<od[0])|(k>0)<<od[1]|(k>1)<<od[2]|(k>2)<<od[3]),"服 %d %d",k,sv.got);CHECK(run_got==((l?0:1<<od[k])|(k==3?gt[l]:0)),"知らせ %d %d: %d",l,k,run_got);game_draw();if(k<3)toplay();}
    CHECK(OWN_HAT(1)&&OWN_WEAP(1)==(l>0)&&OWN_SHIELD(1)==(l>1)&&OWN_HAT(2)==(l>2),"小物 %d",l);for(int i=0;i<3;i++)game_tick();tap(B_OK);CHECK(gstate==G_TITLE,"題");tap(B_R);}
  tap(B_D);tap(B_D);tap(B_OK);CHECK(gstate==G_GEAR,"装備");tap(B_R);CHECK(sv.wear==1+FO_GROK,"服を着る");tap(B_D);tap(B_L);CHECK(sv.weap==1,"武器");tap(B_D);tap(B_OK);CHECK(sv.shield==1,"盾");tap(B_D);tap(B_OK);CHECK(sv.hat==1&&fabsf(ATK_K-1.10f)<1e-6f&&fabsf(DEF_K-.90f)<1e-6f,"おひつ");tap(B_OK);CHECK(sv.hat==2,"兜");game_draw();
  CHECK(fabsf(ATK_K-1.15f)<1e-6f&&fabsf(DEF_K-.90f)<1e-6f,"効き目");tap(B_BACK);CHECK(gstate==G_TITLE,"装備から戻る");
  {float h[2],p[2];for(int i=0;i<2;i++){sv.weap=sv.shield=(u8)i;sv.hat=(u8)(i*2);sv.diff=0;stage_sel=0;run_i=-1;fight_start(0);B.st=BS_OPEN;P.inv=0;P.st=PS_HURT;float a=B.hp,c=P.hp;boss_poke(10,0,0);h[i]=a-B.hp;player_struck(K_FIRE,20,0,B.x);p[i]=c-P.hp;}CHECK(h[0]>0&&fabsf(h[1]/h[0]-1.15f)<.01f&&p[0]>0&&fabsf(p[1]/p[0]-.90f)<.01f,"攻撃 %.3f 防御 %.3f",h[1]/h[0],p[1]/p[0]);}
  cfg_save();sv.weap=sv.wear=sv.shield=0;cfg_load();CHECK(sv.weap==1&&sv.wear==1+FO_GROK&&sv.hat==2&&sv.shield,"装備の保存");sv.weap=2;cfg_save();cfg_load();CHECK(sv.weap==1,"前の版のトライデント");sv.run[1]=sv.run[3]=0;cfg_save();cfg_load();CHECK(!sv.weap&&!sv.hat&&sv.shield,"持っていない武器が残った");gstate=G_TITLE;tap(B_MENU);ui_open(G_FOE);tap(B_BACK);foe=sv.foe=FO_GEMINI;
  tap(B_D);tap(B_D);tap(B_OK);CHECK(gstate==G_SET,"設定");sv.mus=5;tap(B_D);tap(B_R);CHECK(sv.mus==6,"曲の音量");for(int i=0;i<4;i++)tap(B_D);tap(B_OK);CHECK(sv.lite,"軽量モード");tap(B_BACK);CHECK(gstate==G_TITLE,"設定から戻る");sv.inf=1;sv.run[3]=777;cfg_save();memset(&sv,9,sizeof sv);cfg_load();CHECK(sv.lite==1&&sv.inf==1&&sv.run[3]==777&&sv.foe==FO_GEMINI&&sv.mus==6,"保存");
  /* 言語: 既定は英語。題で切り替わり、すぐ保存される。どの言葉でも、ディープシークの台詞は訳さない */
  ui_open(G_TITLE);CHECK(sv.lang==LANG_EN&&!strcmp(tr("はじめる"),"Start"),"既定の言葉 %d",sv.lang);
  for(int i=0;i<4;i++)tap(B_D);for(int i=1;i<=LANG_N;i++){tap(i==2?B_R:B_OK);game_draw();const int l=sv.lang;CHECK(l==i%LANG_N&&gstate==G_TITLE,"言語の切り替え %d",l);sv.lang=9;cfg_load();CHECK(sv.lang==l,"言語が保存されない %d",sv.lang);CHECK(!strcmp(tr("鯨鯨..."),"鯨鯨..."),"ディープシークの台詞");CHECK(!strcmp(tr("ノーマル"),l==LANG_JA?"ノーマル":l==LANG_ZH?"普通":"Normal"),"訳 %s",tr("ノーマル"));}for(int i=0;i<4;i++)tap(B_U);
  gstate=G_TITLE;tap(B_U);tap(B_U);stage_sel=2;run_start();CHECK(!stage_sel&&B.life==3&&run_i==0,"段階選びが勝ち抜きに残った");
  puts("勝ち抜き・インフェルノ・稽古の相手と段階選び・装備・設定: 問題なし");}
static void speed(void){for(int ph=0;ph<3;ph++){sv.diff=1;fight_start(0);boss_init(ph);bg_make(ph);scene_make(ph);B.st=BS_IDLE;Uint64 a=0,mx=0;int n=0;for(;n<400;n++){u32 h=0,p=brain(2,.9f,0,&h);go(h,p);Uint64 q=SDL_GetPerformanceCounter();game_draw();q=SDL_GetPerformanceCounter()-q;a+=q;mx=MAX(mx,q);}double f=1000./SDL_GetPerformanceFrequency();printf("描画 段階%d 平均 %.1fms 最大 %.1fms\n",ph+1,a*f/n,mx*f);}}
int main(int ac,char**av){char t[]="/tmp/shionari-gl-test-XXXXXX";CHECK(mkdtemp(t),"一時フォルダ");setenv("XDG_DATA_HOME",t,1);cfg_load();foe=getenv("FOE")?CLAMP(atoi(getenv("FOE")),0,3):0;sv.foe=(u8)foe;for(int i=0;i<W*H;i++)zb[i]=1e9f;char c[99];int r=0;
  if(ac>1&&!strcmp(av[1],"fuzz"))fuzz(ac>2?atoi(av[2]):1);else if(ac>1&&!strcmp(av[1],"moves"))moves(ac>2?atoi(av[2])%3:1);else if(ac>1&&!strcmp(av[1],"speed"))speed();else if(ac>1&&!strcmp(av[1],"roam"))roamt();else if(ac>1&&!strcmp(av[1],"rules"))rules();else if(ac>1&&!strcmp(av[1],"run"))runt();else bot(ac>1?atoi(av[1]):3);
  snprintf(c,99,"%s/shionari-gl/config",t);remove(c);snprintf(c,99,"%s/shionari-gl",t);remove(c);r=remove(t);(void)r;return 0;}
