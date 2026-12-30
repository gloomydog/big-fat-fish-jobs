// 進行。2人の間合い・技・弾きは src/ の1次元の計算を使い、横の動きと向き、カメラをここで足す
#include "d3.h"
const char*const app_dir="shionari-gl",*const app_title="大肥魚のお仕事";int long_sword=1;float you_sz=.8f;
int gstate,quit_flag,hitstop,slowmo,prac,deflects,hurts,justs;u32 in_held,in_press,frameno,ftime;float camx,camy,shake_;static float zoom_;
Body bp,bb;static Body b2; /* b2: 左の剣の軌跡だけを持つ */V3 ax={0,0,1};static V3 org;static float org_x;static int show;static float orbit,sprint=1;static int runt,side_dir=1,snap_;
void quake(float v){shake_=MAX(shake_,v);}void punch(float z){zoom_=MAX(zoom_,z);}void stop_(int n){hitstop=MAX(hitstop,n);}
V3 at_line(float x,float y){return(V3){org.x+ax.x*(x-org_x),GY-y,org.z+ax.z*(x-org_x)};}
void project(float x,float y,float*sx,float*sy){float z;V3 p=at_line(x,y);if(fabsf(x-B.x)<1){p.x=bb.p.x;p.z=bb.p.z;}if(!proj(p,sx,sy,&z)){*sx=W/2;*sy=60;}*sx=CLAMP(*sx,20,W-20);*sy=CLAMP(*sy,46,230);}
static float adiff(float a,float b){float d=fmodf(a-b,2*PI);return d>PI?d-2*PI:d<-PI?d+2*PI:d;}
static float aim(void){return fabsf(adiff(atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z),bb.yaw))*180/PI;}
static void place(float d){bp=(Body){0};bb=(Body){0};b2=(Body){0};bp.p=(V3){0,0,-d/2};bb.p=(V3){0,0,d/2};bp.yaw=bp.vyaw=0;bb.yaw=bb.vyaw=PI;ax=(V3){0,0,1};org=bp.p;org_x=P.x;}
void fight_start(int pr){
  if(pr)run_i=-1;run_got=0;prac=pr;show=0;fx_clear();haz_clear();warp_home=0;sprint=1;boss_cast=cast3;int one=!pr&&stage_sel,ph=pr?boss_mvphase(prac_mv):one?stage_sel-1:0;player_init();boss_init(ph);if(one){B.life=1;B.t=250;}snap_=1;bg_make(ph);scene_make(ph);music(ph+1);boss_aim=aim;boss_halo=halo_hit;gstate=G_PLAY;ftime=0;deflects=hurts=0;hitstop=slowmo=0;shake_=zoom_=0;place(210);orbit=pr?0:1;}
