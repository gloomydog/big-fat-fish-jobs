// 粒・文字・飛び道具。線上の位置を世界へ移して扱う
#include "d3.h"
typedef struct{u8 k;V3 p,v;float r;int t,life;u32 c;}Pt;
#define NP 800
static Pt pt[NP];static int pn;static struct{char who[40],s[160];int t,life;}line_;static struct{V3 p;const char*s;u32 c;int t;}pop[8];
Shot sh[NSH];static struct{V3 p,v;int deco;}sw[NSH];
int fx_raw;extern V3 ax; /* 主人公 → 相手 の向き */
/* クロード以外の相手: 頁は花びらや星の粒に替え、橙を相手の色に置き換える */
static void turn(int*k,u32*c,float*r){if(!foe||fx_raw)return;if(*k==P_PAGE){*k=P_PETAL;*c=0xffc46c;*r=1.8f;}*c=tone(*c);}
void part(int k,float x,float y,float vx,float vy,int life,u32 c,float r){turn(&k,&c,&r);V3 p=at_line(x,y);float l=k==P_GLOW||k==P_RING?0:k==P_LINE&&fabsf(vx)>4&&fabsf(vy)<.01f?rr(-.4f,.4f):rr(-1,1)*MAX(fabsf(vx),fabsf(vy)*.5f);float o=k==P_DROP||k==P_PETAL||k==P_SPARK?rr(-7,7):0;
  pt[pn]=(Pt){(u8)k,{p.x+ax.z*o,p.y,p.z-ax.x*o},{ax.x*vx+ax.z*l,-vy,ax.z*vx-ax.x*l},r,0,life,c};pn=(pn+1)%NP;}
void part_w(int k,V3 p,V3 v,int life,u32 c,float r){turn(&k,&c,&r);pt[pn]=(Pt){(u8)k,p,v,r,0,life,c};pn=(pn+1)%NP;}
void fx_slash(float x,float y,float r,float a,float b,int l,u32 c){(void)x;(void)y;(void)r;(void)a;(void)b;(void)l;(void)c;} // 3Dでは刃の帯が代わりをする
void fx_burst(float x,float y,u32 c,int n){for(int i=0;i<n;i++){float a=rr(0,2*PI),v=rr(.6f,4);part(P_SPARK,x,y,cosf(a)*v,sinf(a)*v-1,(int)rr(12,30),c,1);}}
void fx_splash(float x,float y,int n){for(int i=0;i<n;i++)part(P_DROP,x+rr(-4,4),y,rr(-2.6f,2.6f),rr(-4.6f,-1),(int)rr(22,44),i%3?0x6cc4ff:0xd8f4ff,1);}
void fx_parry(float x,float y,int big){int raw=fx_raw;fx_raw=1;for(int i=0;i<(big?54:34);i++){float a=rr(0,2*PI),v=rr(1.5f,big?8.f:6.f);part(P_LINE,x,y,cosf(a)*v,sinf(a)*v*.8f-.6f,(int)rr(9,22),i%3?0xffc860:0xffffff,1);}part(P_RING,x,y,0,0,big?16:12,0xffe0a0,big?46:30);part(P_GLOW,x,y,0,0,big?14:9,0xffd890,big?74:52);fx_raw=raw;fx_splash(x,y+4,big?16:9);}
void fx_block(float x,float y){for(int i=0;i<9;i++)part(P_LINE,x,y,rr(-3,3),rr(-3,1),(int)rr(6,14),0xb8c8e8,1);part(P_GLOW,x,y,0,0,6,0x8ca8e0,30);}
void fx_hit(float x,float y,int blue){for(int i=0;i<18;i++){float a=rr(0,2*PI),v=rr(1,5);part(P_LINE,x,y,cosf(a)*v,sinf(a)*v-1,(int)rr(8,18),blue?0x9ce0ff:0xff8a50,1);}part(P_GLOW,x,y,0,0,7,blue?0x60b0ff:0xff7040,42);}
void fx_petals(float x,float y,int n){for(int i=0;i<n;i++)part(P_PETAL,x+rr(-14,14),y+rr(-34,20),rr(-1.6f,1.6f),rr(-1.6f,.6f),(int)rr(40,90),i%4?0xff9a3c:0xffd070,rr(1.4f,2.6f));}
void fx_clear(void){memset(pt,0,sizeof pt);memset(pop,0,sizeof pop);memset(sh,0,sizeof sh);line_.life=0;}
void say(const char*who,const char*s,int life){snprintf(line_.who,sizeof line_.who,"%s",who);snprintf(line_.s,sizeof line_.s,"%s",s);line_.t=0;line_.life=life;}
void popup(float x,float y,const char*s,u32 c){static int n;pop[n]=(typeof(pop[0])){at_line(x,y),s,c,44};n=(n+1)%LEN(pop);}
Shot*shot(int k,float x,float y,float vx,float vy,int life,int dmg,float post){
  int i=0;while(i<NSH-1&&sh[i].k)i++;sh[i]=(Shot){(u8)k,0,x,y,vx,vy,0,life,dmg,post,0};sw[i].p=at_line(x,y);sw[i].v=(V3){ax.x*vx,-vy,ax.z*vx};sw[i].deco=0;
  if(k==J_RING){if(vx*(P.x-B.x)<0)sw[i].deco=1;sw[i].p=bb.p;sw[i].p.y=0;} // 主人公の側へ出た時だけ、円い波として広がる
  return &sh[i];}
