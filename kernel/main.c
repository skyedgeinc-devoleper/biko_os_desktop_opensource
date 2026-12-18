#include "pk.h"
struct bootinfo *bootinfo;
void kmain(struct bootinfo *bi){
    bootinfo=bi; serial_init(); klog("PK %s: boot, fb=%x %ux%u inst=%u flags=%x",PK_VERSION,bi->fb_addr,bi->fb_w,bi->fb_h,bi->installed,bi->boot_flags);
    arch_init(); mm_init(bi);
    gfx_init(bi->fb_addr,bi->fb_w,bi->fb_h,bi->fb_pitch); gfx_ready_flag(1); gfx_rect(0,0,gfx_w(),gfx_h(),0); gfx_present_all();
    input_init(bi->fb_w,bi->fb_h); __asm__ volatile("sti");
    fs_init(); int nd=ata_detect(); klog("ata: %d disk(s)",nd);
    if(bi->installed){ int r=fs_load(); klog("fs_load=%d",r); }          /* установленная система: приложения и данные на диске */
    else { int m=iso_mount(); int n=m?-1:iso_load_dir("APPS"); klog("iso: mount=%d apps=%d",m,n); }   /* live: приложения читаются с ISO */
    if(!fs_find("README.txt")){ const char *t="Welcome to Biko OS Desktop 8!\n\nKernel: PK. Bootloader: BKBoot (press Shift twice at startup for boot options).\nOpen Terminal (Ctrl+Alt+T) and type 'help'.\nStart > Install Biko OS installs the system to a disk.\n"; fs_write("README.txt",t,strlen(t)); }
    if(!(bi->boot_flags&(BF_SAFE|BF_NOANIM))) bootanim_play();
    desktop_main(); }
