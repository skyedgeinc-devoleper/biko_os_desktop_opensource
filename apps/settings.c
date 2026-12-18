// BKAP: name=Settings color=0x4B5563 glyph=S
#include "bkap.h"
typedef struct { int page,hf; char host[32]; } st_t;
static const char *pages[5]={"Personalization","Display","Date & Time","Mouse","System"};
#define CX 176
static void check(int x,int y,const char *l,int v){ ui_panel(x,y,18,18,RGB(0x7A,0x7A,0x7A)); ui_panel(x+1,y+1,16,16,RGB(255,255,255));
    if(v){ for(int i=0;i<4;i++) gfx_rect(x+4+i,y+8+i,2,2,theme.accent_dk); for(int i=0;i<7;i++) gfx_rect(x+7+i,y+11-i,2,2,theme.accent_dk); } gfx_text(x+28,y+1,l,theme.text); }
static void radio(int x,int y,const char *l,int v){ ui_panel(x,y,18,18,RGB(0x7A,0x7A,0x7A)); ui_panel(x+1,y+1,16,16,RGB(255,255,255)); if(v) ui_panel(x+5,y+5,8,8,theme.accent_dk); gfx_text(x+28,y+1,l,theme.text); }
static void head(int x,int y,const char *t){ gfx_text(x,y,t,theme.accent_dk); gfx_hline(x+gfx_text_w(t)+8,y+8,300,RGB(0xD0,0xD4,0xDA)); }
static void s_draw(window_t *w){
    st_t *s=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,RGB(0xFF,0xFF,0xFF));
    gfx_rect(w->cx,w->cy,CX-8,w->ch,RGB(0xEE,0xF2,0xF8)); gfx_vline(w->cx+CX-8,w->cy,w->ch,RGB(0xC9,0xD2,0xE0));
    for(int i=0;i<5;i++){ int y=w->cy+12+i*40; if(i==s->page){ gfx_gradient_v(w->cx+6,y,CX-20,34,RGB(0xE9,0xF4,0xFD),RGB(0xC2,0xE4,0xF9)); gfx_frame(w->cx+6,y,CX-20,34,RGB(0x7D,0xA2,0xCE)); }
        gfx_text(w->cx+16,y+9,pages[i],theme.text); }
    int x=w->cx+CX+8,y=w->cy+16; char b[96];
    if(s->page==0){
        head(x,y,"Wallpaper"); for(int i=0;i<sys_wall_count();i++){ int sx=x+i*70,sy=y+26; ui_panel(sx-2,sy-2,68,44,i==sys_cfg_get(CFG_WALL)?theme.accent_dk:RGB(0xC0,0xC6,0xCE)); sys_wall_preview(i,sx,sy,64,40); }
        gfx_text(x,y+72,sys_wall_name(sys_cfg_get(CFG_WALL)),theme.dim);
        head(x,y+100,"Accent colour"); for(int i=0;i<sys_accent_count();i++){ int sx=x+i*50,sy=y+126; ui_panel(sx-3,sy-3,46,46,i==sys_cfg_get(CFG_ACCENT)?RGB(0x20,0x20,0x20):RGB(0xC0,0xC6,0xCE)); ui_panel(sx,sy,40,40,sys_accent_color(i)); }
        head(x,y+184,"Window transparency"); ui_button(x,y+208,28,26,"-",0); for(int i=0;i<6;i++){ int on=i<=sys_cfg_get(CFG_GLASS); ui_panel(x+36+i*40,y+212,36,18,on?theme.accent:RGB(0xDD,0xE1,0xE6)); }
        ui_button(x+36+6*40+4,y+208,28,26,"+",0);
        check(x,y+256,"Window shadows",sys_cfg_get(CFG_SHADOWS)); check(x,y+286,"Show desktop icons",sys_cfg_get(CFG_ICONS)); }
    else if(s->page==1){
        head(x,y,"Display"); snprintf(b,sizeof b,"Resolution: %dx%d, 32-bit colour",gfx_w(),gfx_h()); gfx_text(x,y+30,b,theme.text);
        gfx_text(x,y+54,"To change the resolution press Shift twice at startup",theme.dim); gfx_text(x,y+72,"and choose Low resolution mode in the boot menu.",theme.dim);
        head(x,y+110,"Taskbar"); check(x,y+136,"Show seconds in the clock",sys_cfg_get(CFG_SECONDS)); }
    else if(s->page==2){
        head(x,y,"Date and time"); struct rtc_time r; rtc_read(&r); snprintf(b,sizeof b,"%02u:%02u:%02u   %02u.%02u.%04u",r.hour,r.min,r.sec,r.day,r.mon,r.year); gfx_text_scaled(x,y+26,b,theme.text,1);
        check(x,y+60,"24-hour clock",sys_cfg_get(CFG_H24));
        head(x,y+100,"Time zone"); int tz=sys_cfg_get(CFG_TZ)*30; int a=tz<0?-tz:tz; snprintf(b,sizeof b,"UTC%c%02d:%02d",tz<0?'-':'+',a/60,a%60);
        ui_button(x,y+124,28,26,"-",0); gfx_text(x+40,y+129,b,theme.text); ui_button(x+130,y+124,28,26,"+",0); gfx_text(x+170,y+129,"(30 minute steps)",theme.dim);
        head(x,y+172,"Date format"); radio(x,y+198,"DD.MM.YYYY",sys_cfg_get(CFG_DATEFMT)==0); radio(x,y+226,"MM/DD/YYYY",sys_cfg_get(CFG_DATEFMT)==1); radio(x,y+254,"YYYY-MM-DD",sys_cfg_get(CFG_DATEFMT)==2); }
    else if(s->page==3){
        head(x,y,"Pointer speed"); static const char *n[4]={"Slow","Normal","Fast","Very fast"}; for(int i=0;i<4;i++) ui_button(x+i*112,y+30,106,34,n[i],sys_cfg_get(CFG_MOUSE)==i+1?2:0);
        gfx_text(x,y+84,"The change applies immediately.",theme.dim); }
    else {
        head(x,y,"Computer name"); ui_input(x,y+26,260,26,s->host,s->hf); ui_button(x+270,y+26,80,26,"Apply",0);
        head(x,y+76,"About"); snprintf(b,sizeof b,"%s",OS_NAME); gfx_text(x,y+102,b,theme.text); snprintf(b,sizeof b,"Kernel PK %s, bootloader BKBoot",PK_VERSION); gfx_text(x,y+122,b,theme.dim);
        snprintf(b,sizeof b,"Memory: %u MB RAM, %u KB heap in use",mm_total_kb()/1024,mm_heap_used()/1024); gfx_text(x,y+142,b,theme.dim);
        snprintf(b,sizeof b,"Boot mode: %s",bootinfo->installed?"installed system":"live (ISO)"); gfx_text(x,y+162,b,theme.dim);
        snprintf(b,sizeof b,"Files in BKFS: %d (%u bytes)",fs_count(),fs_bytes()); gfx_text(x,y+182,b,theme.dim); } }
