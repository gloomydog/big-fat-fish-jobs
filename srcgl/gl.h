// 戦いは src と src3 (game3.c など)、描画は OpenGL 3.3 にする
#pragma once
/* SDL_opengl.h は Windows では windows.h を読む。その名前がこちらの列挙や関数とぶつかるので、先に読んで消しておく */
#ifndef _WIN32
#define GL_GLEXT_PROTOTYPES
#endif
#include <SDL.h>
#include <SDL_opengl.h>
#include <SDL_opengl_glext.h>
#ifdef _WIN32
#undef RGB
#undef near
#undef far
#undef small
#endif
#include "../src3/d3.h"
#ifdef _WIN32
#include "glwin.h"
#endif
int gl_load(void); /* 描画の関数をそろえる。足りなければ 0 */
#define GS 66.f /* モデルの1mが、戦いの計算で何単位か */
#define ZN 8.f
#define ZF 3000.f
extern int gl_ok,rw,rh; /* rw,rh: 描く大きさ */
void gl_start(void);void gl_present(int w,int h);void gl_read(u32*out); /* gl_read: 撮影用 */
GLuint gl_prog(const char*vs,const char*fs);GLuint gl_tex(int w,int h,const void*rgba,int mip);
/* ---- gfx_gl.c: 2D の描画関数と同じ名前で、GPU に三角形を送る ---- */
void gx_init(void);void gx_begin(void);void gx_flush(void);void gx_depth(int on);extern float gx_z; /* 直前に proj した点の奥行き */
void gx_tri3(const V3*p,const u32*c,const float*a,float add); /* 世界の中の三角形。add 1: 光として足す */
/* ---- chara.c: 骨つきの人物 ---- */
void ch_init(void);void ch_pose(int who,Body*b,const Rig*r,float dt);
enum{CM_MAIN,CM_REFL,CM_GHOST};
void ch_draw(int who,const Body*b,int mode,u32 tint,float ta);
void ch_axe(const Body*b,int fly,float k,int dark); /* グロックの斧だけを描く。fly: b の所で床と平らに回る dark: 黒いオーラの塊 */
void ch_sword(const Body*b,float k); /* 橙のオーラの剣だけを描く。直前の ch_pose の姿勢 */
extern float ch_aura;extern int ch_alt;void ch_reset(void);extern float ch_lift[2]; /* 直す前の足裏の高さ (検証用) */
/* ---- title.c ---- */
void title_gl(void); /* 題の絵を画面いっぱいに */
/* ---- stage.c ---- */
void stage_draw(Body*b2,int show);
