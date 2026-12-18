#include "libgui.h"
int wm_glass_alpha=190,wm_shadows=1;
static window_t *wins[MAX_WIN]; static int nwin;
static struct wm_hooks *H;
static int dv,dx0,dy0,dx1,dy1;                    /* накопленная грязная область */
static int work_w,work_h;
static window_t *drag_w,*cap_w; static int dox,doy; static u32 lc_t; static window_t *lc_w;
static void tb_inval(void);
void wm_set_work_area(int w,int h){ work_w=w; work_h=h; }
void wm_invalidate(int x,int y,int w,int h){
    int x1=x+w,y1=y+h; if(x<0)x=0; if(y<0)y=0; if(x1>gfx_w())x1=gfx_w(); if(y1>gfx_h())y1=gfx_h(); if(x1<=x||y1<=y) return;
    if(!dv){ dx0=x;dy0=y;dx1=x1;dy1=y1;dv=1; return; }
    if(x<dx0)dx0=x; if(y<dy0)dy0=y; if(x1>dx1)dx1=x1; if(y1>dy1)dy1=y1; }
void wm_invalidate_win(window_t *w){ wm_invalidate(w->x,w->y,w->w+8,w->h+8); }
void wm_invalidate_client(window_t *w){ wm_invalidate(w->cx,w->cy,w->cw,w->ch); }
static void tb_inval(void){ wm_invalidate(0,gfx_h()-48,gfx_w(),48); }
int wm_count(void){ return nwin; } window_t *wm_at(int i){ return wins[i]; }
static void layout(window_t *w){ w->cx=w->x+BORDER_W; w->cy=w->y+TITLE_H; w->cw=w->w-2*BORDER_W; w->ch=w->h-TITLE_H-BORDER_W; }
window_t *wm_create(const char *title,int x,int y,int w,int h,int flags){
    if(nwin>=MAX_WIN) return 0; window_t *win=kmalloc(sizeof *win); if(!win) return 0; memset(win,0,sizeof *win);
    strncpy(win->title,title,47); win->x=x; win->y=y; win->w=w; win->h=h; win->flags=flags; win->icon_col=theme.accent; layout(win);
    static int ids; win->id=++ids; wins[nwin++]=win; wm_invalidate_win(win); tb_inval(); return win; }
static window_t *top_visible(void){ for(int i=nwin-1;i>=0;i--) if(!(wins[i]->flags&WF_MINIMIZED)) return wins[i]; return 0; }
window_t *wm_focused(void){ return top_visible(); }
void wm_focus(window_t *w){
    int i; for(i=0;i<nwin;i++) if(wins[i]==w) break; if(i==nwin) return;
    if(w->flags&WF_MINIMIZED){ w->flags&=~WF_MINIMIZED; }
    for(;i<nwin-1;i++) wins[i]=wins[i+1]; wins[nwin-1]=w; wm_invalidate_win(w); tb_inval();
    for(int j=0;j<nwin-1;j++) if(!(wins[j]->flags&WF_MINIMIZED)) wm_invalidate(wins[j]->x,wins[j]->y,wins[j]->w,TITLE_H); }
void wm_destroy(window_t *w){
    int i; for(i=0;i<nwin;i++) if(wins[i]==w) break; if(i==nwin) return;
    if(w->close) w->close(w); wm_invalidate_win(w);
    for(;i<nwin-1;i++) wins[i]=wins[i+1]; nwin--; if(drag_w==w) drag_w=0; if(cap_w==w) cap_w=0; if(lc_w==w) lc_w=0;
    kfree(w); tb_inval(); window_t *t=top_visible(); if(t) wm_invalidate(t->x,t->y,t->w,TITLE_H); }
void wm_minimize(window_t *w){ w->flags|=WF_MINIMIZED; wm_invalidate_win(w); tb_inval(); window_t *t=top_visible(); if(t) wm_invalidate(t->x,t->y,t->w,TITLE_H); }
void wm_toggle_max(window_t *w){
    if(w->flags&WF_FIXED) return; wm_invalidate_win(w);
    if(w->flags&WF_MAXIMIZED){ w->x=w->sx;w->y=w->sy;w->w=w->sw;w->h=w->sh; w->flags&=~WF_MAXIMIZED; }
    else { w->sx=w->x;w->sy=w->y;w->sw=w->w;w->sh=w->h; w->x=0;w->y=0;w->w=work_w;w->h=work_h; w->flags|=WF_MAXIMIZED; }
    layout(w); wm_invalidate_win(w); }
