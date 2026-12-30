// 立体の技: 追ってくる光線、花の雨、広がる波紋と、戦場全体を巻き込む大技。床に答えを描いてから発動する
#include "d3.h"
Haz haz[NHZ];Clone clone[NCL];int clone_par;int wide;float tail_on,tail_l;int warp_home;V3 warp_p;Body mist;int mist_t;Axe axe;Whirl whirl;Fam fam[2];Flock flock;float dark_k;Dragon dragon;Halo halo;Claw claw;Echo echo_[NEC];int roar_t;V3 roar_at;static int fan_n,rain_n;
static int tl_t,tl_d=1;static float tl_a;
void haz_clear(void){memset(haz,0,sizeof haz);memset(clone,0,sizeof clone);wide=0;tail_on=0;tl_t=0;mist_t=0;perch=0;memset(cat,0,sizeof cat);bb.spin=0;memset(&axe,0,sizeof axe);memset(&whirl,0,sizeof whirl);memset(fam,0,sizeof fam);flock.t=0;dark_k=0;boss_hold=0;memset(&dragon,0,sizeof dragon);memset(&halo,0,sizeof halo);memset(&claw,0,sizeof claw);memset(echo_,0,sizeof echo_);parry_free=0;roar_t=0;}
static Haz*add(int k,int wind,int life,int dmg){int i=0;while(i<NHZ-1&&haz[i].k)i++;haz[i]=(Haz){.k=k,.wind=wind,.life=life,.dmg=dmg,.p=bb.p};haz[i].p.y=0;return &haz[i];}
static void warn(void){wide=130;sfx(SF_PERIL);}
static float len2(float x,float z){return sqrtf(x*x+z*z);}
/* ---- 紫の糸 (ジェミニ)。縁の8点を1つおき・2つおきに結ぶ星の形と、中央を通る2本 ---- */
Wire wire[NWI];float wire_on;int perch;Cat cat[NCAT];static V3 zip_a,zip_b;static int zip_t,zip_n;
V3 wire_pt(const Wire*w,float u){return(V3){w->a.x+(w->b.x-w->a.x)*u,w->a.y+(w->b.y-w->a.y)*u-68*4*u*(1-u)+(w->hit>0?sinf(frameno*1.1f)*w->hit*5*sinf(u*PI):0),w->a.z+(w->b.z-w->a.z)*u};}
static void wire_tick(void){
  if(foe!=FO_GEMINI||B.phase!=2){wire_on=0;perch=0;return;}
  if(wire_on<=0)for(int i=0;i<NWI;i++){int p=i<8?i:i-8,q=i<8?i+3:i-4+(i-8);float a=p*PI/4+.2f,b=q*PI/4+.2f;if(i>=8){a+=.35f;b=a+PI-.30f;}wire[i]=(Wire){.a={sinf(a)*(ROUND+16),204+10*sinf(i*2.1f),cosf(a)*(ROUND+16)},.b={sinf(b)*(ROUND+16),204+10*sinf(i*1.3f+1),cosf(b)*(ROUND+16)}};}
  wire_on=MIN(wire_on+1/70.f,1);for(int i=0;i<NWI;i++)wire[i].hit=MAX(wire[i].hit-.035f,0);
  if(zip_t<zip_n)zip_t++;}
/* 主人公から lo..hi 離れ、画面の手前へ回り込みすぎない糸の上の点 */
static V3 wire_spot(float lo,float hi,const V3*no,int n,float gap,int*wi){V3 best={0,90,0};float bs=-1e9f;
  for(int k=0;k<60;k++){int i=(int)(rnd()*NWI)%NWI;V3 p=wire_pt(&wire[i],rr(.08f,.92f));float dx=p.x-bp.p.x,dz=p.z-bp.p.z,d=len2(dx,dz),s=rr(0,30);if(len2(p.x,p.z)>ROUND-20||p.y>148)continue;/* 二段ジャンプで届く高さまで */s-=MAX(lo-d,0)*3+MAX(d-hi,0)*3;if(dx*cam.s+dz*cam.c<-.2f*d)s-=160;for(int j=0;j<n;j++)s-=MAX(gap-len2(p.x-no[j].x,p.z-no[j].z),0)*2;if(s>bs){bs=s;best=p;if(wi)*wi=i;}}return best;}
