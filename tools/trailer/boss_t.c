// 紹介動画用: 出す技を外から決められるようにした boss.c と、体力の表示を消せる ui.c
#define next_mv boss_next_mv
#include "../../src/boss.c"
void force_mv(int m){B.mode=MD_PRESS;next_mv=m;if(B.st==BS_IDLE){B.cool=0;}}
