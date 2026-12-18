#include "pk.h"
struct ata_dev ata_devs[4];
static void d400(u16 ctrl){ inb(ctrl); inb(ctrl); inb(ctrl); inb(ctrl); }
static int wait_bsy(u16 base){ for(int i=0;i<2000000;i++){ u8 s=inb(base+7); if(!(s&0x80)) return 0; } return -1; }
static int wait_drq(u16 base){ for(int i=0;i<2000000;i++){ u8 s=inb(base+7); if(s&1) return -1; if(!(s&0x80)&&(s&8)) return 0; } return -1; }
int ata_detect(void){
    static const u16 B[2]={0x1F0,0x170}, C[2]={0x3F6,0x376}; int n=0;
    for(int bus=0;bus<2;bus++){ outb(C[bus],2);
        for(int sl=0;sl<2;sl++){ struct ata_dev *d=&ata_devs[bus*2+sl]; memset(d,0,sizeof *d);
            u16 b=B[bus]; outb(b+6,0xA0|(sl<<4)); d400(C[bus]);
            if(inb(b+7)==0xFF) continue;
            outb(b+2,0); outb(b+3,0); outb(b+4,0); outb(b+5,0); outb(b+7,0xEC); d400(C[bus]);
            if(inb(b+7)==0) continue;
            if(wait_bsy(b)) continue;
            { u8 m=inb(b+4),h=inb(b+5); if(m==0x14&&h==0xEB){ d->atapi=1; d->base=b; d->ctrl=C[bus]; d->slave=sl; continue; } if(m||h) continue; }
            if(wait_drq(b)) continue;
            u16 id[256]; insw(b,id,256);
            d->present=1; d->base=b; d->ctrl=C[bus]; d->slave=sl; d->sectors=id[60]|((u32)id[61]<<16);
            for(int i=0;i<20;i++){ d->model[i*2]=id[27+i]>>8; d->model[i*2+1]=id[27+i]&255; } d->model[40]=0;
            for(int i=39;i>=0&&d->model[i]==' ';i--) d->model[i]=0;
            n++; } }
    return n; }
static void setup(struct ata_dev *d,u32 lba,u32 n,u8 cmd){
    outb(d->base+6,0xE0|(d->slave<<4)|((lba>>24)&15)); outb(d->base+2,n);
    outb(d->base+3,lba); outb(d->base+4,lba>>8); outb(d->base+5,lba>>16); outb(d->base+7,cmd); }
int ata_read(int di,u32 lba,u32 n,void *buf){
    struct ata_dev *d=&ata_devs[di]; if(!d->present) return -1; u8 *p=buf;
    while(n){ u32 c=n>128?128:n; if(wait_bsy(d->base)) return -1; setup(d,lba,c&255,0x20);
        for(u32 i=0;i<c;i++){ d400(d->ctrl); if(wait_drq(d->base)) return -1; insw(d->base,p,256); p+=512; }
        lba+=c; n-=c; }
    return 0; }
int ata_write(int di,u32 lba,u32 n,const void *buf){
    struct ata_dev *d=&ata_devs[di]; if(!d->present) return -1; const u8 *p=buf;
    while(n){ u32 c=n>128?128:n; if(wait_bsy(d->base)) return -1; setup(d,lba,c&255,0x30);
        for(u32 i=0;i<c;i++){ d400(d->ctrl); if(wait_drq(d->base)) return -1; outsw(d->base,p,256); p+=512; }
        outb(d->base+7,0xE7); if(wait_bsy(d->base)) return -1;
        lba+=c; n-=c; }
    return 0; }

/* чтение 2048-байтовых секторов ATAPI-привода (CD/DVD) командой READ(10) в режиме PIO */
int atapi_read(int di,u32 lba,u32 n,void *buf){
    struct ata_dev *d=&ata_devs[di]; if(!d->atapi) return -1; u8 *p=buf;
    while(n){ if(wait_bsy(d->base)) return -1;
        outb(d->base+6,0xA0|(d->slave<<4)); d400(d->ctrl); outb(d->base+1,0); outb(d->base+4,0x00); outb(d->base+5,0x08); outb(d->base+7,0xA0);
        if(wait_drq(d->base)) return -1;
        u8 pk[12]={0x28,0,(u8)(lba>>24),(u8)(lba>>16),(u8)(lba>>8),(u8)lba,0,0,1,0,0,0}; outsw(d->base,pk,6);
        if(wait_drq(d->base)) return -1; insw(d->base,p,1024); p+=2048; lba++; n--; }
    return 0; }