/* ---------------- отрисовка (стекло Aero) ---------------- */
static const int rr[4]={4,2,1,1};
static void glass_rect(int x,int y,int w,int h,u32 c,int a){
    for(int j=0;j<h;j++){ int in=0; if(j<4) in=rr[j]; else if(j>=h-4) in=rr[h-1-j]; gfx_blend_rect(x+in,y+j,w-2*in,1,c,a); } }
static void caption_buttons(window_t *w,int active){
    int bx=w->x+w->w-BORDER_W-47, by=w->y+1; u32 wh=RGB(255,255,255);
    /* закрыть */
    ui_panel(bx,by,47,19,RGB(0x4A,0x1A,0x16)); gfx_gradient_v(bx+1,by+1,45,9,active?RGB(0xE9,0x9A,0x8C):RGB(0xC9,0xB0,0xAC),active?RGB(0xD7,0x6A,0x58):RGB(0xB5,0x95,0x90));
    gfx_gradient_v(bx+1,by+10,45,8,active?RGB(0xC0,0x30,0x1C):RGB(0xA4,0x7A,0x74),active?RGB(0xD9,0x58,0x3F):RGB(0xB5,0x8C,0x86));
    for(int i=0;i<8;i++){ gfx_rect(bx+19+i,by+5+i,2,2,wh); gfx_rect(bx+26-i,by+5+i,2,2,wh); }
    /* свернуть / развернуть */
    int fixed=w->flags&WF_FIXED; int gw=fixed?27:54; int gx=bx-gw;
    ui_panel(gx,by,gw,19,RGB(0x2B,0x3F,0x5F)); gfx_gradient_v(gx+1,by+1,gw-2,9,active?RGB(0xC8,0xDC,0xF4):RGB(0xD6,0xDC,0xE4),active?RGB(0x9C,0xBC,0xE6):RGB(0xBC,0xC4,0xD0));
    gfx_gradient_v(gx+1,by+10,gw-2,8,active?RGB(0x5A,0x8C,0xD2):RGB(0x9C,0xA6,0xB6),active?RGB(0x7C,0xAA,0xE4):RGB(0xAE,0xB8,0xC8));
    gfx_rect(gx+9,by+11,9,3,wh);
    if(!fixed){ gfx_vline(gx+27,by+1,17,RGB(0x2B,0x3F,0x5F)); gfx_rect(gx+37,by+5,10,8,wh); gfx_rect(gx+38,by+7,8,5,active?RGB(0x6E,0x9C,0xDC):RGB(0xA8,0xB2,0xC2)); } }
