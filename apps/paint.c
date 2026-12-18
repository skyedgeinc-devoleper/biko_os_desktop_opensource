// BKAP: name=Paint color=0xD9482D glyph=P
#include "bkap.h"
#define CW 420
#define CH 300
#define PX 104
static const u32 pal[16]={0x000000,0x7F7F7F,0xC3C3C3,0xFFFFFF,0xED1C24,0xFF7F27,0xFFF200,0x22B14C,0x00A2E8,0x3F48CC,0xA349A4,0xB97A57,0xFFAEC9,0xFFC90E,0xB5E61D,0x99D9EA};
typedef struct { u32 *img; u32 col; int size,lx,ly; } pt_t;
static void stamp(pt_t *p,int cx,int cy){ int r=p->size/2; for(int y=cy-r;y<=cy+(p->size-1)-r;y++) for(int x=cx-r;x<=cx+(p->size-1)-r;x++) if(x>=0&&y>=0&&x<CW&&y<CH) p->img[y*CW+x]=p->col; }
static void line(pt_t *p,int x0,int y0,int x1,int y1){ int dx=x1-x0,dy=y1-y0,n=(dx<0?-dx:dx)>(dy<0?-dy:dy)?(dx<0?-dx:dx):(dy<0?-dy:dy); if(!n){ stamp(p,x1,y1); return; }
    for(int i=0;i<=n;i++) stamp(p,x0+dx*i/n,y0+dy*i/n); }
static void draw(window_t *w){
    pt_t *p=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,theme.bg);
    for(int i=0;i<16;i++){ int x=w->cx+8+(i%4)*22,y=w->cy+8+(i/4)*22; ui_panel(x,y,20,20,p->col==pal[i]?RGB(0,0,0):RGB(0x80,0x80,0x80)); gfx_rect(x+2,y+2,16,16,pal[i]); }
    static const int sz[4]={1,3,6,12}; for(int i=0;i<4;i++){ char b[4]; snprintf(b,sizeof b,"%d",sz[i]); ui_button(w->cx+8+(i%2)*44,w->cy+108+(i/2)*30,40,26,b,p->size==sz[i]?2:0); }
    ui_button(w->cx+8,w->cy+176,84,26,"Clear",0); gfx_text(w->cx+8,w->cy+214,"Eraser:",theme.dim); gfx_text(w->cx+8,w->cy+232,"= white",theme.dim);
    gfx_frame(w->cx+PX-1,w->cy+7,CW+2,CH+2,RGB(0x70,0x70,0x70)); gfx_blit(p->img,CW,0,0,w->cx+PX,w->cy+8,CW,CH); }
static void mouse(window_t *w,int x,int y,int b,int pressed,int rel){
    pt_t *p=w->priv; (void)rel;
    if(pressed){ for(int i=0;i<16;i++) if(ui_in(x,y,8+(i%4)*22,8+(i/4)*22,20,20)){ p->col=pal[i]; wm_invalidate_client(w); return; }
        static const int sz[4]={1,3,6,12}; for(int i=0;i<4;i++) if(ui_in(x,y,8+(i%2)*44,108+(i/2)*30,40,26)){ p->size=sz[i]; wm_invalidate_client(w); return; }
        if(ui_in(x,y,8,176,84,26)){ for(int i=0;i<CW*CH;i++) p->img[i]=0xFFFFFF; wm_invalidate_client(w); return; } p->lx=-1; }
    int cx=x-PX,cy=y-8;
    if((b&1)&&cx>=-20&&cy>=-20&&cx<CW+20&&cy<CH+20){ if(p->lx<0) stamp(p,cx,cy); else line(p,p->lx,p->ly,cx,cy); p->lx=cx; p->ly=cy; wm_invalidate(w->cx+PX,w->cy+8,CW,CH); }
    if(rel) p->lx=-1; }
static void close(window_t *w){ pt_t *p=w->priv; kfree(p->img); kfree(p); }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Paint",180,60,PX+CW+12+2*BORDER_W,CH+16+TITLE_H+BORDER_W,WF_FIXED); if(!w) return 0;
    pt_t *p=kmalloc(sizeof *p); p->img=kmalloc(CW*CH*4); for(int i=0;i<CW*CH;i++) p->img[i]=0xFFFFFF; p->col=0; p->size=3; p->lx=-1; p->ly=0;
    w->priv=p; w->icon_col=RGB(0xD9,0x48,0x2D); w->draw=draw; w->mouse=mouse; w->close=close; return w; }
