#include "libgui.h"
theme_t theme;
void ui_set_accent(u32 c){ theme.accent=c; theme.accent_dk=gfx_mix(c,0,70); theme.hot=gfx_mix(c,0xFFFFFF,150); }
void ui_theme_init(void){
    theme.bg=RGB(0xF0,0xF0,0xF0); theme.panel=RGB(0xFF,0xFF,0xFF); theme.text=RGB(0x1A,0x1A,0x1A);
    theme.dim=RGB(0x6D,0x6D,0x6D); theme.border=RGB(0xAD,0xB2,0xB5); ui_set_accent(RGB(0x4B,0x8B,0xD9)); }
int ui_in(int px,int py,int x,int y,int w,int h){ return px>=x&&py>=y&&px<x+w&&py<y+h; }
void ui_panel(int x,int y,int w,int h,u32 fill){ gfx_rect(x+1,y,w-2,h,fill); gfx_rect(x,y+1,w,h-2,fill); }
void ui_text_center(int x,int y,int w,int h,const char *s,u32 c){ gfx_text(x+(w-gfx_text_w(s))/2,y+(h-16)/2,s,c); }
/* кнопка Windows 7: 0 обычная, 1 недоступна, 2 по умолчанию (синяя подсветка) */
void ui_button(int x,int y,int w,int h,const char *label,int state){
    u32 bd,t1,t2,b1,b2,fg=RGB(0,0,0);
    if(state==1){ bd=RGB(0xAD,0xB2,0xB5); t1=t2=b1=b2=RGB(0xF4,0xF4,0xF4); fg=RGB(0x83,0x83,0x83); }
    else if(state==2){ bd=RGB(0x3C,0x7F,0xB1); t1=RGB(0xEA,0xF6,0xFD); t2=RGB(0xD9,0xF0,0xFC); b1=RGB(0xBE,0xE6,0xFD); b2=RGB(0xA7,0xD9,0xF5); }
    else { bd=RGB(0x70,0x70,0x70); t1=RGB(0xF2,0xF2,0xF2); t2=RGB(0xEB,0xEB,0xEB); b1=RGB(0xDD,0xDD,0xDD); b2=RGB(0xCF,0xCF,0xCF); }
    ui_panel(x,y,w,h,bd); int hh=(h-2)/2;
    gfx_gradient_v(x+1,y+1,w-2,hh,t1,t2); gfx_gradient_v(x+1,y+1+hh,w-2,h-2-hh,b1,b2);
    gfx_hline(x+2,y+1,w-4,RGB(0xFF,0xFF,0xFF));
    ui_text_center(x,y,w,h,label,fg); }
void ui_input(int x,int y,int w,int h,const char *text,int focus){
    ui_panel(x,y,w,h,focus?RGB(0x33,0x99,0xFF):RGB(0x7A,0x7A,0x7A)); ui_panel(x+1,y+1,w-2,h-2,theme.panel);
    int tw=gfx_text_w(text), max=w-12; const char *t=text; while(tw>max){ t++; tw-=8; }
    gfx_text(x+6,y+(h-16)/2,t,theme.text);
    if(focus && (pk_ticks()/50)%2==0) gfx_rect(x+6+tw,y+3,1,h-6,theme.text); }
void ui_progress(int x,int y,int w,int h,int pct){
    ui_panel(x,y,w,h,RGB(0x8E,0x8F,0x8F)); ui_panel(x+1,y+1,w-2,h-2,RGB(0xE6,0xE6,0xE6));
    int f=(w-4)*pct/100; if(f>0){ gfx_gradient_v(x+2,y+2,f,(h-4)/2,RGB(0x4C,0xE0,0x6A),RGB(0x1F,0xC3,0x3E)); gfx_gradient_v(x+2,y+2+(h-4)/2,f,h-4-(h-4)/2,RGB(0x06,0xB0,0x25),RGB(0x0A,0x9E,0x2A)); } }
