// BKAP: name=Install_Biko_OS color=0xD92D5A glyph=+
/* Установщик Biko OS Desktop 8: записывает загрузочный образ (из памяти) на ATA-диск */
#include "bkap.h"
#define FLAG_OFF 436
typedef struct { int page,dev,sel,pos,err; u32 total; u8 *img; char msg[80]; } inst_t;
static void sel_first(inst_t *s){ s->sel=-1; for(int i=0;i<4;i++) if(ata_devs[i].present){ s->sel=i; break; } }
static void i_draw(window_t *w){
    inst_t *s=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,theme.panel); gfx_gradient_v(w->cx,w->cy,w->cw,60,theme.accent,theme.accent_dk);
    gfx_text_scaled(w->cx+18,w->cy+10,"Install",RGB(255,255,255),2); gfx_text(w->cx+130,w->cy+28,"Biko OS Desktop 8 / PK kernel",RGB(255,255,255));
    int x=w->cx+20,y=w->cy+80;
    if(s->page==0){
        gfx_text(x,y,"Choose the disk to install Biko OS on:",theme.text); y+=30; int any=0;
        for(int i=0;i<4;i++) if(ata_devs[i].present){ any=1; int sel=(i==s->sel); ui_panel(x,y,w->cw-40,44,sel?theme.accent:theme.border); ui_panel(x+1,y+1,w->cw-42,42,sel?theme.hot:theme.panel);
            char b[80]; snprintf(b,sizeof b,"ata%d  %s",i,ata_devs[i].model); gfx_text(x+12,y+6,b,theme.text); snprintf(b,sizeof b,"%u MB",ata_devs[i].sectors/2048); gfx_text(x+12,y+24,b,theme.dim); y+=52; }
        if(!any) gfx_text(x,y,"No ATA/IDE disks found. (SATA must be in IDE/legacy mode.)",RGB(0xC0,0x30,0x30));
        ui_button(w->cx+w->cw-130,w->cy+w->ch-44,110,30,"Next >",s->sel>=0?0:1);
    } else if(s->page==1){
        gfx_text(x,y,"WARNING",RGB(0xC0,0x30,0x30)); y+=28; char b[100]; snprintf(b,sizeof b,"All data on ata%d (%s) will be overwritten.",s->sel,ata_devs[s->sel].model); gfx_text(x,y,b,theme.text); y+=24;
        gfx_text(x,y,"The bootloader, kernel PK and system will be written to the disk.",theme.text); y+=24; snprintf(b,sizeof b,"Image size: %u KB",s->total*512/1024); gfx_text(x,y,b,theme.dim);
        ui_button(w->cx+20,w->cy+w->ch-44,100,30,"< Back",0); ui_button(w->cx+w->cw-190,w->cy+w->ch-44,170,30,"Erase and install",2);
    } else if(s->page==2){
        gfx_text(x,y,"Installing... do not turn off the computer.",theme.text); y+=34; ui_progress(x,y,w->cw-40,24,s->pos*100/(s->total+1)); y+=40;
        char b[60]; snprintf(b,sizeof b,"%u / %u sectors",s->pos,s->total); gfx_text(x,y,b,theme.dim);
    } else if(s->page==3){
        gfx_text(x,y,"Installation complete and verified.",RGB(0x0E,0x7F,0x4E)); y+=30;
        gfx_text(x,y,"Remove the ISO/CD and restart. Biko OS will boot from the disk.",theme.text); y+=24; gfx_text(x,y,"Files you save will persist across reboots.",theme.dim);
        ui_button(w->cx+w->cw-130,w->cy+w->ch-44,110,30,"Restart",2);
    } else { gfx_text(x,y,"Installation failed",RGB(0xC0,0x30,0x30)); y+=30; gfx_text(x,y,s->msg,theme.text); ui_button(w->cx+20,w->cy+w->ch-44,100,30,"< Back",0); } }
static void step(window_t *w){
    inst_t *s=w->priv; if(s->page!=2) return;
    if(s->pos<(int)s->total){ u32 n=s->total-s->pos; if(n>16) n=16;
        if(ata_write(s->sel,s->pos,n,s->img+s->pos*512)){ s->page=4; strcpy(s->msg,"Disk write error"); }
        else s->pos+=n;
    } else {
        u8 *chk=kmalloc(s->total*512); int bad=0; if(!chk||ata_read(s->sel,0,s->total,chk)) bad=1; else if(memcmp(chk,s->img,s->total*512)) bad=1; if(chk) kfree(chk);
        if(fs_save_dev(s->sel)){ s->page=4; strcpy(s->msg,"Could not write system files"); wm_invalidate_client(w); return; }   /* приложения, настройки и файлы -> BKFS на диске */
        if(bad){ s->page=4; strcpy(s->msg,"Verification failed"); } else s->page=3; }
    wm_invalidate_client(w); }
static void i_mouse(window_t *w,int x,int y,int b,int pressed,int rel){
    inst_t *s=w->priv; (void)b;(void)rel; if(!pressed) return;
    if(s->page==0){ int yy=110; for(int i=0;i<4;i++) if(ata_devs[i].present){ if(ui_in(x,y,20,yy-30+30,w->cw-40,44)) s->sel=i; yy+=52; }
        if(s->sel>=0&&ui_in(x,y,w->cw-130,w->ch-44,110,30)) s->page=1; }
    else if(s->page==1){ if(ui_in(x,y,20,w->ch-44,100,30)) s->page=0;
        else if(ui_in(x,y,w->cw-190,w->ch-44,170,30)){
            s->img=kmalloc(s->total*512); memcpy(s->img,(void*)bootinfo->image_addr,s->total*512); s->img[FLAG_OFF]=1; s->pos=0; s->page=2; w->flags|=WF_FAST; } }
    else if(s->page==3){ if(ui_in(x,y,w->cw-130,w->ch-44,110,30)) pk_reboot(); }
    else if(s->page==4){ if(ui_in(x,y,20,w->ch-44,100,30)){ s->page=0; w->flags&=~WF_FAST; } }
    wm_invalidate_client(w); }
static void i_tick(window_t *w){ step(w); }
static void i_close(window_t *w){ inst_t *s=w->priv; if(s->img) kfree(s->img); kfree(s); }
window_t *bkap_main(const struct bk_api *a){ api=a; window_t *w=wm_create("Install Biko OS",250,120,580,350,WF_FIXED); if(!w) return 0;
    inst_t *s=kmalloc(sizeof *s); memset(s,0,sizeof *s); s->total=bootinfo->total_sectors; sel_first(s); w->priv=s; w->icon_col=RGB(0xD9,0x2D,0x5A); w->draw=i_draw; w->mouse=i_mouse; w->tick=i_tick; w->close=i_close; return w; }
