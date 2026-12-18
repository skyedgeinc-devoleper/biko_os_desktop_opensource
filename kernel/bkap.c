/* Загрузчик приложений .bkap: проверка, размещение в памяти, перемещения, вызов точки входа */
#include "pk.h"
#include "bkap_api.h"
static char api_arg[64];
static struct bk_api API;
static void api_init(void){
    if(API.version) return;
    API.wm_create=wm_create;
    API.wm_destroy=wm_destroy;
    API.wm_focus=wm_focus;
    API.wm_minimize=wm_minimize;
    API.wm_invalidate_client=wm_invalidate_client;
    API.wm_invalidate=wm_invalidate;
    API.wm_count=wm_count;
    API.wm_at=wm_at;
    API.wm_clip_client=wm_clip_client;
    API.gfx_rect=gfx_rect;
    API.gfx_frame=gfx_frame;
    API.gfx_hline=gfx_hline;
    API.gfx_vline=gfx_vline;
    API.gfx_text=gfx_text;
    API.gfx_text_w=gfx_text_w;
    API.gfx_text_scaled=gfx_text_scaled;
    API.gfx_gradient_v=gfx_gradient_v;
    API.gfx_blend_rect=gfx_blend_rect;
    API.gfx_pixel=gfx_pixel;
    API.gfx_mix=gfx_mix;
    API.gfx_blit=gfx_blit;
    API.gfx_set_clip=gfx_set_clip; API.gfx_reset_clip=gfx_reset_clip;
    API.gfx_char=gfx_char;
    API.gfx_w=gfx_w;
    API.gfx_h=gfx_h;
    API.ui_button=ui_button;
    API.ui_input=ui_input;
    API.ui_progress=ui_progress;
    API.ui_panel=ui_panel;
    API.ui_in=ui_in;
    API.ui_text_center=ui_text_center;
    API.kmalloc=kmalloc;
    API.kfree=kfree;
    API.pk_ticks=pk_ticks;
    API.mm_total_kb=mm_total_kb;
    API.mm_heap_total=mm_heap_total;
    API.mm_heap_used=mm_heap_used;
    API.rtc_read=rtc_read;
    API.fs_find=fs_find;
    API.fs_write=fs_write;
    API.fs_create=fs_create;
    API.fs_remove=fs_remove;
    API.fs_save=fs_save;
    API.fs_save_dev=fs_save_dev;
    API.fs_count=fs_count;
    API.fs_bytes=fs_bytes;
    API.fs_persist_dev=fs_persist_dev;
    API.ata_read=ata_read;
    API.ata_write=ata_write;
    API.cpu_vendor=cpu_vendor;
    API.cpu_brand=cpu_brand;
    API.pk_reboot=pk_reboot;
    API.pk_shutdown=pk_shutdown;
    API.panic=panic;
    API.sys_cfg_get=sys_cfg_get;
    API.sys_cfg_set=sys_cfg_set;
    API.sys_host_get=sys_host_get;
    API.sys_host_set=sys_host_set;
    API.sys_wall_count=sys_wall_count;
    API.sys_wall_name=sys_wall_name;
    API.sys_wall_preview=sys_wall_preview;
    API.sys_accent_count=sys_accent_count;
    API.sys_accent_color=sys_accent_color;
    API.sys_accent_name=sys_accent_name;
    API.bkap_run=bkap_run;
    API.bkap_run_arg=bkap_run_arg;
    API.bkap_info=bkap_info;
    API.version=BKAP_VERSION; API.fs_files=fs_files; API.ata_devs=ata_devs; API.bootinfo=bootinfo; API.arg=api_arg; API.theme=&theme; }
static const struct bkap_hdr *check(const fs_file_t *f){
    if(!f||f->size<sizeof(struct bkap_hdr)) return 0; const struct bkap_hdr *h=(const struct bkap_hdr*)f->data;
    if(memcmp(h->magic,"BKAP",4)||h->version!=BKAP_VERSION||h->entry>=h->image_size) return 0;
    if(f->size<sizeof *h+h->image_size+h->nreloc*4) return 0; if(h->image_size>4*1024*1024||h->bss_size>4*1024*1024) return 0; return h; }
int bkap_info(const fs_file_t *f,char *name,u32 *col,char *glyph){ const struct bkap_hdr *h=check(f); if(!h) return -1;
    strncpy(name,h->name,31); name[31]=0; *col=h->color; *glyph=h->glyph; return 0; }
window_t *bkap_run(const char *file){ return bkap_run_arg(file,""); }
window_t *bkap_run_arg(const char *file,const char *arg){ api_init(); strncpy(api_arg,arg?arg:"",63); api_arg[63]=0;
    fs_file_t *f=fs_find(file); const struct bkap_hdr *h=check(f); if(!h){ klog("bkap: %s: invalid",file); return 0; }
    u8 *base=kmalloc(h->image_size+h->bss_size+16); if(!base) return 0;
    memcpy(base,f->data+sizeof *h,h->image_size); memset(base+h->image_size,0,h->bss_size+16);
    const u8 *rel=f->data+sizeof *h+h->image_size;
    for(u32 i=0;i<h->nreloc;i++){ u32 off; memcpy(&off,rel+i*4,4); if(off+4>h->image_size) continue; u32 v; memcpy(&v,base+off,4); v+=(u32)base; memcpy(base+off,&v,4); }
    window_t *(*entry)(const struct bk_api*)=(window_t*(*)(const struct bk_api*))(base+h->entry);
    klog("bkap: run %s @%x",h->name,(u32)base); return entry(&API); }
