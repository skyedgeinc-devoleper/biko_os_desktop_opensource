/* libgui — оконный менеджер и виджеты Biko OS Desktop 8 */
#ifndef LIBGUI_H
#define LIBGUI_H
#include "pk.h"
#define MAX_WIN 24
#define TITLE_H 30
#define BORDER_W 6
#define WF_MINIMIZED 1
#define WF_MAXIMIZED 2
#define WF_FIXED     4      /* нельзя развернуть */
#define WF_FAST      8      /* tick каждый кадр */
typedef struct window window_t;
struct window {
    int id; int x,y,w,h; char title[48]; int flags;
    int sx,sy,sw,sh;                 /* геометрия до разворачивания */
    int cx,cy,cw,ch;                 /* клиентская область (экранные координаты) */
    void *priv; u32 icon_col;
    void (*draw)(window_t*);
    void (*key)(window_t*,struct event*);
    void (*mouse)(window_t*,int x,int y,int buttons,int pressed,int released);  /* x,y — относительно клиента */
    void (*tick)(window_t*);
    void (*close)(window_t*);
};
typedef struct { u32 accent,accent_dk,bg,panel,text,dim,border,hot; } theme_t;
extern theme_t theme; extern int wm_glass_alpha,wm_shadows;
struct wm_hooks {
    void (*draw_bg)(void);                 /* обои + иконки */
    void (*draw_fg)(void);                 /* панель задач, меню */
    int  (*mouse_top)(int x,int y,int b,int ob);     /* панель/меню; 1 = событие поглощено */
    int  (*mouse_desk)(int x,int y,int b,int ob);    /* клик по пустому рабочему столу */
    int  (*key)(struct event *e);
    void (*tick)(void);                    /* раз в 100 мс */
};
/* оконный менеджер */
void wm_set_work_area(int w,int h);
window_t *wm_create(const char *title,int x,int y,int w,int h,int flags);
void wm_destroy(window_t *w);
void wm_focus(window_t *w); window_t *wm_focused(void);
void wm_minimize(window_t *w); void wm_toggle_max(window_t *w);
void wm_invalidate(int x,int y,int w,int h); void wm_invalidate_win(window_t *w); void wm_invalidate_client(window_t *w);
int  wm_count(void); window_t *wm_at(int i);
void wm_run(struct wm_hooks *h); void wm_clip_client(window_t *w);
/* виджеты */
void ui_theme_init(void); void ui_set_accent(u32 c);
int  ui_in(int px,int py,int x,int y,int w,int h);
void ui_button(int x,int y,int w,int h,const char *label,int state);
void ui_input(int x,int y,int w,int h,const char *text,int focus);
void ui_progress(int x,int y,int w,int h,int pct);
void ui_panel(int x,int y,int w,int h,u32 fill);
void ui_text_center(int x,int y,int w,int h,const char *s,u32 c);
#endif