/* 勝ち抜き: 4人を順に倒す。倒すたびに体力も水も元へ戻るが、インフェルノでは戻らない */
int run_got,run_i=-1,run_lv,run_df,run_hu;u32 run_t;const u8 run_ord[4]={FO_GROK,FO_GEMINI,FO_GPT,FO_CLAUDE};
static void run_add(void){run_t+=ftime;run_df+=deflects;run_hu+=hurts;}
void run_start(void){run_i=0;run_lv=LV;run_t=0;run_df=run_hu=0;stage_sel=0;foe=run_ord[0];fight_start(0);}
void run_retry(void){if(run_i>=0&&run_lv==3){run_start();return;}if(run_i>=0)run_add();fight_start(0);}
static void run_next(void){float hp=P.hp;int g=run_got,fl=P.flasks,rv=P.revive;run_add();foe=run_ord[++run_i];fight_start(0);if(run_lv==3){P.hp=P.ghost=hp;P.flasks=fl;P.revive=rv;}run_got=g;ui_open(G_NEXT);}
/* 円の外へ出さない */
static void fence(V3*p){float r=sqrtf(p->x*p->x+p->z*p->z);if(r>ROUND){p->x*=ROUND/r;p->z*=ROUND/r;}}
static void settle(Body*b,float want,float k){b->vyaw+=adiff(want,b->vyaw)*k;b->roll+=(b->rollg-b->roll)*.4f;}
/* 姿勢の表に無い動きを足す: 膝、骨盤と肩の逆ひねり、首、重心の傾き、髪と裾の遅れ */
static void motion(Body*b,Rig*r,const Body*o,float fwd,int run,int look){
  float sp=hypotf(fwd,b->lat),me=b==&bp,ph=sinf(r->step*(me?1.25f:1.4f)),yr=adiff(b->vyaw,b->yv)*180/PI;b->yv=b->vyaw;int air=b->p.y>1;if(run){float a=ph*(me?20+CLAMP(sp,0,4.4f)*10.5f:12+CLAMP(sp,0,4.4f)*6);r->p.l1=a;r->p.l2=-a;} // 速いほど大股
  for(int i=0;i<2;i++){float l=i?r->p.l2:r->p.l1,v=l-b->lp[i];b->lp[i]=l;float t=air?(l<0?62:34):CLAMP(v*(run?5.2f:2.2f),0,run?72:34);b->flex[i]+=(t-b->flex[i])*(air?.25f:.42f);} // 前へ運ぶ脚だけ膝が曲がる
  b->arm+=((run?-ph*17*CLAMP(sp/2.7f,0,1.4f):0)-b->arm)*.35f;b->hip+=((run?ph*13:b->tw*.42f)-b->hip)*.35f;
  b->lx+=((run?CLAMP(sp-2.4f,0,2)*7:0)-b->lx)*.12f;b->bank+=(CLAMP(b->lat*3.4f*cosf(b->vyaw-atan2f(ax.x,ax.z)),-20,20)-b->bank)*.2f;
  float a=0;if(look){a=adiff(atan2f(o->p.x-b->p.x,o->p.z-b->p.z),b->vyaw)*180/PI;a=fabsf(a)>130?0:-CLAMP(a,-62,62);}b->look+=(a-b->look)*.18f;
  b->swv+=(CLAMP(yr*3.2f,-34,34)-b->swy)*.09f;b->swv*=.84f;b->swy+=b->swv;
  if(b->spint>0){b->spint--;b->spin=2*PI*esm(1-b->spint/15.f);if(!b->spint)b->spin=0;}}
