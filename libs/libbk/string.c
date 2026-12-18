#include "libbk.h"
void *memcpy(void *d, const void *s, size_t n){
    void *r=d;
    if(n>=16){ size_t w=n>>2; __asm__ volatile("rep movsl":"+D"(d),"+S"(s),"+c"(w)::"memory"); n&=3; }
    u8 *a=d; const u8 *b=s; while(n--) *a++=*b++; return r; }
void *memmove(void *d, const void *s, size_t n){
    u8 *a=d; const u8 *b=s;
    if(a<b){ while(n--) *a++=*b++; } else { a+=n; b+=n; while(n--) *--a=*--b; }
    return d; }
void *memset(void *d, int c, size_t n){
    void *r=d; u8 *p=d;
    if(n>=16){ u32 v=(u8)c; v|=v<<8; v|=v<<16; size_t w=n>>2; __asm__ volatile("rep stosl":"+D"(p),"+c"(w):"a"(v):"memory"); n&=3; }
    while(n--) *p++=(u8)c; return r; }
int memcmp(const void *a,const void *b,size_t n){ const u8 *x=a,*y=b; while(n--){ if(*x!=*y) return *x-*y; x++; y++; } return 0; }
size_t strlen(const char *s){ size_t n=0; while(s[n]) n++; return n; }
int strcmp(const char *a,const char *b){ while(*a && *a==*b){a++;b++;} return (u8)*a-(u8)*b; }
int strncmp(const char *a,const char *b,size_t n){ while(n && *a && *a==*b){a++;b++;n--;} return n?(u8)*a-(u8)*b:0; }
char *strcpy(char *d,const char *s){ char *r=d; while((*d++=*s++)); return r; }
char *strncpy(char *d,const char *s,size_t n){ size_t i=0; for(;i<n&&s[i];i++) d[i]=s[i]; for(;i<n;i++) d[i]=0; return d; }
char *strcat(char *d,const char *s){ strcpy(d+strlen(d),s); return d; }
char *strchr(const char *s,int c){ for(;*s;s++) if(*s==(char)c) return (char*)s; return c==0?(char*)s:0; }
int isdigit(int c){ return c>='0'&&c<='9'; }
int isspace(int c){ return c==' '||c=='\t'||c=='\n'||c=='\r'; }
int toupper(int c){ return (c>='a'&&c<='z')?c-32:c; }
int tolower(int c){ return (c>='A'&&c<='Z')?c+32:c; }
int atoi(const char *s){ int sg=1,v=0; while(isspace(*s)) s++; if(*s=='-'){sg=-1;s++;} else if(*s=='+') s++; while(isdigit(*s)) v=v*10+(*s++-'0'); return v*sg; }
