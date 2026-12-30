// 姿勢の補間と、体のばね
#include "game.h"
float ein(float t){return t*t*t;}
float eout(float t){t=1-t;return 1-t*t*t;}
float esm(float t){return t*t*(3-2*t);}
Pose plerp(Pose a,Pose b,float t){float*p=(float*)&a,*q=(float*)&b;t=CLAMP(t,0,1);for(int i=0;i<PN;i++)p[i]+=(q[i]-p[i])*t;return a;}
/* 行き過ぎを許す補間 (振り抜き) */
Pose pover(Pose a,Pose b,float t){float*p=(float*)&a,*q=(float*)&b;for(int i=0;i<PN;i++)p[i]+=(q[i]-p[i])*t;return a;}
void rig_tick(Rig*r,float vx,float vy){
  float f=vx*r->face,want=CLAMP(f*7+(vy>0?vy*3.5f:0),-14,46);r->hairv+=(want-r->hair)*.045f;r->hairv*=.84f;r->hair+=r->hairv;r->step+=fabsf(vx)*.085f;
  r->kxv+=-r->kx*.20f;r->kxv*=.70f;r->kx+=r->kxv;r->klv+=-r->kl*.17f;r->klv*=.76f;r->kl+=r->klv;r->ksv+=-r->ks*.26f;r->ksv*=.72f;r->ks+=r->ksv;
}
/* 衝撃: 前後のずれ、のけぞり、伸び縮みをばねで加える。どの姿勢の上にも乗る */
void rig_kick(Rig*r,float x,float lean,float sq){r->kxv+=x;r->klv+=lean;r->ksv+=sq;r->hairv+=fabsf(x)*.8f;}
