// キーとボタンの割り当て。戦闘中は割り当てどおり、画面を開いている間は決まったキーでも必ず動かせる
#include "game.h"
#include <SDL.h>
u8 kbind[KA_N],pbind[KA_N];int key_cap=-1,pad_auto=PT_PS5,use_pad;float stick_x,stick_y;int stick_c;
const char*const ka_name[KA_N]={"ジャンプ","銛で攻撃","弾く (長押しで盥の守り)","回避・見切り","盥の水を飲む","潮の技","一時停止","左へ","右へ","上","下"};
static const u32 act[KA_N]={B_JUMP,B_ATK,B_PARRY,B_DODGE,B_HEAL,B_SKILL,B_MENU,B_L,B_R,B_U,B_D};
static const char*pad_lbl(int c){
  static const char*const n[PT_N][13]={{"×","○","□","△","CREATE","PS","OPTIONS","L3","R3","L1","R1","L2","R2"},{"×","○","□","△","SHARE","PS","OPTIONS","L3","R3","L1","R1","L2","R2"},
    {"A","B","X","Y","View","Xbox","Menu","LS","RS","LB","RB","LT","RT"},{"A","B","X","Y","-","HOME","+","LS","RS","L","R","ZL","ZR"},{"A","B","X","Y","Back","Home","Start","L3","R3","LB","RB","LT","RT"}};
  static const char*const p[]={"↑","↓","←","→"};return c==PAD_L2?n[pad_auto][11]:c==PAD_R2?n[pad_auto][12]:c<11?n[pad_auto][c]:c<15?p[c-11]:"―";}
void keys_reset(int set){
  static const u8 k[2][KA_N]={{SDL_SCANCODE_Z,SDL_SCANCODE_X,SDL_SCANCODE_C,SDL_SCANCODE_SPACE,SDL_SCANCODE_A,SDL_SCANCODE_F,SDL_SCANCODE_TAB,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,SDL_SCANCODE_UP,SDL_SCANCODE_DOWN},
    {SDL_SCANCODE_SPACE,SDL_SCANCODE_J,SDL_SCANCODE_L,SDL_SCANCODE_LSHIFT,SDL_SCANCODE_H,SDL_SCANCODE_I,SDL_SCANCODE_TAB,SDL_SCANCODE_A,SDL_SCANCODE_D,SDL_SCANCODE_W,SDL_SCANCODE_S}};
  static const u8 p[KA_N]={SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_B,PAD_L2,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN};
  if(set<2)memcpy(kbind,k[set],KA_N);else memcpy(pbind,p,KA_N);}
static int bound(const u8*t,int c){for(int i=0;i<KA_N;i++)if(t[i]==c)return i;return -1;}
u32 key_bits(int k){
  int i=bound(kbind,k);u32 fix=k==SDL_SCANCODE_LEFT?B_L:k==SDL_SCANCODE_RIGHT?B_R:k==SDL_SCANCODE_UP?B_U:k==SDL_SCANCODE_DOWN?B_D:0;
  if(gstate==G_PLAY){if(k==SDL_SCANCODE_ESCAPE)return B_MENU;if(i>=0)return act[i];return k==SDL_SCANCODE_LSHIFT&&kbind[KA_DODGE]==SDL_SCANCODE_SPACE?B_DODGE:fix;}
  if(fix)return fix;
  if(k==SDL_SCANCODE_ESCAPE)return B_BACK;
  if(k==SDL_SCANCODE_RETURN||k==SDL_SCANCODE_KP_ENTER)return B_OK;
  if(i>=KA_L)return act[i];
  if(i==KA_JUMP)return B_OK;
  if(i==KA_ATK)return B_BACK;
  if(i==KA_MENU)return B_MENU;
  return k==SDL_SCANCODE_Z||k==SDL_SCANCODE_SPACE?B_OK:k==SDL_SCANCODE_X?B_BACK:0;}
u32 pad_bits(int c){
  if(gstate==G_PLAY){int i=bound(pbind,c);if(i>=0)return act[i];return 0;}
  switch(c){case SDL_CONTROLLER_BUTTON_DPAD_UP:return B_U;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return B_D;case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return B_L;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return B_R;
    case SDL_CONTROLLER_BUTTON_A:return B_OK;case SDL_CONTROLLER_BUTTON_B:return B_BACK;case SDL_CONTROLLER_BUTTON_START:return B_MENU;default:return 0;}}
/* 押されたキー・ボタンを key_cap の操作へ割り当てる。他で使っていれば入れ替える。0: 使えないキー */
int key_capture(int ispad,int c){
  int a=key_cap;if(a<0)return 0;
  if(!ispad&&c==SDL_SCANCODE_ESCAPE){key_cap=-1;return 1;}
  if(ispad?c==SDL_CONTROLLER_BUTTON_GUIDE||a>=KA_L||(c>=SDL_CONTROLLER_BUTTON_DPAD_UP&&c<=SDL_CONTROLLER_BUTTON_DPAD_RIGHT)||c>=PAD_N:c<=0||c>=255||c==SDL_SCANCODE_F11||c==SDL_SCANCODE_LGUI||c==SDL_SCANCODE_RGUI)return 0;
  u8*t=ispad?pbind:kbind;int o=bound(t,c);if(o>=0)t[o]=t[a];t[a]=(u8)c;key_cap=-1;sfx(SF_OK);return 1;}
const char*bind_name(int ispad,int a){
  static char b[4][24];static int n;char*q=b[n=(n+1)&3];int c=ispad?pbind[a]:kbind[a];if(ispad)return pad_lbl(c);
  switch(c){case SDL_SCANCODE_LEFT:return "←";case SDL_SCANCODE_RIGHT:return "→";case SDL_SCANCODE_UP:return "↑";case SDL_SCANCODE_DOWN:return "↓";case SDL_SCANCODE_LSHIFT:return "LShift";case SDL_SCANCODE_RSHIFT:return "RShift";case SDL_SCANCODE_LCTRL:return "LCtrl";case SDL_SCANCODE_RCTRL:return "RCtrl";case SDL_SCANCODE_RETURN:return "Enter";}
  const char*s=SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)c));int ok=s&&*s;for(const char*z=s;ok&&*z;z++)if((u8)*z>126)ok=0;
  if(ok)snprintf(q,24,"%.9s",s);else snprintf(q,24,"#%d",c);
  return q;}
