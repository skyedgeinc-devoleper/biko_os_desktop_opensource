/* Оболочка Biko OS: рабочий стол, панель задач, меню «Пуск», настройки. Приложения — отдельные файлы .bkap (не в ядре). */
#include "pk.h"
#include "libgui.h"
#include "assets.h"
#define TB 40
/* ---------------- конфигурация ---------------- */
static int cfg[CFG_N]={0,0,0,3,1,0,2,1,0,1};            /* CFG_*: обои, акцент, секунды, стекло(0..5), 24ч, пояс(×30 мин), мышь, значки, формат даты, тени */
static char host[32]="biko-pc";
static const char *cfg_key[CFG_N]={"wp","ac","sec","glass","h24","tz","mouse","icons","datefmt","shadows"};
static const int cfg_min[CFG_N]={0,0,0,0,0,-24,1,0,0,0}, cfg_max[CFG_N]={6,5,1,5,1,28,4,1,2,1};
const char *wall_names[7]={"Biko","Harmony","Aurora","Sunset","Forest","Graphite","Ocean"};
static const u32 wall_cols[7][3]={
    {RGB(0xFB,0x6A,0x4A),RGB(0xF8,0xC9,0x8A),RGB(0xFB,0xF0,0x9A)},{RGB(0x07,0x2A,0x6B),RGB(0x2D,0x85,0xD8),RGB(0xBF,0xE4,0xFF)},
    {RGB(0x0B,0x1E,0x4A),RGB(0x1B,0x8A,0x9E),RGB(0x6A,0x3D,0xC8)},{RGB(0x3A,0x1C,0x71),RGB(0xE8,0x6B,0x3F),RGB(0xD7,0x6D,0x77)},
    {RGB(0x0F,0x2B,0x1E),RGB(0x2E,0x8B,0x57),RGB(0x9C,0xC9,0x5B)},{RGB(0x14,0x16,0x1C),RGB(0x3B,0x42,0x52),RGB(0x6B,0x72,0x80)},
    {RGB(0x02,0x24,0x4F),RGB(0x0E,0x7C,0xC9),RGB(0x4F,0xD1,0xC5)}};
static const u32 accents[6]={RGB(0x4B,0x8B,0xD9),RGB(0x2F,0xA8,0x6E),RGB(0x8B,0x5C,0xE0),RGB(0xE5,0x8A,0x3A),RGB(0xD9,0x4F,0x7A),RGB(0x2A,0xA8,0xB8)};
static const char *accent_names[6]={"Sky","Green","Violet","Orange","Rose","Teal"};
static u32 *wall; static int SW,SH; static int safe_mode;
static void gen_wall(int idx);
static void wm_all(void){ wm_invalidate(0,0,SW,SH); }
static void cfg_save(void){
    if(safe_mode) return; char b[256]; int n=0; for(int i=0;i<CFG_N;i++) n+=snprintf(b+n,sizeof b-n,"%s=%d\n",cfg_key[i],cfg[i]); n+=snprintf(b+n,sizeof b-n,"name=%s\n",host);
    fs_write("settings.cfg",b,n); fs_save(); }
static void cfg_apply(int id){
    switch(id){
    case CFG_WALL: if(wall){ gen_wall(cfg[CFG_WALL]); } break;
    case CFG_ACCENT: ui_set_accent(accents[cfg[CFG_ACCENT]]); break;
    case CFG_GLASS: wm_glass_alpha=110+cfg[CFG_GLASS]*20; break;
    case CFG_SHADOWS: wm_shadows=cfg[CFG_SHADOWS]; break;
    case CFG_TZ: rtc_tz_min=cfg[CFG_TZ]*30; break;
    case CFG_MOUSE: mouse_speed=cfg[CFG_MOUSE]; break; }
    if(wall) wm_all(); }