V3 perch_at(void){float k=zip_n?esm(MIN(zip_t/(float)zip_n,1)):1;return(V3){zip_a.x+(zip_b.x-zip_a.x)*k,0,zip_a.z+(zip_b.z-zip_a.z)*k};}
/* ---- 巨大化する尾 (GPT)。根元は体、先へ行くほど遅れてしなる ---- */
static float tail_a,tail_d,tail_h,tail_dv; /* 向き、しなり (先の遅れ)、先の高さ、しなりの勢い */
static float wrap(float e){e=fmodf(e,2*PI);return e>PI?e-2*PI:e<-PI?e+2*PI:e;}
static float tail_dir(float f){return tail_a-tail_d*.45f*f*f;}
V3 tail_pt(float f){float a=tail_dir(f),r=f*tail_l*tail_on,y=bb.p.y+34;return(V3){bb.p.x+sinf(a)*r,y+(tail_h-y)*esm(CLAMP(f*(tail_l>200?4:1.6f)*tail_on,0,1)),bb.p.z+cosf(a)*r};}
static void dust(int n){for(int i=0;i<n;i++){V3 p=tail_pt(rr(.25f,1));p.y=MAX(p.y-9,2);part_w(i%3?P_PETAL:P_SPARK,p,(V3){rr(-1.2f,1.2f),rr(.8f,3.f),rr(-1.2f,1.2f)},(int)rr(20,40),i%2?0xffa040:0xffe0a0,1.5f);}}
#define SW_T 24 /* 近くを払う尾: 一周の長さ。真ん中で主人公に当たる */
static void tail_tick(void){
  if(foe!=FO_GPT){tail_on=0;return;}
  Haz*h=NULL;for(int i=0;i<NHZ&&!h;i++)if(haz[i].k==HZ_TAIL)h=&haz[i];
  float you=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z);int left=99,reach,c=boss_next(&left,&reach),near=c&&boss_sw()==S_TAIL;
  if(B.st==BS_BREAK||B.st==BS_KILLED||B.st==BS_PHASE)tl_t=near=0;
  if(near&&left==SW_T/2){tl_t=SW_T;tl_d=-tl_d;tl_a=you;tail_h=c==3?11:40;sfx(SF_WHALE);sfx(SF_HEAVY);}
  if(!h&&!near&&!tl_t){tail_on=MAX(tail_on-.09f,0);tail_d*=.8f;if(bb.spint<=0)bb.spin=tail_on>0?wrap(tail_a+PI-bb.vyaw)*esm(tail_on):0;return;}
  if(tail_on<=0){tail_a=you+PI;tail_h=11;}
  tail_on=MIN(tail_on+(near||tl_t?.075f:.055f),1);
  if(near||tl_t){tail_l+=(132-tail_l)*(tail_on<.2f?1:.3f);if(tl_t){tl_t--;float q=1-tl_t/(float)SW_T;tail_d+=(tl_d-tail_d)*.4f;tail_a=tl_a+tl_d*(2*PI*(q-.5f)+.16f);dust(3);if(tl_t==0)tail_a=wrap(tail_a);}else{tail_d*=.7f;tail_a+=CLAMP(wrap(you+PI-tail_a),-.2f,.2f);}}
  /* 巨尾の三薙ぎ: 片側へ引いて溜め、鞭のように振り抜く。先は遅れてついて来て、止まると行き過ぎてから戻る。次は、振り抜いた側から逆へ払い返す */
  else{int t=h->t-TAIL_W;const float far=2.45f;
    if(t<0){float q=esm(h->t/(float)TAIL_W);if(t<-5)h->a=you-h->w*(far+.38f*q);tail_a+=wrap(h->a-tail_a)*(.10f+.12f*q);tail_l+=(h->r1*(1-.30f*q)-tail_l)*.16f;tail_h+=(16+34*q-tail_h)*.2f;tail_dv+=(h->w*.25f*q-tail_d)*.10f;}
    else{if(t==0){sfx(SF_CUE);sfx(SF_WHALE);quake(4);h->a=tail_a;float e=wrap(you-tail_a);if(e*h->w<0)e+=h->w*2*PI;h->s[0].x=CLAMP(fabsf(e),1.6f,3.4f)*2;} // 振りの真ん中で、いつも主人公を通る
      float q=CLAMP(t/(float)TAIL_S,0,1),u=q*q*q*(q*(6*q-15)+10),a=h->a+h->w*h->s[0].x*u,sp=fabsf(wrap(a-tail_a));tail_a=a;tail_l+=(h->r1-tail_l)*.34f;tail_h+=(11-tail_h)*.42f;tail_dv+=(h->w*MIN(sp*4.2f,1.7f)-tail_d)*.30f;if(sp>.08f)dust(7);if(t==TAIL_S/2){sfx(SF_HEAVY);quake(6);}
      float d=len2(bp.p.x-bb.p.x,bp.p.z-bb.p.z),e=wrap(you-tail_dir(MIN(d/tail_l,1))),s=e*d;
      if(d<tail_l+12&&t>4&&t<TAIL_S&&fabsf(e)<1.2f&&(fabsf(s)<13||(h->r0!=0&&h->r0*s<0))){int r=player_struck(K_FIRE,h->dmg,-10,B.x);if(r==R_HIT){fx_hit(P.x,P.y+GY-46,0);sfx(SF_HURT);stop_(6);quake(7);}}
      h->r0=fabsf(e)<1.2f?s:0;}
    tail_dv*=.74f;tail_d+=tail_dv;}
  if(bb.spint<=0)bb.spin=wrap(tail_a+PI-bb.vyaw);
}
static V3 inside(V3 p,float m){float r=len2(p.x,p.z);if(r>ROUND-m){p.x*=(ROUND-m)/r;p.z*=(ROUND-m)/r;}p.y=0;return p;}
/* 追ってくる光線。a: 狙い w: 扇の中のずれ r0: 出る高さ r1: 進むごとに下がる量 */
static void aim_at(Haz*h,float rate){float dx=bp.p.x-h->p.x,dz=bp.p.z-h->p.z,d=len2(dx,dz),e=fmodf(atan2f(dx,dz)-h->a,2*PI);e=e>PI?e-2*PI:e<-PI?e+2*PI:e;h->a+=CLAMP(e,-rate,rate);h->r0=bb.p.y+52;float t=B.hover||bb.fly>1?(h->r0-40)/MAX(d,60):0;h->r1+=(t-h->r1)*.2f;}
static void laser(int wind,int on,int dmg,float off){Haz*h=add(HZ_LASER,wind,wind+on,dmg);h->w=off;h->a=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z);h->r1=B.hover?(bb.p.y+12)/MAX(len2(bp.p.x-bb.p.x,bp.p.z-bb.p.z),60):0;aim_at(h,0);}
void cast3(int c,int dmg,float post){
  switch(c){
  case C3_FAN:{int n=fan_n++&1?4:5;float d=len2(bp.p.x-bb.p.x,bp.p.z-bb.p.z),g=CLAMP(78/MAX(d,1),.32f,.95f);for(int i=0;i<n;i++)laser(40,22,dmg+3,(i-(n-1)*.5f)*g);sfx(SF_PAGE);sfx(SF_CHARGE);break;} // 5本は正面を、4本は両脇を焼く
  case C3_LASER:laser(34,22,dmg,0);sfx(SF_CHARGE);break;
  case C3_RAIN:{shot_at(J_FLOWER,inside(bp.p,20),dmg,post);for(int i=0;i<11;i++){float a=(i+rain_n*.37f)*2.39996f,r=sqrtf((i+.7f)/11)*(ROUND-26);V3 p={cosf(a)*r,0,sinf(a)*r};if(len2(p.x-bp.p.x,p.z-bp.p.z)>60)shot_at(J_FLOWER,p,dmg,post);}rain_n++;sfx(SF_PAGE);break;}
  case C3_RING:if(!B.hi)warn();shot(J_RING,B.x,GY,B.face*3.9f,0,240,dmg,post);sfx(SF_CRASH);quake(8);fx_petals(B.x,GY-10,30);break;
  /* 巨大な尾で戦場を一周払う。跳んで越える。振る向きは毎回入れ替わる */
  case C3_TAIL:{if(B.hi<2)warn();wide=MAX(wide,TAIL_T);Haz*h=add(HZ_TAIL,TAIL_W,TAIL_T+(B.hi==3?8:0),dmg);h->r1=ROUND+30;h->w=B.hi&1?1:-1;sfx(SF_CHARGE);break;}
  /* 太陽の紋章: 主人公の足元に描く。post: 描き終わるまで */
  case C3_SUN:{if(B.hi<1)warn();wide=MAX(wide,90);int w=(int)post;Haz*h=add(HZ_SUN,w,w+SUN_B+90,dmg);h->p=inside(bp.p,30);h->r1=w>70?108:78;h->a=rr(0,PI);sfx(SF_RISE);sfx(SF_CHARGE);break;}
  /* 花びらの道を3本。真ん中は主人公を通る。1回おきに、遠い端から爆ぜて返ってくる */
  case C3_PETAL:{if(B.hi<1)warn();wide=MAX(wide,110);const float d=len2(bp.p.x-bb.p.x,bp.p.z-bb.p.z),w=(B.hi&1?-1:1)*.06f,a=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z)-w*CLAMP((d-46)/50,0,PT_N-1);
    for(int i=-1;i<2;i++){Haz*h=add(HZ_PETAL,54,54+PT_N*PT_S+16,dmg);h->a=a+i*.72f;h->w=w;h->r0=B.hi&1;h->s[0].x=!i;}sfx(SF_PAGE);sfx(SF_BLINK);break;}
  /* 主人公から見て本体の左右へ散り、別々の向きから順に来る */
  case C3_CLONE:{int i=0,n=CLAMP(B.hi-1,0,5);while(i<NCL-1&&clone[i].on)i++;static const float off[6]={-.80f,.80f,-.30f,1.05f,-1.05f,.25f};static const u8 sw_[6]={2,1,0,2,1,S_CROSS};static const s8 rl[14]={16,-24,82,0,0,0,0,0,0,0,0,0,0,46};
    Clone*c_=&clone[i];float a=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z)+off[n];*c_=(Clone){.on=1,.wind=42,.s=sw_[n],.dmg=dmg,.post=post,.from=bb.p};c_->at=inside((V3){bp.p.x+sinf(a)*165,0,bp.p.z+cosf(a)*165},24);c_->at.y=14;
    c_->b=(Body){.p=bb.p,.yaw=bb.yaw,.vyaw=bb.yaw,.roll=rl[c_->s],.dual=1,.wl=c_->s==S_CROSS||n%2,.wr=c_->s!=S_CROSS&&n%2,.flex={24,44}};c_->r.face=-1;c_->r.p=boss_swing(c_->s,0,42);sfx(SF_BLINK);for(int q=0;q<10;q++)part_w(P_PETAL,(V3){bb.p.x+rr(-12,12),bb.p.y+rr(20,70),bb.p.z+rr(-12,12)},(V3){rr(-1.5f,1.5f),rr(-.5f,1),rr(-1.5f,1.5f)},34,0xffb050,2);break;}
  /* 髪飾りの星: 1本は主人公の足元、残りは戦場に散らす */
  case C3_STAR:{if(B.hi<2)warn();wide=MAX(wide,90);V3 q[8];for(int i=0;i<8;i++){for(int k=0;k<30;k++){float a=rr(0,2*PI),r=sqrtf(rnd())*(ROUND-40);q[i]=i?(V3){cosf(a)*r,0,sinf(a)*r}:bp.p;q[i].y=0;int ok=1;for(int j=0;j<i;j++)ok&=len2(q[i].x-q[j].x,q[i].z-q[j].z)>150;if(ok||!i)break;}
    Haz*h=add(HZ_STAR,50,72,dmg);h->p=q[i];h->r1=i?rr(84,118):104;h->a=rr(0,PI/2);h->s[0].x=!i;}sfx(SF_CHARGE);break;}
  /* 締め: 戦場いっぱいの星。先の1つが主人公を向く。先と先の間へ逃げる */
  case C3_NOVA:{warn();Haz*h=add(HZ_STAR,88,116,dmg);h->p=(V3){0,0,0};h->r1=ROUND-20;h->a=atan2f(bp.p.x,bp.p.z);h->s[0].x=1;sfx(SF_RISE);break;}
  /* 糸へ跳ぶ。dmg には着くまでの長さが入っている */
  case C3_WIRE:{int w=0;V3 no=bb.p;zip_a=bb.p;zip_b=wire_spot(105,205,&no,1,90,&w);perch_h=zip_b.y;zip_t=0;zip_n=MAX(dmg-4,1);perch=1;wire[w].hit=1;part_w(P_GLOW,zip_b,(V3){0,0,0},16,0xffa040,30);break;}
  /* 八匹の猫: 糸の上に現れ、順に飛びかかる。最後の2匹は続けて */
  case C3_CATS:{V3 q[NCAT];wide=MAX(wide,240);sfx(SF_RISE);sfx(SF_PERIL);for(int i=0;i<NCAT;i++){int w=0;q[i]=wire_spot(110,250,q,i,62,&w);wire[w].hit=.7f;cat[i]=(Cat){.on=1,.wind=42+i*20-(i==NCAT-1)*7,.dmg=dmg,.from=q[i],.p=q[i]};for(int k=0;k<8;k++)part_w(P_PETAL,q[i],(V3){rr(-1.5f,1.5f),rr(0,2.5f),rr(-1.5f,1.5f)},34,0xffa040,2);}break;}
  /* 双子: 主人公を挟む向こう側に、もう1人が実体で現れる。本体と半拍ずらして斬る */
  case C3_TWIN:{memset(clone,0,sizeof clone);Clone*c_=&clone[0];float sd_=rnd()<.5f?-1.35f:1.35f,a=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z)+sd_;*c_=(Clone){.on=1,.twin=1,.side=sd_,.left=3,.wind=36,.s=2,.dmg=dmg,.post=post,.from=bb.p};c_->from.y=0;c_->at=inside((V3){bp.p.x+sinf(a)*118,0,bp.p.z+cosf(a)*118},24);
    c_->b=(Body){.p=c_->from,.yaw=bb.yaw,.vyaw=bb.yaw,.roll=82,.dual=1,.wl=1,.flex={16,22}};c_->r.face=-1;c_->r.p=boss_swing(c_->s,0,42);sfx(SF_BLINK);for(int q=0;q<20;q++)part_w(P_PETAL,(V3){bb.p.x+rr(-12,12),rr(20,80),bb.p.z+rr(-12,12)},(V3){rr(-2,2),rr(-.5f,1.5f),rr(-2,2)},40,0xffb050,2);break;}
  /* 双子座: 糸の上で3人に分かれる。1人目は2度斬り込み、2人目は星を投げてから斬り込み、最後に本体が来る */
  case C3_TRIO:{memset(clone,0,sizeof clone);V3 no[3]={bb.p};for(int i=0;i<2;i++){int w=0;Clone*c_=&clone[i];{float bs=-1e9f;for(int q=0;q<10;q++){int w_=0;V3 e=wire_spot(110,215,no,i+1,90,&w_);float s=((e.x-bb.p.x)*cam.c-(e.z-bb.p.z)*cam.s)*(i?1:-1);s=MIN(s,130);if(s>bs){bs=s;no[i+1]=e;w=w_;}}} /* 本体の左右に分かれる */wire[w].hit=1;*c_=(Clone){.on=1,.wire=1,.left=!i,.stars=i?6:0,.wind=i?138:44,.s=i?S_CROSS:2,.dmg=dmg,.post=post,.from=bb.p,.at=no[i+1]};
      c_->b=(Body){.p=bb.p,.yaw=bb.yaw,.vyaw=bb.yaw,.roll=i?46:82,.dual=1,.wl=1,.wr=i,.flex={24,44}};c_->r.face=-1;c_->r.p=boss_swing(c_->s,0,c_->wind);}
    sfx(SF_BLINK);sfx(SF_RISE);wide=MAX(wide,60);for(int q=0;q<26;q++)part_w(q%4?P_PETAL:P_GLOW,(V3){bb.p.x+rr(-12,12),bb.p.y+rr(10,80),bb.p.z+rr(-12,12)},(V3){rr(-2.4f,2.4f),rr(-.5f,1.8f),rr(-2.4f,2.4f)},q%4?40:10,0xffb050,q%4?2:30);break;}
  /* 白いオーラの竜: 本体の後ろの魔法陣から昇る */
  case C3_DRAGON:{memset(&dragon,0,sizeof dragon);dragon.on=1;dragon.dmg=dmg;float a=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z);dragon.p=inside((V3){bb.p.x+sinf(a)*60,0,bb.p.z+cosf(a)*60},10);dragon.p.y=-30;dragon.v=(V3){0,5,0};dragon.a=a;for(int i=0;i<DGN;i++)dragon.s[i]=(V3){dragon.p.x,-30-i*DGL,dragon.p.z};boss_hold=1;wide=MAX(wide,60);sfx(SF_RISE);sfx(SF_WHALE);quake(6);break;}
  /* 咆哮: 行き先はでたらめ。主人公の近くを通る線が、毎回違う向きで床を走る */
  case C3_ROAR:{if(B.hi<2)warn();wide=MAX(wide,70);Haz*h=add(HZ_BEAM,30,30+BM_T+16,dmg);float a=rr(0,2*PI),o=rr(-75,75),l=rr(210,300);V3 c_={bp.p.x+cosf(a)*o,0,bp.p.z-sinf(a)*o};float u=rr(.35f,.65f);h->s[0]=(V3){c_.x-sinf(a)*l*2*u,0,c_.z-cosf(a)*l*2*u};h->s[1]=(V3){c_.x+sinf(a)*l*2*(1-u),0,c_.z+cosf(a)*l*2*(1-u)};
    for(int i=0;i<2;i++){float r=len2(h->s[i].x,h->s[i].z);if(r>ROUND+30){h->s[i].x*=(ROUND+30)/r;h->s[i].z*=(ROUND+30)/r;}}h->w=BM_W;sfx(SF_CHARGE);break;}
  /* 大斧を投げる。床すれすれを回りながら主人公を追い、通り過ぎてから引き返してもう一度通る */
  case C3_AXE:axe=(Axe){.on=1,.dmg=dmg,.p={bb.hand.x,MAX(bb.hand.y,24),bb.hand.z}};{float a=atan2f(bp.p.x-axe.p.x,bp.p.z-axe.p.z);axe.v=(V3){sinf(a)*AXE_V,0,cosf(a)*AXE_V};}boss_hold=1;sfx(SF_HEAVY);sfx(SF_DASH);quake(3);break;
  case C3_WHIRL:whirl=(Whirl){.on=1,.dmg=dmg,.k=whirl.k};bb.spint=0;boss_hold=1;sfx(SF_RISE);break;
  /* 黒い大斧: dmg には叩きつけるまでの長さ、post に痛さが入っている */
  case C3_DARK:{Haz*h=add(HZ_SLAM,dmg,dmg+26,(int)post);h->a=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z);h->r1=236;h->w=44;sfx(SF_CHARGE);break;}
  /* 黒い衝撃波と、黒い大斧の横薙ぎ。引数は C3_DARK と同じ */
  case C3_GALE:{const int big=post>20;Haz*h=add(HZ_GALE,dmg,dmg+(int)(ROUND*2/GALE_V)+20,(int)post);h->a=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z);h->w=big?104:76;h->r1=big?178:132;sfx(SF_CHARGE);break;}
  case C3_REAP:{Haz*h=add(HZ_REAP,dmg,dmg+26,(int)post);h->a=bb.yaw;h->r1=REAP_R;h->w=REAP_D;sfx(SF_CHARGE);break;}
  /* コウモリの群れになって離れる。dmg 1: 遠くへ */
  case C3_BATS:{const float far=dmg?170:104;float a0=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z);V3 p={0};for(int q=0;q<24;q++){float a=a0+(rnd()<.5f?-1:1)*rr(.7f,2.2f);p=(V3){bp.p.x+sinf(a)*far,0,bp.p.z+cosf(a)*far};if(len2(p.x,p.z)<ROUND-20&&fabsf(sinf(a)*cam.c-cosf(a)*cam.s)>.5f)break;}
    flock=(Flock){FLK,bb.p,inside(p,16)};warp_p=flock.b;warp_home=1;sfx(SF_BLINK);sfx(SF_PAGE);for(int i=0;i<16;i++)part_w(P_PETAL,(V3){bb.p.x+rr(-14,14),rr(10,84),bb.p.z+rr(-14,14)},(V3){rr(-1.6f,1.6f),rr(0,2),rr(-1.6f,1.6f)},(int)rr(20,40),0x4a1840,2.4f);break;}
  /* 橙の剣を、いまの本体の姿勢で残す。dmg<0: 全部消す */
  case C3_ECHO:{if(dmg<0){memset(echo_,0,sizeof echo_);break;}int i=0;while(i<NEC-1&&echo_[i].on)i++;Echo*e=&echo_[i];*e=(Echo){.on=1,.t=-1,.s=boss_sw(),.dmg=dmg,.post=post,.reach=echo_reach,.arc=echo_arc,.b=bb};e->b.rn=0;e->b.spin=0;e->b.spint=0;e->b.vyaw=bb.yaw;e->r.face=-1;e->r.p=boss_swing(e->s,0,ECHO_T);break;}
  case C3_HOME:warp_home=1;warp_p=(V3){0,0,0};sfx(SF_BLINK);fx_petals(B.x,GY-46,26);break;
  /* 主人公のまわりの別の角度へ跳ぶ。画面で主人公の陰にならない側を選ぶ */
  case C3_FADE:case C3_FLASH:{const float far=c==C3_FADE?165:76;if(foe==FO_GEMINI){mist=bb;mist_t=MIST;}float a0=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z);V3 p={0};for(int q=0;q<24;q++){float a=a0+(rnd()<.5f?-1:1)*rr(.8f,2.4f);p=(V3){bp.p.x+sinf(a)*far,0,bp.p.z+cosf(a)*far};if(len2(p.x,p.z)<ROUND-20&&fabsf(sinf(a)*cam.c-cosf(a)*cam.s)>.55f)break;}
    warp_p=inside(p,16);warp_home=1;sfx(SF_BLINK);for(int i=0;i<22;i++){float k=i/21.f;V3 e={bb.p.x+(warp_p.x-bb.p.x)*k,bb.p.y+rr(24,70),bb.p.z+(warp_p.z-bb.p.z)*k};part_w(i%3?P_PETAL:P_GLOW,e,(V3){rr(-.5f,.5f),rr(-.2f,.8f),rr(-.5f,.5f)},i%3?(int)rr(18,36):9,i%3?0xffb050:0xffd080,i%3?2:26);}break;}
  }
}
#define STAR_T 48 /* 糸の上の分身が星を投げ始めるまで。1人目の斬りと重ならない */
static void scatter(const Clone*c,int n){for(int q=0;q<n;q++)part_w(q%4?P_PETAL:P_GLOW,(V3){c->b.p.x+rr(-12,12),c->b.p.y+rr(10,80),c->b.p.z+rr(-12,12)},(V3){rr(-2.2f,2.2f),rr(-.4f,2),rr(-2.2f,2.2f)},q%4?(int)rr(24,48):9,0xffb050,q%4?2:24);}
static int hurt(const Haz*h,float post);
static float LX_(V3 q){extern V3 ax;return P.x+((q.x-bp.p.x)*ax.x+(q.z-bp.p.z)*ax.z);}
static void cat_tick(void){
  for(int i=0;i<NCAT;i++){Cat*c=&cat[i];if(!c->on)continue;int t=++c->t,l=c->wind-t;if(B.st!=BS_ATK||P.st==PS_DEAD||l<-20){for(int k=0;k<8;k++)part_w(P_PETAL,(V3){c->p.x+rr(-9,9),c->p.y+rr(4,22),c->p.z+rr(-9,9)},(V3){rr(-1.5f,1.5f),rr(0,2),rr(-1.5f,1.5f)},(int)rr(20,40),0xffa040,2);c->on=0;continue;}
    if(l>=CAT_LOCK){c->to=bp.p;c->to.y=0;c->p=c->from;}
    float dx=c->to.x-c->from.x,dz=c->to.z-c->from.z,d=len2(dx,dz)+.01f;c->yaw=atan2f(dx,dz);
    if(l==CAT_LOCK)sfx(SF_CUE);if(l==14){sfx(SF_DASH);sfxk(SF_SWING,1.25f);}
    if(l<=14){float k=(14-l)/14.f,e=k<=1?k:1+(k-1)*.55f;c->p=(V3){c->from.x+dx*e,k<1?c->from.y*(1-k*k)+16*sinf(k*PI):0,c->from.z+dz*e};c->pitch=k<1?-.35f+k*1.0f:0;if(l>-12&&t%2)part_w(P_PETAL,(V3){c->p.x,c->p.y+12,c->p.z},(V3){0,.3f,0},22,0xffa040,2);
      if(!c->hit&&l<=3&&l>=-3&&len2(bp.p.x-c->to.x,bp.p.z-c->to.z)<21/* 床の赤い丸の中だけ。着いて滑った先では当たらない */&&bp.p.y<44){Haz h={.dmg=c->dmg};c->hit=hurt(&h,8);}}
    (void)d;}
}
void clone_tick(void){
  if(mist_t>0)mist_t--;cat_tick();
  for(int i=0;i<NCL;i++){Clone*c=&clone[i];if(!c->on)continue;Body*b=&c->b;int w=c->wind,t=++c->t;
    if(B.st!=BS_ATK||P.st==PS_DEAD){scatter(c,14);c->on=0;continue;} // 本体が落ちれば、分身も消える
    if(c->twin&&t<w-11){float a=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z)+c->side;V3 z=inside((V3){bp.p.x+sinf(a)*112,0,bp.p.z+cosf(a)*112},24);c->at=z;if(t>16){b->p.x+=(z.x-b->p.x)*.2f;b->p.z+=(z.z-b->p.z)*.2f;}} // 本体が回り込んでも、横から挟み続ける
    if(c->wire){ // 糸の上: 狙って待ち、跳び下りて斬る
      if(t<=16){float k=esm(t/16.f);b->p=(V3){c->from.x+(c->at.x-c->from.x)*k,c->from.y+(c->at.y-c->from.y)*k+sinf(k*PI)*22,c->from.z+(c->at.z-c->from.z)*k};}
      if(c->stars&&t>=STAR_T&&(t-STAR_T)%9==0){c->stars--;float a=b->vyaw;V3 o={b->p.x+sinf(a)*16,b->p.y+52,b->p.z+cosf(a)*16};shot_at(J_PAGE,o,7,8);sfx(SF_PAGE);part_w(P_GLOW,o,(V3){0,0,0},7,0xffd080,22);}}
    else if(t<=16){float k=esm(t/16.f);b->p=(V3){c->from.x+(c->at.x-c->from.x)*k,c->from.y+(c->at.y-c->from.y)*k,c->from.z+(c->at.z-c->from.z)*k};}
    if(t<w-3){float a=atan2f(bp.p.x-b->p.x,bp.p.z-b->p.z);b->yaw=b->vyaw=a;}
    if(t==w-13)sfx(SF_CUE);if(t==w-5)sfx(SF_SWING);
    const float fy=c->twin||c->wire?0:14;
    if(c->wire){if(t==w-17){float dx=bp.p.x-b->p.x,dz=bp.p.z-b->p.z,l=len2(dx,dz)+.01f,g=MAX(l-54,0);c->from=b->p;c->at=(V3){b->p.x+dx/l*g,0,b->p.z+dz/l*g};sfx(SF_DASH);}
      else if(t>w-17&&t<w){float dx=bp.p.x-c->from.x,dz=bp.p.z-c->from.z,l=len2(dx,dz)+.01f,g=MAX(l-54,0),k=(t-(w-17))/16.f;if(t<w-4){c->at.x=c->from.x+dx/l*g;c->at.z=c->from.z+dz/l*g;}b->p=(V3){c->from.x+(c->at.x-c->from.x)*k,c->from.y*(1-k*k),c->from.z+(c->at.z-c->from.z)*k};if(t%2)part_w(P_PETAL,(V3){b->p.x,b->p.y+rr(20,60),b->p.z},(V3){0,.2f,0},24,0xffb050,2);}}
    else if(t==w-11){float dx=bp.p.x-b->p.x,dz=bp.p.z-b->p.z,l=len2(dx,dz)+.01f,g=MAX(l-58,0);c->from=b->p;c->at=(V3){b->p.x+dx/l*g,fy,b->p.z+dz/l*g};sfx(SF_DASH);}
    if(!c->wire&&t>w-11&&t<=w-1){float k=esm((t-(w-11))/10.f);b->p=(V3){c->from.x+(c->at.x-c->from.x)*k,fy,c->from.z+(c->at.z-c->from.z)*k};if(t%2)part_w(P_PETAL,(V3){b->p.x,rr(20,60),b->p.z},(V3){0,.2f,0},24,0xffb050,2);}
    if(t>w){b->p.x+=sinf(b->vyaw)*2.2f;b->p.z+=cosf(b->vyaw)*2.2f;}
    if(!c->wire)c->r.p=boss_swing(c->s,t,w);else{int l=w-t;if(c->wind>130&&t>STAR_T-9&&t<STAR_T+54){int q=(t+9-STAR_T)%9;c->r.p=boss_swing(10,q*3,33);} /* 星を投げる手つき */else if(l>34)c->r.p=boss_swing(c->s,0,30);else c->r.p=boss_swing(c->s,34-l,34);}ribbon_tick(b,t>=w-4&&t<=w+2,tone(0xffb860));
    if(t==w&&len2(bp.p.x-b->p.x,bp.p.z-b->p.z)<98&&P.y>-74){int d0=deflects,r=player_struck(K_NORM,c->dmg,c->post,B.x);float mx=P.x+P.face*18,my=P.y+GY-46;
      if(r==R_PARRY){if(deflects>d0)clone_par=1;fx_parry(mx,my,0);sfxk(SF_PARRY,.98f+rnd()*.1f);stop_(4);quake(3);punch(.03f);boss_parried(2.2f);if((c->twin||c->wire)&&c->left>0){c->t=w+5;scatter(c,8);}else{scatter(c,26);c->on=0;}continue;}
      if(r==R_GUARD){fx_block(mx,my);sfx(SF_BLOCK);stop_(3);quake(2);}else if(r==R_HIT){fx_hit(P.x,my,0);sfx(SF_HURT);stop_(5);quake(4);}}
    if(t>w+12&&c->twin&&c->left>0){static const u8 sw_[3]={1,0,2};static const s8 rl[3]={-24,16,82};int n=3-c->left--;float a0=atan2f(bb.p.x-bp.p.x,bb.p.z-bp.p.z),e=wrap(atan2f(b->p.x-bp.p.x,b->p.z-bp.p.z)-a0),a=a0+(n==1?-1:1)*(e<0?-1.35f:1.35f);c->twin=2;c->t=0;c->side=a-a0;c->wind=34;c->s=sw_[n];b->roll=rl[n];b->wl=1;b->wr=n==1;c->from=b->p;c->at=inside((V3){bp.p.x+sinf(a)*112,0,bp.p.z+cosf(a)*112},24);sfx(SF_DASH);continue;} // 双子は跳び退いて、左右のどちらかからまた来る
    if(t>w+12&&c->wire&&c->left>0){V3 no[3]={bb.p,clone[1].b.p,b->p};int wi=0;c->left--;c->from=b->p;c->at=wire_spot(110,215,no,3,90,&wi);wire[wi].hit=1;c->t=0;c->wind=115;c->s=1;b->roll=-24;b->wr=1;sfx(SF_JUMP);sfx(SF_DASH);continue;} // 糸へ跳び戻り、別の所からもう一度
    if(t>w+12){scatter(c,8);c->on=0;}}
}
static int hurt(const Haz*h,float post){int r=player_struck(K_FIRE,h->dmg,post,B.x);if(r!=R_HIT)return 0;fx_hit(P.x,P.y+GY-46,0);sfx(SF_HURT);stop_(6);quake(6);return 1;}
/* ---- グロック ---- */
static void axe_tick(void){
  Axe*a=&axe;if(!a->on)return;if(B.st!=BS_ATK||foe!=FO_GROK){for(int q=0;q<14;q++)part_w(P_PETAL,a->p,(V3){rr(-2,2),rr(0,3),rr(-2,2)},30,0xffc050,2);a->on=0;boss_hold=0;return;}
  a->t++;a->spin=fmodf(a->spin+.60f,2*PI);const Body*g=a->leg==2?&bb:&bp;float dx=g->p.x-a->p.x,dz=g->p.z-a->p.z,d=len2(dx,dz)+.01f;
  if(a->leg==2){float v=10.5f;a->v.x+=(dx/d*v-a->v.x)*.3f;a->v.z+=(dz/d*v-a->v.z)*.3f;a->p.y+=(44-a->p.y)*.12f;if(d<24||a->t>150){a->on=0;boss_hold=0;sfx(SF_CLASH);sfxk(SF_PARRY,.7f);part_w(P_GLOW,bb.hand,(V3){0,0,0},9,0xffc050,40);rig_kick(&B.r,-3,-5,.03f);return;}}
  else{a->p.y+=(15-a->p.y)*.16f;
    if(!a->past){float k=a->leg&&a->t<16?.10f:.28f;a->v.x+=(dx/d*AXE_V-a->v.x)*k;a->v.z+=(dz/d*AXE_V-a->v.z)*k; // 触れる寸前まで追うので、歩いても転がっても外れない
      if(!a->cue&&d<AXE_R+AXE_V*14){a->cue=1;sfx(SF_CUE);}if(d<24||a->t>190){a->past=1;}}
    else{a->past++;if(a->leg==0&&a->past>12){a->v.x*=.90f;a->v.z*=.90f;}if(a->past>(a->leg?10:34)){a->leg++;a->t=a->past=a->hit=a->cue=0;}}
    if(!a->hit&&a->t>4&&d<AXE_R){int r=player_struck(K_LOW,a->dmg,9,LX_(a->p));if(r==R_HIT){a->hit=1;fx_hit(P.x,P.y+GY-30,0);sfx(SF_HURT);stop_(7);quake(6);}}}
  a->p.x+=a->v.x;a->p.z+=a->v.z;{float r=len2(a->p.x,a->p.z);if(r>ROUND+60){a->p.x*=(ROUND+60)/r;a->p.z*=(ROUND+60)/r;}}
  if(a->t%9==0)sfxk(SF_SWING,.7f);if(frameno%2)part_w(P_SPARK,(V3){a->p.x+rr(-30,30),3,a->p.z+rr(-30,30)},(V3){-a->v.x*.1f,rr(.5f,2),-a->v.z*.1f},16,0xffc070,1);
}
/* 旋風: その場で回って狙い、突き抜ける。触れる瞬間に回避していれば無傷で抜けられる */
static void whirl_tick(void){
  Whirl*w=&whirl;int l=99,r_,c=boss_next(&l,&r_),up=foe==FO_GROK&&c==C3_WHIRL&&l<34;
  if(w->on&&(B.st!=BS_ATK||foe!=FO_GROK)){w->on=0;boss_hold=0;}
  w->k+=((w->on?1:up?.45f:0)-w->k)*.12f;if(!w->on){if(w->k<.02f)w->k=0;if(bb.spint<=0&&foe==FO_GROK&&bb.spin!=0)bb.spin=fabsf(bb.spin)<.05f?0:wrap(bb.spin)*.78f;return;}
  bb.spint=0;bb.spin=wrap(bb.spin+.52f);wide=MAX(wide,30);w->t++;if(w->t%12==0)sfxk(SF_SWING,.8f);
  float dx=bp.p.x-bb.p.x,dz=bp.p.z-bb.p.z,d=len2(dx,dz)+.01f,to=atan2f(dx,dz);const int aim=w->n?30:18;
  if(!w->dash){w->a=to;float v=w->n?0:1.f;bb.p.x+=sinf(to)*v;bb.p.z+=cosf(to)*v;if(w->t==aim-13)sfx(SF_CUE);if(w->t>=aim){w->dash=1;w->t=w->done=w->past=0;sfx(SF_DASH);sfx(SF_WHALE);quake(4);}}
  else{if(!w->past&&d>58)w->a+=CLAMP(wrap(to-w->a),-.075f,.075f);float v=WHL_V*MIN(w->t/5.f,1)*(w->past>14?MAX(1-(w->past-14)/8.f,0):1);bb.p.x+=sinf(w->a)*v;bb.p.z+=cosf(w->a)*v;
    if(d<WHL_R&&!w->done){int r=player_struck(K_FIRE,w->dmg,12,B.x);if(r==R_HIT){fx_hit(P.x,P.y+GY-46,0);sfx(SF_HURT);stop_(7);quake(8);}if(r!=R_MISS||d<40)w->done=1;}
    if(w->done||dx*sinf(w->a)+dz*cosf(w->a)<0||w->t>100)w->past++;
    if(w->past>22){w->dash=w->t=0;if(++w->n>=3){w->on=0;boss_hold=0;}}}
  float r=len2(bb.p.x,bb.p.z);if(r>ROUND-6){bb.p.x*=(ROUND-6)/r;bb.p.z*=(ROUND-6)/r;if(w->dash&&!w->past)w->past=12;}
  for(int i=0;i<2;i++){float a=rr(0,2*PI),q=rr(24,62);part_w(i?P_PETAL:P_SPARK,(V3){bb.p.x+sinf(a)*q,rr(2,40),bb.p.z+cosf(a)*q},(V3){cosf(a)*4,rr(.6f,2.4f),-sinf(a)*4},(int)rr(14,28),i?0x5a2a50:0xe8dcf0,1.6f);}
}
/* 眷属のコウモリ2匹。いつも本体の両脇に浮き、代わる代わる黒い弾を撃つ (弾は弾いて返せる) */
static void fam_tick(void){
  static int cd,who;int on=foe==FO_GROK&&B.phase==2&&B.st!=BS_PHASE&&B.st!=BS_END&&!(B.st==BS_KILLED&&B.life<=0&&!prac);
  int calm=(B.st==BS_IDLE||B.st==BS_ATK||B.st==BS_OPEN)&&P.st!=PS_DEAD&&P.st!=PS_CAUGHT&&P.st!=PS_RISE,busy=boss_hold||B.danger>0||flock.t>0||dark_k>.05f;
  if(!on){cd=110;}
  for(int i=0;i<2;i++){Fam*f=&fam[i];if(!on&&f->on<=0)continue;float sd=i?1:-1,s=sinf(bb.yaw),c=cosf(bb.yaw),b=frameno*.045f+i*2.6f;V3 g={bb.p.x+c*sd*54-s*20+sinf(b)*7,(B.hover?bb.p.y*.6f:0)+100+sinf(b*1.7f)*8,bb.p.z-s*sd*54-c*20+cosf(b*.8f)*7};
    if(f->on<=0)f->p=(V3){bb.p.x,bb.p.y+60,bb.p.z};f->on=CLAMP(f->on+(on?.03f:-.03f),0,1);f->p.x+=(g.x-f->p.x)*.10f;f->p.y+=(g.y-f->p.y)*.10f;f->p.z+=(g.z-f->p.z)*.10f;f->yaw=atan2f(bp.p.x-f->p.x,bp.p.z-f->p.z);
    if(f->ch>0){if(!calm){f->ch=0;continue;}if(--f->ch==0){shot_at(J_DARK,(V3){f->p.x+sinf(f->yaw)*12,f->p.y-4,f->p.z+cosf(f->yaw)*12},8,9);sfxk(SF_BOLT,.7f);}}}
  static const int gap[3]={210,165,125};if(on&&calm&&fam[0].on>=1&&!busy&&--cd<=0){who^=1;fam[who].ch=34;sfxk(SF_CHARGE,.8f);cd=gap[sv.diff]+(int)rr(0,60);}
}
/* ---- GPT の竜。舞い上がり、狙いをつけ、床すれすれを突き抜ける。触れる瞬間に回避していれば抜けられる ---- */
static void dragon_tick(void){
  Dragon*g=&dragon;if(!g->on){if(g->k>0){g->k=MAX(g->k-.05f,0);for(int i=1;i<DGN;i++)g->s[i].y+=.8f;}return;}
  if(B.st!=BS_ATK||foe!=FO_GPT||P.st==PS_DEAD){g->on=0;boss_hold=0;for(int i=0;i<DGN;i++)for(int q=0;q<3;q++)part_w(P_PETAL,(V3){g->s[i].x+rr(-9,9),g->s[i].y+rr(-9,9),g->s[i].z+rr(-9,9)},(V3){rr(-1.4f,1.4f),rr(-.2f,1.6f),rr(-1.4f,1.4f)},(int)rr(24,54),0xf4eaff,2);return;}
  g->t++;g->k=MIN(g->k+.03f,1);wide=MAX(wide,30);float dx=bp.p.x-g->p.x,dz=bp.p.z-g->p.z,d=len2(dx,dz)+.01f;V3 to=g->p;float v=8,turn=.12f;
  if(g->mode==0){g->a+=.075f;float r=60+g->t*.6f;to=(V3){bb.p.x+sinf(g->a)*r,40+g->t*4.6f,bb.p.z+cosf(g->a)*r};v=8.5f;turn=.2f;if(g->t>42){g->mode=1;g->t=0;}} // 本体のまわりを巻いて昇る
  if(g->mode==1){if(g->t==1){float sd=g->n&1?-1:1,base=atan2f(cam.s,cam.c),b=0;for(int q=0;q<12;q++){b=base+sd*(.15f+.12f*q);V3 e={bp.p.x+sinf(b)*300,0,bp.p.z+cosf(b)*300};if(len2(e.x,e.z)<ROUND+70)break;}g->a=b;} // 画面の奥の左右から、交互に来る
    to=(V3){bp.p.x+sinf(g->a)*300,128,bp.p.z+cosf(g->a)*300};{float r=len2(to.x,to.z);if(r>ROUND+90){to.x*=(ROUND+90)/r;to.z*=(ROUND+90)/r;}}v=14;turn=.15f;if((len2(to.x-g->p.x,to.z-g->p.z)<46&&d>200)||(g->t>90&&d>220)||g->t>240){g->mode=2;g->t=0;sfx(SF_WHALE);}}
  if(g->mode==2){to=d>210?(V3){bp.p.x,90,bp.p.z}:(V3){g->p.x-dx,96,g->p.z-dz};v=2.6f;turn=.16f; /* 近すぎる時は下がり、避ける間を必ず残す */if(g->t>=24){g->mode=3;g->t=g->past=g->done=g->cue=0;sfx(SF_DASH);sfx(SF_HEAVY);quake(5);}}
  if(g->mode==3){v=MIN(3+g->t*1.6f,DGV);turn=.30f;to=(V3){bp.p.x,34,bp.p.z};
    if(!g->past&&!g->cue&&d<DGR+DGV*13){g->cue=1;sfx(SF_CUE);}
    if(d<DGR&&!g->done){int r=player_struck(K_FIRE,g->dmg,12,LX_(g->p));if(r==R_HIT){fx_hit(P.x,P.y+GY-46,0);sfx(SF_HURT);stop_(7);quake(8);}if(r!=R_MISS||d<26)g->done=1;}
    if(!g->past&&(g->done||d<24||g->t>150)){g->past=1;float l=len2(g->v.x,g->v.z)+.01f;g->to=(V3){g->v.x/l,0,g->v.z/l};}
    if(g->past){to=(V3){g->p.x+g->to.x*100,34+(g->past>8?(g->past-8)*7.f:0),g->p.z+g->to.z*100};turn=.22f;if(++g->past>26){if(++g->n>=3){g->past=0;g->mode=4;}else g->mode=1;g->t=0;}}
    if(g->p.y<70)for(int i=0;i<3;i++)part_w(i?P_PETAL:P_SPARK,(V3){g->p.x+rr(-24,24),rr(1,10),g->p.z+rr(-24,24)},(V3){rr(-1.5f,1.5f),rr(.8f,3),rr(-1.5f,1.5f)},(int)rr(18,36),0xf4eaff,2);}
  if(g->mode==4){to=(V3){g->p.x+g->to.x*60,g->p.y+90,g->p.z+g->to.z*60};v=12;turn=.12f;g->k=1-MIN(g->t/34.f,1);if(g->t>=34){g->on=0;g->k=0;boss_hold=0;return;}} // 天へ帰る
  V3 q={to.x-g->p.x,to.y-g->p.y,to.z-g->p.z};float l=sqrtf(q.x*q.x+q.y*q.y+q.z*q.z)+.01f;g->v.x+=(q.x/l*v-g->v.x)*turn;g->v.y+=(q.y/l*v-g->v.y)*turn;g->v.z+=(q.z/l*v-g->v.z)*turn;g->p.x+=g->v.x;g->p.y+=g->v.y;g->p.z+=g->v.z;{float r=len2(g->p.x,g->p.z);if(r>WALL-60){g->p.x*=(WALL-60)/r;g->p.z*=(WALL-60)/r;}}
  g->s[0]=g->p;for(int i=1;i<DGN;i++){V3*a=&g->s[i-1],*b=&g->s[i];float x=b->x-a->x,y=b->y-a->y,z=b->z-a->z,m=sqrtf(x*x+y*y+z*z)+.001f;if(m>DGL){b->x=a->x+x/m*DGL;b->y=a->y+y/m*DGL;b->z=a->z+z/m*DGL;}}
}
/* ---- GPT の光の刃。杖の先から戦場の端まで伸びる ---- */
V3 halo_dir(float yaw,float el){return(V3){sinf(yaw)*cosf(el),sinf(el),cosf(yaw)*cosf(el)};}
int halo_hit(int s){if(s==S_WIDE)return P.y>-16;float x=bp.p.x-bb.p.x,z=bp.p.z-bb.p.z;return fabsf(x*cosf(halo.a)-z*sinf(halo.a))<HALO_W&&x*sinf(halo.a)+z*cosf(halo.a)>-10;}
static void halo_tick(void){
  Halo*g=&halo;int l=99,r,c=boss_next(&l,&r),s=boss_sw(),on=foe==FO_GPT&&c==1&&(s==S_WIDE||s==S_FALL),live=B.st==BS_ATK&&foe==FO_GPT&&(on||g->hold>0);const float you=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z),rest=.05f;
  if(!live&&g->hold<=0){g->k=MAX(g->k-.10f,0);if(g->k<=0)g->n=g->lit=0;}
  if(B.st!=BS_ATK&&B.st!=BS_OPEN)g->hold=0;
  if(on&&g->k<=0){g->yaw=you+1.2f;g->el=.9f;sfx(SF_RISE);sfx(SF_CHARGE);}
  if(on)g->k=MIN(g->k+(1-g->k)*.09f+.004f,1);
  if(g->lit>0)g->lit--;
  if(on&&s==S_FALL&&l>=17)g->a=you; // 縦: 落ちる向きは、当たる少し前に固まる
  if(on&&s==S_WIDE&&l==7){g->hold=22;g->s=s;g->a=g->yaw;float e=wrap(you-g->yaw);if(e>0)e-=2*PI;g->sw=(int)(-e*1000);sfx(SF_LASER);sfx(SF_HEAVY);}
  if(on&&s==S_FALL&&l==6){g->hold=20;g->s=s;g->sw=(int)(g->el*1000);sfx(SF_LASER);}
  if(g->hold>0){g->hold--;
    if(g->s==S_WIDE){float q=MIN((21-g->hold)/14.f,1),u=q*q*(3-2*q);g->yaw=g->a-g->sw/1000.f*2*u;g->el+=(-.012f-g->el)*.5f;} // 真ん中で主人公を通る
    else{float q=MIN((19-g->hold+1)/6.f,1);g->yaw=g->a;g->el=g->sw/1000.f*(1-q*q)+-.02f*q;
      if(g->hold==14){g->lit=22;sfx(SF_CRASH);quake(12);punch(.05f);for(int i=0;i<70;i++){float e=rr(20,ROUND*2);V3 p={bb.p.x+sinf(g->a)*e+rr(-14,14),2,bb.p.z+cosf(g->a)*e+rr(-14,14)};if(len2(p.x,p.z)<ROUND+20)part_w(i%3?P_PETAL:P_SPARK,p,(V3){rr(-1.6f,1.6f),rr(1.5f,6.5f),rr(-1.6f,1.6f)},(int)rr(24,54),0xf4eaff,2.2f);}}}}
  else if(on){float ty=s==S_WIDE?you+1.95f:g->a,te=s==S_WIDE?rest:1.50f,k=.10f+.06f*CLAMP(1-l/40.f,0,1);if(l<9)k*=.4f;g->yaw+=wrap(ty-g->yaw)*k;g->el+=(te-g->el)*k;}
  for(int i=HTR-1;i>0;i--)g->tr[i]=g->tr[i-1];
  g->tr[0].h=bb.hand;g->tr[0].yaw=g->yaw;g->tr[0].el=g->el;if(g->n<HTR)g->n++;if(g->k>0)wide=MAX(wide,20);
}
/* ---- クロードの橙の剣 ---- */
void echo_tick(void){
  parry_free=0;for(int i=0;i<NEC;i++)parry_free|=echo_[i].on;
  for(int i=0;i<NEC;i++){Echo*e=&echo_[i];if(!e->on)continue;Body*b=&e->b;const int t=++e->t;
    if(foe!=FO_CLAUDE||t>ECHO_T+12||P.st==PS_DEAD||(B.st!=BS_ATK&&B.st!=BS_OPEN&&B.st!=BS_IDLE)){e->on=0;continue;} // 本体を崩せば消える
    e->r.p=boss_swing(e->s,t,ECHO_T);const V3 h=b->hand,p=b->tip;if(b->wr>.5f){b->hand=b->hand2;b->tip=b->tip2;}ribbon_tick(b,t>=ECHO_T-4&&t<=ECHO_T+2,0xff8a28);b->hand=h;b->tip=p;
    if(t==ECHO_T-13)sfxk(SF_CUE,1.25f);if(t==ECHO_T-5)sfxk(SF_SWING,1.2f);
    if(t<ECHO_T&&t%2){float a=b->vyaw+rr(-.9f,.9f),r=rr(20,60);part_w(P_PETAL,(V3){b->p.x+sinf(a)*r,b->p.y+rr(30,90),b->p.z+cosf(a)*r},(V3){0,.5f,0},18,0xff9030,1.4f);}
    if(t!=ECHO_T)continue;const float dx=bp.p.x-b->p.x,dz=bp.p.z-b->p.z,d=len2(dx,dz);if(d>e->reach||P.y<-74||(d>20&&fabsf(wrap(atan2f(dx,dz)-b->vyaw))*180/PI>e->arc))continue;
    int d0=deflects,r=player_struck(K_NORM,e->dmg,e->post,B.x);const float mx=P.x+P.face*18,my=P.y+GY-46;
    if(r==R_PARRY){if(deflects>d0)clone_par=1;fx_parry(mx,my,0);sfxk(SF_PARRY,1.08f+rnd()*.1f);stop_(3);quake(2);boss_parried(1.6f);}
    else if(r==R_GUARD){fx_block(mx,my);sfx(SF_BLOCK);stop_(2);}else if(r==R_HIT){fx_hit(P.x,my,0);sfx(SF_HURT);stop_(5);quake(4);}}
}
/* ---- GPT の竜の左腕。第三段階の間は、いつも白いオーラの鉤爪になっている ---- */
static void claw_tick(void){
  Claw*g=&claw;int l=99,r,c=boss_next(&l,&r),s=boss_sw(),on=foe==FO_GPT&&c==C3_CLAW;const V3 ho=s==S_SLAM?bb.hand2:bb.p;const float you=atan2f(bp.p.x-ho.x,bp.p.z-ho.z); // 叩きつけは、手から主人公へまっすぐ
  if(foe!=FO_GPT||(B.st!=BS_ATK&&B.st!=BS_OPEN))g->hold=0;
  if(!on&&g->hold<=0){const int rest=foe==FO_GPT&&B.phase==2&&B.st!=BS_KILLED&&B.st!=BS_END;g->act=g->n=0;
    if(!rest){g->k=MAX(g->k-.05f,0);return;}
    const float ty=bb.vyaw-.62f+.10f*sinf(frameno*.045f),te=(B.st==BS_BREAK?-.95f:-.42f)+.07f*sinf(frameno*.07f);if(g->k<=0){g->yaw=ty;g->el=te;}g->yaw+=wrap(ty-g->yaw)*.16f;g->el+=(te-g->el)*.12f;g->k+=(CLAW_K-g->k)*.09f;g->s=S_CLAW;
    if(frameno%4==0){V3 d=halo_dir(g->yaw,g->el);float e=rr(8,50);part_w(P_PETAL,(V3){bb.hand2.x+d.x*e+rr(-5,5),bb.hand2.y+d.y*e+rr(-5,5),bb.hand2.z+d.z*e+rr(-5,5)},(V3){rr(-.3f,.3f),rr(.3f,.9f),rr(-.3f,.3f)},20,0xf4eaff,1.3f);}return;}
  if(g->k<=0){g->yaw=you-1.1f;g->el=-.5f;}
  if(on&&!g->act){g->act=1;g->s=s;sfx(SF_RISE);sfxk(SF_WHALE,1.2f);for(int i=0;i<18;i++)part_w(P_PETAL,bb.hand2,(V3){rr(-2,2),rr(-1,3),rr(-2,2)},36,0xf4eaff,2);}
  if(on)g->k=MIN(g->k+.045f,1);
  const int S0=s==S_SLAM?6:7;
  if(on&&l==S0){g->hold=20;g->s=s;g->a=g->yaw;g->b=g->el;sfx(SF_HEAVY);sfx(SF_DASH);}
  if(g->hold>0){g->hold--;int t=20-g->hold;
    if(g->s==S_SLAM){float q=MIN(t/6.f,1);g->yaw=g->a+wrap(you-g->a)*(t<4?.3f:0);g->el=g->b+(-.30f-g->b)*q*q;if(t==6)for(int i=0;i<46;i++){float e=rr(30,CLAW_L+20);part_w(i%3?P_PETAL:P_SPARK,(V3){bb.p.x+sinf(g->yaw)*e+rr(-20,20),2,bb.p.z+cosf(g->yaw)*e+rr(-20,20)},(V3){rr(-3,3),rr(1.5f,6),rr(-3,3)},(int)rr(24,50),0xf4eaff,2.2f);}}
    else{float q=MIN(t/14.f,1),u=q*q*(3-2*q),e=wrap(you-g->a),d=g->s==S_CLAW?1:-1;if(t==1){if(e*d<0)e+=d*2*PI;g->b=CLAMP(fabsf(e),1.2f,2.6f)*d*2;}g->yaw=g->a+g->b*u;g->el+=(-.10f-g->el)*.35f;} // 真ん中で主人公を通る
  }else if(on){float ty=you+(s==S_CLAW?-1.9f:s==S_BACK?1.8f:-.10f),te=s==S_SLAM?1.25f:s==S_CLAW?.25f:.10f,k=.10f+.06f*CLAMP(1-l/30.f,0,1);if(l<11)k*=.4f;g->yaw+=wrap(ty-g->yaw)*k;g->el+=(te-g->el)*k;g->s=s;}
  for(int i=7;i>0;i--)g->tr[i]=g->tr[i-1];
  g->tr[0].h=bb.hand2;g->tr[0].yaw=g->yaw;g->tr[0].el=g->el;if(g->n<8)g->n++;
  if(frameno%2==0){V3 d=halo_dir(g->yaw,g->el);float e=rr(10,120);part_w(P_PETAL,(V3){bb.hand2.x+d.x*e+rr(-8,8),bb.hand2.y+d.y*e+rr(-8,8),bb.hand2.z+d.z*e+rr(-8,8)},(V3){rr(-.4f,.4f),rr(.2f,1),rr(-.4f,.4f)},22,0xf4eaff,1.6f);}
}
V3 mouth(void){float s=sinf(bb.vyaw),c=cosf(bb.vyaw);return(V3){bb.p.x+s*15,bb.p.y+73,bb.p.z+c*15};}
V3 beam_at(const Haz*h){float k=CLAMP((h->t-h->wind)/(float)BM_T,0,1);return(V3){h->s[0].x+(h->s[1].x-h->s[0].x)*k,0,h->s[0].z+(h->s[1].z-h->s[0].z)*k};}
static void beam_tick(Haz*h,int left){
  if(left>-BM_T&&B.st!=BS_ATK){h->k=0;return;} // 撃ち落とせば止まる
  if(left<=14&&left>-BM_T){roar_t=3;roar_at=left>0?h->s[0]:beam_at(h);}
  if(left==13)sfx(SF_CUE);if(left==0){sfx(SF_LASER);sfxk(SF_WHALE,1.5f);quake(7);punch(.03f);}
  if(left>0||left<-BM_T)return;V3 p=beam_at(h);Haz o=*h;o.t--;V3 q=left==0?p:beam_at(&o);
  for(int i=0;i<5;i++)part_w(i%2?P_PETAL:P_SPARK,(V3){p.x+rr(-16,16),2,p.z+rr(-16,16)},(V3){rr(-2,2),rr(2,6.5f),rr(-2,2)},(int)rr(20,44),0xf4eaff,2.2f);
  float dx=p.x-q.x,dz=p.z-q.z,m=dx*dx+dz*dz,u=m>.01f?CLAMP(((bp.p.x-q.x)*dx+(bp.p.z-q.z)*dz)/m,0,1):0;if(len2(bp.p.x-q.x-dx*u,bp.p.z-q.z-dz*u)<h->w)hurt(h,12);
}
static void slam_tick(Haz*h,int left){
  if(left>0&&B.st!=BS_ATK){h->k=0;return;}if(left>0){h->p=bb.p;h->p.y=0;if(left>15){float e=wrap(atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z)-h->a);h->a+=CLAMP(e,-.12f,.12f);}return;}
  if(left==0){float s=sinf(h->a),c=cosf(h->a);for(int q=0;q<60;q++){float l=rr(10,h->r1),k=rr(-1,1);V3 p={h->p.x+s*l+c*k*h->w,2,h->p.z+c*l-s*k*h->w};part_w(q%3?P_PETAL:P_SPARK,p,(V3){c*k*2.4f,rr(1.5f,6.5f),-s*k*2.4f},(int)rr(24,54),q%3?(q&1?0x2a0c34:0x641c58):0xff70b0,2.6f);}}
  if(left>-4&&haz_in(h,bp.p.x,bp.p.z))hurt(h,14);
}
/* 黒い衝撃波: 向きは放つ少し前に固まる。弾けず守れず、跳び越えられない */
static void gale_tick(Haz*h,int left){
  const float s=sinf(h->a),c=cosf(h->a);if(left>=0){if(left>0&&B.st!=BS_ATK){h->k=0;return;}h->p=bb.p;h->p.y=0;if(left>12)h->a+=CLAMP(wrap(atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z)-h->a),-.12f,.12f);return;}
  h->p.x+=s*GALE_V;h->p.z+=c*GALE_V;if(len2(h->p.x,h->p.z)>ROUND+70){h->k=0;return;}
  const float x=bp.p.x-h->p.x,z=bp.p.z-h->p.z,l=x*s+z*c;if(l<14&&l>-GALE_V-6&&fabsf(x*c-z*s)<h->w)hurt(h,14);
  for(int q=0;q<6;q++){float k=rr(-1,1);part_w(q%3?P_PETAL:P_SPARK,(V3){h->p.x+c*k*h->w,rr(2,h->r1*.6f),h->p.z-s*k*h->w},(V3){-s*rr(0,3)+c*k*1.5f,rr(.5f,3.5f),-c*rr(0,3)-s*k*1.5f},(int)rr(16,34),q%3?(q&1?0x1c0826:0x4a1450):0xff4090,2.4f);}
}

