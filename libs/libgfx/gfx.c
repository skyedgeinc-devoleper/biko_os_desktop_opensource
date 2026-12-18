#include "libgfx.h"
static u32 *lfb, *back; static int W,H,PITCH4;
static int cx0,cy0,cx1,cy1;              /* clip [x0,x1) */
static int dx0,dy0,dx1,dy1,dirty;
extern void *kmalloc(size_t n);
void gfx_init(u32 addr,int w,int h,int pitch){
    lfb=(u32*)addr; W=w; H=h; PITCH4=pitch/4;
    back=kmalloc((size_t)w*h*4); memset(back,0,(size_t)w*h*4);
    gfx_reset_clip(); dirty=0; }
int gfx_w(void){return W;} int gfx_h(void){return H;} u32 *gfx_backbuf(void){return back;}
void gfx_set_clip(int x,int y,int w,int h){
    cx0=x<0?0:x; cy0=y<0?0:y; cx1=x+w>W?W:x+w; cy1=y+h>H?H:y+h; }
void gfx_reset_clip(void){ cx0=0;cy0=0;cx1=W;cy1=H; }
void gfx_dirty(int x,int y,int w,int h){
    int x1=x+w,y1=y+h; if(x<0)x=0; if(y<0)y=0; if(x1>W)x1=W; if(y1>H)y1=H; if(x1<=x||y1<=y) return;
    if(!dirty){dx0=x;dy0=y;dx1=x1;dy1=y1;dirty=1;return;}
    if(x<dx0)dx0=x; if(y<dy0)dy0=y; if(x1>dx1)dx1=x1; if(y1>dy1)dy1=y1; }
void gfx_copy_back_to_screen(int x,int y,int w,int h){
    int x1=x+w,y1=y+h; if(x<0)x=0; if(y<0)y=0; if(x1>W)x1=W; if(y1>H)y1=H;
    for(int j=y;j<y1;j++) memcpy(lfb+j*PITCH4+x, back+j*W+x, (size_t)(x1-x)*4); }
void gfx_present(void){ if(!dirty) return; gfx_copy_back_to_screen(dx0,dy0,dx1-dx0,dy1-dy0); dirty=0; }
void gfx_present_all(void){ gfx_copy_back_to_screen(0,0,W,H); dirty=0; }
void gfx_pixel(int x,int y,u32 c){ if(x>=cx0&&x<cx1&&y>=cy0&&y<cy1) back[y*W+x]=c; }
void gfx_rect(int x,int y,int w,int h,u32 c){
    int x1=x+w,y1=y+h; if(x<cx0)x=cx0; if(y<cy0)y=cy0; if(x1>cx1)x1=cx1; if(y1>cy1)y1=cy1;
    if(x1<=x) return;
    for(int j=y;j<y1;j++){ u32 *p=back+j*W+x; int n=x1-x; __asm__ volatile("rep stosl":"+D"(p),"+c"(n):"a"(c):"memory"); } }
void gfx_hline(int x,int y,int w,u32 c){ gfx_rect(x,y,w,1,c); }
void gfx_vline(int x,int y,int h,u32 c){ gfx_rect(x,y,1,h,c); }
void gfx_frame(int x,int y,int w,int h,u32 c){ gfx_hline(x,y,w,c); gfx_hline(x,y+h-1,w,c); gfx_vline(x,y,h,c); gfx_vline(x+w-1,y,h,c); }
u32 gfx_mix(u32 a,u32 b,int t){
    int ar=(a>>16)&255,ag=(a>>8)&255,ab=a&255,br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;
    return RGB((ar*(255-t)+br*t)/255,(ag*(255-t)+bg*t)/255,(ab*(255-t)+bb*t)/255); }
void gfx_gradient_v(int x,int y,int w,int h,u32 c1,u32 c2){
    for(int j=0;j<h;j++) gfx_rect(x,y+j,w,1,gfx_mix(c1,c2,h>1?j*255/(h-1):0)); }
