// 体力と体幹の表示、題の画面、稽古、設定
#include "game.h"
static int cur_,set_from,nt;int stage_sel; /* nt: 次の相手へ移る間の残り */
static const char*const DF[4]={"やさしい","ノーマル","ハード","インフェルノ"};
static void lv_(int d){int n=4,l=(LV+n+d)%n;sv.inf=l==3;sv.diff=(u8)MIN(l,2);}
static const char*const KD[]={"三段階を通して","第一段階だけ","第二段階だけ","第三段階だけ","技を選んで受ける","戻る"}; /* 稽古の中身。1-3 は stage_sel と同じ番号 */
#define SOLO (run_i<0&&!prac)
static const u32 INK=0xfff2dc,DIM=0x9a90b0,GOLD=0xffc870,SEA=0x7cc8ff;
static void panel(float x,float y,float w,float h){recta(x,y,w,h,0x0a0818,214);frame(x,y,w,h,0x6a5a80);frame(x+2,y+2,w-4,h-4,0x2c2444);for(int k=0;k<4;k++){float a=x+(k&1?w-4:0),b=y+(k&2?h-4:0);rectf(a,b,4,4,GOLD);rectf(a+1,b+1,2,2,0x5a3a1c);}}
/* 体幹: 中央から左右へ伸びる。溜まるほど赤くなる */
static void posture(float cx,float y,float hw,float v,int brk,u32 c0){
  v=CLAMP(v/POMAX,0,1);recta(cx-hw-1,y-1,hw*2+2,6,0x08060e,190);frame(cx-hw-2,y-2,hw*2+4,8,v>.8f&&(frameno&8)?0xffe0a0:0x5a4a48);if(v>.005f){u32 c=brk?0xff4030:mix(c0,0xff5a28,(int)(v*v*256));rectf(cx-hw*v,y,hw*v*2,4,c);rectf(cx-hw*v,y,hw*v*2,1,mix(c,0xffffff,110));rectf(cx-hw*v-1,y-1,2,6,0xffffff);rectf(cx+hw*v-1,y-1,2,6,0xffffff);if(v>.75f)glow(cx,y+2,60*v,0xff8030,90);}
  tri(cx-4,y+2,cx,y-3,cx+4,y+2,GOLD);tri(cx-4,y+2,cx,y+7,cx+4,y+2,GOLD);
}
static void bar(float x,float y,float w,float h,float v,float g,u32 c){recta(x-1,y-1,w+2,h+2,0x08060e,200);frame(x-2,y-2,w+4,h+4,0x5a4a48);v=CLAMP(v,0,1);g=CLAMP(g,0,1);if(g>v)rectf(x+w*v,y,w*(g-v),h,0xe8d0a0);if(v>.002f){rectf(x,y,w*v,h,c);rectf(x,y,w*v,1,mix(c,0xffffff,100));rectf(x,y+h-1,w*v,1,mix(c,0,80));}}
void hud_draw(void){
  if(B.st==BS_INTRO||gstate==G_TITLE||gstate==G_WIN)return;
  /* 敵: 左上に体力と残りの命、上の中央に体幹 */
  for(int i=0;i<3;i++){float x=20+i*13,y=14;int on=i<B.life;ell(x,y,5,5,0x120a12);ell(x,y,4,4,on?0xd83a28:0x3a2a34);if(on)ell(x-1,y-1,1.5f,1.5f,0xffb090);}
  texts(58,7,foe_title[foe],INK);bar(16,25,150,5,B.hp/B.hpmax,B.ghost/B.hpmax,(const u32[]){0xc83c2c,0x6a5ce8,0xa890e0,0xc88a18}[foe]);
  posture(240,38,112,B.post,B.st==BS_BREAK,0xe8b040);
  /* 主人公: 左下に体力、水、潮。下の中央に体幹 */
  bar(16,250,130,6,P.hp/HPMAX,P.ghost/HPMAX,P.hp<30&&(frameno&16)?0xff7a6a:0x3a9ad8);
  for(int i=0;i<3;i++){float x=22+i*14,y=238;int on=i<P.flasks;ell(x,y,5.4f,3.6f,on?0xb8c4dc:0x3c4260);ell(x,y-1,4.2f,2.2f,on?0x4cb0f4:0x22263c);if(on)rectf(x-2,y-2,2,1,0xffffff);}
  if(P.revive&&!prac)texts(150,244,"再起",GOLD);
  if(P.post>1||P.guard)posture(240,252,84,P.post,P.st==PS_BREAK,0x5cb4f0);
  if(P.charge)textc(240,228,"着地で雷を返す",0xfff0a0);
  if(prac){texts(464-textw(boss_mvname(prac_mv)),8,boss_mvname(prac_mv),GOLD);const char*s="稽古中";texts(464-textw(s),24,s,DIM);}
  else if(SOLO){const char*s=stage_sel?KD[stage_sel]:"稽古";texts(464-textw(s),8,s,GOLD);}
  else if(run_i>=0){char b[40];snprintf(b,40,"%d / 4",run_i+1);texts(464-textw(b),8,b,GOLD);if(run_lv==3)texts(464-textw(DF[3]),24,DF[3],0xff6a48);}
  if(B.st==BS_BREAK&&P.st!=PS_KILL){float x,y,x2,y2;project(B.x,GY-58,&x,&y);project(B.x,GY-124,&x2,&y2);float r=5+sinf(frameno*.2f)*1.2f;glow(x,y,46,0xff3020,300);ell(x,y,r+2,r+2,0x3a0408);ell(x,y,r,r,0xff3424);ell(x-1,y-1,r*.4f,r*.4f,0xffd0c0);if(fabsf(P.x-B.x)<92){char b[40];snprintf(b,40,tr("%s とどめ"),bind_name(use_pad,KA_ATK));textc(x2,y2,b,0xffe0d0);}}
  if(B.danger>0&&P.st!=PS_DEAD){float x,y;project(P.x,GY-138+P.y*.5f,&x,&y);y=MAX(y,48);int a=MIN(B.danger*14,256);glow(x,y+14,60,0xff2010,a*2);textbig(x,y,"危",2,0xff3828,a);}
}
/* 使わない割り当て (潮の技) を飛ばして並べる */
#define KN (KA_N-1)
#define KI(i) ((i)+((i)>=KA_SKILL))
static int mvn(void){int n=0;for(int i=0;i<boss_moves();i++)n+=boss_has(i);return n;}
static int mvi(int k){for(int i=0;i<boss_moves();i++)if(boss_has(i)&&k--==0)return i;return 0;}
static int nav(int n){int o=cur_;if(in_press&B_U)cur_=(cur_+n-1)%n;if(in_press&B_D)cur_=(cur_+1)%n;if(o!=cur_)sfx(SF_MENU);return !!(in_press&B_OK);}
static void item(float x,float y,const char*s,int on){if(on){recta(x-14,y-1,textw(s)+28,15,0xff9a3c,50);texts(x-12,y,"▶",GOLD);}texts(x,y,s,on?INK:DIM);}
void ui_open(int g){gstate=g;cur_=0;nt=0;sfx(SF_OK);}
void ui_pause(void){if(gstate==G_PLAY&&P.st!=PS_DEAD&&B.st!=BS_END)ui_open(G_PAUSE);}
static const char*const T3[]={"はじめる","稽古","装備","設定","言語: 日本語","おわる"},*const PA[]={"つづける","はじめからやり直す","設定","題へ戻る"},*const PR[]={"つづける","技を選び直す","設定","題へ戻る"};
#define AGAIN (run_i<0?PA[1]:run_lv==3?"最初の相手からやり直す":"この相手からやり直す")
/* 設定の並び */
enum{S_DIFF,S_SFX,S_KIND,S_MUS,S_FULL,S_SHAKE,S_KEYS,S_RET,S_LITE};
static const u8 S3[]={S_DIFF,S_MUS,S_SFX,S_KIND,S_FULL,S_LITE,S_SHAKE,S_KEYS,S_RET};
#define SN 9
#define SI(i) S3[i]
/* 音量の目盛り。右ほど高くなる10本 */
static void gauge(float x,float y,int v,int on){for(int i=0;i<10;i++){float h=3+i*.8f;rectf(x+i*8,y+12-h,6,h,i<v?on?GOLD:0xa89070:0x3a3252);}char b[8];snprintf(b,8,"%d",v);texts(x+100-textw(b),y,b,on?GOLD:DIM);}
/* 装備。服は、倒す順に並べる */
static int pk[4]; /* 選んでいるもの。持っていなければ、見るだけで身に着けない */
static const u8 WO[5]={0,1+FO_GROK,1+FO_GEMINI,1+FO_GPT,1+FO_CLAUDE},GN[4]={5,2,2,3};
static int own(int r,int k){return r==0?OWN_WEAR(WO[k]):r==1?OWN_WEAP(k):r==2?OWN_SHIELD(k):OWN_HAT(k);}
static void gname(char*b,size_t n,int r,int k){static const char*const s[3][3]={{"しゃもじ","トライデント",""},{"盥","鯨の盾",""},{"ヘッドドレス","銀のおひつ","鯨の兜"}};if(r)snprintf(b,n,"%s",tr(s[r-1][k]));else if(k)snprintf(b,n,tr("%sの衣装"),tr(foe_name[WO[k]-1]));else snprintf(b,n,"%s",tr("メイド服"));}
static void lang_(int d){sv.lang=(u8)((sv.lang+LANG_N+d)%LANG_N);apply_lang();cfg_save();sfx(SF_OK);}
static void to_gear(void){ui_open(G_GEAR);pk[0]=0;for(int i=0;i<5;i++)if(WO[i]==sv.wear)pk[0]=i;pk[1]=sv.weap;pk[2]=sv.shield;pk[3]=sv.hat;}
/* 手に入れたものの知らせ */
static int got_lines(float y){char b[120],a[60];int n=0;static const char*const s[4]={"銀のおひつ","トライデント","鯨の盾","鯨の兜"};for(int i=0;i<8;i++)if(run_got>>i&1){if(i<4)snprintf(a,60,tr("%sの衣装"),tr(foe_name[i]));else snprintf(a,60,"%s",tr(s[i-4]));snprintf(b,120,tr("%s を手に入れた"),a);textc(240,y+15*n++,b,GOLD);}if(n)textc(240,y+15*n,"題の「装備」で身に着けられる",DIM);return n;}
static void to_foe(void){ui_open(G_FOE);for(int i=0;i<4;i++)if(run_ord[i]==foe)cur_=i;}
static void to_title(void){run_i=-1;foe=sv.foe;gstate=G_TITLE;cur_=0;prac=0;fx_clear();bg_make(0);music(0);}
static void to_from(void){int f=set_from;ui_open(f);cur_=2+(f==G_TITLE);}
void ui_tick(void){
  switch(gstate){
  case G_TITLE:if(nav(6))switch(cur_){case 0:sfx(SF_OK);run_start();break;case 1:to_foe();break;case 2:to_gear();break;case 3:set_from=G_TITLE;ui_open(G_SET);break;case 4:lang_(1);break;case 5:quit_flag=1;break;}
    else if(in_press&(B_L|B_R)){const int d=in_press&B_R?1:-1;if(cur_==0){lv_(d);sfx(SF_MENU);}else if(cur_==4)lang_(d);}break;
  case G_PAUSE:if(in_press&(B_BACK|B_MENU)){gstate=G_PLAY;sfx(SF_OK);break;}
    if(nav(4))switch(cur_){case 0:gstate=G_PLAY;break;case 1:if(prac)ui_open(G_PRAC);else run_retry();break;case 2:set_from=G_PAUSE;ui_open(G_SET);break;case 3:to_title();break;}break;
  case G_FOE:if(in_press&(B_BACK|B_MENU)){foe=run_ord[cur_];sv.foe=(u8)foe;to_title();cur_=1;break;}{int ok=nav(4);foe=run_ord[cur_];if(ok){sv.foe=(u8)foe;cfg_save();ui_open(G_STAGE);}}break;
  case G_STAGE:if(in_press&(B_BACK|B_MENU)){to_foe();break;}if(in_press&(B_L|B_R)){lv_(in_press&B_R?1:-1);sfx(SF_MENU);}
    if(nav(6)){if(cur_==5)to_foe();else if(cur_==4)ui_open(G_PRAC);else{stage_sel=cur_;run_i=-1;sfx(SF_OK);fight_start(0);}}break;
  case G_GEAR:if(in_press&(B_BACK|B_MENU)){cfg_save();to_title();cur_=2;break;}{int ok=nav(5),d=in_press&B_L?-1:ok||(in_press&B_R);if(cur_==4){if(ok){cfg_save();to_title();cur_=2;}break;}
    if(d){int n=GN[cur_],k=pk[cur_]=(pk[cur_]+n+d)%n;if(own(cur_,k)){if(cur_==0)sv.wear=WO[k];else if(cur_==1)sv.weap=(u8)k;else if(cur_==2)sv.shield=(u8)k;else sv.hat=(u8)k;sfx(SF_OK);}else sfx(SF_NO);}}break;
  case G_PRAC:if(in_press&B_BACK){ui_open(G_STAGE);cur_=4;break;}{int n=mvn(),k=n>18?12:9;if(in_press&(B_L|B_R)){cur_=CLAMP(cur_+(in_press&B_R?k:-k),0,n-1);sfx(SF_MENU);}if(nav(n)){prac_mv=mvi(cur_);sfx(SF_OK);fight_start(1);}}break;
  case G_SET:{if(in_press&(B_BACK|B_MENU)){cfg_save();to_from();break;}int ok=nav(SN),d=in_press&B_R?1:in_press&B_L?-1:0,k=SI(cur_);if(ok&&k!=S_KEYS&&k!=S_RET)d=1;
    if(d){switch(k){case S_DIFF:lv_(d);break;case S_SFX:sv.sfx=(u8)CLAMP(sv.sfx+d,0,10);vol_sfx=sv.sfx;break;case S_KIND:sv.snd=(u8)((sv.snd+3+d)%3);snd_kind=sv.snd;sfx(SF_PARRY);break;case S_MUS:sv.mus=(u8)CLAMP(sv.mus+d,0,10);vol_mus=sv.mus;break;case S_FULL:sv.full^=1;apply_settings();break;case S_SHAKE:sv.shake^=1;break;case S_LITE:sv.lite^=1;break;}sfx(SF_MENU);}
    if(ok&&k==S_KEYS){ui_open(G_KEYS);}else if(ok&&k==S_RET){cfg_save();to_from();}break;}
  case G_KEYS:if(key_cap>=0)break;if(in_press&(B_BACK|B_MENU)){memcpy(sv.kb,kbind,KA_N);memcpy(sv.pb,pbind,KA_N);cfg_save();ui_open(G_SET);cur_=7;break;}
    if(nav(KN+2)){if(cur_<KN)key_cap=KI(cur_);else{keys_reset(cur_-KN);keys_reset(2);sv.preset=(u8)(cur_-KN);sfx(SF_OK);}}break;
  case G_DEAD:if(P.t<50)break;{int n=P.revive?3:2;if(nav(n)){int c=cur_+(P.revive?0:1);if(c==0){P.revive=0;P.hp=60;P.post=0;P.st=PS_RISE;P.t=0;gstate=G_PLAY;sfx(SF_RISE);}else if(c==1)run_retry();else to_title();}}break;
  case G_WIN:if(P.t>0&&(in_press&(B_OK|B_BACK|B_MENU))){int s=SOLO?stage_sel:-1;to_title();if(s>=0){ui_open(G_STAGE);cur_=s;}}break;
  case G_NEXT:if(++nt>150||(nt>40&&(in_press&(B_OK|B_BACK|B_MENU)))){nt=run_got=0;gstate=G_PLAY;}break;
  }
}
static const char*bn(int a){return bind_name(use_pad,a);}
static void help(float x,float y){char b[160];static const char*const f[]={"弾く %s","攻撃 %s","回避 %s","跳ぶ %s","飲む %s"};static const u8 a[]={KA_PARRY,KA_ATK,KA_DODGE,KA_JUMP,KA_HEAL};
  for(int i=0;i<5;i++){snprintf(b,sizeof b,tr(f[i]),bn(a[i]));texts(x+i*92,y,b,0xb4acd0);}}
