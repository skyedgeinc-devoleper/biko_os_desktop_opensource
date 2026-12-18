/* BKAP ABI v2 — таблица функций ядра PK / libgui, передаваемая приложению .bkap */
#ifndef BKAP_API_H
#define BKAP_API_H
#include "libgui.h"
#define BKAP_VERSION 2
struct bk_api {
    u32 version;
    /* окна */
    window_t *(*wm_create)(const char *title,int x,int y,int w,int h,int flags);
    void (*wm_destroy)(window_t *w); void (*wm_focus)(window_t *w); void (*wm_minimize)(window_t *w);
    void (*wm_invalidate_client)(window_t *w); void (*wm_invalidate)(int x,int y,int w,int h);
    int (*wm_count)(void); window_t *(*wm_at)(int i); void (*wm_clip_client)(window_t *w);
    /* графика */
    void (*gfx_rect)(int,int,int,int,u32); void (*gfx_frame)(int,int,int,int,u32);
    void (*gfx_hline)(int,int,int,u32); void (*gfx_vline)(int,int,int,u32);
    int  (*gfx_text)(int,int,const char*,u32); int (*gfx_text_w)(const char*); int (*gfx_text_scaled)(int,int,const char*,u32,int);
    void (*gfx_gradient_v)(int,int,int,int,u32,u32); void (*gfx_blend_rect)(int,int,int,int,u32,int);
    void (*gfx_pixel)(int,int,u32); u32 (*gfx_mix)(u32,u32,int); void (*gfx_blit)(const u32*,int,int,int,int,int,int,int);
    int (*gfx_char)(int,int,u32,u32); int (*gfx_w)(void); int (*gfx_h)(void); void (*gfx_set_clip)(int,int,int,int); void (*gfx_reset_clip)(void);
    /* виджеты */
    void (*ui_button)(int,int,int,int,const char*,int); void (*ui_input)(int,int,int,int,const char*,int);
    void (*ui_progress)(int,int,int,int,int); void (*ui_panel)(int,int,int,int,u32); int (*ui_in)(int,int,int,int,int,int);
    void (*ui_text_center)(int,int,int,int,const char*,u32);
    /* память, время */
    void *(*kmalloc)(size_t); void (*kfree)(void*); u32 (*pk_ticks)(void);
    u32 (*mm_total_kb)(void); u32 (*mm_heap_total)(void); u32 (*mm_heap_used)(void);
    void (*rtc_read)(struct rtc_time*);
    /* файловая система BKFS */
    fs_file_t *fs_files; fs_file_t *(*fs_find)(const char*); int (*fs_write)(const char*,const void*,u32); fs_file_t *(*fs_create)(const char*);
    int (*fs_remove)(const char*); int (*fs_save)(void); int (*fs_save_dev)(int); int (*fs_count)(void); u32 (*fs_bytes)(void); int (*fs_persist_dev)(void);
    /* диски */
    struct ata_dev *ata_devs; int (*ata_read)(int,u32,u32,void*); int (*ata_write)(int,u32,u32,const void*);
    /* система */
    struct bootinfo *bootinfo; void (*cpu_vendor)(char*); void (*cpu_brand)(char*); void (*pk_reboot)(void); void (*pk_shutdown)(void); void (*panic)(const char*,...);
    /* настройки оболочки */
    int (*sys_cfg_get)(int); void (*sys_cfg_set)(int,int); void (*sys_host_get)(char*); void (*sys_host_set)(const char*);
    int (*sys_wall_count)(void); const char *(*sys_wall_name)(int); void (*sys_wall_preview)(int,int,int,int,int);
    int (*sys_accent_count)(void); u32 (*sys_accent_color)(int); const char *(*sys_accent_name)(int);
    /* запуск приложений */
    window_t *(*bkap_run)(const char *file); window_t *(*bkap_run_arg)(const char *file,const char *arg); int (*bkap_info)(const fs_file_t*,char*,u32*,char*);
    const char *arg; const theme_t *theme;
};
/* формат файла .bkap: [заголовок 64 Б][образ image_size Б][таблица перемещений nreloc*u32] */
struct bkap_hdr { char magic[4]; u32 version,entry,image_size,bss_size,nreloc,color; char glyph,pad[3]; char name[32]; } __attribute__((packed));
#endif