int sys_cfg_get(int id){ return id>=0&&id<CFG_N?cfg[id]:0; }
void sys_cfg_set(int id,int v){ if(id<0||id>=CFG_N) return; if(v<cfg_min[id]) v=cfg_min[id]; if(v>cfg_max[id]) v=cfg_max[id]; cfg[id]=v; cfg_apply(id); cfg_save(); }
void sys_host_get(char *o){ strcpy(o,host); } void sys_host_set(const char *s){ strncpy(host,s,31); host[31]=0; cfg_save(); }
int sys_wall_count(void){ return 7; } const char *sys_wall_name(int i){ return wall_names[i]; }
int sys_accent_count(void){ return 6; } u32 sys_accent_color(int i){ return accents[i]; } const char *sys_accent_name(int i){ return accent_names[i]; }
static void cfg_load(void){
    if(safe_mode) return; fs_file_t *f=fs_find("settings.cfg"); if(!f) return;
    for(char *p=(char*)f->data;*p;){ for(int i=0;i<CFG_N;i++){ int l=strlen(cfg_key[i]); if(!strncmp(p,cfg_key[i],l)&&p[l]=='='){ int v=atoi(p+l+1); if(v>=cfg_min[i]&&v<=cfg_max[i]) cfg[i]=v; } }
        if(!strncmp(p,"name=",5)){ char *e=p+5; int k=0; while(*e&&*e!='\n'&&k<31) host[k++]=*e++; host[k]=0; }
        while(*p&&*p!='\n') p++; if(*p) p++; } }
/* ---------------- обои ---------------- */
static void gen_wall(int idx){
    const u32 *c=wall_cols[idx]; int W=SW,H=SH; static int dx2[2048],tx[2048];
    if(idx==0){
        int sw,sh; const u32 *src=asset_wall(&sw,&sh); if(src){
            int stepx=(sw<<16)/W, stepy=(sh<<16)/H, step=stepx<stepy?stepx:stepy; int ox=((sw<<16)-W*step)/2, oy=((sh<<16)-H*step)/2;
            for(int y=0;y<H;y++){ int fy=oy+y*step; if(fy<0) fy=0; int iy=fy>>16,ty=(fy>>8)&255; int iy2=iy+1<sh?iy+1:sh-1; if(iy>=sh){ iy=sh-1; iy2=iy; }
                u32 *row=wall+y*W; const u32 *r0=src+iy*sw,*r1=src+iy2*sw;
                for(int x=0;x<W;x++){ int fx=ox+x*step; if(fx<0) fx=0; int ix=fx>>16,tx2=(fx>>8)&255; int ix2=ix+1<sw?ix+1:sw-1; if(ix>=sw){ ix=sw-1; ix2=ix; }
                    u32 a=r0[ix],b=r0[ix2],cc=r1[ix],d=r1[ix2]; u32 o=0;
                    for(int sft=16;sft>=0;sft-=8){ int pa=(a>>sft)&255,pb=(b>>sft)&255,pc=(cc>>sft)&255,pd=(d>>sft)&255;
                        int top=pa*(256-tx2)+pb*tx2, bot=pc*(256-tx2)+pd*tx2; o|=((top*(256-ty)+bot*ty)>>16)<<sft; } row[x]=o; } }
            return; }
        idx=1; c=wall_cols[1]; }
    if(idx==1){
        int gx=W*62/100, gy=H*36/100; for(int x=0;x<W;x++){ int d=x-gx; dx2[x]=d*d; } u32 glow=c[2];
        for(int y=0;y<H;y++){ u32 b=gfx_mix(c[0],c[1],y*255/H); int br=(b>>16)&255,bg=(b>>8)&255,bb=b&255; int dy=y-gy,dy2=dy*dy; u32 *row=wall+y*W;
            for(int x=0;x<W;x++){ int g=255-((dx2[x]+dy2)>>10); if(g<0) g=0; int a=(g*g)>>9; if(a>130) a=130;
                int r=(br*(256-a)+(((glow>>16)&255)*a))>>8, gg=(bg*(256-a)+(((glow>>8)&255)*a))>>8, bl=(bb*(256-a)+((glow&255)*a))>>8; row[x]=(r<<16)|(gg<<8)|bl; } }
        return; }
    for(int x=0;x<W;x++) tx[x]=x*200/W;
    for(int y=0;y<H;y++){ u32 b=gfx_mix(c[0],c[1],y*255/H); int br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;
        int cr=(c[2]>>16)&255,cg=(c[2]>>8)&255,cb=c[2]&255; u32 *row=wall+y*W; int glow=(y*180/H);
        for(int x=0;x<W;x++){ int t=(tx[x]*(255-glow)/255); if(t>255) t=255;
            row[x]=((((br*(256-t)+cr*t)>>8))<<16)|((((bg*(256-t)+cg*t)>>8))<<8)|((bb*(256-t)+cb*t)>>8); } } }
