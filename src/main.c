// SDL2 層: ウィンドウ・入力・固定60Hz
#include "game.h"
#include <SDL.h>
#include <signal.h>
#include <unistd.h>
#ifdef _WIN32
/* Windows に alarm は無いので、待って終わらせる糸を1本出す */
static int SDLCALL late(void*s){SDL_Delay((Uint32)(size_t)s*1000);_exit(0);return 0;}
static void alarm(unsigned s){SDL_DetachThread(SDL_CreateThread(late,"late",(void*)(size_t)s));}
/* GPU が2つある機械では、速い方を使ってもらう */
__declspec(dllexport) unsigned long NvOptimusEnablement=1;__declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1;
#endif
int gl_load(void);void gl_start(void);void gl_present(int,int);static SDL_GLContext glc;
static SDL_Window*win;static int isfull;static volatile sig_atomic_t term;static SDL_GameController*pad;
static u32 kheld,pheld,axis;
/* 表示や音声のサーバーが返事をしなくても、必ず終われるようにする */
#ifndef _WIN32
static void on_alarm(int s){(void)s;_exit(0);}
#endif
static void on_term(int s){(void)s;term=1;alarm(2);}
void apply_lang(void){if(win)SDL_SetWindowTitle(win,tr(app_title));}
void apply_settings(void){if(win&&isfull!=sv.full){isfull=sv.full;SDL_SetWindowFullscreen(win,isfull?SDL_WINDOW_FULLSCREEN_DESKTOP:0);}}
/* つないだ機器から、ボタンの呼び名を決める。対応表の無い機器にも、よくある並びを当てて使えるようにする */
static void pad_open(int which){
  if(!SDL_IsGameController(which)){SDL_Joystick*j=SDL_JoystickOpen(which);if(!j)return;int b=SDL_JoystickNumButtons(j),a=SDL_JoystickNumAxes(j),h=SDL_JoystickNumHats(j);char g[40],m[420];SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(j),g,sizeof g);SDL_JoystickClose(j);
    if(b<8||a<2||b>24)return; // 操縦桿やペダルは相手にしない
    snprintf(m,sizeof m,"%s,Generic,a:b0,b:b1,x:b2,y:b3,leftshoulder:b4,rightshoulder:b5,%sleftx:a0,lefty:a1,%s",g,b>=10?"lefttrigger:b6,righttrigger:b7,back:b8,start:b9,":"back:b6,start:b7,",h?"dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,":"");
    if(SDL_GameControllerAddMapping(m)<0)return;
    pad=SDL_GameControllerOpen(which);if(pad)pad_auto=PT_GEN;return;}
  pad=SDL_GameControllerOpen(which);if(!pad)return;
  switch(SDL_GameControllerGetType(pad)){case SDL_CONTROLLER_TYPE_PS5:pad_auto=PT_PS5;break;case SDL_CONTROLLER_TYPE_PS3:case SDL_CONTROLLER_TYPE_PS4:pad_auto=PT_PS4;break;case SDL_CONTROLLER_TYPE_XBOX360:case SDL_CONTROLLER_TYPE_XBOXONE:pad_auto=PT_XB;break;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:pad_auto=PT_SW;break;default:pad_auto=PT_GEN;}
}
static u32 scan(void){
  int n;const Uint8*s=SDL_GetKeyboardState(&n);u32 h=0;
  for(int k=1;k<MIN(n,256);k++)if(s[k])h|=key_bits(k);
  stick_x=stick_y=0;stick_c=0;pheld=0;if(pad){for(int i=0;i<=SDL_CONTROLLER_BUTTON_TOUCHPAD;i++)if(SDL_GameControllerGetButton(pad,(SDL_GameControllerButton)i))pheld|=pad_bits(i);
    int x=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX),y=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY);axis=(x<-12000?B_L:x>12000?B_R:0)|(y<-18000?B_U:y>18000?B_D:0);pheld|=axis;
    for(int i=0;i<2;i++){float v=SDL_GameControllerGetAxis(pad,i?SDL_CONTROLLER_AXIS_RIGHTY:SDL_CONTROLLER_AXIS_RIGHTX)/32767.f,q=(fabsf(v)-.18f)/.82f;q=q>0?SGN(v)*MIN(q,1)*MIN(q,1):0;if(i)stick_y=q;else stick_x=q;}stick_c=!pad_bits(SDL_CONTROLLER_BUTTON_RIGHTSTICK)&&SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_RIGHTSTICK); // 押し込みに技を割り当てていれば、そちらを優先
    for(int i=0;i<2;i++)if(SDL_GameControllerGetAxis(pad,i?SDL_CONTROLLER_AXIS_TRIGGERRIGHT:SDL_CONTROLLER_AXIS_TRIGGERLEFT)>12000)pheld|=pad_bits(i?PAD_R2:PAD_L2);}
  if(pheld)use_pad=1;else if(h)use_pad=0;
  return h|pheld;
}
static int make_window(int scale){
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
  win=SDL_CreateWindow(tr(app_title),SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W*scale,H*scale,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|SDL_WINDOW_OPENGL);if(!win||!(glc=SDL_GL_CreateContext(win)))return 0;
  SDL_SetWindowMinimumSize(win,W,H);SDL_GL_SetSwapInterval(0);if(!gl_load()){SDL_SetError("OpenGL 3.3");return 0;}gl_start();return 1;
}
static int fail(void){char b[400];snprintf(b,sizeof b,"%s\n(OpenGL 3.3)",SDL_GetError());fprintf(stderr,"shionari-gl: %s\n",b);SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"shionari-gl",b,NULL);return 1;}
static void present(void){int w,h;SDL_GL_GetDrawableSize(win,&w,&h);if(w>=16&&h>=9){gl_present(w,h);SDL_GL_SwapWindow(win);}}
int main(int ac,char**av){
  int scale=0,full=-1,nosound=0,x11=0;cfg_load();
  for(int i=1;i<ac;i++){
    if(!strcmp(av[i],"--x11"))x11=1;
    else if(!strcmp(av[i],"--fullscreen"))full=1;
    else if(!strcmp(av[i],"--window"))full=0;
    else if(!strcmp(av[i],"--mute"))nosound=1;
    else if(!strcmp(av[i],"--scale")&&i+1<ac){scale=atoi(av[++i]);scale=CLAMP(scale,1,8);}
    else{fputs(tr("大肥魚のお仕事\n  --scale N     ウィンドウ倍率 (1-8)\n  --fullscreen  全画面\n  --window      ウィンドウ表示\n  --x11         WaylandでもX11 (XWayland) で表示\n  --mute        音なし\n"),stdout);return !!strcmp(av[i],"--help");}}
#ifndef _WIN32
  signal(SIGALRM,on_alarm);
#endif
  signal(SIGTERM,on_term);signal(SIGINT,on_term);SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS,"1");
  SDL_SetHint(SDL_HINT_VIDEO_X11_NET_WM_BYPASS_COMPOSITOR,"0");
  /* Wayland: XWaylandを挟むと、そこが詰まった時に道連れで固まるので、ネイティブで表示する。SDL_VIDEODRIVER の指定があればそれを尊重する */
  int set=getenv("SDL_VIDEODRIVER")||getenv("SDL_VIDEO_DRIVER"),ok=0;const char*wl=getenv("WAYLAND_DISPLAY");
  if(!set&&!x11&&wl&&*wl){SDL_setenv("SDL_VIDEODRIVER","wayland",1);ok=!SDL_Init(SDL_INIT_VIDEO);if(!ok)SDL_setenv("SDL_VIDEODRIVER","",1);}
  if(!ok&&SDL_Init(SDL_INIT_VIDEO)){fprintf(stderr,"shionari-gl: %s\n",SDL_GetError());return 1;}
  SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS,"1"); // Switch は刻印の A/B で決定と戻るを読む
  SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
  int waskey=0,wasplay=0;
  if(full>=0)sv.full=(u8)full;
  if(!scale){SDL_DisplayMode m;scale=2;if(!SDL_GetDesktopDisplayMode(0,&m)){scale=CLAMP(MIN(m.w*9/10/W,m.h*9/10/H),1,8);}}
  if(!make_window(scale))return fail();
  if(!nosound)audio_init();
  apply_settings();SDL_ShowCursor(SDL_DISABLE);rng^=(u32)SDL_GetPerformanceCounter()|1;
  u64 fq=SDL_GetPerformanceFrequency(),step=fq/60,next=SDL_GetPerformanceCounter();u32 latch=0;int run=1;
  while(run&&!quit_flag&&!term){
    SDL_Event e;while(SDL_PollEvent(&e)){
      if(e.type==SDL_QUIT)run=0;
      else if(e.type==SDL_KEYDOWN&&!e.key.repeat&&(e.key.keysym.sym==SDLK_F11||(e.key.keysym.sym==SDLK_RETURN&&(e.key.keysym.mod&KMOD_ALT)))){latch=0;sv.full^=1;apply_settings();}
      else if(e.type==SDL_KEYDOWN&&!e.key.repeat){if(key_cap>=0){key_capture(0,e.key.keysym.scancode);latch=0;}else latch|=key_bits(e.key.keysym.scancode);}
      else if(e.type==SDL_CONTROLLERBUTTONDOWN&&key_cap>=0)key_capture(1,e.cbutton.button);
      else if(e.type==SDL_CONTROLLERAXISMOTION&&key_cap>=0&&e.caxis.value>16000&&e.caxis.axis>=SDL_CONTROLLER_AXIS_TRIGGERLEFT)key_capture(1,e.caxis.axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT?PAD_L2:PAD_R2);
      else if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST&&gstate==G_PLAY)ui_pause();
      else if(e.type==SDL_JOYDEVICEADDED&&!pad)pad_open(e.jdevice.which);
      else if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&e.cdevice.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))){SDL_GameControllerClose(pad);pad=NULL;for(int i=0;i<SDL_NumJoysticks()&&!pad;i++)pad_open(i);}
    }
    u64 now=SDL_GetPerformanceCounter();
    if(now<next){u32 ms=(u32)((next-now)*1000/fq);if(ms>1)SDL_Delay(ms-1);else SDL_Delay(1);continue;}
    if(now-next>fq/8)next=now;
    next+=step;
    int play=gstate==G_PLAY;u32 h=scan();if(waskey||play!=wasplay)kheld=h; // 画面が変わると同じキーの意味も変わる。押したままのキーを、新しく押したことにしない
    waskey=key_cap>=0;wasplay=play;in_held=h;in_press=waskey?0:(h&~kheld)|latch;latch=0;kheld=h;
    game_tick();in_press=0;
    if(sv.lite?frameno&1:SDL_GetPerformanceCounter()<next||(frameno&3)<2){ // 軽量モードは、動きの計算は60のまま、描くのを1つおきにする
      game_draw();present();}
  }
  cfg_save();
  alarm(2);if(!audio_quit())_exit(0); // 保存は済んだ。後始末が返ってこなければ、2秒で打ち切る
  SDL_GL_DeleteContext(glc);SDL_DestroyWindow(win);SDL_Quit();return 0;
}
