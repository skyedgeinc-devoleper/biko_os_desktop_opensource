/* libgfx — 2D-графика для Biko OS: LFB 32bpp, двойная буферизация, clip, шрифт 8x16 */
#ifndef LIBGFX_H
#define LIBGFX_H
#include "libbk.h"
#define RGB(r,g,b) ((u32)(((r)<<16)|((g)<<8)|(b)))
typedef struct { int x,y,w,h; } rect_t;
extern const uint32_t font_cp[]; extern const uint8_t font_bits[][16]; extern const int font_count;
void gfx_init(u32 lfb,int w,int h,int pitch);
int  gfx_w(void); int gfx_h(void);
void gfx_set_clip(int x,int y,int w,int h);   /* ограничение рисования */
void gfx_reset_clip(void);
void gfx_dirty(int x,int y,int w,int h);      /* пометить область для present */
void gfx_present(void);                       /* back -> LFB (только dirty) */
void gfx_present_all(void);
void gfx_pixel(int x,int y,u32 c);
void gfx_rect(int x,int y,int w,int h,u32 c);       /* заливка */
void gfx_frame(int x,int y,int w,int h,u32 c);      /* рамка 1px */
void gfx_hline(int x,int y,int w,u32 c);
void gfx_vline(int x,int y,int h,u32 c);
void gfx_gradient_v(int x,int y,int w,int h,u32 c1,u32 c2);
void gfx_blend_rect(int x,int y,int w,int h,u32 c,int alpha); /* alpha 0..255 */
u32  gfx_mix(u32 a,u32 b,int t);                    /* t 0..255 */
int  gfx_char(int x,int y,u32 cp,u32 fg);           /* возвращает ширину */
int  gfx_text(int x,int y,const char *utf8,u32 fg); /* возвращает ширину */
int  gfx_text_w(const char *utf8);
void gfx_cursor_draw(int x,int y);                  /* прямо в LFB */
void gfx_cursor_erase(int x,int y);                 /* восстановить из back */
void gfx_copy_back_to_screen(int x,int y,int w,int h);
u32 *gfx_backbuf(void);
int  gfx_text_scaled(int x,int y,const char *utf8,u32 fg,int k);
void gfx_blit(const u32 *src,int spitch,int sx,int sy,int dx,int dy,int w,int h);
#endif
