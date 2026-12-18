/* Встроенные ресурсы: анимация загрузки Biko OS и обои по умолчанию */
#include "pk.h"
#include "assets.h"
static const u8 lutq[16]={0,1,4,9,16,25,36,49,65,82,101,122,144,169,196,225};   /* (q/15)^2 */
static u8 lv(int q){ return (u8)((q*q*255+112)/225); }
static void draw_logo(const u8 *q,int scale,int ox,int oy,int w,int h){
    u32 *bb=gfx_backbuf(); int W=gfx_w(); for(int y=0;y<h;y++){ u32 *row=bb+(oy+y)*W+ox; for(int x=0;x<w;x++){ int v=(lv(q[y*w+x])*scale)>>8; if(v>255) v=255; row[x]=v*0x010101u; } }
    gfx_dirty(ox,oy,w,h); gfx_present(); }
static int skip_requested(void){ struct event e; while(event_pop(&e)) if(e.type==EV_KEY) return 1; return 0; }
static int wait_until(u32 t){ while((i32)(t-pk_ticks())>0){ if(skip_requested()) return 1; __asm__ volatile("hlt"); } return 0; }
void bootanim_play(void){
    const struct bootanim_info *a=&bootanim; int w=a->w,h=a->h,W=gfx_w(),H=gfx_h(); if(w>W||h>H) return;
    u32 fsz=(u32)w*h; u8 *buf=kmalloc(fsz*a->n0), *cur=kmalloc(fsz), *ref=kmalloc(fsz); if(!buf||!cur||!ref) return;
    int ok=inflate_raw(anim0_z,anim0_z_len,buf,fsz*a->n0)==(int)(fsz*a->n0) && inflate_raw(anim1_ref_z,anim1_ref_z_len,ref,fsz)==(int)fsz;
    gfx_reset_clip(); gfx_rect(0,0,W,H,0); gfx_present_all(); if(!ok){ klog("bootanim: inflate failed"); return; }
    int ox=(W-w)/2,oy=(H-h)/2,skip=0; u32 t0=pk_ticks(); u32 per=100/a->fps;                    /* тиков на кадр (66,7 мс -> 6 + коррекция) */
    memset(cur,0,fsz);
    for(int k=0;k<a->n0&&!skip;k++){ const u8 *d=buf+(u32)k*fsz; for(u32 i=0;i<fsz;i++) cur[i]=(cur[i]+d[i])&15;
        draw_logo(cur,256,ox,oy,w,h); skip=wait_until(t0+(u32)(k+1)*100/a->fps); (void)per; }
    t0=pk_ticks();
    for(int k=0;k<a->n1&&!skip;k++){ draw_logo(ref,(anim1_scale[k]*256)/255,ox,oy,w,h); skip=wait_until(t0+(u32)(k+1)*100/a->fps); }
    for(int f=255;f>=0&&!skip;f-=32){ draw_logo(ref,f,ox,oy,w,h); wait_until(pk_ticks()+2); }   /* плавное затухание */
    gfx_rect(0,0,W,H,0); gfx_present_all(); kfree(buf); kfree(cur); kfree(ref); (void)lutq; }
/* обои: декодирование в RGB32 */
static u32 *wpx;
const u32 *asset_wall(int *w,int *h){
    if(!wpx){ u32 n=wall_w*wall_h*3; u8 *raw=kmalloc(n); if(!raw||inflate_raw(wall_z,wall_z_len,raw,n)!=(int)n) return 0; wpx=kmalloc(wall_w*wall_h*4);
        for(int y=0;y<wall_h;y++){ u8 r=0,g=0,b=0; for(int x=0;x<wall_w;x++){ u8 *p=raw+(y*wall_w+x)*3; r+=p[0]; g+=p[1]; b+=p[2]; wpx[y*wall_w+x]=(r<<16)|(g<<8)|b; } } kfree(raw); }
    *w=wall_w; *h=wall_h; return wpx; }
