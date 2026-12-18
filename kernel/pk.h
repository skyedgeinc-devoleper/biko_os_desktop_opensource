/* PK — ядро Biko OS Desktop 8 (i386, монолитное, flat-модель) */
#ifndef PK_H
#define PK_H
#include "libbk.h"
#include "libgfx.h"
#define BF_SAFE 1        /* безопасный режим: тема по умолчанию, настройки не читаются и не пишутся */
#define BF_LOWRES 2      /* 640x480 */
#define BF_NOANIM 4      /* без анимации загрузки */
#define BF_INSTALLER 8   /* сразу открыть установщик */
#define OS_NAME     "Biko OS Desktop 8"
#define PK_VERSION  "1.0.0"
struct bootinfo {
    u32 magic; u8 drive; u8 p0[3]; u32 total_sectors; u32 fb_addr; u16 fb_w, fb_h, fb_pitch;
    u8 fb_bpp; u8 p1; u16 e820_count; u16 p2; u8 installed; u8 p3[3]; u32 image_addr; u32 boot_flags;
} __attribute__((packed));
extern struct bootinfo *bootinfo;
struct regs { u32 gs,fs,es,ds, edi,esi,ebp,esp,ebx,edx,ecx,eax, int_no,err, eip,cs,eflags; };

static inline void outb(u16 p,u8 v){ __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p)); }
static inline u8   inb(u16 p){ u8 v; __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p)); return v; }
static inline void outw(u16 p,u16 v){ __asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p)); }
static inline u16  inw(u16 p){ u16 v; __asm__ volatile("inw %1,%0":"=a"(v):"Nd"(p)); return v; }
static inline void insw(u16 p,void *b,u32 n){ __asm__ volatile("rep insw":"+D"(b),"+c"(n):"d"(p):"memory"); }
static inline void outsw(u16 p,const void *b,u32 n){ __asm__ volatile("rep outsw":"+S"(b),"+c"(n):"d"(p):"memory"); }

/* serial.c */  void serial_init(void); void klog(const char *fmt,...);
/* mm.c */      void mm_init(struct bootinfo *bi); void *kmalloc(size_t n); void kfree(void *p);
                u32 mm_total_kb(void); u32 mm_heap_total(void); u32 mm_heap_used(void);
/* arch.c */    void arch_init(void); void irq_install(int irq,void (*h)(void)); void panic(const char *fmt,...);
                u32 pk_ticks(void); void sleep_ms(u32 ms); void pk_reboot(void); void pk_shutdown(void);
                void cpu_vendor(char *o); void cpu_brand(char *o); void gfx_ready_flag(int v);
/* input.c */   
#define KEY_UP 0x81
#define KEY_DOWN 0x82
#define KEY_LEFT 0x83
#define KEY_RIGHT 0x84
#define KEY_HOME 0x85
#define KEY_END 0x86
#define KEY_PGUP 0x87
#define KEY_PGDN 0x88
#define KEY_DEL 0x89
#define KEY_INS 0x8A
#define KEY_F1 0x90
#define MOD_SHIFT 1
#define MOD_CTRL 2
#define MOD_ALT 4
enum { EV_KEY=1, EV_MOUSE=2 };
struct event { u8 type; u8 mods; u16 key; i32 x,y; u8 buttons,old_buttons; };
extern int mouse_speed; void input_init(int w,int h); int event_pop(struct event *e); void mouse_pos(int *x,int *y);
/* rtc.c */     struct rtc_time { u8 sec,min,hour,day,mon; u16 year; }; void rtc_read(struct rtc_time *t); extern int rtc_tz_min;
/* ata.c */     struct ata_dev { int present,atapi; u16 base,ctrl; u8 slave; u32 sectors; char model[41]; };
                extern struct ata_dev ata_devs[4]; int ata_detect(void);
                int atapi_read(int d,u32 lba,u32 n,void *buf); int ata_read(int d,u32 lba,u32 n,void *buf); int ata_write(int d,u32 lba,u32 n,const void *buf);
/* fs.c (BKFS — RAM-ФС с сохранением на диск) */
#define FS_MAX 128
typedef struct { char name[32]; u8 *data; u32 size,cap; int used; } fs_file_t;
extern fs_file_t fs_files[FS_MAX];
fs_file_t *fs_find(const char *name); fs_file_t *fs_create(const char *name);
int fs_write(const char *name,const void *data,u32 len); int fs_remove(const char *name);
int fs_count(void); u32 fs_bytes(void); void fs_init(void);
int fs_persist_dev(void); int fs_save(void); int fs_save_dev(int d); int fs_load(void);
/* iso.c */     int iso_mount(void); int iso_load_dir(const char *dir);
#define FS_LBA 2048
/* inflate.c / assets.c */ int inflate_raw(const u8 *in,u32 inlen,u8 *out,u32 outlen); void bootanim_play(void); const u32 *asset_wall(int *w,int *h);
/* bkap.c */   struct window; struct window *bkap_run(const char *file); int bkap_info(const fs_file_t *f,char *name,u32 *col,char *glyph);
/* desktop */   void desktop_main(void);
/* sysconf (настройки оболочки) */
enum { CFG_WALL,CFG_ACCENT,CFG_SECONDS,CFG_GLASS,CFG_H24,CFG_TZ,CFG_MOUSE,CFG_ICONS,CFG_DATEFMT,CFG_SHADOWS,CFG_N };
int sys_cfg_get(int id); void sys_cfg_set(int id,int v); void sys_host_get(char *o); void sys_host_set(const char *s);
int sys_wall_count(void); const char *sys_wall_name(int i); void sys_wall_preview(int i,int x,int y,int w,int h);
int sys_accent_count(void); u32 sys_accent_color(int i); const char *sys_accent_name(int i);
struct window *bkap_run_arg(const char *file,const char *arg);
#endif
