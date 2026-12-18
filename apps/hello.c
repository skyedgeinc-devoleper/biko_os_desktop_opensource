// BKAP: name=Hello color=0xE0A11B glyph=H
/* Минимальный пример приложения Biko OS (.bkap) */
#include "bkap.h"
static int clicks;
static void draw(window_t *w){
    gfx_text_scaled(w->cx+20,w->cy+20,"Hello, Biko!",RGB(0x1F,0x5F,0xB0),2);
    gfx_text(w->cx+20,w->cy+64,"This is a .bkap application loaded from BKFS.",theme.text);
    char b[40]; snprintf(b,sizeof b,"Button pressed: %d times",clicks); gfx_text(w->cx+20,w->cy+90,b,theme.dim);
    ui_button(w->cx+20,w->cy+124,140,28,"Press me",0); }
static void mouse(window_t *w,int x,int y,int b,int pressed,int rel){ (void)b;(void)rel; if(pressed&&ui_in(x,y,20,124,140,28)){ clicks++; wm_invalidate_client(w); } }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Hello",320,200,440,240,WF_FIXED); if(!w) return 0;
    w->icon_col=RGB(0xE0,0xA1,0x1B); w->draw=draw; w->mouse=mouse; return w; }