void sys_wall_preview(int idx,int x,int y,int w,int h){
    if(idx==0){ int sw,sh; const u32 *src=asset_wall(&sw,&sh); if(src){ for(int j=0;j<h;j++) for(int i=0;i<w;i++) gfx_pixel(x+i,y+j,src[(j*sh/h)*sw+(i*sw/w)]); return; } }
    const u32 *c=wall_cols[idx]; gfx_gradient_v(x,y,w,h,c[0],c[1]); gfx_rect(x+w*5/8,y,w*3/8,h,gfx_mix(c[1],c[2],128)); }
/* ---------------- приложения = файлы .bkap в BKFS ---------------- */
struct mi { char name[32]; u32 col; char glyph[3]; char file[32]; };
static struct mi L[48]; static int nL,mscroll; static char query[24]; static int qlen;
static const char *pinned[]={"terminal.bkap","files.bkap","notepad.bkap","calc.bkap","settings.bkap","sysinfo.bkap"};
static const char *rfiles[]={"files.bkap","settings.bkap","sysinfo.bkap","taskmgr.bkap","installer.bkap"};
static const char *rnames[]={"Files","Settings","System Info","Task Manager","Install Biko OS"};
static int is_bkap(const char *f){ int l=strlen(f); return l>5&&!strcmp(f+l-5,".bkap"); }
static int in_right(const char *f){ for(int i=0;i<5;i++) if(!strcmp(f,rfiles[i])) return 1; return 0; }
static int contains(const char *h,const char *n){ if(!*n) return 1; for(;*h;h++){ const char *a=h,*b=n; while(*a&&*b&&tolower(*a)==tolower(*b)){a++;b++;} if(!*b) return 1; } return 0; }
static int meta(const char *file,struct mi *m){ fs_file_t *f=fs_find(file); if(!f) return -1; char g; if(bkap_info(f,m->name,&m->col,&g)) return -1; m->glyph[0]=g; m->glyph[1]=0; strcpy(m->file,file); return 0; }
static void menu_build(void){
    nL=0; for(int i=0;i<FS_MAX&&nL<48;i++) if(fs_files[i].used&&is_bkap(fs_files[i].name)){ struct mi m; if(meta(fs_files[i].name,&m)) continue;
        if(query[0]? !contains(m.name,query) : in_right(m.file)) continue; L[nL++]=m; }
    for(int i=1;i<nL;i++){ struct mi k=L[i]; int j=i-1; while(j>=0&&strcmp(L[j].name,k.name)>0){ L[j+1]=L[j]; j--; } L[j+1]=k; } if(mscroll>nL-1) mscroll=0; }
/* ---------------- вид ---------------- */
#define MW 424
#define MH 440
#define LROWS 8
static int menu_open=0,hov=-1,orb_hot=0,icon_sel=-1,icon_last=-1; static u32 icon_t; static int menu_x=4,menu_y; static struct rtc_time now; static int last_key=-1;
static int isqrt(int v){ int r=0; while((r+1)*(r+1)<=v) r++; return r; }
static void circle(int cx,int cy,int r,u32 c1,u32 c2){ for(int dy=-r;dy<=r;dy++){ int hw=isqrt(r*r-dy*dy); gfx_rect(cx-hw,cy+dy,2*hw+1,1,gfx_mix(c1,c2,(dy+r)*255/(2*r))); } }
static void icon_tile(int x,int y,int s,u32 col,const char *glyph){
    ui_panel(x,y,s,s,RGB(0xFF,0xFF,0xFF)); ui_panel(x+1,y+1,s-2,s-2,gfx_mix(col,0,40)); gfx_gradient_v(x+2,y+2,s-4,(s-4)/2,gfx_mix(col,0xFFFFFF,70),col); gfx_gradient_v(x+2,y+2+(s-4)/2,s-4,s-4-(s-4)/2,gfx_mix(col,0,20),gfx_mix(col,0,70));
    int k=s>=40?2:1; int gw=gfx_text_w(glyph)*k; gfx_text_scaled(x+(s-gw)/2,y+(s-16*k)/2,glyph,RGB(255,255,255),k); }
