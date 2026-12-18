#include "pk.h"
typedef struct blk { u32 size; u32 used; } blk_t;       /* size = полезная нагрузка */
extern char _kend[];
static u8 *hs,*he; static u32 total_kb, used_bytes;
void mm_init(struct bootinfo *bi){
    u8 *e=(u8*)0x600; u32 best_base=0,best_end=0;
    for(int i=0;i<bi->e820_count;i++,e+=24){
        u32 base=*(u32*)e, bhi=*(u32*)(e+4), len=*(u32*)(e+8), lhi=*(u32*)(e+12), type=*(u32*)(e+16);
        if(type!=1 || bhi) continue;
        u32 end = lhi ? 0xFFFFF000u : base+len; if(end<base) end=0xFFFFF000u;
        total_kb += (end-base)>>10;
        if(base<=0x100000 && end>0x100000){ best_base=base; best_end=end; } }
    (void)best_base;
    if(best_end>0x30000000u) best_end=0x30000000u;
    u32 start=((u32)_kend+0xFFFF)&~0xFFFFu;
    if(!best_end || best_end<start+0x800000) { klog("mm: not enough memory"); for(;;) __asm__ volatile("cli;hlt"); }
    hs=(u8*)start; he=(u8*)best_end;
    blk_t *b=(blk_t*)hs; b->size=(u32)(he-hs)-sizeof(blk_t); b->used=0; }
void *kmalloc(size_t n){
    n=(n+15)&~15u; if(!n) n=16;
    for(blk_t *b=(blk_t*)hs;(u8*)b<he;b=(blk_t*)((u8*)b+sizeof(blk_t)+b->size)){
        if(b->used) continue;
        blk_t *nx=(blk_t*)((u8*)b+sizeof(blk_t)+b->size);
        while((u8*)nx<he && !nx->used){ b->size+=sizeof(blk_t)+nx->size; nx=(blk_t*)((u8*)b+sizeof(blk_t)+b->size); }
        if(b->size<n) continue;
        if(b->size>=n+sizeof(blk_t)+32){ blk_t *r=(blk_t*)((u8*)b+sizeof(blk_t)+n); r->size=b->size-n-sizeof(blk_t); r->used=0; b->size=n; }
        b->used=1; used_bytes+=b->size; return (u8*)b+sizeof(blk_t); }
    return 0; }
void kfree(void *p){ if(!p) return; blk_t *b=(blk_t*)((u8*)p-sizeof(blk_t)); if(b->used){ b->used=0; used_bytes-=b->size; } }
u32 mm_total_kb(void){ return total_kb; }
u32 mm_heap_total(void){ return (u32)(he-hs); }
u32 mm_heap_used(void){ return used_bytes; }
