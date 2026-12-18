// BKAP: name=Minesweeper color=0x6B7280 glyph=M
#include "bkap.h"
#define N 9
#define CS 30
#define MINES 10
typedef struct { u8 mine[N*N],open[N*N],flag[N*N],cnt[N*N]; int started,over,won,opened,flags; u32 t0,t1,seed; } ms_t;
static u32 rnd(ms_t *g){ g->seed=g->seed*1664525u+1013904223u; return g->seed>>8; }
static void reset(ms_t *g){ memset(g,0,sizeof *g); g->seed=pk_ticks()*2654435761u+7; }
static int nb(int i,int *o){ int x=i%N,y=i/N,n=0; for(int dy=-1;dy<=1;dy++) for(int dx=-1;dx<=1;dx++){ if(!dx&&!dy) continue; int xx=x+dx,yy=y+dy; if(xx>=0&&yy>=0&&xx<N&&yy<N) o[n++]=yy*N+xx; } return n; }
static void place(ms_t *g,int safe){ for(int m=0;m<MINES;){ int i=rnd(g)%(N*N); if(i==safe||g->mine[i]) continue; g->mine[i]=1; m++; }
    for(int i=0;i<N*N;i++){ int o[8],n=nb(i,o),c=0; for(int k=0;k<n;k++) c+=g->mine[o[k]]; g->cnt[i]=c; } }
static void flood(ms_t *g,int i){ int st[N*N],sp=0; st[sp++]=i; while(sp){ int c=st[--sp]; if(g->open[c]||g->flag[c]) continue; g->open[c]=1; g->opened++; if(!g->cnt[c]&&!g->mine[c]){ int o[8],n=nb(c,o); for(int k=0;k<n;k++) if(!g->open[o[k]]) st[sp++]=o[k]; } } }
static const u32 numc[9]={0,0x2030D0,0x108030,0xD02020,0x101080,0x802010,0x108080,0,0x606060};
static void draw(window_t *w){
    ms_t *g=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,RGB(0xC0,0xC4,0xCC)); char b[24];
    ui_panel(w->cx+10,w->cy+10,70,32,RGB(0x20,0x20,0x20)); snprintf(b,sizeof b,"%03d",MINES-g->flags); gfx_text_scaled(w->cx+14,w->cy+18,b,RGB(0xFF,0x30,0x30),1); 
    u32 t=g->started?((g->over?g->t1:pk_ticks())-g->t0)/100:0; ui_panel(w->cx+w->cw-80,w->cy+10,70,32,RGB(0x20,0x20,0x20)); snprintf(b,sizeof b,"%03u",t>999?999:t); gfx_text_scaled(w->cx+w->cw-76,w->cy+18,b,RGB(0xFF,0x30,0x30),1);
    ui_button(w->cx+w->cw/2-45,w->cy+10,90,32,g->over?(g->won?"You win!":"Boom! :("):"New game",0);
    for(int i=0;i<N*N;i++){ int x=w->cx+10+(i%N)*CS,y=w->cy+54+(i/N)*CS;
        if(g->open[i]){ ui_panel(x,y,CS,CS,RGB(0x90,0x94,0x9C)); ui_panel(x+1,y+1,CS-1,CS-1,RGB(0xDC,0xDF,0xE4));
            if(g->mine[i]){ ui_panel(x+9,y+9,12,12,RGB(0,0,0)); } else if(g->cnt[i]){ char c[2]={'0'+g->cnt[i],0}; gfx_text(x+11,y+7,c,numc[g->cnt[i]]); } }
        else { ui_panel(x,y,CS,CS,RGB(0x60,0x64,0x6C)); gfx_gradient_v(x+2,y+2,CS-4,CS-4,RGB(0xF4,0xF6,0xF9),RGB(0xB4,0xBA,0xC4));
            if(g->flag[i]){ gfx_rect(x+14,y+7,2,16,RGB(0,0,0)); gfx_rect(x+9,y+7,7,6,RGB(0xE0,0x20,0x20)); }
            else if(g->over&&g->mine[i]) ui_panel(x+9,y+9,12,12,RGB(0x30,0x30,0x30)); } } }
static void mouse(window_t *w,int x,int y,int b,int pressed,int rel){
    ms_t *g=w->priv; (void)b;(void)rel; if(!pressed) return;
    if(ui_in(x,y,w->cw/2-45,10,90,32)){ reset(g); wm_invalidate_client(w); return; }
    if(g->over) return; int cx=(x-10)/CS,cy=(y-54)/CS; if(x<10||y<54||cx>=N||cy>=N) return; int i=cy*N+cx;
    if(pressed&2){ if(!g->open[i]){ g->flag[i]^=1; g->flags+=g->flag[i]?1:-1; } }
    else if(!g->flag[i]&&!g->open[i]){
        if(!g->started){ g->started=1; g->t0=pk_ticks(); place(g,i); }
        if(g->mine[i]){ g->over=1; g->t1=pk_ticks(); g->open[i]=1; }
        else { flood(g,i); if(g->opened==N*N-MINES){ g->over=g->won=1; g->t1=pk_ticks(); } } }
    wm_invalidate_client(w); }
static void tick(window_t *w){ ms_t *g=w->priv; if(g->started&&!g->over) wm_invalidate(w->cx,w->cy,w->cw,50); }
static void close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Minesweeper",380,90,N*CS+20+2*BORDER_W,N*CS+64+TITLE_H+BORDER_W,WF_FIXED); if(!w) return 0; ms_t *g=kmalloc(sizeof *g); reset(g);
    w->priv=g; w->icon_col=RGB(0x6B,0x72,0x80); w->draw=draw; w->mouse=mouse; w->tick=tick; w->close=close; return w; }