static void draw_window(window_t *w,int active){
    int x=w->x,y=w->y,W=w->w,H=w->h;
    if(wm_shadows){ gfx_blend_rect(x+6,y+8,W,H,0,22); gfx_blend_rect(x+4,y+5,W,H,0,26); gfx_blend_rect(x+2,y+3,W,H,0,30); }
    u32 tint=active?gfx_mix(theme.accent,0xFFFFFF,60):RGB(0xE2,0xE8,0xF0); int al=active?wm_glass_alpha:wm_glass_alpha-40;
    /* стеклянная рамка: заголовок + три границы (клиент рисуется непрозрачным ниже) */
    glass_rect(x,y,W,TITLE_H,tint,al);
    gfx_blend_rect(x,y+TITLE_H,BORDER_W,H-TITLE_H-4,tint,al); gfx_blend_rect(x+W-BORDER_W,y+TITLE_H,BORDER_W,H-TITLE_H-4,tint,al);
    for(int j=0;j<BORDER_W;j++){ int in=(j>=BORDER_W-2)?(j==BORDER_W-1?2:1):0; gfx_blend_rect(x+in,y+H-BORDER_W+j,W-2*in,1,tint,al); }
    /* блик */
    for(int j=1;j<15;j++){ int a=active?58-j*3:40-j*2; if(a<4) a=4; gfx_blend_rect(x+3,y+j,W-6,1,RGB(255,255,255),a); }
    gfx_blend_rect(x+W/3,y+1,W/3,12,RGB(255,255,255),active?26:12);
    /* контуры */
    for(int j=2;j<H-2;j++){ gfx_blend_rect(x,y+j,1,1,0,130); gfx_blend_rect(x+W-1,y+j,1,1,0,130); }
    gfx_blend_rect(x+2,y,W-4,1,0,130); gfx_blend_rect(x+2,y+H-1,W-4,1,0,130); gfx_blend_rect(x+1,y+1,1,1,0,90); gfx_blend_rect(x+W-2,y+1,1,1,0,90); gfx_blend_rect(x+1,y+H-2,1,1,0,90); gfx_blend_rect(x+W-2,y+H-2,1,1,0,90);
    gfx_blend_rect(x+1,y+2,1,H-4,RGB(255,255,255),90); gfx_blend_rect(x+W-2,y+2,1,H-4,RGB(255,255,255),90); gfx_blend_rect(x+2,y+1,W-4,1,RGB(255,255,255),110);
    /* значок и заголовок */
    ui_panel(x+8,y+7,16,16,RGB(255,255,255)); ui_panel(x+9,y+8,14,14,w->icon_col); gfx_blend_rect(x+9,y+8,14,6,RGB(255,255,255),70);
    int tx=x+30,ty=y+6; u32 gl=RGB(255,255,255); gfx_text(tx+1,ty+1,w->title,gl);
    gfx_text(tx,ty,w->title,active?RGB(0,0,0):RGB(0x4A,0x50,0x5A));
    caption_buttons(w,active);
    /* клиентская область */
    gfx_blend_rect(w->cx-1,w->cy-1,w->cw+2,1,0,150); gfx_blend_rect(w->cx-1,w->cy+w->ch,w->cw+2,1,0,150);
    gfx_blend_rect(w->cx-1,w->cy,1,w->ch,0,150); gfx_blend_rect(w->cx+w->cw,w->cy,1,w->ch,0,150);
    gfx_rect(w->cx,w->cy,w->cw,w->ch,theme.bg);
    if(w->draw){ extern void wm_clip_client(window_t*); wm_clip_client(w); w->draw(w); } }
static int clip_x,clip_y,clip_w,clip_h;
void wm_clip_client(window_t *w){
    int x0=w->cx>clip_x?w->cx:clip_x, y0=w->cy>clip_y?w->cy:clip_y;
    int x1=(w->cx+w->cw<clip_x+clip_w)?w->cx+w->cw:clip_x+clip_w, y1=(w->cy+w->ch<clip_y+clip_h)?w->cy+w->ch:clip_y+clip_h;
    gfx_set_clip(x0,y0,x1-x0>0?x1-x0:0,y1-y0>0?y1-y0:0); }
static void render(void){
    clip_x=dx0; clip_y=dy0; clip_w=dx1-dx0; clip_h=dy1-dy0; dv=0;
    gfx_set_clip(clip_x,clip_y,clip_w,clip_h);
    if(H->draw_bg) H->draw_bg();
    window_t *act=top_visible();
    for(int i=0;i<nwin;i++){ window_t *w=wins[i]; if(w->flags&WF_MINIMIZED) continue;
        if(w->x>=clip_x+clip_w||w->y>=clip_y+clip_h||w->x+w->w+8<=clip_x||w->y+w->h+8<=clip_y) continue;
        gfx_set_clip(clip_x,clip_y,clip_w,clip_h); draw_window(w,w==act); }
    gfx_set_clip(clip_x,clip_y,clip_w,clip_h);
    if(H->draw_fg) H->draw_fg();
    gfx_reset_clip(); gfx_dirty(dx0,dy0,dx1-dx0,dy1-dy0); }
