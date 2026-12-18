// BKAP: name=Task_Manager color=0x0E8FA3 glyph=T
#include "bkap.h"
typedef struct { window_t *self,*sel; } tm_t;
static void draw(window_t *w){
    tm_t *t=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,RGB(0xFF,0xFF,0xFF));
    gfx_rect(w->cx,w->cy,w->cw,26,RGB(0xEE,0xF2,0xF8)); gfx_hline(w->cx,w->cy+26,w->cw,RGB(0xC9,0xD2,0xE0)); gfx_text(w->cx+34,w->cy+5,"Window",theme.dim); gfx_text(w->cx+w->cw-110,w->cy+5,"State",theme.dim);
    int n=wm_count(); for(int i=0;i<n&&i<10;i++){ window_t *x=wm_at(n-1-i); int y=w->cy+30+i*24; int sel=(x==t->sel);
        if(sel){ gfx_gradient_v(w->cx+4,y,w->cw-8,22,RGB(0xE9,0xF4,0xFD),RGB(0xC2,0xE4,0xF9)); gfx_frame(w->cx+4,y,w->cw-8,22,RGB(0x7D,0xA2,0xCE)); }
        ui_panel(w->cx+10,y+4,14,14,x->icon_col); gfx_text(w->cx+34,y+3,x->title,theme.text); gfx_text(w->cx+w->cw-110,y+3,(x->flags&WF_MINIMIZED)?"Minimized":"Running",theme.dim); }
    int py=w->cy+w->ch-150; gfx_hline(w->cx,py,w->cw,RGB(0xC9,0xD2,0xE0)); ui_button(w->cx+w->cw-120,py+8,108,26,"End task",t->sel&&t->sel!=t->self?0:1);
    u32 used=mm_heap_used()/1024,tot=mm_heap_total()/1024; int pct=tot?(int)(used*100/tot):0; char b[96];
    gfx_text(w->cx+12,py+14,"Memory (heap)",theme.text); ui_progress(w->cx+12,py+36,w->cw-150,20,pct);
    snprintf(b,sizeof b,"%u KB used of %u KB  (%d%%)",used,tot,pct); gfx_text(w->cx+12,py+62,b,theme.dim);
    u32 up=pk_ticks()/100; snprintf(b,sizeof b,"RAM: %u MB   Windows: %d   Files: %d   Uptime: %u:%02u:%02u",mm_total_kb()/1024,n,fs_count(),up/3600,(up/60)%60,up%60); gfx_text(w->cx+12,py+86,b,theme.dim);
    gfx_text(w->cx+12,py+110,"Tip: Ctrl+Shift+Esc opens Task Manager anywhere.",theme.dim); }
static void mouse(window_t *w,int x,int y,int b,int pressed,int rel){
    tm_t *t=w->priv; (void)b;(void)rel; if(!(pressed&1)) return; int n=wm_count(); int py=w->ch-150;
    if(y>=30&&y<30+24*10){ int i=(y-30)/24; if(i<n&&i<10){ t->sel=wm_at(n-1-i); wm_invalidate_client(w); } return; }
    if(ui_in(x,y,w->cw-120,py+8,108,26)&&t->sel&&t->sel!=t->self){ for(int i=0;i<n;i++) if(wm_at(i)==t->sel){ wm_destroy(t->sel); break; } t->sel=0; wm_invalidate_client(w); } }
static void tick(window_t *w){ wm_invalidate_client(w); }
static void close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Task Manager",260,90,520,470,0); if(!w) return 0; tm_t *t=kmalloc(sizeof *t); memset(t,0,sizeof *t); t->self=w;
    w->priv=t; w->icon_col=RGB(0x0E,0x8F,0xA3); w->draw=draw; w->mouse=mouse; w->tick=tick; w->close=close; return w; }
