// BKAP: name=Notepad color=0x2F9E6B glyph=N
/* Блокнот */
#include "bkap.h"
#define CAP 32768
typedef struct { char *buf; int len,cur,top; char name[32]; int modified,fname; char msg[48]; u32 msg_t; } np_t;
static int cols_of(window_t *w){ return (w->cw-16)/8; }
static int rows_of(window_t *w){ return (w->ch-36-24)/16; }
static void pos_of(np_t *n,int cols,int idx,int *ln,int *cl){ int l=0,c=0; for(int i=0;i<idx&&i<n->len;i++){ if(n->buf[i]=='\n'){ l++; c=0; } else { c++; if(c>=cols){ l++; c=0; } } } *ln=l; *cl=c; }
static int index_at(np_t *n,int cols,int tl,int tc){ int l=0,c=0;
    for(int i=0;i<n->len;i++){ if(l==tl&&c>=tc) return i; char ch=n->buf[i];
        if(ch=='\n'){ if(l==tl) return i; l++; c=0; } else { c++; if(c>=cols){ l++; c=0; if(l>tl) return i+1; } } }
    return n->len; }
static void fix_scroll(window_t *w){ np_t *n=w->priv; int l,c; pos_of(n,cols_of(w),n->cur,&l,&c); int r=rows_of(w); if(r<1) r=1;
    if(l<n->top) n->top=l; if(l>=n->top+r) n->top=l-r+1; }
static void flash(np_t *n,const char *m){ strncpy(n->msg,m,47); n->msg[47]=0; n->msg_t=pk_ticks(); }
static void do_save(window_t *w){ np_t *n=w->priv;
    if(!n->name[0]){ flash(n,"Type a file name first"); n->fname=1; return; }
    if(fs_write(n->name,n->buf,n->len)){ flash(n,"Save failed"); return; }
    n->modified=0; int r=fs_save(); flash(n,r==0?"Saved to disk":"Saved (RAM only - live session)");
    snprintf(w->title,48,"Notepad - %s",n->name); }
static void ins(window_t *w,char c){ np_t *n=w->priv; if(n->len>=CAP-2) return; memmove(n->buf+n->cur+1,n->buf+n->cur,n->len-n->cur); n->buf[n->cur++]=c; n->len++; n->modified=1; }
static void np_draw(window_t *w){
    np_t *n=w->priv; int cols=cols_of(w),rows=rows_of(w); int x0=w->cx+8,y0=w->cy+36;
    gfx_rect(w->cx,w->cy,w->cw,34,RGB(0xE9,0xEC,0xF1)); gfx_hline(w->cx,w->cy+34,w->cw,theme.border);
    ui_button(w->cx+6,w->cy+5,54,24,"New",0); ui_button(w->cx+66,w->cy+5,54,24,"Save",0);
    gfx_text(w->cx+130,w->cy+9,"File:",theme.dim); ui_input(w->cx+172,w->cy+5,w->cw-180,24,n->name,n->fname);
    gfx_rect(w->cx,w->cy+35,w->cw,w->ch-35,theme.panel);
    int l=0,c=0; for(int i=0;i<=n->len;i++){
        if(i==n->cur && l>=n->top && l<n->top+rows && !n->fname && (pk_ticks()/50)%2==0) gfx_rect(x0+c*8,y0+(l-n->top)*16,2,16,theme.text);
        if(i==n->len) break; char ch=n->buf[i];
        if(ch=='\n'){ l++; c=0; } else { if(l>=n->top&&l<n->top+rows) gfx_char(x0+c*8,y0+(l-n->top)*16,(u8)ch>=32&&(u8)ch<127?(u8)ch:'?',theme.text); c++; if(c>=cols){ l++; c=0; } }
        if(l>=n->top+rows && i>n->cur) break; }
    int sy=w->cy+w->ch-24; gfx_rect(w->cx,sy,w->cw,24,RGB(0xE9,0xEC,0xF1)); gfx_hline(w->cx,sy,w->cw,theme.border);
    int ln,cl; pos_of(n,cols,n->cur,&ln,&cl); char s[96]; snprintf(s,sizeof s,"Ln %d, Col %d   %d chars   %s",ln+1,cl+1,n->len,n->modified?"* modified":"saved");
    gfx_text(w->cx+8,sy+4,s,theme.dim);
    if(n->msg[0]&&pk_ticks()-n->msg_t<300) gfx_text(w->cx+w->cw-8-gfx_text_w(n->msg),sy+4,n->msg,theme.accent_dk); }