static void s_mouse(window_t *w,int mx,int my,int b,int pressed,int rel){
    st_t *s=w->priv; (void)b;(void)rel; if(!(pressed&1)) return; int x=CX+8,y=16;
    if(mx<CX-8){ for(int i=0;i<5;i++) if(ui_in(mx,my,6,12+i*40,CX-20,34)){ if(s->page==4&&s->hf){ sys_host_set(s->host); } s->page=i; s->hf=0; } wm_invalidate_client(w); return; }
    if(s->page==0){
        for(int i=0;i<sys_wall_count();i++) if(ui_in(mx,my,x+i*70,y+26,64,40)) sys_cfg_set(CFG_WALL,i);
        for(int i=0;i<sys_accent_count();i++) if(ui_in(mx,my,x+i*50,y+126,40,40)) sys_cfg_set(CFG_ACCENT,i);
        if(ui_in(mx,my,x,y+208,28,26)) sys_cfg_set(CFG_GLASS,sys_cfg_get(CFG_GLASS)-1);
        if(ui_in(mx,my,x+36+6*40+4,y+208,28,26)) sys_cfg_set(CFG_GLASS,sys_cfg_get(CFG_GLASS)+1);
        for(int i=0;i<6;i++) if(ui_in(mx,my,x+36+i*40,y+212,36,18)) sys_cfg_set(CFG_GLASS,i);
        if(ui_in(mx,my,x,y+256,200,18)) sys_cfg_set(CFG_SHADOWS,!sys_cfg_get(CFG_SHADOWS));
        if(ui_in(mx,my,x,y+286,200,18)) sys_cfg_set(CFG_ICONS,!sys_cfg_get(CFG_ICONS)); }
    else if(s->page==1){ if(ui_in(mx,my,x,y+136,260,18)) sys_cfg_set(CFG_SECONDS,!sys_cfg_get(CFG_SECONDS)); }
    else if(s->page==2){
        if(ui_in(mx,my,x,y+60,200,18)) sys_cfg_set(CFG_H24,!sys_cfg_get(CFG_H24));
        if(ui_in(mx,my,x,y+124,28,26)) sys_cfg_set(CFG_TZ,sys_cfg_get(CFG_TZ)-1);
        if(ui_in(mx,my,x+130,y+124,28,26)) sys_cfg_set(CFG_TZ,sys_cfg_get(CFG_TZ)+1);
        for(int i=0;i<3;i++) if(ui_in(mx,my,x,y+198+i*28,200,18)) sys_cfg_set(CFG_DATEFMT,i); }
    else if(s->page==3){ for(int i=0;i<4;i++) if(ui_in(mx,my,x+i*112,y+30,106,34)) sys_cfg_set(CFG_MOUSE,i+1); }
    else { s->hf=ui_in(mx,my,x,y+26,260,26); if(ui_in(mx,my,x+270,y+26,80,26)){ sys_host_set(s->host); s->hf=0; } }
    wm_invalidate_client(w); }
static void s_key(window_t *w,struct event *e){ st_t *s=w->priv; if(s->page!=4||!s->hf) return; int k=e->key,l=strlen(s->host);
    if(k=='\n'){ sys_host_set(s->host); s->hf=0; } else if(k==8){ if(l) s->host[l-1]=0; } else if(k>32&&k<127&&l<20&&k!='/'&&k!='\\'){ s->host[l]=k; s->host[l+1]=0; } else return; wm_invalidate_client(w); }
static void s_tick(window_t *w){ st_t *s=w->priv; if(s->page==2||(s->page==4&&s->hf)) wm_invalidate_client(w); }
static void s_close(window_t *w){ st_t *s=w->priv; if(s->hf) sys_host_set(s->host); kfree(s); }
window_t *bkap_main(const struct bk_api *a){
    api=a; window_t *w=wm_create("Settings",150,60,700,468,WF_FIXED); if(!w) return 0; st_t *s=kmalloc(sizeof *s); memset(s,0,sizeof *s); sys_host_get(s->host);
    w->priv=s; w->icon_col=RGB(0x4B,0x55,0x63); w->draw=s_draw; w->mouse=s_mouse; w->key=s_key; w->tick=s_tick; w->close=s_close; return w; }
