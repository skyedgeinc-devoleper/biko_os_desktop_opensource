// BKAP: name=Terminal color=0x1F2937 glyph=>
/* Terminal — командная оболочка bksh */
#include "bkap.h"
static int bkap_name_ok(const char *f){ int l=strlen(f); return l>5&&!strcmp(f+l-5,".bkap"); }
#define TL 300
#define TC 112
typedef struct { char lines[TL][TC]; u8 pl[TL]; int n,col,plen,scroll; char hist[8][TC]; int nh,hi; } term_t;
static void t_nl(term_t *t){ if(t->n==TL){ memmove(t->lines[0],t->lines[1],(TL-1)*TC); memmove(t->pl,t->pl+1,TL-1); t->n--; }
    memset(t->lines[t->n],0,TC); t->pl[t->n]=0; t->n++; t->col=0; }
static void t_putc(term_t *t,char c){ if(c=='\n'){ t_nl(t); return; } if(t->col>=TC-2) t_nl(t); t->lines[t->n-1][t->col++]=c; }
static void t_puts(term_t *t,const char *s){ while(*s) t_putc(t,*s++); }
static void t_printf(term_t *t,const char *f,...){ char b[256]; va_list ap; va_start(ap,f); vsnprintf(b,sizeof b,f,ap); va_end(ap); t_puts(t,b); }
static void prompt(term_t *t){ if(t->col) t_nl(t); char hn[32]; sys_host_get(hn); char p[64]; snprintf(p,sizeof p,"biko@%s:~$ ",hn); t_puts(t,p); t->plen=(int)strlen(p); t->pl[t->n-1]=t->plen; t->scroll=0; }
static void cmd_neofetch(term_t *t){
    char cpu[64]; cpu_brand(cpu); struct rtc_time rt; rtc_read(&rt); u32 up=pk_ticks()/100;
    t_puts(t,"   ____  _ _\n  | __ )(_) | _____       biko@pk\n");
    t_printf(t,"  |  _ \\| | |/ / _ \\      --------\n");
    t_printf(t,"  | |_) | |   < (_) |     OS:      %s\n",OS_NAME);
    t_printf(t,"  |____/|_|_|\\_\\___/      Kernel:  PK %s (i386)\n",PK_VERSION);
    t_printf(t,"                          CPU:     %s\n",cpu);
    t_printf(t,"                          Memory:  %u MB total, %u KB heap used\n",mm_total_kb()/1024,mm_heap_used()/1024);
    t_printf(t,"                          Display: %ux%u 32bpp\n",gfx_w(),gfx_h());
    t_printf(t,"                          Uptime:  %u min %u s\n",up/60,up%60); }
