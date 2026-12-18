// BKAP: name=Calendar color=0xD94F7A glyph=C
#include "bkap.h"
typedef struct { int y,m,sel,ty,tm,td; } cal_t;
static const char *mn[12]={"January","February","March","April","May","June","July","August","September","October","November","December"};
static int dim(int m,int y){ static const int d[]={31,28,31,30,31,30,31,31,30,31,30,31}; return (m==2&&((y%4==0&&y%100)||y%400==0))?29:d[m-1]; }
static int dow(int y,int m,int d){ static const int t[]={0,3,2,5,0,3,5,1,4,6,2,4}; if(m<3) y--; return (y+y/4-y/100+y/400+t[m-1]+d)%7; }
static void draw(window_t *w){
    cal_t *c=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,RGB(0xFF,0xFF,0xFF)); char b[40]; snprintf(b,sizeof b,"%s %d",mn[c->m-1],c->y);
    gfx_gradient_v(w->cx,w->cy,w->cw,50,RGB(0xE9,0xF4,0xFD),RGB(0xC2,0xE4,0xF9)); gfx_hline(w->cx,w->cy+50,w->cw,RGB(0x7D,0xA2,0xCE));
    ui_button(w->cx+10,w->cy+12,30,26,"<",0); ui_button(w->cx+w->cw-40,w->cy+12,30,26,">",0); gfx_text_scaled(w->cx+(w->cw-gfx_text_w(b)*2)/2,w->cy+9,b,theme.text,2);
    static const char *dn[7]={"Mo","Tu","We","Th","Fr","Sa","Su"}; for(int i=0;i<7;i++) gfx_text(w->cx+14+i*50+17,w->cy+62,dn[i],i>=5?RGB(0xC0,0x30,0x30):theme.dim);
    int off=(dow(c->y,c->m,1)+6)%7, n=dim(c->m,c->y);
    for(int d=1;d<=n;d++){ int k=off+d-1,col=k%7,row=k/7; int x=w->cx+10+col*50,y=w->cy+86+row*44; int today=(c->y==c->ty&&c->m==c->tm&&d==c->td);
        if(today){ gfx_gradient_v(x,y,46,40,theme.hot,theme.accent); gfx_frame(x,y,46,40,theme.accent_dk); } else if(d==c->sel){ gfx_gradient_v(x,y,46,40,RGB(0xE9,0xF4,0xFD),RGB(0xC2,0xE4,0xF9)); gfx_frame(x,y,46,40,RGB(0x7D,0xA2,0xCE)); } else gfx_frame(x,y,46,40,RGB(0xE4,0xE7,0xEC));
        char t[4]; snprintf(t,sizeof t,"%d",d); gfx_text(x+23-gfx_text_w(t)/2,y+12,t,today?RGB(255,255,255):(col>=5?RGB(0xC0,0x30,0x30):theme.text)); }
    ui_button(w->cx+w->cw/2-40,w->cy+w->ch-40,80,28,"Today",0); }
static void mouse(window_t *w,int x,int y,int b,int pressed,int rel){ cal_t *c=w->priv; (void)b;(void)rel; if(!(pressed&1)) return;
    if(ui_in(x,y,10,12,30,26)){ if(--c->m<1){ c->m=12; c->y--; } c->sel=0; }
    else if(ui_in(x,y,w->cw-40,12,30,26)){ if(++c->m>12){ c->m=1; c->y++; } c->sel=0; }
    else if(ui_in(x,y,w->cw/2-40,w->ch-40,80,28)){ c->y=c->ty; c->m=c->tm; c->sel=c->td; }
    else { int off=(dow(c->y,c->m,1)+6)%7; for(int d=1;d<=dim(c->m,c->y);d++){ int k=off+d-1; if(ui_in(x,y,10+(k%7)*50,86+(k/7)*44,46,40)) c->sel=d; } }
    wm_invalidate_client(w); }
static void close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Calendar",330,80,380+2*BORDER_W-0,380+TITLE_H+BORDER_W+40,WF_FIXED); if(!w) return 0; cal_t *c=kmalloc(sizeof *c); memset(c,0,sizeof *c);
    struct rtc_time r; rtc_read(&r); c->ty=c->y=r.year; c->tm=c->m=r.mon; c->td=c->sel=r.day; w->priv=c; w->icon_col=RGB(0xD9,0x4F,0x7A); w->draw=draw; w->mouse=mouse; w->close=close; return w; }
