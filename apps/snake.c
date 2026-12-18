// BKAP: name=Snake color=0x2E9F6B glyph=S
#include "bkap.h"
#define N 20
#define CS 16
typedef struct { int x[N*N],y[N*N],len,dx,dy,ndx,ndy,fx,fy,over,score,cnt; u32 seed; } snake_t;
static u32 rnd(snake_t *s){ s->seed=s->seed*1664525u+1013904223u; return s->seed>>8; }
static void place(snake_t *s){ for(;;){ s->fx=rnd(s)%N; s->fy=rnd(s)%N; int ok=1; for(int i=0;i<s->len;i++) if(s->x[i]==s->fx&&s->y[i]==s->fy) ok=0; if(ok) return; } }
static void reset(snake_t *s){ s->len=3; for(int i=0;i<3;i++){ s->x[i]=10-i; s->y[i]=10; } s->dx=s->ndx=1; s->dy=s->ndy=0; s->over=0; s->score=0; s->cnt=0; s->seed^=pk_ticks(); place(s); }
static void draw(window_t *w){
    snake_t *s=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,RGB(0x1B,0x26,0x1F));
    char b[48]; snprintf(b,sizeof b,"Score: %d   (arrows, Space = restart)",s->score); gfx_text(w->cx+10,w->cy+10,b,RGB(0xDD,0xF5,0xE6));
    int ox=w->cx+10,oy=w->cy+36; gfx_rect(ox-2,oy-2,N*CS+4,N*CS+4,RGB(0x3C,0x5A,0x48)); gfx_rect(ox,oy,N*CS,N*CS,RGB(0x12,0x1A,0x15));
    for(int i=s->len-1;i>=0;i--) gfx_rect(ox+s->x[i]*CS+1,oy+s->y[i]*CS+1,CS-2,CS-2,i==0?RGB(0x7B,0xE0,0x9F):RGB(0x3F,0xB0,0x6B));
    gfx_rect(ox+s->fx*CS+2,oy+s->fy*CS+2,CS-4,CS-4,RGB(0xE0,0x4A,0x4A));
    if(s->over){ gfx_blend_rect(ox,oy,N*CS,N*CS,0,150); gfx_text_scaled(ox+N*CS/2-gfx_text_w("Game over")*3/2,oy+N*CS/2-24,"Game over",RGB(255,255,255),3); } }
static void tick(window_t *w){ snake_t *s=w->priv; if(s->over) return; int spd=s->score>=100?1:2; if(++s->cnt<spd) return; s->cnt=0;
    s->dx=s->ndx; s->dy=s->ndy; int nx=s->x[0]+s->dx, ny=s->y[0]+s->dy;
    if(nx<0||ny<0||nx>=N||ny>=N){ s->over=1; wm_invalidate_client(w); return; }
    for(int i=0;i<s->len-1;i++) if(s->x[i]==nx&&s->y[i]==ny){ s->over=1; wm_invalidate_client(w); return; }
    int eat=(nx==s->fx&&ny==s->fy); if(eat&&s->len<N*N) s->len++;
    for(int i=s->len-1;i>0;i--){ s->x[i]=s->x[i-1]; s->y[i]=s->y[i-1]; } s->x[0]=nx; s->y[0]=ny;
    if(eat){ s->score+=10; place(s); } wm_invalidate_client(w); }
static void key(window_t *w,struct event *e){ snake_t *s=w->priv; int k=e->key;
    if(k==KEY_UP&&s->dy==0){ s->ndx=0; s->ndy=-1; } else if(k==KEY_DOWN&&s->dy==0){ s->ndx=0; s->ndy=1; }
    else if(k==KEY_LEFT&&s->dx==0){ s->ndx=-1; s->ndy=0; } else if(k==KEY_RIGHT&&s->dx==0){ s->ndx=1; s->ndy=0; }
    else if(k==' '){ reset(s); wm_invalidate_client(w); } }
static void close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Snake",330,60,N*CS+32,N*CS+36+BORDER_W+TITLE_H+16,WF_FIXED); if(!w) return 0;
    snake_t *s=kmalloc(sizeof *s); memset(s,0,sizeof *s); s->seed=12345; reset(s); w->priv=s; w->icon_col=RGB(0x2E,0x9F,0x6B);
    w->draw=draw; w->tick=tick; w->key=key; w->close=close; return w; }