static void reap_tick(Haz*h,int left){
  if(left>0){if(B.st!=BS_ATK){h->k=0;return;}h->p=bb.p;h->p.y=0;h->a=bb.yaw;wide=MAX(wide,24);return;}
  if(left>-20&&foe==FO_GROK){float q=1+left/20.f;bb.spint=0;bb.spin=wrap(REAP_D*2*PI*(1-q*q));} // 振り抜いた勢いのまま、体ごと一回りする
  if(left==0)for(int q=0;q<50;q++){float a=h->a+rr(-1.35f,1.35f),r=rr(60,h->r1),v=rr(1,4)*h->w;part_w(q%3?P_PETAL:P_SPARK,(V3){h->p.x+sinf(a)*r,rr(4,50),h->p.z+cosf(a)*r},(V3){cosf(a)*v,rr(.5f,3.5f),-sinf(a)*v},(int)rr(20,44),q%3?(q&1?0x2a0c34:0x641c58):0xff70b0,2.6f);}
}
static void grok_tick(void){
  axe_tick();whirl_tick();fam_tick();if(flock.t>0)flock.t--;int l=99,r,c=boss_next(&l,&r),on=foe==FO_GROK&&(c==C3_SLAM||c==C3_REAP||c==C3_GALE||(c==C3_RISE&&B.mv==18&&l<18));for(int i=0;i<NHZ;i++)on|=(haz[i].k==HZ_SLAM||haz[i].k==HZ_REAP)&&haz[i].t<haz[i].wind+14;dark_k+=((c==C3_GALE?.55f:on?1:0)-dark_k)*(on?.13f:.16f);if(!on&&dark_k<.03f)dark_k=0;
}
void haz_tick(void){
  if(wide>0)wide--;tail_tick();wire_tick();grok_tick();dragon_tick();halo_tick();claw_tick();if(roar_t>0)roar_t--;
  if(B.st==BS_BREAK||B.st==BS_KILLED||B.st==BS_PHASE||B.st==BS_END){memset(haz,0,sizeof haz);wide=0;return;} // 崩せば、大技も止まる
  for(int i=0;i<NHZ;i++){Haz*h=&haz[i];if(!h->k)continue;if(++h->t>h->life){h->k=0;continue;}if(h->k==HZ_TAIL)continue;
    if(h->k==HZ_BEAM){beam_tick(h,h->wind-h->t);continue;}
    if(h->k==HZ_SLAM){slam_tick(h,h->wind-h->t);continue;}
    if(h->k==HZ_GALE){gale_tick(h,h->wind-h->t);continue;}
    if(h->k==HZ_REAP){reap_tick(h,h->wind-h->t);continue;}
    float dx=bp.p.x-h->p.x,dz=bp.p.z-h->p.z;int left=h->wind-h->t,hot=left<=0&&left>-8;
    if(h->k==HZ_LASER){h->p=bb.p;dx=bp.p.x-bb.p.x;dz=bp.p.z-bb.p.z;float d=len2(dx,dz);
      if(left>LOCK)aim_at(h,.09f);else if(left<=0)aim_at(h,MIN(.95f/MAX(d,40),.02f)); // 撃ちながらの追尾は、歩くより遅い
      if(left==LOCK&&fabsf(h->w)<.5f)sfx(SF_CUE);if(left==0&&fabsf(h->w)<.45f){sfx(SF_LASER);quake(4);}
      float a=h->a+h->w,s=sinf(a),c=cosf(a),al=dx*s+dz*c,la=dx*c-dz*s,y=h->r0-h->r1*al;
      if(left<=0&&h->t<h->life-4&&al>12&&fabsf(la)<8&&y>-6&&fabsf(y-(bp.p.y+44))<36)hurt(h,10);
      if(left<=0&&h->t%2){float e=h->r1>.02f?MIN(h->r0/h->r1,ROUND*2):rr(30,ROUND);V3 q={h->p.x+s*e,MAX(h->r0-h->r1*e,2),h->p.z+c*e};if(len2(q.x,q.z)<ROUND+30)part_w(P_SPARK,q,(V3){rr(-1.5f,1.5f),rr(.5f,2.5f),rr(-1.5f,1.5f)},20,0xffd070,1);}
      continue;}
    if(h->k==HZ_STAR){int one=h->s[0].x>0,giant=h->r1>200;if(one&&(left==18||(giant&&(left==36||left==54))))sfx(SF_CUE);
      if(left==0){if(one){sfx(SF_LASER);if(giant)sfx(SF_CRASH);quake(giant?12:5);}for(int q=0;q<(giant?70:10);q++){float u=rr(0,1),r=u*u*h->r1,b=h->a+(int)(rnd()*4)*PI/2;V3 p={h->p.x+sinf(b)*r,2,h->p.z+cosf(b)*r};if(len2(p.x,p.z)<ROUND)part_w(P_PETAL,p,(V3){rr(-1,1),rr(2,6),rr(-1,1)},(int)rr(30,60),q&1?0xffd070:0xff9a3c,2);}}
      if(left<=0&&left>-12&&haz_in(h,bp.p.x,bp.p.z))hurt(h,10);continue;}
    if(h->k==HZ_SUN){
      if(left==18)sfx(SF_CUE);
      if(left==0){sfx(SF_CRASH);sfx(SF_FIRE);quake(9);punch(.04f);for(int q=0;q<46;q++){float a=rr(0,2*PI),r=sqrtf(rnd())*h->r1;part_w(q%3?P_PETAL:P_SPARK,(V3){h->p.x+cosf(a)*r,2,h->p.z+sinf(a)*r},(V3){rr(-1,1),rr(2,6),rr(-1,1)},(int)rr(30,60),q&1?0xffd070:0xff8a30,2);}}
      if(!haz_live(h))continue;if(left<=0&&h->t%3==0){float a=rr(0,2*PI),r=sqrtf(rnd())*h->r1;part_w(P_SPARK,(V3){h->p.x+cosf(a)*r,2,h->p.z+sinf(a)*r},(V3){rr(-.4f,.4f),rr(1,3),rr(-.4f,.4f)},(int)rr(20,40),0xff9a30,1);}
      if(left<=0&&bp.p.y<30&&haz_in(h,bp.p.x,bp.p.z)){if(hot)hurt(h,10);else if(h->w<=0){Haz b=*h;b.dmg=MAX(h->dmg/3,3);h->w=30;hurt(&b,6);}} // 焼け残りは、触れている間だけ少しずつ
      if(h->w>0)h->w--;continue;}
    if(h->k==HZ_PETAL)for(int i=0;i<PT_N;i++){if(!petal_ok(h,i))continue;const int l=petal_due(h,i);const V3 p=petal_at(h,i);
      if(l>0&&l<40&&(h->t+i)%7==0)part_w(P_PETAL,(V3){p.x+rr(-26,26),rr(20,80),p.z+rr(-26,26)},(V3){rr(-.8f,.8f),rr(-.6f,.2f),rr(-.8f,.8f)},34,0xff9428,1.8f);
      if(l==14&&i==(h->r0!=0?PT_N-1:0)&&h->s[0].x>0)sfx(SF_CUE);
      if(l==0){if(h->s[0].x>0){sfxk(SF_FIRE,.95f+.04f*(h->t-h->wind)/PT_S);if((h->t-h->wind)%(PT_S*3)==0)sfx(SF_CRASH);quake(3);}for(int q=0;q<9;q++)part_w(q%3?P_PETAL:P_SPARK,(V3){p.x,rr(6,24),p.z},(V3){rr(-3.4f,3.4f),rr(1,5),rr(-3.4f,3.4f)},(int)rr(22,46),q&1?0xffa030:0xff7418,2);}
      if(l<=0&&l>-4&&bp.p.y<70&&len2(bp.p.x-p.x,bp.p.z-p.z)<PT_R)hurt(h,10);}
  }
}
V3 petal_at(const Haz*h,int i){float a=h->a+h->w*i,r=46+50*i;return(V3){h->p.x+sinf(a)*r,0,h->p.z+cosf(a)*r};}
int petal_due(const Haz*h,int i){return h->wind+(h->r0!=0?PT_N-1-i:i)*PT_S-h->t;}
int petal_ok(const Haz*h,int i){V3 p=petal_at(h,i);return len2(p.x,p.z)<ROUND+20;}
int haz_live(const Haz*h){return h->k==HZ_SUN?h->t<h->wind+SUN_B:h->k==HZ_PETAL?h->t<h->wind+PT_N*PT_S:h->k==HZ_STAR?h->t<=h->wind+12:h->k!=0;}
/* その場所が燃えるか */
int haz_in(const Haz*h,float x,float z){
  if(h->k==HZ_SUN)return len2(x-h->p.x,z-h->p.z)<h->r1;
  if(h->k==HZ_PETAL){for(int i=0;i<PT_N;i++){V3 p=petal_at(h,i);if(petal_due(h,i)>-4&&petal_ok(h,i)&&len2(x-p.x,z-p.z)<PT_R)return 1;}return 0;}
  if(h->k==HZ_BEAM){float dx=h->s[1].x-h->s[0].x,dz=h->s[1].z-h->s[0].z,u=CLAMP(((x-h->s[0].x)*dx+(z-h->s[0].z)*dz)/(dx*dx+dz*dz+.01f),0,1);return len2(x-h->s[0].x-dx*u,z-h->s[0].z-dz*u)<h->w;}
  if(h->k==HZ_SLAM){float dx=x-h->p.x,dz=z-h->p.z,s=sinf(h->a),c=cosf(h->a),l=dx*s+dz*c;return l>-16&&l<h->r1&&fabsf(dx*c-dz*s)<h->w;}
  if(h->k==HZ_GALE){float dx=x-h->p.x,dz=z-h->p.z,s=sinf(h->a),c=cosf(h->a);return dx*s+dz*c>-GALE_V&&fabsf(dx*c-dz*s)<h->w;} // これから通る帯
  if(h->k==HZ_STAR){float dx=x-h->p.x,dz=z-h->p.z,s=sinf(h->a),c=cosf(h->a);return sqrtf(fabsf(dx*c-dz*s))+sqrtf(fabsf(dx*s+dz*c))<sqrtf(h->r1);}return 0;}
