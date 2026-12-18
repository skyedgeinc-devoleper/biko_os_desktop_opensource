#include "pk.h"
#define QN 256
static struct event q[QN]; static volatile int qh,qt;
static int mx,my,mw,mh; static u8 mb;
static void push(struct event *e){ int n=(qt+1)%QN; if(n==qh) return; q[qt]=*e; qt=n; }
int event_pop(struct event *e){ int r=0; u32 fl; __asm__ volatile("pushf;pop %0;cli":"=r"(fl)::"memory");
    if(qh!=qt){ *e=q[qh]; qh=(qh+1)%QN; r=1; } if(fl&0x200) __asm__ volatile("sti"); return r; }
void mouse_pos(int *x,int *y){ *x=mx; *y=my; }
/* ---------- клавиатура (PS/2, scancode set 1, раскладка US) ---------- */
static char nm[128],sh[128];
static void settab(int s,const char *n,const char *h){ for(int i=0;n[i];i++){ nm[s+i]=n[i]; sh[s+i]=h[i]; } }
static int shift,ctrl,alt,caps,e0;
static void kbd_irq(void){
    u8 sc=inb(0x60);
    if(sc==0xE0){ e0=1; return; }
    int rel=sc&0x80; sc&=0x7F; int ext=e0; e0=0;
    if(sc==0x2A||sc==0x36){ shift=!rel; return; }
    if(sc==0x1D){ ctrl=!rel; return; }
    if(sc==0x38){ alt=!rel; return; }
    if(rel) return;
    if(sc==0x3A){ caps^=1; return; }
    struct event e={0}; e.type=EV_KEY; e.mods=(shift?MOD_SHIFT:0)|(ctrl?MOD_CTRL:0)|(alt?MOD_ALT:0);
    u16 k=0;
    if(ext){ switch(sc){ case 0x48:k=KEY_UP;break; case 0x50:k=KEY_DOWN;break; case 0x4B:k=KEY_LEFT;break; case 0x4D:k=KEY_RIGHT;break;
        case 0x47:k=KEY_HOME;break; case 0x4F:k=KEY_END;break; case 0x49:k=KEY_PGUP;break; case 0x51:k=KEY_PGDN;break;
        case 0x53:k=KEY_DEL;break; case 0x52:k=KEY_INS;break; case 0x1C:k='\n';break; case 0x35:k='/';break; } }
    else if(sc>=0x3B&&sc<=0x44) k=KEY_F1+(sc-0x3B);
    else if(sc==0x57) k=KEY_F1+10; else if(sc==0x58) k=KEY_F1+11;
    else { char c=shift?sh[sc]:nm[sc];
        if(caps && c>='a'&&c<='z' && !shift) c-=32; else if(caps && c>='A'&&c<='Z' && shift) c+=32;
        k=(u8)c; }
    if(!k) return; e.key=k; push(&e); }
/* ---------- мышь (PS/2) ---------- */
static void wi(void){ for(int i=0;i<100000;i++) if(!(inb(0x64)&2)) return; }
static void wo(void){ for(int i=0;i<100000;i++) if(inb(0x64)&1) return; }
static void mwrite(u8 v){ wi(); outb(0x64,0xD4); wi(); outb(0x60,v); }
int mouse_speed=2;
static int mcyc; static u8 mp[3];
static void mouse_irq(void){
    u8 d=inb(0x60);
    if(mcyc==0 && !(d&8)) return;               /* ресинхронизация */
    mp[mcyc++]=d; if(mcyc<3) return; mcyc=0;
    if(mp[0]&0xC0) return;                      /* overflow */
    int dx=(int)mp[1]-((mp[0]<<4)&0x100), dy=(int)mp[2]-((mp[0]<<3)&0x100);
    { int ox=dx,oy=dy; dx=dx*mouse_speed/2; dy=dy*mouse_speed/2; if(!dx&&ox) dx=ox>0?1:-1; if(!dy&&oy) dy=oy>0?1:-1; }
    mx+=dx; my-=dy; if(mx<0)mx=0; if(my<0)my=0; if(mx>=mw)mx=mw-1; if(my>=mh)my=mh-1;
    struct event e={0}; e.type=EV_MOUSE; e.x=mx; e.y=my; e.old_buttons=mb; mb=mp[0]&7; e.buttons=mb;
    push(&e); }
void input_init(int w,int h){
    mw=w; mh=h; mx=w/2; my=h/2;
    nm[1]=sh[1]=27; nm[0x0E]=sh[0x0E]=8; nm[0x0F]=sh[0x0F]='\t'; nm[0x1C]=sh[0x1C]='\n'; nm[0x39]=sh[0x39]=' '; nm[0x37]=sh[0x37]='*';
    settab(0x02,"1234567890-=","!@#$%^&*()_+"); settab(0x10,"qwertyuiop[]","QWERTYUIOP{}");
    settab(0x1E,"asdfghjkl;'`","ASDFGHJKL:\"~"); settab(0x2B,"\\zxcvbnm,./","|ZXCVBNM<>?");
    while(inb(0x64)&1) inb(0x60);               /* сброс буфера */
    wi(); outb(0x64,0xA8);
    wi(); outb(0x64,0x20); wo(); u8 st=inb(0x60); st|=3; st&=~0x20;
    wi(); outb(0x64,0x60); wi(); outb(0x60,st);
    mwrite(0xF6); wo(); inb(0x60);
    mwrite(0xF4); wo(); inb(0x60);
    irq_install(1,kbd_irq); irq_install(12,mouse_irq);
    outb(0x21,inb(0x21)&~0x06); outb(0xA1,inb(0xA1)&~0x10); }
