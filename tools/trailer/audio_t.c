// 紹介動画用: 音の機器を開かず、合成した音をそのまま受け取る
#include "../../src/audio.c"
void audio_on(void){dev=1;}
void audio_pull(short*b,int n){cb(NULL,(Uint8*)b,n*2);}
