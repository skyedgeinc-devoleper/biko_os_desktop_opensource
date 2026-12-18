#include "libbk.h"
static void put(char *b,size_t n,size_t *pos,char c){ if(*pos+1<n) b[*pos]=c; (*pos)++; }
static void putnum(char *b,size_t n,size_t *pos,u32 v,int base,int width,int zero,int neg,int upper){
    char t[34]; int l=0; const char *dg=upper?"0123456789ABCDEF":"0123456789abcdef";
    if(!v) t[l++]='0'; while(v){ t[l++]=dg[v%base]; v/=base; }
    int pad=width-l-(neg?1:0);
    if(neg && zero) put(b,n,pos,'-');
    while(pad-->0) put(b,n,pos,zero?'0':' ');
    if(neg && !zero) put(b,n,pos,'-');
    while(l) put(b,n,pos,t[--l]);
}
int vsnprintf(char *b,size_t n,const char *f,va_list ap){
    size_t pos=0;
    for(;*f;f++){
        if(*f!='%'){ put(b,n,&pos,*f); continue; }
        f++; int zero=0,width=0,left=0;
        if(*f=='-'){left=1;f++;}
        if(*f=='0'){zero=1;f++;}
        while(isdigit(*f)) width=width*10+(*f++-'0');
        if(*f=='l') f++;
        switch(*f){
        case 'd': case 'i': { i32 v=va_arg(ap,i32); putnum(b,n,&pos,v<0?-(u32)v:(u32)v,10,width,zero,v<0,0); } break;
        case 'u': putnum(b,n,&pos,va_arg(ap,u32),10,width,zero,0,0); break;
        case 'x': putnum(b,n,&pos,va_arg(ap,u32),16,width,zero,0,0); break;
        case 'X': putnum(b,n,&pos,va_arg(ap,u32),16,width,zero,0,1); break;
        case 'p': put(b,n,&pos,'0'); put(b,n,&pos,'x'); putnum(b,n,&pos,va_arg(ap,u32),16,8,1,0,0); break;
        case 'c': put(b,n,&pos,(char)va_arg(ap,int)); break;
        case 's': { const char *s=va_arg(ap,const char*); if(!s) s="(null)"; int l=(int)strlen(s);
                    if(!left) for(int i=l;i<width;i++) put(b,n,&pos,' ');
                    while(*s) put(b,n,&pos,*s++);
                    if(left) for(int i=l;i<width;i++) put(b,n,&pos,' '); } break;
        case '%': put(b,n,&pos,'%'); break;
        case 0: f--; break;
        default: put(b,n,&pos,'%'); put(b,n,&pos,*f); }
    }
    if(n) b[pos<n?pos:n-1]=0;
    return (int)pos;
}
int snprintf(char *b,size_t n,const char *f,...){ va_list ap; va_start(ap,f); int r=vsnprintf(b,n,f,ap); va_end(ap); return r; }
