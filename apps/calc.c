// BKAP: name=Calculator color=0x7C3AED glyph==
/* Калькулятор */
#include "bkap.h"
typedef struct { char ent[24]; double acc; int op,fresh,err; } calc_t;
static double parse(const char *s){ int neg=0; double v=0,f=0.1; if(*s=='-'){neg=1;s++;} while(isdigit(*s)) v=v*10+(*s++-'0'); if(*s=='.'){ s++; while(isdigit(*s)){ v+=(*s++-'0')*f; f/=10; } } return neg?-v:v; }
static void fmt(double v,char *o){ int neg=v<0; if(neg) v=-v; if(v>=2e9){ strcpy(o,"Overflow"); return; }
    u32 ip=(u32)v; u32 fr=(u32)((v-ip)*1e6+0.5); if(fr>=1000000){ ip++; fr-=1000000; } char t[24]; int n=0;
    if(fr){ snprintf(t,sizeof t,"%06u",fr); int l=6; while(l>0&&t[l-1]=='0') l--; t[l]=0; n=snprintf(o,24,"%s%u.%s",neg&&(ip||fr)?"-":"",ip,t); } else n=snprintf(o,24,"%s%u",neg&&ip?"-":"",ip); (void)n; }
static void apply(calc_t *c){ double b=parse(c->ent),a=c->acc;
    switch(c->op){ case '+':a+=b;break; case '-':a-=b;break; case '*':a*=b;break; case '/': if(b==0){ c->err=1; return; } a/=b; break; default:a=b; }
    c->acc=a; fmt(a,c->ent); }
static void press(calc_t *c,int k){
    if(c->err&&k!='C'){ return; }
    if(isdigit(k)){ if(c->fresh){ c->ent[0]=0; c->fresh=0; } int l=strlen(c->ent); if(!strcmp(c->ent,"0")){ l=0; } if(l<14){ c->ent[l]=k; c->ent[l+1]=0; } }
    else if(k=='.'){ if(c->fresh){ strcpy(c->ent,"0"); c->fresh=0; } if(!strchr(c->ent,'.')) strcat(c->ent,"."); }
    else if(k=='+'||k=='-'||k=='*'||k=='/'){ if(!c->fresh||!c->op) apply(c); else c->acc=parse(c->ent); c->op=k; c->fresh=1; }
    else if(k=='='||k=='\n'){ apply(c); c->op=0; c->fresh=1; }
    else if(k=='C'||k==27){ memset(c,0,sizeof *c); strcpy(c->ent,"0"); }
    else if(k==8||k=='<'){ int l=strlen(c->ent); if(c->fresh) return; if(l>1) c->ent[l-1]=0; else strcpy(c->ent,"0"); }
    else if(k=='N'){ if(strcmp(c->ent,"0")){ if(c->ent[0]=='-') memmove(c->ent,c->ent+1,strlen(c->ent)); else { memmove(c->ent+1,c->ent,strlen(c->ent)+1); c->ent[0]='-'; } } }
    else if(k=='%'){ double v=parse(c->ent)/100; fmt(v,c->ent); } }
static const char *lab[5][4]={{"C","+/-","%","/"},{"7","8","9","*"},{"4","5","6","-"},{"1","2","3","+"},{"<","0",".","="}};
static const int keyc[5][4]={{'C','N','%','/'},{'7','8','9','*'},{'4','5','6','-'},{'1','2','3','+'},{'<','0','.','='}};
static void c_draw(window_t *w){
    calc_t *c=w->priv; gfx_rect(w->cx,w->cy,w->cw,w->ch,theme.bg);
    ui_panel(w->cx+10,w->cy+10,w->cw-20,70,RGB(0x1B,0x22,0x30)); const char *s=c->err?"Error":c->ent; int tw=gfx_text_w(s)*2; if(tw>w->cw-40) tw=w->cw-40;
    gfx_set_clip(w->cx+12,w->cy+12,w->cw-24,66); gfx_text_scaled(w->cx+w->cw-22-gfx_text_w(s)*2,w->cy+36,s,RGB(255,255,255),2); wm_clip_client(w);
    if(c->op) { char o[2]={c->op,0}; gfx_text(w->cx+18,w->cy+16,o,RGB(0x9C,0xA3,0xAF)); }
    for(int r=0;r<5;r++) for(int q=0;q<4;q++){ int x=w->cx+10+q*66,y=w->cy+92+r*58; int op=(q==3); ui_panel(x,y,60,52,op?theme.accent:theme.border); ui_panel(x+1,y+1,58,50,op?theme.accent:(r==0?RGB(0xD9,0xDD,0xE4):RGB(0xFF,0xFF,0xFF)));
        gfx_text_scaled(x+30-gfx_text_w(lab[r][q]),y+10,lab[r][q],op?RGB(255,255,255):theme.text,2); } }
static void c_mouse(window_t *w,int x,int y,int b,int pressed,int rel){ (void)b;(void)rel; if(!pressed) return;
    for(int r=0;r<5;r++) for(int q=0;q<4;q++) if(ui_in(x,y,10+q*66,92+r*58,60,52)){ press(w->priv,keyc[r][q]); wm_invalidate_client(w); } }
static void c_key(window_t *w,struct event *e){ int k=e->key; if(k=='c') k='C'; if(k=='='||k=='\n'||k==8||k==27||isdigit(k)||k=='.'||k=='+'||k=='-'||k=='*'||k=='/'||k=='C'||k=='%'){ press(w->priv,k); wm_invalidate_client(w); } }
static void c_close(window_t *w){ kfree(w->priv); }
window_t *bkap_main(const struct bk_api *a){ api=a; window_t *w=wm_create("Calculator",300,100,296,420,WF_FIXED); if(!w) return 0; calc_t *c=kmalloc(sizeof *c); memset(c,0,sizeof *c); strcpy(c->ent,"0");
    w->priv=c; w->icon_col=RGB(0x7C,0x3A,0xED); w->draw=c_draw; w->mouse=c_mouse; w->key=c_key; w->close=c_close; return w; }