void gfx_blend_rect(int x,int y,int w,int h,u32 c,int a){
    int x1=x+w,y1=y+h; if(x<cx0)x=cx0; if(y<cy0)y=cy0; if(x1>cx1)x1=cx1; if(y1>cy1)y1=cy1;
    for(int j=y;j<y1;j++) for(int i=x;i<x1;i++) back[j*W+i]=gfx_mix(back[j*W+i],c,a); }
static int glyph_index(u32 cp){
    int lo=0,hi=font_count-1;
    while(lo<=hi){ int m=(lo+hi)/2; if(font_cp[m]==cp) return m; if(font_cp[m]<cp) lo=m+1; else hi=m-1; }
    return -1; }
int gfx_char(int x,int y,u32 cp,u32 fg){
    int g=glyph_index(cp); if(g<0) g=glyph_index('?');
    if(y+16<=cy0||y>=cy1||x+8<=cx0||x>=cx1) return 8;
    for(int j=0;j<16;j++){ u8 b=font_bits[g][j]; if(!b) continue; int yy=y+j; if(yy<cy0||yy>=cy1) continue;
        for(int i=0;i<8;i++) if(b&(0x80>>i)){ int xx=x+i; if(xx>=cx0&&xx<cx1) back[yy*W+xx]=fg; } }
    return 8; }
static u32 utf8_next(const char **s){
    const u8 *p=(const u8*)*s; u32 c=*p++;
    if(c<0x80){} else if((c&0xE0)==0xC0){ c=((c&0x1F)<<6)|(*p++&0x3F); }
    else if((c&0xF0)==0xE0){ c=((c&0x0F)<<12)|((p[0]&0x3F)<<6)|(p[1]&0x3F); p+=2; }
    else { c='?'; while((*p&0xC0)==0x80) p++; }
    *s=(const char*)p; return c; }
int gfx_text(int x,int y,const char *s,u32 fg){ int x0=x; while(*s){ u32 c=utf8_next(&s); x+=gfx_char(x,y,c,fg);} return x-x0; }
int gfx_text_w(const char *s){ int n=0; while(*s){ utf8_next(&s); n++; } return n*8; }
/* ---- курсор мыши: рисуется прямо в LFB поверх сцены ---- */
static const char *cur[17]={
"X           ","XX          ","XOX         ","XOOX        ","XOOOX       ","XOOOOX      ",
"XOOOOOX     ","XOOOOOOX    ","XOOOOOOOX   ","XOOOOOOOOX  ","XOOOOOOXXXX ","XOOXOOX     ",
"XOX XOOX    ","XX  XOOX    ","X    XOOX   ","     XOOX   ","      XX    "};
void gfx_cursor_draw(int x,int y){
    for(int j=0;j<17;j++) for(int i=0;i<12;i++){ char c=cur[j][i]; int xx=x+i,yy=y+j;
        if(c==' '||xx<0||yy<0||xx>=W||yy>=H) continue; lfb[yy*PITCH4+xx]=(c=='X')?0x000000:0xFFFFFF; } }
void gfx_cursor_erase(int x,int y){ gfx_copy_back_to_screen(x,y,12,17); }
int gfx_text_scaled(int x,int y,const char *s,u32 fg,int k){
    int x0=x; while(*s){ u32 c=utf8_next(&s); int g=glyph_index(c); if(g<0) g=glyph_index('?');
        for(int j=0;j<16;j++){ u8 b=font_bits[g][j]; for(int i=0;i<8;i++) if(b&(0x80>>i)) gfx_rect(x+i*k,y+j*k,k,k,fg); }
        x+=8*k; } return x-x0; }
void gfx_blit(const u32 *src,int spitch,int sx,int sy,int dx,int dy,int w,int h){
    int x0=dx,y0=dy,x1=dx+w,y1=dy+h; if(x0<cx0)x0=cx0; if(y0<cy0)y0=cy0; if(x1>cx1)x1=cx1; if(y1>cy1)y1=cy1;
    if(x1<=x0) return;
    for(int j=y0;j<y1;j++) memcpy(back+j*W+x0, src+(sy+j-dy)*spitch+(sx+x0-dx), (size_t)(x1-x0)*4); }