static int npin(void){ int n=0; for(int i=0;i<6;i++) if(fs_find(pinned[i])) n++; return n; }
static void draw_icon(int i,const struct mi *m){
    int x=18,y=14+i*94;
    if(i==icon_sel){ gfx_blend_rect(x-8,y-6,86,88,RGB(0x9C,0xC8,0xFF),70); gfx_frame(x-8,y-6,86,88,RGB(0xBF,0xDC,0xFF)); gfx_blend_rect(x-7,y-5,84,86,RGB(255,255,255),18); }
    icon_tile(x+4,y,52,m->col,m->glyph); int tw=gfx_text_w(m->name); int tx=x+31-tw/2; gfx_text(tx+1,y+58,m->name,RGB(0,0,0)); gfx_text(tx,y+57,m->name,RGB(255,255,255)); }
static int pin_meta(int k,struct mi *m){ int n=0; for(int i=0;i<6;i++) if(fs_find(pinned[i])){ if(n==k) return meta(pinned[i],m); n++; } return -1; }
static void draw_bg(void){ gfx_blit(wall,SW,0,0,0,0,SW,SH); if(!cfg[CFG_ICONS]) return; int n=npin(); for(int i=0;i<n;i++){ struct mi m; if(!pin_meta(i,&m)) draw_icon(i,&m); } }
static int order(window_t **o){ int n=wm_count(); for(int i=0;i<n;i++) o[i]=wm_at(i);
    for(int i=1;i<n;i++){ window_t *k=o[i]; int j=i-1; while(j>=0&&o[j]->id>k->id){ o[j+1]=o[j]; j--; } o[j+1]=k; } return n; }
/* Логотип Biko: стеклянный диск с буквой B и дугой-бликом (оригинальный знак) */
static void draw_orb(int cx,int cy,int hot){
    circle(cx,cy,19,RGB(0x08,0x18,0x30),RGB(0x10,0x30,0x58)); circle(cx,cy,17,hot?RGB(0xA6,0xD8,0xFF):RGB(0x7F,0xB8,0xF0),hot?RGB(0x2C,0x78,0xD8):RGB(0x1B,0x4F,0xA8));
    for(int dy=-15;dy<=-2;dy++){ int hw=isqrt(15*15-dy*dy)-2; if(hw>0) gfx_blend_rect(cx-hw,cy+dy,2*hw+1,1,RGB(255,255,255),50); }
    gfx_text_scaled(cx-8,cy-14,"B",RGB(0,0x20,0x50),2); gfx_text_scaled(cx-9,cy-15,"B",RGB(255,255,255),2); }
static void clock_strings(char *t,char *d){
    int h=now.hour; const char *sfx=""; if(!cfg[CFG_H24]){ sfx=h>=12?" PM":" AM"; h=h%12; if(!h) h=12; }
    if(cfg[CFG_SECONDS]) snprintf(t,24,"%02d:%02u:%02u%s",h,now.min,now.sec,sfx); else snprintf(t,24,"%02d:%02u%s",h,now.min,sfx);
    if(cfg[CFG_DATEFMT]==1) snprintf(d,24,"%02u/%02u/%04u",now.mon,now.day,now.year); else if(cfg[CFG_DATEFMT]==2) snprintf(d,24,"%04u-%02u-%02u",now.year,now.mon,now.day); else snprintf(d,24,"%02u.%02u.%04u",now.day,now.mon,now.year); }