Shot*shot_at(int k,V3 p,int dmg,float post){Shot*s=shot(k,P.x,GY,0,0,60,dmg,post);sw[s-sh].p=p;s->x=P.x+(p.x-bp.p.x)*ax.x+(p.z-bp.p.z)*ax.z;return s;}
V3 shot_pos(int i){return sw[i].p;}V3 shot_vel(int i){return sw[i].v;}
void fx_tick(void){
  for(int i=0;i<NP;i++){Pt*p=&pt[i];if(!p->life)continue;p->p.x+=p->v.x;p->p.y+=p->v.y;p->p.z+=p->v.z;float d=1,g=0;
    switch(p->k){case P_SPARK:g=.12f;d=.96f;break;case P_LINE:d=.88f;g=.06f;break;case P_DROP:g=.2f;if(p->p.y<0)p->life=0;break;case P_PETAL:case P_PAGE:d=.975f;g=.025f;p->v.x+=sinf(p->t*.13f+i)*.04f;p->v.z+=cosf(p->t*.11f+i)*.04f;if(p->p.y<.5f)p->p.y=.5f;break;}
    p->v.x*=d;p->v.z*=d;p->v.y=p->v.y*(p->k==P_LINE?d:1)-g;if(++p->t>=p->life)p->life=0;}
  if(line_.life&&++line_.t>=line_.life)line_.life=0;
  for(int i=0;i<LEN(pop);i++)if(pop[i].t){pop[i].t--;pop[i].p.y+=.4f;}
}
static int hid(float x,float y,float z){int a=(int)x,b=(int)y;return (unsigned)a<W&&(unsigned)b<H&&zb[b*W+a]<z-4;}
void fx_draw(int layer){
  if(layer==0){for(int i=0;i<NP;i++){Pt*p=&pt[i];if(!p->life)continue;float x,y,z;if(!proj(p->p,&x,&y,&z)||z<20)continue;float s=cam.f/z,k=1-(float)p->t/p->life;int a=(int)(256*MIN(k*1.8f,1));if(p->k!=P_GLOW&&p->k!=P_RING&&hid(x,y,z))continue;
    switch(p->k){case P_SPARK:dot(x,y,p->r*s,p->c,a);break;case P_LINE:{float x2,y2,z2;V3 q={p->p.x-p->v.x*2.6f,p->p.y-p->v.y*2.6f,p->p.z-p->v.z*2.6f};if(proj(q,&x2,&y2,&z2)&&z2>20)spark(x,y,x2,y2,p->c,a);break;}
      case P_DROP:rectf(x,y,MAX(p->r*s,1),MAX(p->r*s,1)+(fabsf(p->v.y)>2),p->c);break;
      case P_PETAL:if(foe==FO_GEMINI){float q=p->r*s*(1.3f+.7f*sinf(p->t*.3f+i));spark(x-q,y,x+q,y,p->c,a);spark(x,y-q*1.4f,x,y+q*1.4f,p->c,a);break;}{float q=sinf(p->t*.16f+i);int o=ga;ga=a;ell(x,y,p->r*s,MAX(p->r*s*fabsf(q),.8f),q>0?p->c:mix(p->c,0x8a2a10,80));ga=o;break;}
      case P_PAGE:{float q=sinf(p->t*.14f+i)*3*s;int o=ga;ga=a;quad(x-3*s,y-q,x+3*s,y+q*.4f,x+3*s,y+q*.4f+4*s,x-3*s,y-q+4*s,q>0?0xfff4de:0xd8c0a0);ga=o;break;}
      case P_GLOW:glow(x,y,p->r*s,p->c,(int)(560*k));break;case P_RING:ring(x,y,p->r*s*eout(1-k),2.4f*k+.6f,p->c,(int)(230*k));break;}}return;}
  for(int i=0;i<LEN(pop);i++)if(pop[i].t){float x,y,z;if(proj(pop[i].p,&x,&y,&z))textc(x,CLAMP(y,46,220),pop[i].s,pop[i].c);}
  if(line_.life){int a=MIN(MIN(line_.t*16,(line_.life-line_.t)*12),256),n=0;const char*const L=tr(line_.s),*s=L;char b[164];while(*s&&n<line_.t){n+=(u8)*s<128?1:2;s++;while((*s&0xc0)==0x80)s++;}snprintf(b,sizeof b,"%.*s",(int)(s-L),L);
    int o=ga;float w=MAX(textw(line_.s),textw(line_.who)),x=floorf(240-w/2);recta(0,196,W,H-196-34,0x06040e,a*110>>8);ga=a;texts(x,199,line_.who,strcmp(line_.who,"ディープシーク")?tone(0xffa04a):0x7cc8ff);texts(x,216,b,0xfff4e4);ga=o;}
}
/* ---- 飛び道具 ---- */
static float d2(V3 a,V3 b){float x=a.x-b.x,z=a.z-b.z;return sqrtf(x*x+z*z);}
static V3 dirto(V3 a,V3 b,float v){V3 d={b.x-a.x,b.y-a.y,b.z-a.z};float l=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z)+.01f;return(V3){d.x/l*v,d.y/l*v,d.z/l*v};}
static V3 mid(const Body*b){V3 p=b->p;p.y+=46;return p;}
static float from(V3 v){return P.x-SGN(v.x*ax.x+v.z*ax.z)*20;} /* 弾の来た側 */
#define LX(q_) (P.x+(q_.x-bp.p.x)*ax.x+(q_.z-bp.p.z)*ax.z)
void shots_tick(void){
  V3 pm=mid(&bp),bm=mid(&bb);
  for(int i=0;i<NSH;i++){Shot*s=&sh[i];if(!s->k)continue;s->t++;int k=s->k;V3*p=&sw[i].p,*v=&sw[i].v;if(s->t>s->life){s->k=0;continue;}
    if(k==J_PAGE&&s->t==1&&s->a){float c=cosf(s->a),n=sinf(s->a),x=v->x;v->x=x*c+v->z*n;v->z=v->z*c-x*n;} // 扇: 出た直後に向きを散らす
    if(k==J_PAGE&&s->t==1&&v->x*v->x+v->z*v->z<.01f)*v=dirto(*p,pm,STAR_V); // 糸の上から投げた星
    float sx=LX((*p)),sy=GY-p->y;
    if(k==J_ORB){float a=i*1.3f+frameno*.03f;if(s->t<(int)s->a){V3 g={bb.p.x+cosf(a)*44,bb.p.y+108+sinf(a*1.7f)*6,bb.p.z+sinf(a)*44};p->x+=(g.x-p->x)*.12f;p->y+=(g.y-p->y)*.12f;p->z+=(g.z-p->z)*.12f;if(s->t==(int)s->a-14){sfx(SF_CUE);part(P_GLOW,sx,sy,0,0,12,0xffffff,40);}continue;}
      if(s->t==(int)s->a){*v=dirto(*p,pm,7);s->life=s->t+80;sfx(SF_BOLT);}}
    if(k==J_BOLT&&s->t<40){V3 g=dirto(*p,pm,4.4f);v->x+=(g.x-v->x)*.07f;v->y+=(g.y-v->y)*.07f;v->z+=(g.z-v->z)*.07f;}
    int hold=(k==J_BOLT||k==J_PAGE)&&s->t<10;if(k!=J_FLOWER&&k!=J_STRIKE&&k!=J_SPOUT&&k!=J_RING){float q=hold?.12f:1;p->x+=v->x*q;p->y+=v->y*q;p->z+=v->z*q;}
    switch(k){
    case J_DARK:if(s->t==1){*v=dirto(*p,pm,6.4f);s->life=170;}
    /* fallthrough */
    case J_BOLT:case J_PAGE:case J_ORB:case J_WAVE:
      if(s->t%2==0)part(k==J_PAGE?P_PAGE:P_PETAL,sx,sy+rr(-4,4),0,rr(-.6f,.2f),18,k==J_WAVE?0xffd070:k==J_DARK?0x4a1450:0xffa040,k==J_DARK?2.2f:1.2f);
      if(!hold&&d2(*p,bp.p)<(k==J_WAVE?22:16)&&(k==J_WAVE?bp.p.y<34:fabsf(p->y-pm.y)<40)){int r=player_struck(K_SHOT,s->dmg,s->post,k==J_PAGE&&foe?B.x:from(*v));
        if(r==R_PARRY){fx_parry(P.x+18,GY-pm.y,0);sfxk(SF_PARRY,1.12f);stop_(3);if(k==J_BOLT||k==J_ORB||k==J_DARK){s->k=J_BACK;s->own=1;*v=dirto(*p,bm,9);s->t=0;s->life=90;s->dmg=9;}else{boss_deflect_shot(s->post*.2f);s->k=0;}}
        else if(r==R_GUARD){fx_block(P.x+14,GY-pm.y);sfx(SF_BLOCK);s->k=0;}
        else if(r==R_HIT){fx_hit(P.x,GY-pm.y,0);sfx(SF_HURT);quake(3);stop_(4);s->k=0;}}break;
    case J_FLOWER:if(s->t==1)sfx(SF_FIRE);if(s->t==46){sfx(SF_CRASH);quake(4);fx_petals(sx,GY-30,22);fx_burst(sx,GY-10,0xffc050,16);}
      if(s->t>=46&&s->t<58&&d2(*p,bp.p)<26&&player_struck(K_FIRE,s->dmg,s->post,s->x)==R_HIT){fx_hit(P.x,GY-pm.y,0);sfx(SF_HURT);stop_(5);}break;
    case J_RING:if(sw[i].deco){s->k=0;break;}{float r=s->t*3.9f+14;if(fabsf(d2(*p,bp.p)-r)<10&&player_struck(K_FIRE,s->dmg,-10,B.x)==R_HIT){fx_hit(P.x,GY-pm.y,0);sfx(SF_HURT);stop_(5);quake(4);}if(r>ROUND*2.1f)s->k=0;}break;
    case J_STRIKE:if(s->t<30){p->x+=(bp.p.x-p->x)*.2f;p->z+=(bp.p.z-p->z)*.2f;p->y=0;}if(s->t==44){sfx(SF_ELEC);quake(9);part(P_GLOW,sx,GY-60,0,0,14,0xfff0a0,150);fx_burst(sx,GY-4,0xfff0a0,24);
        if(d2(*p,bp.p)<46&&player_struck(K_BOLT_,s->dmg,s->post,P.x)==R_HIT){fx_hit(P.x,GY-pm.y,0);sfx(SF_HURT);stop_(6);popup(P.x,GY-112,"感電",0xffe890);}}break;
    case J_HARP:if(B.hover&&s->own==1&&s->t<16)*v=dirto(*p,bm,11);if(s->t>16&&s->own==1)s->own=3;if(s->own==3){*v=dirto(*p,pm,13);if(d2(*p,bp.p)<16)s->k=0;break;}
      if(d2(*p,bb.p)<26&&(bb.p.y<50||B.hover)&&B.st!=BS_KILLED&&B.st!=BS_END){boss_poke(s->dmg,s->post,1);s->own=3;if(B.x-P.x>90){P.vx=8.5f;P.recoil=16;}}break;
    case J_SPOUT:if(s->t==1||s->t==2)quake(5);if(s->t>0&&s->t<30){for(int q=0;q<3;q++)part(P_DROP,sx+rr(-12,12),GY-rr(20,110),rr(-1.5f,1.5f),rr(-4,-1),34,q?0x7cccff:0xe8faff,1.5f);if(s->t==6&&d2(*p,bb.p)<36&&bb.p.y<70){boss_poke(s->dmg,s->post,2);fx_splash(B.x,GY-46,24);}}break;
    case J_BACK:if(s->t%2==0)part(P_LINE,sx,sy,rr(-1,1),rr(-1,1),12,s->own==2?0xfff0a0:0x9ce0ff,1);*v=dirto(*p,bm,s->own==2?12:9);
      if(d2(*p,bb.p)<22){if(B.st!=BS_KILLED&&B.st!=BS_END&&B.st!=BS_PHASE&&B.st!=BS_INTRO){boss_deflect_shot(s->own==2?s->post:2.6f);B.hp-=s->dmg*(B.st!=BS_BREAK);B.r.fl=.8f;if(B.hp<=0){B.hp=0;if(B.st!=BS_BREAK)boss_break();}}
        fx_hit(B.x,sy,1);sfx(SF_HIT);stop_(s->own==2?10:3);quake(s->own==2?9:2);if(s->own==2)popup(B.x,GY-118,"雷返し",0xfff0a0);s->k=0;boss_fall();}break;}
    if(k==J_PAGE&&s->k&&p->y<3){part(P_PAGE,sx,GY-4,rr(-1,1),-1,24,0,1);s->k=0;}
    s->x=LX((*p));s->y=GY-p->y;if(k==J_RING)s->x=P.x+d2(*p,bp.p)-(s->t*3.9f+14);else s->vx=v->x*ax.x+v->z*ax.z;
    if(s->k&&sqrtf(p->x*p->x+p->z*p->z)>WALL-14)s->k=0;}
}
/* ここから下の飛び道具は、色を tone に通して描く */
#define glow(x,y,r,c,a) glow(x,y,r,tone(c),a)
#define ell(x,y,a,b,c) ell(x,y,a,b,tone(c))
#define line(a,b,c,d,w,k) line(a,b,c,d,w,tone(k))
#define rectf(x,y,w,h,c) rectf(x,y,w,h,tone(c))
static void orb(float x,float y,float r,u32 a,u32 b){glow(x,y,r*5,a,230);ell(x,y,r,r,a);ell(x,y,r*.62f,r*.62f,b);}
/* 床に描く輪 */
static void floorring(V3 c,float r,float wob,float hgt,float th,u32 col,int al){int o=ga;float px_=0,py_=0;int ok=0;const int N=56;for(int i=0;i<=N;i++){float a=i*2*PI/N,R=r+wob*sinf(a*8);float x,y,z;V3 q={c.x+cosf(a)*R,hgt,c.z+sinf(a)*R};int v=proj(q,&x,&y,&z)&&z>30;ga=al;if(v&&ok&&!hid(x,y,z))line(px_,py_,x,y,MAX(th*cam.f/z,1),col);px_=x;py_=y;ok=v;}ga=o;}
void shots_draw(void){
  for(int i=0;i<NSH;i++){Shot*s=&sh[i];if(!s->k)continue;V3 p=sw[i].p,v=sw[i].v;float x,y,z;
    if(s->k==J_RING){float r=s->t*3.9f+14;for(int k=0;k<4;k++)floorring(p,r-k*3,0,2+(3-k)*4+rr(0,3),3,k<1?0xfff0b0:k<3?0xffb040:0xe86a28,200);continue;}
    if(!proj(p,&x,&y,&z)||z<24)continue;float c=cam.f/z;V3 g=p;g.y=0;float gx,gy,gz;proj(g,&gx,&gy,&gz);
    switch(s->k){
    case J_BOLT:case J_ORB:orb(x,y,(5.5f+sinf(frameno*.4f)*.6f)*c,0xff9430,0xfff0b8);glow(gx,gy,26*c,0xff8a30,90);break;
    case J_DARK:{float q=(1+.12f*sinf(frameno*.7f))*c;(glow)(x,y,34*q,0xd02878,300);(ell)(x,y,8*q,8*q,0xc03080);(ell)(x,y,6.4f*q,6.4f*q,0x0c0412);(ell)(x-2*q,y-2*q,1.4f*q,1.4f*q,0xffa0d0);(glow)(gx,gy,24*c,0xa02060,120);break;}
    case J_BACK:orb(x,y,5*c,s->own==2?0xffe060:0x4ca8ff,0xffffff);break;
    case J_PAGE:case J_HARP:{V3 e={p.x+v.x*(s->k==J_PAGE?2.4f:3.2f)*(s->own==3?-1:1),p.y+v.y,p.z+v.z*(s->k==J_PAGE?2.4f:3.2f)*(s->own==3?-1:1)};float a,b,q;if(!proj(e,&a,&b,&q)||q<24)break;
      if(s->k==J_PAGE&&foe){V3 g_={p.x-v.x*.9f,p.y-v.y*.9f,p.z-v.z*.9f};float gx_,gy_,gz_;if(!proj(g_,&gx_,&gy_,&gz_))break;(line)(gx_,gy_,x,y,2.6f*c,0x3a2f74);(line)(x,y,a,b,3.6f*c,0xe6ecff);(line)(x,y,x+(a-x)*.7f,y+(b-y)*.7f,1.2f*c,0x9fb4ff);(ell)(x,y,2.6f*c,2.6f*c,0xe8b450);glow(x,y,26*c,0xffb060,150);}
      else if(s->k==J_PAGE){line(x,y,a,b,6*c,0xfff4dc);line(x,y,a,b,1.4f*c,0xe08a40);glow(x,y,24*c,0xffb060,120);}else{float hx,hy,hz;if(proj(bp.hand,&hx,&hy,&hz))line(hx,hy,x,y,1,0xd8c090);line(x,y,a,b,4*c,0x83532f);line(x+(a-x)*.6f,y+(b-y)*.6f,a,b,7*c,0xdce6f8);}break;}
    case J_WAVE:for(int k=0;k<3;k++){float px_=0,py_=0;int ok=0;for(int j=-8;j<=8;j++){float q=j/8.f,h=4+(1-q*q)*4,bk=q*q*20+k*4;(void)h;float l=sqrtf(v.x*v.x+v.z*v.z)+.01f,fx=v.x/l,fz=v.z/l;V3 e={p.x-fx*bk+fz*q*13,36+q*34,p.z-fz*bk-fx*q*13};float a,b,d;int w=proj(e,&a,&b,&d);if(w&&ok)line(px_,py_,a,b,(1.2f-q*q)*5*c+1,k==0?0xfffbe0:k==1?0xffc050:0xf07a28);px_=a;py_=b;ok=w;}}glow(x,y,46*c,0xff9030,150);break;
    case J_FLOWER:{float k=CLAMP(s->t/46.f,0,1);if(s->t<46){V3 q=p;q.y=0;floorring(q,26,0,.5f,1.6f,0xffe090,(int)(90+150*k));floorring(q,15*eout(k)+3,7*eout(k),.5f,3,0xff8a28,200);glow(gx,gy,60*k*c,0xff8a30,110);}
      else{float q=(s->t-46)/14.f;if(q<1){int o=ga;ga=(int)(230*(1-q));float w=22*c*(1-q*.5f);rectf(gx-w,0,w*2,gy,0xff8a30);rectf(gx-w*.62f,0,w*1.24f,gy,0xffd070);rectf(gx-w*.28f,0,w*.56f,gy,0xffffff);ga=o;glow(gx,gy-50*c,110*c,0xffa040,(int)(400*(1-q)));}}break;}
    case J_STRIKE:if(s->t<44){V3 q=p;q.y=0;floorring(q,46,0,.5f,2,0xffe060,80+s->t*3);textc(gx,MAX(gy-150*c,44),"雷",s->t&4?0xffffff:0xffd850);}else if(s->t<58){for(int b=0;b<4;b++){float a=gx+(b-1.5f)*10;for(int yy=0;yy<gy;yy+=12){float n=gx+(b-1.5f)*20*c*(yy/gy)+rr(-9,9);line(a,yy,n,yy+12,b==1?3:1.4f,b&1?0xffffff:0xffe470);a=n;}}glow(gx,gy-60*c,150,0xffe070,(60-s->t)*30);}break;
    case J_SPOUT:if(s->t>0){float k=s->t<8?s->t/8.f:s->t>30?MAX(1-(s->t-30)/20.f,0):1,h=128*eout(k)*c,w=k*15*c;if(h<2)break;int o=ga;ga=190;rectf(gx-w,gy-h,w*2,h,0x2a78d0);ga=220;rectf(gx-w*.7f,gy-h-3,w*1.4f,h+3,0x5cb8f4);ga=o;for(int q=0;q<5;q++){float X=gx-w*.6f+q*w*.3f;int a=(q*17+s->t*9)%40;for(int Y=(int)(gy-h)+a;Y<gy;Y+=40)rectf(X,Y,1.5f,16,0xe8faff);}for(int q=0;q<9;q++){float a=PI+q*PI/8;ell(gx+cosf(a)*w*1.5f,gy-h+2+sinf(a)*5,4*c,3.4f*c,q&1?0xd8f4ff:0x8cd4ff);}V3 q=p;q.y=0;floorring(q,24,3,.5f,2,0xd8f4ff,220);glow(gx,gy-h*.5f,90,0x3a90f0,150);}break;}}
}