static int seen(float x,float y,float z){int a=(int)x,b=(int)y;return (unsigned)a>=W||(unsigned)b>=H||zb[b*W+a]>=z-4;}
/* 合図の黄はそのまま、ほかは相手の色で描く */
#define glow(x,y,r,c,a) glow(x,y,r,tone(c),a)
#define ell(x,y,a,b,c) ell(x,y,a,b,tone(c))
#define line(a,b,c,d,w,k) line(a,b,c,d,w,tone(k))
#define rectf(x,y,w,h,c) rectf(x,y,w,h,tone(c))
void haz_draw(void){
  for(int i=0;i<NCL;i++){const Clone*c=&clone[i];float x,y,z;V3 e=c->b.p;e.y+=62;int l=c->wind-c->t;if(c->on&&l<=13&&l>4&&proj(e,&x,&y,&z)&&z>30){float k=(l-4)/9.f,q=(14*k+5)*cam.f/z;(glow)(x,y,46*cam.f/z,0xffd040,(int)(420*k));spark(x,y,x-q,y,0xffe890,256);spark(x,y,x+q,y,0xffe890,256);spark(x,y,x,y-q,0xffe890,256);spark(x,y,x,y+q,0xffe890,256);}} // 分身が斬りかかる合図
  for(int i=0;i<NHZ;i++){Haz*h=&haz[i];if(h->k!=HZ_LASER)continue;int left=h->wind-h->t;
    {float a=h->a+h->w,s=sinf(a),c=cosf(a),px_=0,py_=0,k=left>0?0:MIN(MIN((1-left)/3.f,(h->life-h->t)/6.f),1);int ok=0,lock=left<=LOCK;
      for(int ps=left>0?3:0;ps<4;ps++,ok=0)for(int q=0;q<=60;q++){float r=14+q*16,yy=h->r0-h->r1*r;if(yy<0)break;V3 p={h->p.x+s*r,yy,h->p.z+c*r};if(len2(p.x,p.z)>WALL-20)break;float x,y,z;int v=proj(p,&x,&y,&z)&&z>30;
        if(v&&ok&&!ps){if(q%2==0&&seen(x,y,z))glow(x,y,34*cam.f/z,0xff9030,(int)(80*k));} // にじみを先に、芯を上に
        else if(v&&ok&&seen(x,y,z)){float m=cam.f/z;int o=ga;if(left>0){ga=lock?250:left&2?170:70;line(px_,py_,x,y,MAX((lock?1.5f:.8f)*m,1),lock?0xff3020:0xffb060);}
          else{ga=256;line(px_,py_,x,y,(ps==1?15:ps==2?10:5)*m*k,ps==1?0xff8428:ps==2?0xffc850:0xffffff);}ga=o;} // 外側・中・芯を1層ずつ
        px_=x;py_=y;ok=v;}
      float x,y,z;V3 e={h->p.x+s*14,h->r0,h->p.z+c*14};if(fabsf(h->w)<.45f&&proj(e,&x,&y,&z)&&z>30){float q=left>0?1-left/(float)h->wind:1;glow(x,y,(10+30*q)*cam.f/z,0xffc060,(int)(260*q));ell(x,y,(1+4*q)*cam.f/z,(1+4*q)*cam.f/z,0xfff4d0);}
      continue;}
  }
}
