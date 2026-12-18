/* inflate (raw deflate) — компактная реализация по схеме Марка Адлера (puff) */
#include "pk.h"
#define MAXB 15
struct st { const u8 *in; u32 inlen,incnt,bitbuf; int bitcnt; u8 *out; u32 outlen,outcnt; int err; };
struct hf { short count[MAXB+1]; short symbol[320]; };
static int bits(struct st *s,int need){ u32 v=s->bitbuf; while(s->bitcnt<need){ if(s->incnt>=s->inlen){ s->err=1; return 0; } v|=(u32)s->in[s->incnt++]<<s->bitcnt; s->bitcnt+=8; }
    s->bitbuf=v>>need; s->bitcnt-=need; return (int)(v&((1u<<need)-1)); }
static int decode(struct st *s,const struct hf *h){ int code=0,first=0,index=0;
    for(int len=1;len<=MAXB;len++){ code|=bits(s,1); if(s->err) return -1; int count=h->count[len]; if(code-count<first) return h->symbol[index+(code-first)]; index+=count; first+=count; first<<=1; code<<=1; }
    return -10; }
static int construct(struct hf *h,const short *length,int n){ short offs[MAXB+1]; int left=1;
    for(int l=0;l<=MAXB;l++) h->count[l]=0; for(int i=0;i<n;i++) h->count[length[i]]++; if(h->count[0]==n) return 0;
    for(int l=1;l<=MAXB;l++){ left<<=1; left-=h->count[l]; if(left<0) return left; }
    offs[1]=0; for(int l=1;l<MAXB;l++) offs[l+1]=offs[l]+h->count[l];
    for(int i=0;i<n;i++) if(length[i]) h->symbol[offs[length[i]]++]=i; return left; }
static const short lens[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const short lext[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const short dists[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const short dext[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static int codes(struct st *s,const struct hf *lc,const struct hf *dc){
    for(;;){ int sym=decode(s,lc); if(sym<0) return sym;
        if(sym<256){ if(s->outcnt>=s->outlen) return 1; s->out[s->outcnt++]=sym; }
        else if(sym>256){ sym-=257; if(sym>=29) return -10; int len=lens[sym]+bits(s,lext[sym]); sym=decode(s,dc); if(sym<0) return sym;
            u32 dist=dists[sym]+bits(s,dext[sym]); if(s->err) return -1; if(dist>s->outcnt) return -11; if(s->outcnt+len>s->outlen) return 1;
            while(len--){ s->out[s->outcnt]=s->out[s->outcnt-dist]; s->outcnt++; } }
        else return 0; } }
static int dynamic(struct st *s){
    static const short order[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15}; short lengths[320]; struct hf lc,dc;
    int nlen=bits(s,5)+257,ndist=bits(s,5)+1,ncode=bits(s,4)+4; if(nlen>286||ndist>30) return -3; int i;
    for(i=0;i<ncode;i++) lengths[order[i]]=bits(s,3); for(;i<19;i++) lengths[order[i]]=0;
    if(construct(&lc,lengths,19)!=0) return -4; int idx=0;
    while(idx<nlen+ndist){ int sym=decode(s,&lc); if(sym<0) return sym; if(sym<16) lengths[idx++]=sym;
        else { int len=0; if(sym==16){ if(!idx) return -5; len=lengths[idx-1]; sym=3+bits(s,2); } else if(sym==17) sym=3+bits(s,3); else sym=11+bits(s,7);
            if(idx+sym>nlen+ndist) return -6; while(sym--) lengths[idx++]=len; } }
    if(lengths[256]==0) return -9;
    int e=construct(&lc,lengths,nlen); if(e&&(e<0||nlen!=lc.count[0]+lc.count[1])) return -7;
    e=construct(&dc,lengths+nlen,ndist); if(e&&(e<0||ndist!=dc.count[0]+dc.count[1])) return -8;
    return codes(s,&lc,&dc); }
static int fixed(struct st *s){ short l[288]; struct hf lc,dc; int i; for(i=0;i<144;i++) l[i]=8; for(;i<256;i++) l[i]=9; for(;i<280;i++) l[i]=7; for(;i<288;i++) l[i]=8;
    construct(&lc,l,288); for(i=0;i<30;i++) l[i]=5; construct(&dc,l,30); return codes(s,&lc,&dc); }
/* возвращает число записанных байт или <0 при ошибке */
int inflate_raw(const u8 *in,u32 inlen,u8 *out,u32 outlen){
    struct st s={in,inlen,0,0,0,out,outlen,0,0}; int last,e;
    do{ last=bits(&s,1); int type=bits(&s,2); if(s.err) return -1;
        if(type==0){ s.bitbuf=0; s.bitcnt=0; if(s.incnt+4>s.inlen) return -2; u32 len=s.in[s.incnt]|(s.in[s.incnt+1]<<8); s.incnt+=4;
            if(s.incnt+len>s.inlen||s.outcnt+len>s.outlen) return -2; memcpy(s.out+s.outcnt,s.in+s.incnt,len); s.incnt+=len; s.outcnt+=len; e=0; }
        else if(type==1) e=fixed(&s); else if(type==2) e=dynamic(&s); else return -3;
        if(e) return e<0?e:-20; }while(!last);
    return (int)s.outcnt; }
