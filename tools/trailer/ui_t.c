#define hud_draw hud_draw_
#define ui_draw ui_draw_
#include "../../src/ui.c"
#undef hud_draw
#undef ui_draw
int no_hud;void hud_draw(void){if(!no_hud)hud_draw_();}void ui_draw(void){if(gstate!=G_TITLE)ui_draw_();}