static void draw_taskbar(void){
    int y=SH-TB; gfx_blend_rect(0,y,SW,TB,RGB(0x12,0x2C,0x52),wm_glass_alpha+15); gfx_blend_rect(0,y,SW,1,RGB(255,255,255),110); gfx_blend_rect(0,y+1,SW,18,RGB(255,255,255),26); gfx_blend_rect(0,y+TB/2,SW,TB/2,RGB(0x00,0x10,0x30),40);
    draw_orb(34,y+TB/2,menu_open||orb_hot);
    window_t *o[MAX_WIN]; int n=order(o); window_t *f=wm_focused();
    for(int i=0;i<n;i++){ int x=66+i*56; int act=(o[i]==f&&!(o[i]->flags&WF_MINIMIZED));
        gfx_blend_rect(x,y+3,52,TB-4,RGB(255,255,255),act?70:22); gfx_frame(x,y+3,52,TB-4,act?RGB(0xCF,0xE4,0xFF):RGB(0x5C,0x78,0xA0)); if(act) gfx_blend_rect(x+1,y+4,50,12,RGB(255,255,255),40);
        char g[2]={o[i]->title[0],0}; icon_tile(x+13,y+8,26,o[i]->icon_col,g); if(o[i]->flags&WF_MINIMIZED) gfx_blend_rect(x+1,y+4,50,TB-6,0,60); }
    char t[24],d[24]; clock_strings(t,d); int cx=SW-16-48; gfx_text(cx-gfx_text_w(t)/2,y+3,t,RGB(255,255,255)); gfx_text(cx-gfx_text_w(d)/2,y+20,d,RGB(0xDD,0xE8,0xF8));
    gfx_blend_rect(SW-12,y+2,1,TB-2,RGB(255,255,255),90); gfx_blend_rect(SW-11,y+1,11,TB-1,RGB(255,255,255),30); }
static void draw_menu(void){
    int x=menu_x,y=menu_y=SH-TB-MH+2; gfx_blend_rect(x+5,y+6,MW,MH,0,60);
    gfx_blend_rect(x,y,MW,MH,RGB(0x0E,0x2C,0x58),225); gfx_blend_rect(x,y,MW,60,RGB(255,255,255),30); gfx_frame(x,y,MW,MH,RGB(0x08,0x14,0x28)); gfx_blend_rect(x+1,y+1,MW-2,1,RGB(255,255,255),110);
    ui_panel(x+8,y+8,246,MH-62,RGB(0xFF,0xFF,0xFF)); gfx_frame(x+8,y+8,246,MH-62,RGB(0x8A,0x9A,0xB4));
    if(!nL) gfx_text(x+24,y+24,"No matching programs",RGB(0x6D,0x6D,0x6D));
    for(int i=0;i<LROWS&&mscroll+i<nL;i++){ int ry=y+12+i*38; struct mi *m=&L[mscroll+i]; if(hov==i){ gfx_gradient_v(x+12,ry,238,36,RGB(0xE9,0xF4,0xFD),RGB(0xC2,0xE4,0xF9)); gfx_frame(x+12,ry,238,36,RGB(0x7D,0xA2,0xCE)); }
        icon_tile(x+18,ry+4,28,m->col,m->glyph); gfx_text(x+56,ry+10,m->name,RGB(0x1A,0x1A,0x1A)); }
    if(nL>LROWS){ ui_button(x+192,y+MH-86,26,22,"\xE2\x86\x91",hov==50?2:0); ui_button(x+222,y+MH-86,26,22,"\xE2\x86\x93",hov==51?2:0); }
    ui_input(x+8,y+MH-46,246,26,query,1); if(!qlen) gfx_text(x+16,y+MH-41,"Search programs",RGB(0x9A,0x9A,0x9A));
    int rx=x+266; ui_panel(rx,y+12,52,52,RGB(255,255,255)); ui_panel(rx+2,y+14,48,48,theme.accent); gfx_blend_rect(rx+2,y+14,48,22,RGB(255,255,255),60);
    gfx_text_scaled(rx+18,y+22,"B",RGB(255,255,255),2); char hn[32]; sys_host_get(hn); gfx_text(rx+62,y+18,hn,RGB(255,255,255)); gfx_text(rx+62,y+38,bootinfo->installed?"Installed":"Live (ISO)",RGB(0xB8,0xD0,0xF0));
    gfx_blend_rect(rx,y+72,152,1,RGB(255,255,255),70);
    for(int i=0;i<6;i++){ int ry=y+82+i*34; if(hov==100+i){ gfx_blend_rect(rx-2,ry,156,30,RGB(0x9C,0xC8,0xFF),90); gfx_frame(rx-2,ry,156,30,RGB(0xBF,0xDC,0xFF)); }
        gfx_text(rx+8,ry+7,i<5?rnames[i]:"Restart",RGB(255,255,255)); }
    ui_button(rx,y+MH-46,150,26,"Shut down",hov==200?2:0); }