static void sim(void){
  /* 世界 → 2人を結ぶ線 */
  float dx=bb.p.x-bp.p.x,dz=bb.p.z-bp.p.z,d=sqrtf(dx*dx+dz*dz);if(d>1){ax.x=dx/d;ax.z=dz/d;}
  if(B.x<P.x){P.face=-P.face;B.face=-B.face;P.vx=-P.vx;B.vx=-B.vx;P.dir=-P.dir;} // すれ違ったら、向きの符号だけ入れ替える
  P.x=ARENA/2-d/2;B.x=ARENA/2+d/2;org=bp.p;org_x=P.x;float px0=P.x,bx0=B.x;int ph=B.phase;
  /* 画面の上 = 相手へ。左右は回り込み */
  u32 h=in_held,pr=in_press;int lr=h&B_L?-1:h&B_R?1:0,fb=h&B_U?1:h&B_D?-1:0;if((h&(B_L|B_R))==(B_L|B_R))lr=0;if(B.st==BS_INTRO||B.st==BS_END)lr=0;
  if((lr||fb)&&fabsf(cam_uy)>PI/8){int k=(int)lroundf((atan2f(lr,fb)+cam_uy)/(PI/4));float a=k*PI/4;lr=(int)lroundf(sinf(a));fb=(int)lroundf(cosf(a));} // カメラを回した時も、押した方向へ画面の上で動く
  in_held=(h&~(u32)(B_L|B_R|B_D|B_U|B_SKILL))|(fb>0?B_R:fb<0?B_L:0);in_press=pr&~(u32)(B_L|B_R|B_D|B_U|B_SKILL); // 潮の技は使わない
  int st0=P.st;player_tick();
  if(P.st==PS_DODGE&&(st0!=PS_DODGE||P.t==0)&&lr){float v=7.28f*(fb?.72f:1);bp.lat=lr*v;P.vx=fb*v;P.dir=fb;P.x=px0+P.vx;}
  int going=P.st==PS_MOVE&&!P.guard&&!P.air&&!P.stomp&&!P.recoil&&(lr||fb)&&P.pt>12&&d>104;runt=going?runt+1:0;sprint+=((runt>26?1.28f:1)-sprint)*.07f;if(P.st!=PS_MOVE||P.guard)sprint=1; // 離れていれば駆け足になる
  if(P.st==PS_MOVE&&!P.air&&sprint>1.01f){float e=P.vx*(sprint-1);P.x+=e;P.r.step+=fabsf(e)*.05f;}
  float sp=P.st==PS_MOVE&&!P.stomp&&!P.recoil?(P.guard?1.05f:WALK3*sprint)*lr*(fb?.75f:1):0;if(P.st==PS_DODGE){if(P.t>6)bp.lat*=.78f;}else bp.lat+=(sp-bp.lat)*(P.air?.14f:.4f);
  if(P.st==PS_MOVE&&!P.air&&fabsf(bp.lat)>.6f&&!P.stomp){P.r.step+=fabsf(bp.lat)*.085f;if(P.pt>12&&!P.guard){float a=fabsf(bp.lat)>1.25f?40:20;P.r.p.l1=sinf(P.r.step*1.25f)*a;P.r.p.l2=-P.r.p.l1;P.r.p.lean+=(10-P.r.p.lean)*.2f;}}
  V3 sd={ax.z,0,-ax.x};bp.p.x+=ax.x*(P.x-px0)+sd.x*bp.lat;bp.p.z+=ax.z*(P.x-px0)+sd.z*bp.lat;bp.p.y=-P.y;fence(&bp.p);
  float pd=P.x-px0;org=bp.p;org_x=P.x;(void)pd;
  float bx1=B.x;boss_tick();float bd=B.x-bx1;if(warp_home){warp_home=0;int fl=boss_warps();bb.p=(V3){warp_p.x,bb.p.y,warp_p.z};bd=0;bb.lat=0;if(fl){B.vx=0;bb.yaw=bb.vyaw=bb.yv=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z);}fx_petals(B.x,GY-46,8);for(int i=0;i<(fl?10:26);i++)part_w(P_PETAL,(V3){bb.p.x+rr(-14,14),rr(10,80),bb.p.z+rr(-14,14)},(V3){rr(-1.6f,1.6f),rr(-.6f,1.6f),rr(-1.6f,1.6f)},60,0xff9a3c,2);}V3 bdir=ax;int left,reach,c=boss_next(&left,&reach),lock=((c>=1&&c<=4)||c==C3_CLAW||c==C3_REAP)&&left<8;(void)bx0;
  float to=roar_t>0?atan2f(roar_at.x-bb.p.x,roar_at.z-bb.p.z):atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z);if(lock&&fabsf(bd)<20){bdir.x=-sinf(bb.yaw);bdir.z=-cosf(bb.yaw);} // 振り下ろす直前からは向きを変えられない
  bb.p.x+=bdir.x*bd;bb.p.z+=bdir.z*bd;
  if(!lock&&B.st!=BS_BREAK&&B.st!=BS_KILLED&&B.st!=BS_OPEN)bb.yaw+=CLAMP(adiff(to,bb.yaw),roar_t>0?-.40f:-.14f,roar_t>0?.40f:.14f);
  int casting=c==5||c==6||c==C3_FAN||(c==0&&B.st==BS_ATK&&B.hover);for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_LASER&&haz[i].t>=haz[i].wind-LOCK-6){casting=0;bb.lat*=.6f;} // 光線を放つ間は足を止める。撃つ間も横へ流れる (5:陽弾 6:頁)
  int circ=c>=1&&c<=4&&left>16&&reach>0&&!B.hover&&boss_sw()<S_WIDE;{static int m0=-1;if(B.st!=BS_ATK)m0=-1;else if(m0!=B.mv){m0=B.mv;if(rnd()<.5f)side_dir=-side_dir;}} // 溜めている間も回り込む
  static int c0;if(c==C3_SIDE&&c0!=c){side_dir=-side_dir;sfx(SF_DASH);fx_petals(B.x,GY-20,6);}int fresh=c0!=c;c0=c;if(c==C3_SIDE&&left>4)bb.lat+=(side_dir*6.4f*(foe==FO_GEMINI?1.35f:1)-bb.lat)*.35f;else if(c==12/* C_BACK */&&foe==FO_GEMINI&&B.mv==16){if(fresh)side_dir=-side_dir;bb.lat+=(side_dir*7.f-bb.lat)*.4f;}else if(B.slipt>0)bb.lat+=(B.slip*8.6f-bb.lat)*.5f;else bb.lat+=((B.st==BS_IDLE&&B.flash<=0&&P.st!=PS_KILL&&P.st!=PS_DEAD?B.side*boss_quick():casting?side_dir*2.f:circ?side_dir*2.7f*boss_quick():0)-bb.lat)*(B.st==BS_IDLE?.12f:.2f);bb.p.x+=sd.x*bb.lat;bb.p.z+=sd.z*bb.lat;
  {int up=FLYING&&(B.st<=BS_OPEN),dn=(c==10||c==C3_DIVE)&&left<16;float t=!up||dn?0:(c==3?5:13)+2.5f*sinf(frameno*.07f);bb.fly+=(t-bb.fly)*(dn?.3f:up?.09f:.16f);if(!up&&bb.fly<.3f)bb.fly=0; /* 第三段階は少し宙に浮いて滑る。見た目の高さだけで、当たり判定は床の時と同じ */
    if(bb.fly>6&&frameno%5==0)part_w(P_PETAL,(V3){bb.p.x+rr(-9,9),bb.fly*.6f,bb.p.z+rr(-9,9)},(V3){-ax.x*bd*.1f,-.15f,-ax.z*bd*.1f},26,0xffa040,1.5f);}
  if(perch){int l_=99,q_;int k_=boss_next(&l_,&q_);if(B.st!=BS_ATK||(k_==C3_DIVE&&l_<=20)||k_==C3_LAND)perch=0;else{V3 z=perch_at();bb.p.x=z.x;bb.p.z=z.z;bb.lat=0;B.vx=0;}} // 糸の上
  bb.p.y=-B.y+bb.fly*(1-CLAMP(-B.y/60,0,1));fence(&bb.p);
  if(!FLYING&&B.st==BS_IDLE&&fabsf(bb.lat)>.35f&&fabsf(B.vx)<.5f){B.r.step+=.05f;B.r.p.l1=sinf(B.r.step*1.4f)*14;B.r.p.l2=-B.r.p.l1;}
  if(B.phase!=ph){scene_make(B.phase);if(B.phase==2&&!foe)for(int i=0;i<70;i++)part_w(i%3?P_PAGE:P_GLOW,bb.hand2,(V3){rr(-3,3),rr(-1,4),rr(-3,3)},i%3?(int)rr(40,90):14,0xffd070,i%3?1:rr(20,60));} // 本がほどけて剣になる
  bb.dual=foe==FO_GEMINI||(foe==FO_CLAUDE&&B.phase==2);{int q=boss_sw();if(q==3&&foe==FO_GEMINI)q=8;int both=q==5||q==9||q==3||q==7||q==11||q==S_SPIN||q==S_CROSS,sw_=q>=0&&!both&&q!=6&&q!=8&&B.hi%2;float l=bb.dual&&((both&&q!=5&&q!=9)||sw_),r=bb.dual&&sw_;bb.wl+=(l-bb.wl)*.35f;bb.wr+=(r-bb.wr)*.35f;} // 左右の剣を交互に、大振りは両方で
  org=bp.p;org_x=P.x;shots_tick();haz_tick();clone_tick();echo_tick();
  /* 体の向きと、振りの面の傾き */
  static const s16 pr_[8]={0,34,-28,82,0,18,46,0},br_[20]={16,-24,82,0,84,0,0,6,-54,0,40,30,86,46,0,82,0,0,0,0};
  bp.rollg=P.st==PS_ATK?pr_[player_combo()&7]:0;int s=boss_sw();bb.rollg=s>=0&&s<20?br_[s]:0;if(s==S_SPIN&&left==10)bb.spint=15;if(B.st!=BS_ATK&&B.st!=BS_OPEN)bb.spint=MIN(bb.spint,1);
  float fw=atan2f(ax.x,ax.z),fv=P.vx,mvn=P.st==PS_MOVE&&!P.guard&&!P.stomp&&P.pt>12&&hypotf(fv,bp.lat)>.8f,run=mvn&&fabsf(bp.lat)>.8f?(fv>-.6f?CLAMP(atan2f(bp.lat,MAX(fv,.7f)),-1.2f,1.2f):-atan2f(bp.lat,-fv)*.6f):P.st==PS_DODGE&&fabsf(bp.lat)>1?SGN(bp.lat)*.9f:0;
  bp.yaw=fw+(P.face<0?PI:0);settle(&bp,bp.yaw+run,.3f);settle(&bb,bb.yaw,.45f);
  bp.tw+=(CLAMP((P.r.p.a1-30)*.40f,-46,40)*(P.st==PS_ATK||P.st==PS_KILL)-bp.tw)*.45f;bb.tw+=(CLAMP((B.r.p.a1-30)*.38f,-46,38)*(B.st==BS_ATK)-bb.tw)*.45f;
  motion(&bp,&P.r,&bb,fv,mvn&&!P.air,P.st!=PS_DEAD&&P.st!=PS_RISE&&P.st!=PS_CAUGHT&&P.st!=PS_BREAK);motion(&bb,&B.r,&bp,fabsf(bd),!FLYING&&(B.st==BS_IDLE||((casting||circ)&&!B.hover))&&hypotf(bd,bb.lat)>.7f,B.st==BS_IDLE||B.st==BS_ATK||B.st==BS_OPEN);
  P.r.hx2=P.x+20;P.r.hy2=GY-46;B.r.hx2=B.x-22;B.r.hy2=GY+B.y-52;in_held=h;in_press=0;
}
/* 見下ろす時の収まり: 2人の頭と足が、画面の縦横に入るか */
static int fits_hi(float yaw,float r,float mx,float mz,float ph,float f,float*lo,float*hi){
  float s=sinf(yaw),c=cosf(yaw),cx=mx-s*r,cz=mz-c*r,hgt=34+r*tanf(ph),ps=sinf(ph),pc=cosf(ph);int ok=1;*lo=1e9f;*hi=-1e9f;
  for(int i=0;i<2;i++)for(int k=0;k<2;k++){const Body*b=i?&bb:&bp;float y=k?b->p.y+94*(i?1:you_sz):i?b->p.y:MIN(b->p.y,20),dx=b->p.x-cx,dz=b->p.z-cz,x=dx*c-dz*s,h=dx*s+dz*c,dy=y-hgt,z=h*pc-dy*ps;if(z<70){ok=0;z=70;}float q=f/z,v=-(dy*pc+h*ps)*q;if(fabsf(x*q)+26*q>W/2-14)ok=0;*lo=MIN(*lo,v);*hi=MAX(*hi,v);}
  return ok&&*hi-*lo<174;}
