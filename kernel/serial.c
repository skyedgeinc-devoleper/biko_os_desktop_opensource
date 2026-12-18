#include "pk.h"
void serial_init(void){ outb(0x3F9,0); outb(0x3FB,0x80); outb(0x3F8,1); outb(0x3F9,0); outb(0x3FB,3); outb(0x3FA,0xC7); outb(0x3FC,0x0B); }
static void sputc(char c){ for(int i=0;i<10000 && !(inb(0x3FD)&0x20);i++); outb(0x3F8,c); }
void klog(const char *fmt,...){ char b[256]; va_list ap; va_start(ap,fmt); vsnprintf(b,sizeof b,fmt,ap); va_end(ap);
    for(char *p=b;*p;p++){ if(*p=='\n') sputc('\r'); sputc(*p); } sputc('\r'); sputc('\n'); }