static void run(term_t *t,window_t *w,char *line){
    while(isspace(*line)) line++; if(!*line) return;
    char *arg=line; while(*arg&&!isspace(*arg)) arg++; if(*arg){ *arg++=0; while(isspace(*arg)) arg++; }
    if(!strcmp(line,"help")){ t_puts(t,"Commands: help ver uname neofetch mem uptime date ls cat echo touch rm clear cpu disks\n"
        "          open <file> sync install reboot shutdown panic\n          apps (list .bkap programs)   run <name> / just type the name to start one\n"
        "          echo text > file   writes a file;  Ctrl+Alt+T opens a new terminal\n"); }
    else if(!strcmp(line,"ver")||!strcmp(line,"uname")) t_printf(t,"%s  |  PK kernel %s  |  i386, flat model, monolithic\n",OS_NAME,PK_VERSION);
    else if(!strcmp(line,"neofetch")) cmd_neofetch(t);
    else if(!strcmp(line,"mem")) t_printf(t,"RAM:  %u MB detected (E820)\nHeap: %u KB used of %u KB\nFiles: %d (%u bytes)\n",mm_total_kb()/1024,mm_heap_used()/1024,mm_heap_total()/1024,fs_count(),fs_bytes());
    else if(!strcmp(line,"uptime")){ u32 s=pk_ticks()/100; t_printf(t,"up %u:%02u:%02u\n",s/3600,(s/60)%60,s%60); }
    else if(!strcmp(line,"date")||!strcmp(line,"time")){ struct rtc_time r; rtc_read(&r); t_printf(t,"%04u-%02u-%02u %02u:%02u:%02u\n",r.year,r.mon,r.day,r.hour,r.min,r.sec); }
    else if(!strcmp(line,"ls")){ int c=0; for(int i=0;i<FS_MAX;i++) if(fs_files[i].used){ t_printf(t,"%-24s %6u\n",fs_files[i].name,fs_files[i].size); c++; } if(!c) t_puts(t,"(empty)\n"); }
    else if(!strcmp(line,"cat")){ fs_file_t *f=fs_find(arg); if(!f) t_puts(t,"cat: no such file\n"); else { for(u32 i=0;i<f->size;i++) t_putc(t,f->data[i]>=32||f->data[i]=='\n'?f->data[i]:'.'); t_putc(t,'\n'); } }
    else if(!strcmp(line,"echo")){ char *g=strchr(arg,'>'); if(g){ *g++=0; while(isspace(*g)) g++; char *e=arg+strlen(arg); while(e>arg&&isspace(e[-1])) *--e=0;
            char buf[200]; snprintf(buf,sizeof buf,"%s\n",arg); if(fs_write(g,buf,strlen(buf))) t_puts(t,"echo: write failed\n"); else fs_save(); }
        else { t_puts(t,arg); t_putc(t,'\n'); } }
    else if(!strcmp(line,"touch")){ if(!*arg||!fs_create(arg)) t_puts(t,"touch: failed\n"); }
    else if(!strcmp(line,"rm")){ if(fs_remove(arg)) t_puts(t,"rm: no such file\n"); else fs_save(); }
    else if(!strcmp(line,"clear")||!strcmp(line,"cls")){ t->n=0; t->col=0; t_nl(t); t->n=1; }
    else if(!strcmp(line,"cpu")){ char v[16],b[64]; cpu_vendor(v); cpu_brand(b); t_printf(t,"%s\n%s\n",v,b); }
    else if(!strcmp(line,"disks")){ int c=0; for(int i=0;i<4;i++) if(ata_devs[i].present){ t_printf(t,"ata%d: %s  %u MB\n",i,ata_devs[i].model,ata_devs[i].sectors/2048); c++; } if(!c) t_puts(t,"no ATA disks found\n"); }
    else if(!strcmp(line,"open")){ if(fs_find(arg)){ window_t *n=bkap_run_arg("notepad.bkap",arg); if(n) wm_focus(n); } else t_puts(t,"open: no such file\n"); }
    else if(!strcmp(line,"sync")){ int r=fs_save(); t_puts(t,r==0?"saved to disk\n":(r==-1?"live session: files live in RAM only (install to keep them)\n":"sync failed\n")); }
    else if(!strcmp(line,"install")){ window_t *n=bkap_run("installer.bkap"); if(n) wm_focus(n); }
    else if(!strcmp(line,"reboot")){ fs_save(); pk_reboot(); }
    else if(!strcmp(line,"shutdown")||!strcmp(line,"poweroff")){ fs_save(); t_puts(t,"Powering off...\n"); pk_shutdown(); }
    else if(!strcmp(line,"panic")){ panic("Manual panic requested from terminal"); }
    else if(!strcmp(line,"run")||!strcmp(line,"apps")){
        if(!strcmp(line,"apps")||!*arg){ for(int i=0;i<FS_MAX;i++) if(fs_files[i].used&&bkap_name_ok(fs_files[i].name)){ char nm[32],g; u32 c; if(!bkap_info(&fs_files[i],nm,&c,&g)) t_printf(t,"%-18s %s\n",fs_files[i].name,nm); } }
        else { char f[40]; snprintf(f,sizeof f,"%s%s",arg,bkap_name_ok(arg)?"":".bkap"); if(!fs_find(f)) t_puts(t,"run: no such application\n"); else { window_t *n=bkap_run(f); if(n) wm_focus(n); else t_puts(t,"run: invalid .bkap file\n"); } } }
    else { char f[40]; snprintf(f,sizeof f,"%s%s",line,bkap_name_ok(line)?"":".bkap"); if(fs_find(f)){ window_t *n=bkap_run(f); if(n) wm_focus(n); else t_puts(t,"bksh: invalid .bkap file\n"); } else t_printf(t,"bksh: %s: command not found (try 'help')\n",line); }
    (void)w; }