float cam_uy,cam_up;
/* 戦いのカメラ: 主人公の後ろ、斜め上から。少しだけ横へずらし、敵が主人公の陰に入らないようにする */
static void camera_hi(int snap){
  int big=wide>0,shut=B.st==BS_INTRO||B.st==BS_END;for(int i=0;i<NHZ;i++)big|=haz[i].k!=HZ_LASER&&haz_live(&haz[i]);for(int i=0;i<NCL;i++)big|=clone[i].on;big|=axe.on||dragon.on||halo.k>0||claw.act;static float cy,cv,la,ff,ph,cr,cxm,czm,hz_;
  float mx=(bp.p.x+bb.p.x)*.5f,mz=(bp.p.z+bb.p.z)*.5f,d=hypotf(bb.p.x-bp.p.x,bb.p.z-bp.p.z),ln=atan2f(ax.x,ax.z),yaw=ln+.20f+.18f*CLAMP(1-(d-50)/140,0,1),pt=big?.66f:.58f-.18f*CLAMP((d-90)/170,0,1),f=300;
  if(B.st==BS_INTRO){yaw=ln+.36f+MAX(1-B.t/300.f,0)*1.3f;pt=.16f+.42f*esm(CLAMP((B.t-240)/100.f,0,1));}else if(B.st==BS_END){yaw=ln+1.1f;pt=.20f;}else if(P.st==PS_KILL||B.st==BS_PHASE){yaw+=.35f;pt=.36f;}
  if(snap){cy=yaw;cv=ff=0;la=ln;ph=pt;cxm=mx;czm=mz;}
  static int back;if(stick_x||stick_y)back=0;if(stick_c)back=1;cam_uy=adiff(cam_uy+stick_x*.050f,0);cam_up=CLAMP(cam_up+stick_y*.018f,-.42f,.50f);if(back){cam_uy*=.80f;cam_up*=.80f;if(fabsf(cam_uy)+fabsf(cam_up)<.01f)cam_uy=cam_up=0,back=0;} /* 右スティック。押し込むと元へ戻る */
  int wp_=boss_warps()||whirl.on;ff+=(CLAMP(wp_?0:adiff(ln,la),-.07f,.07f)-ff)*.4f;la=ln;float e=adiff(yaw,cy);if(fabsf(e)<.05f&&fabsf(cv)<.004f)e*=.4f;if(wp_)e*=.3f;cv+=(CLAMP(e*.085f+ff,-.085f,.085f)-cv)*.4f;cy+=cv;
  ph+=(pt-ph)*.05f;cxm+=(mx-cxm)*.18f;czm+=(mz-czm)*.18f;float r=shut?165+d*.3f:150+d*.35f,lo,hi;if(big)r=MAX(r,250);float yw=cy+cam_uy,pi=CLAMP(ph+cam_up,.12f,1.12f);while(r<600&&!fits_hi(yw,r,cxm,czm,pi,f,&lo,&hi))r+=6;
  if(snap)cr=r;cr+=(r-cr)*(r>cr?.22f:.045f);r=cr;float s=sinf(yw),c=cosf(yw);while(r>70&&hypotf(cxm-s*r,czm-c*r)>WALL-22)r-=4;
  while(f>170&&!fits_hi(yw,r,cxm,czm,pi,f,&lo,&hi))f-=5; // 壁を背にして下がれない時は、画角を広げる
  fits_hi(yw,r,cxm,czm,pi,f,&lo,&hi);float a=54-lo,b=232-hi,base=a>b?(a+b)/2:CLAMP(146.f,a,b);if(snap)hz_=base;hz_+=(base-hz_)*.24f;
  float q=sv.shake&&shake_>.4f?shake_:0;cam=(Cam){cxm-s*r+sinf(frameno*2.3f)*q*.4f,34+r*tanf(pi)+cosf(frameno*2.9f)*q*.3f,czm-c*r,yw,s,c,f*(1+(sv.shake?zoom_:0)),hz_,sinf(pi),cosf(pi)};}