static void draw_fg(void){ draw_taskbar(); if(menu_open) draw_menu(); }
/* ---------------- события ---------------- */
static void menu_inval(void){ wm_invalidate(0,SH-TB-MH-10,MW+20,MH+TB+10); }
static void menu_close(void){ if(menu_open){ menu_open=0; qlen=0; query[0]=0; mscroll=0; menu_inval(); } }
static void menu_show(void){ menu_open=1; hov=-1; qlen=0; query[0]=0; mscroll=0; menu_build(); menu_inval(); }
static void launch(const char *f){ window_t *w=bkap_run(f); if(w) wm_focus(w); }
static void do_shutdown(void){ fs_save(); gfx_set_clip(0,0,SW,SH); gfx_rect(0,0,SW,SH,0);
    const char *m="It is now safe to turn off your computer."; gfx_text((SW-gfx_text_w(m))/2,SH/2-8,m,RGB(255,160,40)); gfx_present_all(); pk_shutdown(); }
static void act_left(int r){ if(mscroll+r>=nL) return; char f[32]; strcpy(f,L[mscroll+r].file); menu_close(); launch(f); }
static void act_right(int i){ menu_close(); if(i<5) launch(rfiles[i]); else { fs_save(); pk_reboot(); } }
static int menu_hit(int x,int y){
    if(!ui_in(x,y,menu_x,menu_y,MW,MH)) return -1;
    if(nL>LROWS){ if(ui_in(x,y,menu_x+192,menu_y+MH-86,26,22)) return 50; if(ui_in(x,y,menu_x+222,menu_y+MH-86,26,22)) return 51; }
    for(int i=0;i<LROWS&&mscroll+i<nL;i++) if(ui_in(x,y,menu_x+12,menu_y+12+i*38,238,36)) return i;
    for(int i=0;i<6;i++) if(ui_in(x,y,menu_x+264,menu_y+82+i*34,156,30)) return 100+i;
    if(ui_in(x,y,menu_x+266,menu_y+MH-46,150,26)) return 200; return -1; }
static int mouse_top(int x,int y,int b,int ob){
    int down=(b&~ob)&1,ty=SH-TB;
    int oh=ui_in(x,y,8,ty+2,52,TB-2); if(oh!=orb_hot){ orb_hot=oh; wm_invalidate(0,ty,70,TB); }
    if(menu_open){
        int it=menu_hit(x,y); if(it!=hov){ hov=it; wm_invalidate(menu_x,menu_y,MW,MH); }
        if(ui_in(x,y,menu_x,menu_y,MW,MH)){ if(down){ if(it==50){ if(mscroll>0) mscroll--; wm_invalidate(menu_x,menu_y,MW,MH); } else if(it==51){ if(mscroll+LROWS<nL) mscroll++; wm_invalidate(menu_x,menu_y,MW,MH); }
                else if(it>=0&&it<LROWS) act_left(it); else if(it>=100&&it<200) act_right(it-100); else if(it==200){ menu_close(); do_shutdown(); } } return 1; }
        if(down&&y<ty){ menu_close(); return 0; } }
    if(y>=ty){
        if(down){
            if(ui_in(x,y,8,ty+2,52,TB-2)){ if(menu_open) menu_close(); else menu_show(); return 1; }
            if(menu_open) menu_close();
            if(x>=SW-12){ int any=0; for(int i=0;i<wm_count();i++) if(!(wm_at(i)->flags&WF_MINIMIZED)) any=1;
                for(int i=0;i<wm_count();i++){ window_t *w=wm_at(i); if(any) w->flags|=WF_MINIMIZED; else w->flags&=~WF_MINIMIZED; } wm_all(); return 1; }
            window_t *o[MAX_WIN]; int n=order(o);
            for(int i=0;i<n;i++) if(ui_in(x,y,66+i*56,ty+3,52,TB-4)){ window_t *w=o[i];
                if(w->flags&WF_MINIMIZED) wm_focus(w); else if(w==wm_focused()) wm_minimize(w); else wm_focus(w); wm_invalidate(0,ty,SW,TB); break; } }
        return 1; }
    return 0; }
