#include "pk.h"
/* BKFS: плоская файловая система в RAM; при установке на диск сохраняется в область LBA 2048.. */
fs_file_t fs_files[FS_MAX];
void fs_init(void){ memset(fs_files,0,sizeof fs_files); }
fs_file_t *fs_find(const char *n){ for(int i=0;i<FS_MAX;i++) if(fs_files[i].used&&!strcmp(fs_files[i].name,n)) return &fs_files[i]; return 0; }
fs_file_t *fs_create(const char *n){
    fs_file_t *f=fs_find(n); if(f) return f; if(!n[0]||strlen(n)>=32) return 0;
    for(int i=0;i<FS_MAX;i++) if(!fs_files[i].used){ f=&fs_files[i]; memset(f,0,sizeof *f); strcpy(f->name,n); f->used=1; return f; }
    return 0; }
int fs_write(const char *n,const void *d,u32 len){
    fs_file_t *f=fs_create(n); if(!f) return -1;
    if(len+1>f->cap){ u32 nc=(len+1+255)&~255u; u8 *nb=kmalloc(nc); if(!nb) return -1; if(f->data) kfree(f->data); f->data=nb; f->cap=nc; }
    if(len) memcpy(f->data,d,len); f->data[len]=0; f->size=len; return 0; }
int fs_remove(const char *n){ fs_file_t *f=fs_find(n); if(!f) return -1; if(f->data) kfree(f->data); memset(f,0,sizeof *f); return 0; }
int fs_count(void){ int c=0; for(int i=0;i<FS_MAX;i++) c+=fs_files[i].used; return c; }
u32 fs_bytes(void){ u32 b=0; for(int i=0;i<FS_MAX;i++) if(fs_files[i].used) b+=fs_files[i].size; return b; }
int fs_persist_dev(void){ if(!bootinfo->installed) return -1; for(int i=0;i<4;i++) if(ata_devs[i].present && ata_devs[i].sectors>FS_LBA+4200) return i; return -1; }
#define MAGIC 0x53464B42u   /* 'BKFS' */
int fs_save(void){ int d=fs_persist_dev(); if(d<0) return -1; return fs_save_dev(d); }
int fs_save_dev(int d){
    if(d<0||!ata_devs[d].present) return -1;
    u32 total=16; for(int i=0;i<FS_MAX;i++) if(fs_files[i].used) total+=36+((fs_files[i].size+3)&~3u);
    if(total>8*1024*1024-512||FS_LBA+(total+511)/512>ata_devs[d].sectors) return -2;
    u32 secs=(total+511)/512; u8 *b=kmalloc(secs*512); if(!b) return -3; memset(b,0,secs*512);
    u32 *h=(u32*)b; h[0]=MAGIC; h[1]=fs_count(); h[2]=total; u8 *p=b+16;
    for(int i=0;i<FS_MAX;i++) if(fs_files[i].used){ fs_file_t *f=&fs_files[i]; memcpy(p,f->name,32); *(u32*)(p+32)=f->size; memcpy(p+36,f->data,f->size); p+=36+((f->size+3)&~3u); }
    int r=ata_write(d,FS_LBA,secs,b); kfree(b); return r; }
int fs_load(void){
    int d=fs_persist_dev(); if(d<0) return -1;
    u8 hs[512]; if(ata_read(d,FS_LBA,1,hs)) return -2; u32 *h=(u32*)hs; if(h[0]!=MAGIC||h[2]<16||h[2]>8*1024*1024) return -3;
    u32 secs=(h[2]+511)/512; u8 *b=kmalloc(secs*512); if(!b) return -4; if(ata_read(d,FS_LBA,secs,b)){ kfree(b); return -2; }
    u32 cnt=((u32*)b)[1]; u8 *p=b+16;
    for(u32 i=0;i<cnt && (u32)(p-b)<h[2];i++){ char nm[32]; memcpy(nm,p,32); nm[31]=0; u32 sz=*(u32*)(p+32); fs_write(nm,p+36,sz); p+=36+((sz+3)&~3u); }
    kfree(b); return 0; }