static void camera(int snap){
  if(!show){camera_hi(snap);return;}
  if(gstate==G_GEAR){orbit+=.012f;float yaw=PI+orbit-.5f,s=sinf(yaw),c=cosf(yaw),r=132,o=48;cam=(Cam){bp.p.x-s*r+c*o,42,bp.p.z-c*r-s*o,yaw,s,c,300,146,0,1};return;} // 装備: 主人公を左に大きく映し、ゆっくり一周する
  orbit+=.006f;float yaw=-PI/2+sinf(orbit)*.38f,mx=(bp.p.x+bb.p.x)*.5f,mz=(bp.p.z+bb.p.z)*.5f,s=sinf(yaw),c=cosf(yaw),r=212;cam=(Cam){mx-s*r,58,mz-c*r,yaw,s,c,300,128,0,1};} // 題の画面
static void attract(void){if(show&&P.st==PS_MOVE&&B.st==BS_IDLE){rig_tick(&P.r,.5f,0);rig_tick(&B.r,-.4f,0);return;}prac=1;player_init();boss_init(0);prac=0;bg_make(0);scene_make(0);place(190);show=1;orbit=.4f;bb.dual=foe==FO_GEMINI;hitstop=slowmo=0;shake_=zoom_=0;music(0);}
void game_tick(void){
  frameno++;if(!hitstop)zoom_*=slowmo?.965f:.86f;shake_*=.86f;
  if(gstate==G_PLAY&&(in_press&B_MENU)){ui_pause();return;}
  if(gstate!=G_PLAY){
#define STAND(g) ((g)==G_TITLE||(g)==G_FOE||(g)==G_STAGE||(g)==G_GEAR) /* 後ろで2人が立っている画面 */
    int g=gstate,f=foe;ui_tick();if(STAND(gstate)){if(!STAND(g)||f!=foe)show=0;attract();if(gstate==G_GEAR&&g!=G_GEAR)orbit=0;}
    if(show){if(frameno%14==0)part(P_PETAL,P.x+rr(-60,180),GY-120,rr(-1,1),.2f,300,0xff9a3c,2);fx_tick();ribbon_tick(&bp,0,0);ribbon_tick(&bb,0,0);camera(0);}
    else if(gstate==G_DEAD||gstate==G_WIN){fx_tick();if(gstate==G_DEAD){int t=P.t;sim();P.t=t+1;}else sim();camera(0);}
    return;}
  if(run_i>=0)run_lv=MIN(run_lv,LV);
  const u32 AC=B_ATK|B_DODGE|B_HEAL|B_JUMP;
  if(hitstop>0){hitstop--;if(in_press&AC){P.buf=(int)(in_press&AC);P.buft=11;}static u32 keep;keep|=in_press&B_PARRY;if(!hitstop){in_press|=keep;keep=0;}else{fx_tick();camera(0);return;}in_press&=B_PARRY;}
  if(slowmo>0){slowmo--;if(slowmo&1){fx_tick();camera(0);return;}}
  sim();fx_tick();ribbon_tick(&bp,player_swing(),player_combo()==6?0x5cc0ff:0x9cdcff);u32 bc=tone((u32)boss_trail());ribbon_tick(&bb,bc!=0&&bb.wr<.5f,bc);b2.hand=bb.hand2;b2.tip=bb.tip2;ribbon_tick(&b2,bc!=0&&bb.dual&&bb.wl>.5f,bc);camera(snap_||(ftime==0&&B.t<2));snap_=0;
  if(B.st!=BS_INTRO&&B.st!=BS_END&&B.st!=BS_PHASE)ftime++;
  if(P.st==PS_DEAD&&P.t>50){ui_open(G_DEAD);P.t=0;slowmo=0;}
  if(B.st==BS_END&&run_i>=0&&!(sv.got>>foe&1)){sv.got|=(u8)(1<<foe);run_got|=1<<foe;cfg_save();}
  if(B.st==BS_END&&B.t==400){if(run_i>=0&&run_i<3){run_next();return;}gstate=G_WIN;sfx(SF_WIN);music(4);if(run_i<0)return;run_add();u32*r=&sv.run[run_lv];if(!*r)run_got|=GOT_HAT<<run_lv;if(!*r||run_t<*r)*r=run_t;cfg_save();}
}
void stage_draw(Body*,int);void game_draw(void){stage_draw(&b2,show);} // srcgl/stage.c
