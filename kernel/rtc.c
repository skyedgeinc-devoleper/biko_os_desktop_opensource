#include "pk.h"
int rtc_tz_min;
static int dim(int m,int y){ static const u8 d[]={31,28,31,30,31,30,31,31,30,31,30,31}; return (m==2&&((y%4==0&&y%100)||y%400==0))?29:d[m-1]; }
static u8 rd(u8 r){ outb(0x70,r); return inb(0x71); }
void rtc_read(struct rtc_time *t){
    while(rd(0x0A)&0x80);
    u8 s=rd(0),m=rd(2),h=rd(4),d=rd(7),mo=rd(8),y=rd(9),b=rd(0x0B);
    if(!(b&4)){ s=(s&15)+(s>>4)*10; m=(m&15)+(m>>4)*10; h=((h&15)+((h&0x70)>>4)*10)|(h&0x80); d=(d&15)+(d>>4)*10; mo=(mo&15)+(mo>>4)*10; y=(y&15)+(y>>4)*10; }
    if(!(b&2) && (h&0x80)) h=((h&0x7F)+12)%24;
    t->sec=s; t->min=m; t->hour=h; t->day=d; t->mon=mo; t->year=2000+y;
    int tot=t->hour*60+t->min+rtc_tz_min, dd=0; while(tot<0){ tot+=1440; dd--; } while(tot>=1440){ tot-=1440; dd++; } t->hour=tot/60; t->min=tot%60;
    while(dd>0){ if(++t->day>dim(t->mon,t->year)){ t->day=1; if(++t->mon>12){ t->mon=1; t->year++; } } dd--; }
    while(dd<0){ if(--t->day<1){ if(--t->mon<1){ t->mon=12; t->year--; } t->day=dim(t->mon,t->year); } dd++; } }