void ui_draw(void){
  char b[200];if(run_i>=0&&gstate==G_PLAY){int a=B.st==BS_END&&run_i<3?(B.t-360)*7:B.st==BS_INTRO&&run_i?256-B.t*9:0;if(a>0)recta(0,0,W,H,0x05030c,MIN(a,256));} // 次の相手へ、暗くなって移る
  switch(gstate){
  case G_TITLE:{ /* 絵 (srcgl/title.c) の右下に並べる */
      for(int i=0;i<6;i++){const float y=136+i*15;item(352,y,T3[i],cur_==i);if(cur_==4&&i==4){texts(325,y,"←",GOLD);texts(354+textw(T3[4]),y,"→",GOLD);}}
      if(cur_==0){snprintf(b,sizeof b,"← %s →",tr(DF[LV]));const float x=468-textw(b);texts(x,228,b,LV==3?0xff6a48:GOLD);const u32 t=sv.run[LV]/60;if(t){snprintf(b,sizeof b,tr("最速 %u:%02u"),t/60,t%60);texts(x-textw(b)-14,228,b,SEA);}const char*s=LV==3?"ハードの4人抜き。倒しても体力と水は戻らない":"4人を順に倒す。倒すたびに体力と水が戻る";texts(468-textw(s),242,s,INK);}
      help(14,255);break;}
  case G_PAUSE:recta(0,0,W,H,0x05030c,130);panel(92,46,296,192);textc(240,54,"一時停止",GOLD);for(int i=0;i<4;i++)item(118,76+i*17,prac?PR[i]:i==1?AGAIN:PA[i],cur_==i);
    texts(104,150,"黄の光: 弾く   危と赤い軌跡: 弾けない技が多い",DIM);texts(104,165,"突き → 敵へ向かって回避で「見切り」",SEA);texts(104,180,"払い → 跳んで、空中で攻撃して「踏みつけ」",SEA);texts(104,195,"抱擁 → 離れるか、どちらかへ回避",SEA);texts(104,210,"危はどれも、当たる寸前に回避すると相手が怯む",GOLD);break;
  case G_FOE:{panel(150,140,180,118);textc(240,148,"稽古の相手",GOLD);for(int i=0;i<4;i++)item(240-textw(foe_title[run_ord[i]])/2,168+i*17,foe_title[run_ord[i]],cur_==i);snprintf(b,sizeof b,tr("%s 戻る"),use_pad?bind_name(1,KA_DODGE):"Esc");textc(240,240,b,DIM);break;}
  case G_STAGE:{panel(150,106,180,152);textc(240,113,foe_title[foe],GOLD);for(int i=0;i<6;i++)item(240-textw(KD[i])/2,131+i*17,KD[i],cur_==i);snprintf(b,sizeof b,"← %s →",tr(DF[LV]));textc(240,239,b,LV==3?0xff6a48:SEA);break;}
  case G_GEAR:{panel(272,58,196,166);textc(370,65,"装備",GOLD);static const char*const rn[]={"服","武器","盾","頭"};
    for(int i=0;i<4;i++){float y=84+i*18;int on=cur_==i,o=own(i,pk[i]);texts(284,y,rn[i],on?INK:DIM);if(on){recta(322,y-1,140,15,0xff9a3c,50);texts(323,y,"←",GOLD);texts(449,y,"→",GOLD);}gname(b,sizeof b,i,pk[i]);textc(392,y,b,!o?0x6a6280:on?INK:0xc8bcc8);}
    item(370-textw("戻る")/2,156,"戻る",cur_==4);snprintf(b,sizeof b,tr("攻撃力 +%d%%   被ダメージ -%d%%"),(int)lroundf((ATK_K-1)*100),(int)lroundf((1-DEF_K)*100));textc(370,206,b,GOLD);
    if(cur_<4){int k=pk[cur_],o=own(cur_,k);b[0]=0;if(o)snprintf(b,sizeof b,"%s",cur_==0?"見た目だけが変わる":cur_==1?(k?"攻撃力 +10%":"はじめから持っている"):cur_==2?(k?"受けるダメージ -5%":"はじめから持っている"):(const char*const[]){"はじめから着けている","受けるダメージ -5%","攻撃力 +5%  受けるダメージ -5%"}[k]);
      else if(cur_==0)snprintf(b,sizeof b,tr("本編で%sを倒すと手に入る"),tr(foe_name[WO[k]-1]));else snprintf(b,sizeof b,tr("%sをクリアすると手に入る"),tr(DF[cur_==1?1:cur_==2?2:k==2?3:0]));textc(370,o?183:189,b,o?SEA:DIM);if(!o)textc(370,175,"まだ持っていない",0xff8a6a);}break;}
  case G_NEXT:{recta(0,0,W,H,0x05030c,256);float x=240;snprintf(b,sizeof b,tr("%s を倒した"),tr(foe_name[run_ord[MAX(run_i-1,0)]]));textc(x,62,b,DIM);snprintf(b,sizeof b,tr("次の相手  %d / 4"),run_i+1);textc(x,92,b,GOLD);textbig(x,112,foe_title[foe],2,INK,256);
    textc(x,158,run_lv==3?"体力も水も、そのまま":"体力と水が、すべて戻った",run_lv==3?0xff6a48:SEA);bar(175,184,130,6,P.hp/HPMAX,0,0x3a9ad8);for(int i=0;i<3;i++){ell(226+i*14,202,5.4f,3.6f,i<P.flasks?0xb8c4dc:0x3c4260);ell(226+i*14,201,4.2f,2.2f,i<P.flasks?0x4cb0f4:0x22263c);}got_lines(222);break;}
  case G_PRAC:{recta(0,0,W,H,0x05030c,130);int n=mvn(),k=n>18?12:9,wd=n>18?146:156;if(n>18)panel(14,20,452,232);else panel(70,20,340,232);textc(240,28,"稽古 ― 受ける技を選ぶ ―",GOLD);for(int i=0;i<n;i++){float x=(n>18?46:100)+(i/k)*wd,y=(n>18?44:52)+(i%k)*(n>18?14:17);static const u32 pc[]={0xffd890,0x9cc4ff,0xffa060};item(x,y,boss_mvname(mvi(i)),cur_==i);rectf(x-20,y+4,3,6,pc[boss_mvphase(mvi(i))]);}
    textc(240,214,"段階 一: 黄  二: 青  三: 橙   早い・遅いも表示する",DIM);snprintf(b,sizeof b,tr("%s 戻る"),use_pad?bind_name(1,KA_DODGE):"Esc");textc(240,230,b,DIM);break;}
  case G_SET:{recta(0,0,W,H,0x05030c,130);panel(110,44,260,192);textc(240,52,"設定",GOLD);const char*const s[]={"難易度","効果音の音量","音の種類","曲の音量","全画面","画面の揺れ","割り当てを変える","戻る","軽量モード"};
    for(int i=0;i<SN;i++){float y=74+i*17;int k=SI(i),on=cur_==i;item(138,y,s[k],on);b[0]=0;switch(k){case S_DIFF:snprintf(b,99,"%s",DF[LV]);break;case S_SFX:case S_MUS:{int v=k==S_SFX?sv.sfx:sv.mus;gauge(246,y,v,on);break;}case S_KIND:snprintf(b,99,"%s",(const char*const[]){"標準","重厚","電子"}[sv.snd%3]);break;case S_FULL:snprintf(b,99,"%s",sv.full?"はい":"いいえ");break;case S_SHAKE:snprintf(b,99,"%s",sv.shake?"あり":"なし");break;case S_LITE:snprintf(b,99,"%s",sv.lite?"あり (30fps)":"なし (60fps)");break;}if(b[0])texts(346-textw(b),y,b,on?GOLD:DIM);}break;}
  case G_KEYS:{recta(0,0,W,H,0x05030c,130);panel(80,12,320,246);textc(240,18,"割り当て",GOLD);texts(268,34,"キー",DIM);texts(338,34,"ボタン",DIM);for(int i=0;i<KN+2;i++){float y=48+i*15;item(108,y,i<KN?i==KA_ATK?"攻撃・とどめ":ka_name[KI(i)]:i==KN?"矢印の配置に戻す":"WASDの配置に戻す",cur_==i);if(i<KN){int a=KI(i);texts(268,y,key_cap==a?"押す…":bind_name(0,a),key_cap==a?0xff8060:INK);texts(338,y,bind_name(1,a),INK);}}break;}
  case G_DEAD:{int a=CLAMP(P.t*4,0,200);recta(0,0,W,H,0x02060e,a);if(P.t>16){textbig(240,82,"沈",2,0x7cc8ff,(P.t-16)*8);textc(240,118,"潮に沈んだ",0xa8c8e8);}
    if(P.t>=50){int n=P.revive?3:2;const char*const s[]={run_i>=0&&run_lv==3?"再起する (4人を通して一度だけ)":"再起する (この戦いで一度だけ)",AGAIN,"題へ戻る"};for(int i=0;i<n;i++){const char*q=s[i+(P.revive?0:1)];item(240-textw(q)/2,144+i*18,q,cur_==i);}}break;}
  case G_WIN:{recta(0,30,W,88,0x05030c,130);textbig(240,34,"潮、満ちる",2,0xffe0a0,256);const int run=run_i>=0,hu=run?run_hu:hurts,q=run?4:1;u32 t=(run?run_t:ftime)/60;snprintf(b,sizeof b,tr("%s   %u:%02u   弾き %d   被弾 %d"),tr(DF[run?run_lv:LV]),t/60,t%60,run?run_df:deflects,hu);textc(240,70,b,INK);
    const char*r=hu<=3*q?"称号: 明鏡止水":hu<=9*q?"称号: 銀盤の達人":hu<=18*q?"称号: 書庫のおそうじ係":"称号: びしょ濡れ";textc(240,86,r,GOLD);snprintf(b,sizeof b,tr(SOLO?"%s 戻る":"%s 題へ"),use_pad?bind_name(1,KA_JUMP):"Enter");textc(240,101,b,DIM);if(run_got){int n=0;for(int i=0;i<8;i++)n+=run_got>>i&1;recta(0,118,W,(float)(n*15+20),0x05030c,130);got_lines(118);}break;}
  }
}
