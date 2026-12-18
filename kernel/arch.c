#include "pk.h"
struct gdt_e { u16 lim,base0; u8 base1,acc,gran,base2; } __attribute__((packed));
struct dtr { u16 lim; u32 base; } __attribute__((packed));
struct idt_e { u16 lo,sel; u8 zero,flags; u16 hi; } __attribute__((packed));
static struct gdt_e gdt[3]; static struct idt_e idt[256];
extern u32 isr_table[];
static void (*irq_h[16])(void);
static volatile u32 ticks; static int gfx_ready;
void gfx_ready_flag(int v){ gfx_ready=v; }
static void gset(int i,u8 acc){ gdt[i].lim=0xFFFF; gdt[i].base0=0; gdt[i].base1=0; gdt[i].acc=acc; gdt[i].gran=0xCF; gdt[i].base2=0; }
static void pit_irq(void){ ticks++; }
u32 pk_ticks(void){ return ticks; }
void irq_install(int irq,void (*h)(void)){ irq_h[irq]=h; }
static void pic_init(void){
    outb(0x20,0x11); outb(0xA0,0x11); outb(0x21,0x20); outb(0xA1,0x28);
    outb(0x21,4); outb(0xA1,2); outb(0x21,1); outb(0xA1,1);
    outb(0x21,0xFF); outb(0xA1,0xFF); }
void arch_init(void){
    gset(1,0x9A); gset(2,0x92);
    struct dtr g={sizeof gdt-1,(u32)gdt};
    __asm__ volatile("lgdt %0\n ljmp $0x08,$1f\n 1: mov $0x10,%%ax\n mov %%ax,%%ds\n mov %%ax,%%es\n mov %%ax,%%fs\n mov %%ax,%%gs\n mov %%ax,%%ss"::"m"(g):"eax","memory");
    for(int i=0;i<48;i++){ u32 a=isr_table[i]; idt[i].lo=a&0xFFFF; idt[i].hi=a>>16; idt[i].sel=8; idt[i].zero=0; idt[i].flags=0x8E; }
    struct dtr d={sizeof idt-1,(u32)idt};
    __asm__ volatile("lidt %0"::"m"(d));
    pic_init();
    u16 div=11931;                       /* 100 Гц */
    outb(0x43,0x36); outb(0x40,div&255); outb(0x40,div>>8);
    irq_install(0,pit_irq);
    outb(0x21,inb(0x21)&~0x01); }
void sleep_ms(u32 ms){ u32 t=ticks+(ms+9)/10; while((i32)(t-ticks)>0) __asm__ volatile("hlt"); }
static const char *exn[]={"Divide error","Debug","NMI","Breakpoint","Overflow","Bound range","Invalid opcode","Device not available",
 "Double fault","Coprocessor","Invalid TSS","Segment not present","Stack fault","General protection fault","Page fault","Reserved",
 "x87 FPU error","Alignment check","Machine check","SIMD error"};
static void bsod(const char *msg,struct regs *r){
    __asm__ volatile("cli");
    klog("*** PK PANIC: %s",msg);
    if(r) klog("eip=%x cs=%x eflags=%x eax=%x ebx=%x ecx=%x edx=%x esi=%x edi=%x ebp=%x esp=%x err=%x",
               r->eip,r->cs,r->eflags,r->eax,r->ebx,r->ecx,r->edx,r->esi,r->edi,r->ebp,r->esp,r->err);
    if(gfx_ready){
        gfx_reset_clip(); gfx_rect(0,0,gfx_w(),gfx_h(),RGB(0,60,160));
        int y=40; gfx_text_scaled(40,y,":(",RGB(255,255,255),6); y+=120;
        gfx_text(40,y,"Biko OS Desktop 8 - PK kernel panic",RGB(255,255,255)); y+=24;
        gfx_text(40,y,msg,RGB(255,255,0)); y+=32;
        if(r){ char b[96];
            snprintf(b,sizeof b,"EIP=%08x  CS=%04x  EFLAGS=%08x  ERR=%08x",r->eip,r->cs,r->eflags,r->err); gfx_text(40,y,b,RGB(255,255,255)); y+=20;
            snprintf(b,sizeof b,"EAX=%08x EBX=%08x ECX=%08x EDX=%08x",r->eax,r->ebx,r->ecx,r->edx); gfx_text(40,y,b,RGB(255,255,255)); y+=20;
            snprintf(b,sizeof b,"ESI=%08x EDI=%08x EBP=%08x ESP=%08x",r->esi,r->edi,r->ebp,r->esp); gfx_text(40,y,b,RGB(255,255,255)); y+=20; }
        y+=20; gfx_text(40,y,"System halted. Press the reset button or Ctrl+Alt+Del to restart.",RGB(200,220,255));
        gfx_present_all(); }
    for(;;) __asm__ volatile("hlt"); }
void panic(const char *fmt,...){ char b[160]; va_list ap; va_start(ap,fmt); vsnprintf(b,sizeof b,fmt,ap); va_end(ap); bsod(b,0); }
void isr_dispatch(struct regs *r){
    if(r->int_no==2){                      /* NMI: ошибка шины/чётности, сигнал VM или сторожевой таймер — не фатально */
        u8 s=inb(0x61); klog("NMI ignored (port61=%x)",s); if(s&0xC0){ outb(0x61,(s&0x0F)|0x0C); outb(0x61,s&0x0F); } return; }
    if(r->int_no<32){ const char *n=r->int_no<20?exn[r->int_no]:"Exception"; char b[96]; snprintf(b,sizeof b,"%s (#%u)",n,r->int_no); bsod(b,r); }
    int irq=r->int_no-32;
    if(irq_h[irq]) irq_h[irq]();
    if(irq>=8) outb(0xA0,0x20);
    outb(0x20,0x20); }
void cpu_vendor(char *o){ u32 a,b,c,d; __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0)); memcpy(o,&b,4); memcpy(o+4,&d,4); memcpy(o+8,&c,4); o[12]=0; }
void cpu_brand(char *o){
    u32 a,b,c,d; __asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(0x80000000));
    if(a<0x80000004){ strcpy(o,"Generic x86 CPU"); return; }
    u32 *p=(u32*)o; for(u32 i=0;i<3;i++){ __asm__ volatile("cpuid":"=a"(p[i*4]),"=b"(p[i*4+1]),"=c"(p[i*4+2]),"=d"(p[i*4+3]):"a"(0x80000002+i)); }
    o[48]=0; char *s=o; while(*s==' ') s++; if(s!=o) memmove(o,s,strlen(s)+1); }
void pk_reboot(void){
    __asm__ volatile("cli"); for(int i=0;i<100000;i++){ if(!(inb(0x64)&2)) break; } outb(0x64,0xFE);
    struct dtr z={0,0}; __asm__ volatile("lidt %0; int3"::"m"(z)); for(;;) __asm__ volatile("hlt"); }
void pk_shutdown(void){
    outw(0x604,0x2000); outw(0xB004,0x2000); outw(0x4004,0x3400); outw(0x600,0x2000);
    __asm__ volatile("cli"); for(;;) __asm__ volatile("hlt"); }