static void t_draw(window_t *w){
    term_t *t=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,RGB(0x0F,0x14,0x1E));
    int rows=(w->ch-8)/16; int top=t->n-rows-t->scroll; if(top<0) top=0;
    for(int r=0;r<rows&&top+r<t->n;r++){ int li=top+r; int y=w->cy+4+r*16; int pl=t->pl[li];
        char *s=t->lines[li]; char tmp[TC]; if(pl){ memcpy(tmp,s,pl); tmp[pl]=0; gfx_text(w->cx+6,y,tmp,RGB(0x4A,0xDE,0x80)); gfx_text(w->cx+6+pl*8,y,s+pl,RGB(0xE5,0xE7,0xEB)); }
        else gfx_text(w->cx+6,y,s,RGB(0xC9,0xCE,0xD6)); }
    if(t->scroll==0 && (pk_ticks()/50)%2==0){ int r=t->n-1-top; if(r>=0&&r<rows) gfx_rect(w->cx+6+t->col*8,w->cy+4+r*16+2,8,13,RGB(0xE5,0xE7,0xEB)); } }
static void t_key(window_t *w,struct event *e){
    term_t *t=w->priv; int k=e->key;
    if(k==KEY_PGUP){ t->scroll+=8; if(t->scroll>t->n-1) t->scroll=t->n-1; }
    else if(k==KEY_PGDN){ t->scroll-=8; if(t->scroll<0) t->scroll=0; }
    else if(k=='\n'){ char line[TC]; strncpy(line,t->lines[t->n-1]+t->plen,TC-1); line[TC-1]=0; t_nl(t);
        if(line[0]){ strcpy(t->hist[t->nh%8],line); t->nh++; } t->hi=t->nh; run(t,w,line); prompt(t); }
    else if(k==8){ if(t->col>t->plen){ t->col--; t->lines[t->n-1][t->col]=0; } t->scroll=0; }
    else if(k==KEY_UP||k==KEY_DOWN){ if(!t->nh) return; if(k==KEY_UP&&t->hi>(t->nh>8?t->nh-8:0)) t->hi--; else if(k==KEY_DOWN&&t->hi<t->nh) t->hi++;
        t->col=t->plen; memset(t->lines[t->n-1]+t->plen,0,TC-t->plen); if(t->hi<t->nh) t_puts(t,t->hist[t->hi%8]); }
    else if((e->mods&MOD_CTRL)&&k=='l'){ t->n=0; t->col=0; t_nl(t); prompt(t); }
    else if(k>=32&&k<127){ if(t->col<TC-3){ t_putc(t,k); t->scroll=0; } }
    else return;
    wm_invalidate_client(w); }
static void t_tick(window_t *w){ wm_invalidate(w->cx,w->cy+w->ch-24,w->cw,24); wm_invalidate_client(w); }
static void t_close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){
    api=a; static int cnt; window_t *w=wm_create("Terminal",60+(cnt%5)*28,50+(cnt%5)*28,780,470,0); cnt++; if(!w) return 0;
    term_t *t=kmalloc(sizeof *t); memset(t,0,sizeof *t); t->n=1; w->priv=t; w->icon_col=RGB(0x1F,0x29,0x37);
    w->draw=t_draw; w->key=t_key; w->close=t_close; w->tick=t_tick;
    t_printf(t,"%s - bksh on PK %s\nType 'help' for a list of commands.\n",OS_NAME,PK_VERSION); prompt(t); return w; }