static int mouse_desk(int x,int y,int b,int ob){
    if(!((b&~ob)&1)||!cfg[CFG_ICONS]) return 0; int n=npin(),hit=-1; for(int i=0;i<n;i++) if(ui_in(x,y,10,8+i*94,76,88)) hit=i; u32 t=pk_ticks();
    if(hit>=0&&hit==icon_last&&t-icon_t<70){ struct mi m; if(!pin_meta(hit,&m)) launch(m.file); icon_last=-1; } else { icon_last=hit; icon_t=t; }
    if(hit!=icon_sel){ icon_sel=hit; wm_invalidate(0,0,100,n*94+20); } return 1; }
static int key_hook(struct event *e){
    int k=e->key;
    if((e->mods&MOD_CTRL)&&(e->mods&MOD_ALT)&&k=='t'){ launch("terminal.bkap"); return 1; }
    if((e->mods&MOD_CTRL)&&(e->mods&MOD_SHIFT)&&k==27){ launch("taskmgr.bkap"); return 1; }
    if(k==KEY_F1+9){ if(menu_open) menu_close(); else menu_show(); return 1; }
    if(!menu_open) return 0;
    if(k==27){ menu_close(); return 1; }
    if(k=='\n'){ if(nL) act_left(0); return 1; }
    if(k==KEY_DOWN){ if(mscroll+LROWS<nL) mscroll++; wm_invalidate(menu_x,menu_y,MW,MH); return 1; }
    if(k==KEY_UP){ if(mscroll>0) mscroll--; wm_invalidate(menu_x,menu_y,MW,MH); return 1; }
    if(k==8){ if(qlen){ query[--qlen]=0; mscroll=0; menu_build(); wm_invalidate(menu_x,menu_y,MW,MH); } return 1; }
    if(k>=32&&k<127&&qlen<22){ query[qlen++]=k; query[qlen]=0; mscroll=0; menu_build(); wm_invalidate(menu_x,menu_y,MW,MH); return 1; }
    return 1; }
static void tick_hook(void){ rtc_read(&now); int key=cfg[CFG_SECONDS]?now.sec:now.min; if(key!=last_key){ last_key=key; wm_invalidate(SW-130,SH-TB,130,TB); } }
static struct wm_hooks hooks={draw_bg,draw_fg,mouse_top,mouse_desk,key_hook,tick_hook};
void desktop_main(void){
    SW=gfx_w(); SH=gfx_h(); safe_mode=(bootinfo->boot_flags&BF_SAFE)!=0; wall=kmalloc((size_t)SW*SH*4);
    ui_theme_init(); cfg_load(); wm_glass_alpha=110+cfg[CFG_GLASS]*20; wm_shadows=cfg[CFG_SHADOWS]; rtc_tz_min=cfg[CFG_TZ]*30; mouse_speed=cfg[CFG_MOUSE];
    ui_set_accent(accents[cfg[CFG_ACCENT]]); gen_wall(cfg[CFG_WALL]); wm_set_work_area(SW,SH-TB); rtc_read(&now);
    if(bootinfo->boot_flags&BF_INSTALLER){ window_t *w=bkap_run("installer.bkap"); if(w) wm_focus(w); }
    wm_run(&hooks); }