static void np_key(window_t *w,struct event *e){
    np_t *n=w->priv; int k=e->key,cols=cols_of(w);
    if(e->mods&MOD_CTRL){ if(k=='s'){ do_save(w); } else if(k=='n'){ n->len=0;n->cur=0;n->top=0;n->name[0]=0;n->modified=0; strcpy(w->title,"Notepad - untitled"); } wm_invalidate_client(w); return; }
    if(n->fname){ int l=strlen(n->name);
        if(k=='\n'){ n->fname=0; do_save(w); } else if(k==8){ if(l) n->name[l-1]=0; } else if(k==27||k=='\t') n->fname=0;
        else if(k>32&&k<127&&l<30&&k!='/'&&k!='\\'){ n->name[l]=k; n->name[l+1]=0; }
        wm_invalidate_client(w); return; }
    if(k>=32&&k<127) ins(w,k); else if(k=='\n') ins(w,'\n'); else if(k=='\t'){ for(int i=0;i<4;i++) ins(w,' '); }
    else if(k==8){ if(n->cur>0){ memmove(n->buf+n->cur-1,n->buf+n->cur,n->len-n->cur); n->cur--; n->len--; n->modified=1; } }
    else if(k==KEY_DEL){ if(n->cur<n->len){ memmove(n->buf+n->cur,n->buf+n->cur+1,n->len-n->cur-1); n->len--; n->modified=1; } }
    else if(k==KEY_LEFT){ if(n->cur>0) n->cur--; } else if(k==KEY_RIGHT){ if(n->cur<n->len) n->cur++; }
    else if(k==KEY_UP||k==KEY_DOWN||k==KEY_PGUP||k==KEY_PGDN){ int l,c; pos_of(n,cols,n->cur,&l,&c); int d=(k==KEY_UP)?-1:(k==KEY_DOWN)?1:(k==KEY_PGUP)?-rows_of(w):rows_of(w);
        l+=d; if(l<0){ l=0; } n->cur=index_at(n,cols,l,c); }
    else if(k==KEY_HOME){ int l,c; pos_of(n,cols,n->cur,&l,&c); n->cur=index_at(n,cols,l,0); }
    else if(k==KEY_END){ int l,c; pos_of(n,cols,n->cur,&l,&c); n->cur=index_at(n,cols,l,9999); }
    else if(k==27){ return; } else return;
    n->buf[n->len]=0; fix_scroll(w); wm_invalidate_client(w); }
static void np_mouse(window_t *w,int x,int y,int b,int pressed,int released){
    np_t *n=w->priv; (void)b; (void)released; if(!pressed) return;
    if(ui_in(x,y,6,5,54,24)){ struct event e={EV_KEY,MOD_CTRL,'n'}; np_key(w,&e); return; }
    if(ui_in(x,y,66,5,54,24)){ do_save(w); wm_invalidate_client(w); return; }
    if(ui_in(x,y,172,5,w->cw-180,24)){ n->fname=1; wm_invalidate_client(w); return; }
    if(y>35&&y<w->ch-24){ n->fname=0; int cols=cols_of(w); int l=n->top+(y-36)/16, c=(x-8)/8; if(c<0)c=0; n->cur=index_at(n,cols,l,c); wm_invalidate_client(w); } }
static void np_tick(window_t *w){ wm_invalidate(w->cx+8,w->cy+36,w->cw-16,w->ch-60); np_t *n=w->priv; if(n->msg[0]) wm_invalidate(w->cx,w->cy+w->ch-24,w->cw,24); }
static void np_close(window_t *w){ np_t *n=w->priv; kfree(n->buf); kfree(n); }
window_t *bkap_main(const struct bk_api *a){
    api=a; const char *file=api->arg[0]?api->arg:0; static int cnt; window_t *w=wm_create("Notepad - untitled",120+(cnt%5)*30,70+(cnt%5)*30,640,460,0); cnt++; if(!w) return 0;
    np_t *n=kmalloc(sizeof *n); memset(n,0,sizeof *n); n->buf=kmalloc(CAP); memset(n->buf,0,CAP); w->priv=n; w->icon_col=RGB(0x2F,0x9E,0x6B);
    w->draw=np_draw; w->key=np_key; w->mouse=np_mouse; w->tick=np_tick; w->close=np_close;
    if(file){ fs_file_t *f=fs_find(file); strncpy(n->name,file,31); if(f){ n->len=f->size<CAP-2?f->size:CAP-2; memcpy(n->buf,f->data,n->len); } snprintf(w->title,48,"Notepad - %s",file); }
    return w; }