/* ---------------- ввод ---------------- */
static window_t *hit(int x,int y){ for(int i=nwin-1;i>=0;i--){ window_t *w=wins[i]; if(!(w->flags&WF_MINIMIZED)&&ui_in(x,y,w->x,w->y,w->w,w->h)) return w; } return 0; }
static void wm_mouse(int x,int y,int b,int ob){
    int down=b&~ob, up=ob&~b;
    if(drag_w){ if(b&1){ int nx=x-dox,ny=y-doy; if(ny<0) ny=0;
            if(nx!=drag_w->x||ny!=drag_w->y){ wm_invalidate_win(drag_w); drag_w->x=nx; drag_w->y=ny; layout(drag_w); wm_invalidate_win(drag_w); } return; }
        drag_w=0; }
    if(cap_w){ if(cap_w->mouse) cap_w->mouse(cap_w,x-cap_w->cx,y-cap_w->cy,b,0,up!=0); if(!b) cap_w=0; return; }
    if(H->mouse_top && H->mouse_top(x,y,b,ob)) return;
    window_t *w=hit(x,y);
    if(!w){ if(H->mouse_desk) H->mouse_desk(x,y,b,ob); return; }
    if(!down) return;
    if(w!=top_visible()) wm_focus(w);
    if(y<w->y+TITLE_H){ if(!(down&1)) return;
        int bx=w->x+w->w-BORDER_W-47, by=w->y+1;
        if(ui_in(x,y,bx,by,47,19)){ wm_destroy(w); return; }
        if(w->flags&WF_FIXED){ if(ui_in(x,y,bx-27,by,27,19)){ wm_minimize(w); return; } }
        else { if(ui_in(x,y,bx-27,by,27,19)){ wm_toggle_max(w); return; } if(ui_in(x,y,bx-54,by,27,19)){ wm_minimize(w); return; } }
        u32 t=pk_ticks(); if(lc_w==w && t-lc_t<60 && !(w->flags&WF_FIXED)){ wm_toggle_max(w); lc_w=0; return; } lc_w=w; lc_t=t;
        if(!(w->flags&WF_MAXIMIZED)){ drag_w=w; dox=x-w->x; doy=y-w->y; }
        return; }
    if(ui_in(x,y,w->cx,w->cy,w->cw,w->ch)){ cap_w=w; if(w->mouse) w->mouse(w,x-w->cx,y-w->cy,b,down,0); } }
static void wm_key(struct event *e){
    if(e->mods&MOD_ALT){ window_t *f=top_visible();
        if(e->key==KEY_F1+3 && f){ wm_destroy(f); return; }
        if(e->key=='\t'){ for(int i=0;i<nwin-1;i++) if(!(wins[i]->flags&WF_MINIMIZED)){ wm_focus(wins[i]); return; } return; } }
    if(H->key && H->key(e)) return;
    window_t *f=top_visible(); if(f&&f->key) f->key(f,e); }
void wm_run(struct wm_hooks *h){
    H=h; int cmx=-100,cmy=-100; u32 last=pk_ticks(); wm_invalidate(0,0,gfx_w(),gfx_h());
    for(;;){
        struct event e;
        while(event_pop(&e)){ if(e.type==EV_KEY) wm_key(&e); else wm_mouse(e.x,e.y,e.buttons,e.old_buttons); }
        for(int i=0;i<nwin;i++) if((wins[i]->flags&WF_FAST)&&wins[i]->tick) wins[i]->tick(wins[i]);
        u32 t=pk_ticks();
        if(t-last>=10){ last=t; for(int i=0;i<nwin;i++) if(!(wins[i]->flags&WF_FAST)&&wins[i]->tick) wins[i]->tick(wins[i]); if(H->tick) H->tick(); }
        int mx,my; mouse_pos(&mx,&my);
        if(dv){ if(cmx>=-50) gfx_cursor_erase(cmx,cmy); render(); gfx_present(); gfx_cursor_draw(mx,my); cmx=mx; cmy=my; }
        else if(mx!=cmx||my!=cmy){ if(cmx>=-50) gfx_cursor_erase(cmx,cmy); gfx_cursor_draw(mx,my); cmx=mx; cmy=my; }
        __asm__ volatile("hlt"); } }
