/* SDK приложений Biko OS (.bkap). Подключите этот заголовок и определите bkap_main(). */
#ifndef BKAP_H
#define BKAP_H
#include "bkap_api.h"
static const struct bk_api *api;
#define wm_create api->wm_create
#define wm_destroy api->wm_destroy
#define wm_focus api->wm_focus
#define wm_minimize api->wm_minimize
#define wm_invalidate_client api->wm_invalidate_client
#define wm_invalidate api->wm_invalidate
#define wm_count api->wm_count
#define wm_at api->wm_at
#define wm_clip_client api->wm_clip_client
#define gfx_rect api->gfx_rect
#define gfx_frame api->gfx_frame
#define gfx_hline api->gfx_hline
#define gfx_vline api->gfx_vline
#define gfx_text api->gfx_text
#define gfx_text_w api->gfx_text_w
#define gfx_text_scaled api->gfx_text_scaled
#define gfx_gradient_v api->gfx_gradient_v
#define gfx_blend_rect api->gfx_blend_rect
#define gfx_pixel api->gfx_pixel
#define gfx_mix api->gfx_mix
#define gfx_blit api->gfx_blit
#define gfx_set_clip api->gfx_set_clip
#define gfx_reset_clip api->gfx_reset_clip
#define gfx_char api->gfx_char
#define gfx_w api->gfx_w
#define gfx_h api->gfx_h
#define ui_button api->ui_button
#define ui_input api->ui_input
#define ui_progress api->ui_progress
#define ui_panel api->ui_panel
#define ui_in api->ui_in
#define ui_text_center api->ui_text_center
#define kmalloc api->kmalloc
#define kfree api->kfree
#define pk_ticks api->pk_ticks
#define mm_total_kb api->mm_total_kb
#define mm_heap_total api->mm_heap_total
#define mm_heap_used api->mm_heap_used
#define rtc_read api->rtc_read
#define fs_find api->fs_find
#define fs_write api->fs_write
#define fs_create api->fs_create
#define fs_remove api->fs_remove
#define fs_save api->fs_save
#define fs_save_dev api->fs_save_dev
#define fs_count api->fs_count
#define fs_bytes api->fs_bytes
#define fs_persist_dev api->fs_persist_dev
#define ata_read api->ata_read
#define ata_write api->ata_write
#define cpu_vendor api->cpu_vendor
#define cpu_brand api->cpu_brand
#define pk_reboot api->pk_reboot
#define pk_shutdown api->pk_shutdown
#define panic api->panic
#define sys_cfg_get api->sys_cfg_get
#define sys_cfg_set api->sys_cfg_set
#define sys_host_get api->sys_host_get
#define sys_host_set api->sys_host_set
#define sys_wall_count api->sys_wall_count
#define sys_wall_name api->sys_wall_name
#define sys_wall_preview api->sys_wall_preview
#define sys_accent_count api->sys_accent_count
#define sys_accent_color api->sys_accent_color
#define sys_accent_name api->sys_accent_name
#define bkap_run api->bkap_run
#define bkap_run_arg api->bkap_run_arg
#define bkap_info api->bkap_info
#define fs_files api->fs_files
#define ata_devs api->ata_devs
#define bootinfo api->bootinfo
#define theme (*api->theme)
/* Точка входа: создайте окно и верните его. Аргумент запуска — api->arg (строка, может быть пустой). */
window_t *bkap_main(const struct bk_api *a);
#endif
