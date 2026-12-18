// BKAP: name=Files color=0xE0A11B glyph=F
/* Файловый менеджер */
#include "bkap.h"
static int bkap_name_ok(const char *f){ int l=strlen(f); return l>5&&!strcmp(f+l-5,".bkap"); }
typedef struct { int sel,top; u32 ct; int last; } fm_t;
static int idx_to_slot(int n){ int c=0; for(int i=0;i<FS_MAX;i++) if(fs_files[i].used){ if(c==n) return i; c++; } return -1; }
static int rows(window_t *w){ return (w->ch-34-30)/22; }
static void f_draw(window_t *w){
    fm_t *f=w->priv; gfx_rect(w->cx,w->cy,w->cw,34,RGB(0xE9,0xEC,0xF1)); gfx_hline(w->cx,w->cy+34,w->cw,theme.border);
    ui_button(w->cx+6,w->cy+5,70,24,"New",0); ui_button(w->cx+82,w->cy+5,70,24,"Open",0); ui_button(w->cx+158,w->cy+5,70,24,"Delete",0); ui_button(w->cx+234,w->cy+5,70,24,"Sync",0);
    gfx_rect(w->cx,w->cy+35,w->cw,w->ch-35,theme.panel);
    gfx_text(w->cx+14,w->cy+40,"Name",theme.dim); gfx_text(w->cx+w->cw-90,w->cy+40,"Size",theme.dim); gfx_hline(w->cx,w->cy+58,w->cw,theme.border);
    int n=fs_count(),r=rows(w)-1; for(int i=0;i<r&&f->top+i<n;i++){ int s=idx_to_slot(f->top+i); int y=w->cy+60+i*22;
        if(f->top+i==f->sel){ gfx_rect(w->cx+4,y,w->cw-8,22,theme.accent); }
        u32 c=f->top+i==f->sel?RGB(255,255,255):theme.text; gfx_rect(w->cx+12,y+5,10,12,f->top+i==f->sel?RGB(255,255,255):RGB(0xE0,0xA1,0x1B));
        gfx_text(w->cx+30,y+3,fs_files[s].name,c); char b[16]; snprintf(b,sizeof b,"%u B",fs_files[s].size); gfx_text(w->cx+w->cw-12-gfx_text_w(b),y+3,b,c); }
    int sy=w->cy+w->ch-24; gfx_rect(w->cx,sy,w->cw,24,RGB(0xE9,0xEC,0xF1)); gfx_hline(w->cx,sy,w->cw,theme.border);
    char s[100]; snprintf(s,sizeof s,"%d files, %u bytes  |  %s",n,fs_bytes(),fs_persist_dev()>=0?"storage: disk (persistent)":"storage: RAM (live session)"); gfx_text(w->cx+8,sy+4,s,theme.dim); }
static void open_sel(fm_t *f){ int s=idx_to_slot(f->sel); if(s>=0){ window_t *n=bkap_name_ok(fs_files[s].name)?bkap_run(fs_files[s].name):bkap_run_arg("notepad.bkap",fs_files[s].name); if(n) wm_focus(n); } }
static void f_mouse(window_t *w,int x,int y,int b,int pressed,int rel){
    fm_t *f=w->priv; (void)b;(void)rel; if(!pressed) return;
    if(y<34){
        if(ui_in(x,y,6,5,70,24)){ char nm[32]; for(int i=1;i<100;i++){ snprintf(nm,sizeof nm,"new%d.txt",i); if(!fs_find(nm)) break; } fs_create(nm); fs_save(); window_t *n=bkap_run_arg("notepad.bkap",nm); if(n) wm_focus(n); }
        else if(ui_in(x,y,82,5,70,24)) open_sel(f);
        else if(ui_in(x,y,158,5,70,24)){ int s=idx_to_slot(f->sel); if(s>=0){ char nm[32]; strcpy(nm,fs_files[s].name); fs_remove(nm); fs_save(); if(f->sel>=fs_count()) f->sel=fs_count()-1; } }
        else if(ui_in(x,y,234,5,70,24)) fs_save();
    } else if(y>=60&&y<w->ch-24){ int i=f->top+(y-60)/22; if(i<fs_count()){ u32 t=pk_ticks(); if(i==f->last&&t-f->ct<70){ f->sel=i; open_sel(f); } f->sel=i; f->last=i; f->ct=t; } }
    wm_invalidate_client(w); }
static void f_key(window_t *w,struct event *e){ fm_t *f=w->priv; int n=fs_count();
    if(e->key==KEY_DOWN&&f->sel<n-1) f->sel++; else if(e->key==KEY_UP&&f->sel>0) f->sel--; else if(e->key=='\n') open_sel(f); else if(e->key==KEY_DEL){ int s=idx_to_slot(f->sel); if(s>=0){ char nm[32]; strcpy(nm,fs_files[s].name); fs_remove(nm); fs_save(); } } else return;
    int r=rows(w)-1; if(f->sel<f->top) f->top=f->sel; if(f->sel>=f->top+r) f->top=f->sel-r+1; wm_invalidate_client(w); }
static void f_tick(window_t *w){ wm_invalidate_client(w); }
static void f_close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){ api=a; window_t *w=wm_create("Files",150,90,580,420,0); if(!w) return 0; fm_t *f=kmalloc(sizeof *f); memset(f,0,sizeof *f); f->last=-1; w->priv=f; w->icon_col=RGB(0xE0,0xA1,0x1B); w->draw=f_draw; w->mouse=f_mouse; w->key=f_key; w->close=f_close; w->tick=f_tick; return w; }
