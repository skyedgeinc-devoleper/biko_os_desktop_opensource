/* Минимальный ISO9660: чтение файлов каталога с загрузочного диска (приложения .bkap лежат на ISO, а не в ядре) */
#include "pk.h"
static int cd=-1;
static int rd(u32 lba,void *b){ return atapi_read(cd,lba,1,b); }
int iso_mount(void){
    static u8 sec[2048];
    for(int i=0;i<4;i++) if(ata_devs[i].atapi){ cd=i; if(rd(16,sec)==0&&sec[0]==1&&!memcmp(sec+1,"CD001",5)) return 0; }
    cd=-1; return -1; }
static u8 *read_extent(u32 lba,u32 size){ u32 n=(size+2047)/2048; u8 *b=kmalloc(n*2048+16); if(!b) return 0; if(atapi_read(cd,lba,n,b)){ kfree(b); return 0; } return b; }
static int name_eq(const u8 *r,const char *want){ int l=r[32]; const u8 *nm=r+33; int i=0; for(;i<l&&want[i];i++) if(tolower(nm[i])!=tolower(want[i])) return 0; return want[i]==0&&(i==l||nm[i]==';'||nm[i]=='.'); }
/* копирует все файлы каталога /dir (в корне диска) в BKFS; возвращает число файлов */
int iso_load_dir(const char *dir){
    if(cd<0) return -1; static u8 sec[2048]; if(rd(16,sec)) return -1;
    u32 rext=*(u32*)(sec+156+2), rsz=*(u32*)(sec+156+10); u8 *root=read_extent(rext,rsz); if(!root) return -1;
    u32 dext=0,dsz=0; for(u32 o=0;o<rsz;){ u8 *r=root+o; if(!r[0]){ o=(o+2048)&~2047u; continue; } if((r[25]&2)&&r[32]>1&&name_eq(r,dir)){ dext=*(u32*)(r+2); dsz=*(u32*)(r+10); break; } o+=r[0]; }
    kfree(root); if(!dext) return -2; u8 *d=read_extent(dext,dsz); if(!d) return -1; int cnt=0;
    for(u32 o=0;o<dsz;){ u8 *r=d+o; if(!r[0]){ o=(o+2048)&~2047u; continue; }
        if(!(r[25]&2)&&r[32]>1){ char nm[40]; int l=r[32]; if(l>38) l=38; int k=0; for(int i=0;i<l&&r[33+i]!=';';i++) nm[k++]=tolower(r[33+i]); if(k&&nm[k-1]=='.') k--; nm[k]=0;
            u32 ext=*(u32*)(r+2),sz=*(u32*)(r+10); u8 *f=read_extent(ext,sz); if(f){ if(!fs_write(nm,f,sz)) cnt++; kfree(f); } }
        o+=r[0]; }
    kfree(d); return cnt; }
