// BKAP: name=System_Info color=0x0E8FA3 glyph=i
/* О системе */
#include "bkap.h"
static void i_draw(window_t *w){
    gfx_rect(w->cx,w->cy,w->cw,w->ch,theme.panel); gfx_gradient_v(w->cx,w->cy,w->cw,86,theme.accent,theme.accent_dk);
    gfx_text_scaled(w->cx+20,w->cy+14,"Biko OS",RGB(255,255,255),3); gfx_text(w->cx+24,w->cy+66,"Desktop 8",RGB(255,255,255));
    char cpu[64],ven[16],b[128]; cpu_brand(cpu); cpu_vendor(ven); u32 up=pk_ticks()/100; struct rtc_time r; rtc_read(&r);
    int y=w->cy+104,x=w->cx+20; struct { const char *k; char v[110]; } L[10]; int n=0;
    #define ROW(K,...) do{ L[n].k=K; snprintf(L[n].v,110,__VA_ARGS__); n++; }while(0)
    ROW("Operating system","%s",OS_NAME); ROW("Kernel","PK %s (monolithic, i386)",PK_VERSION); ROW("Bootloader","BKBoot 2-stage, BIOS/El Torito");
    ROW("Processor","%s",cpu); ROW("Vendor","%s",ven); ROW("Memory","%u MB (heap used %u KB)",mm_total_kb()/1024,mm_heap_used()/1024);
    ROW("Display","%ux%u, 32 bpp, linear framebuffer",gfx_w(),gfx_h());
    int d=-1; for(int i=0;i<4;i++) if(ata_devs[i].present){ d=i; break; }
    if(d>=0) ROW("Disk","%s (%u MB)",ata_devs[d].model,ata_devs[d].sectors/2048); else ROW("Disk","none detected");
    ROW("Boot mode","%s",bootinfo->installed?"installed system":"live (ISO)"); ROW("Uptime","%u min %u s    %02u.%02u.%04u",up/60,up%60,r.day,r.mon,r.year);
    for(int i=0;i<n;i++){ gfx_text(x,y+i*24,L[i].k,theme.dim); gfx_text(x+150,y+i*24,L[i].v,theme.text); } (void)b; }
static void i_tick(window_t *w){ wm_invalidate_client(w); }
window_t *bkap_main(const struct bk_api *a){ api=a; window_t *w=wm_create("System Info",230,110,580,410,WF_FIXED); if(!w) return 0; w->icon_col=RGB(0x0E,0x8F,0xA3); w->draw=i_draw; w->tick=i_tick; return w; }
