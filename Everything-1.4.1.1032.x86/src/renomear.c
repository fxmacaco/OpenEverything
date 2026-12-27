/* Renomear varios, Mover para e Copiar para avancados (005170a0, 005159e0, 00514bb0, 00514f40, 00513870, 00513350, 005131a0).
   Os formatos sao tratados em UTF-8, byte a byte, como no original. */
#include "dlg.h"
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
WCHAR *title15(const WCHAR *t);
typedef struct { char *p; int n,cap; } SB;
typedef struct { WCHAR *name,*path; u32 attr; } RF;
typedef struct { int mode; BOOL cli,drop,guard,ext; Item **it; RF *f; int nf; char **l; int *ln,nl; HWND o,n,tip; WCHAR *last; HICON ic; } RN;
static void sadd(SB *b,const char *s,int n){ if(b->n+n+1>b->cap){ b->cap=(b->n+n)*2+64; b->p=mem_realloc(b->p,b->cap); } CopyMemory(b->p+b->n,s,n); b->n+=n; b->p[b->n]=0; }
static void sch(SB *b,char c){ sadd(b,&c,1); }
static void sst(SB *b,const char *s){ int n=0; while(s[n]) n++; sadd(b,s,n); }
static char *u8of(const WCHAR *s,int n,int *o){ char *p=w_to_utf8(s,n,o); return p; }
static int clen(const char *s){ u8 c=(u8)*s; int k=(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1; for(int i=1;i<k;i++) if(((u8)s[i]&0xc0)!=0x80) return 1; return k; }
static int cp(const char *s,int k){ const u8 *p=(const u8*)s; return k==1?p[0]:k==2?(p[0]&31)<<6|(p[1]&63):k==3?(p[0]&15)<<12|(p[1]&63)<<6|(p[2]&63):0x10000|(p[0]&7)<<18|(p[1]&63)<<12|(p[2]&63)<<6|(p[3]&63); }
static BOOL mdia,mcase; /* 1.5: "Match diacritics" e "Match case" */
static int semd(int x){ return x<128||x>65535?x:fold_mark[x]; }
static BOOL ceq(const char *a,int la,const char *b,int lb){ int x=cp(a,la),y=cp(b,lb);   if(x<65536) x=fold_win[x]; if(y<65536) y=fold_win[y]; return x==y; }
/* 005132a0: o resto do formato casa daqui? */
static BOOL tail(const char *s,const char *f,BOOL cs){ if(!*f) return FALSE; for(;*f;){ if(*f=='%'){ char c=f[1]; if(c=='%'){ if(*s!='%') return FALSE; s++; f+=2; } else { if(c>='0'&&c<='9') return TRUE; if(!c) break; f+=2; } } else if(!cs){ int a=clen(s),b=clen(f); if(!*s||!ceq(s,a,f,b)) return FALSE; s+=a; f+=b; } else { if(*f!=*s) return FALSE; s++; f++; } } return !*s; }
static int root8(const char *s){ if(*s&&s[1]==':') return 2; const char *p=s; if(*s=='\\'&&s[1]=='\\'){ p=s+2; char c=*p; if(c){ for(;;){ p++; BOOL q=c=='\\'; c=*p; if(q) break; if(!c) return (int)(p-s); } while(*p&&*p!='\\') p++; } return (int)(p-s); } for(;*p&&*p!=':';p++) ; if(!*p) return 0; p++; if(p[0]=='/'&&p[1]=='/') p+=2; while(*p&&*p!='/') p++; return (int)(p-s); }
static BOOL eat(const char **s,const char *k){ const char *p=*s; for(;*k;k++,p++){ char c=*p; if(c>='A'&&c<='Z') c+=32; if(c!=*k) return FALSE; } *s=p; return TRUE; }
/* 00513350: formato novo com $funcoes() */
static const char *expand(SB *o,const char **cap,const int *cl,const char *s,int d){
 while(*s){ if(*s==')'&&d>0) return s+1; if(*s=='$'){ s++; if(*s=='('||*s==')'||*s=='$'){ sch(o,*s++); continue; } if(d>=16) continue;
   int k=eat(&s,"pathpart(")||eat(&s,"parent(")?1:eat(&s,"strippath(")||eat(&s,"filenamepart(")?2:eat(&s,"striproot(")?3:eat(&s,"uppercase(")?4:eat(&s,"lowercase(")?5:eat(&s,"titlecase(")?6:0; if(!k) continue;
   SB b={0}; sst(&b,""); s=expand(&b,cap,cl,s,d+1); const char *p=b.p,*q=b.p;
   if(k==1){ for(;*p;p++) if(*p=='\\'||*p=='/') q=p; sadd(o,b.p,(int)(q-b.p)); } else if(k==2){ for(;*p;p++) if(*p=='\\'||*p=='/') q=p+1; sst(o,q); } else if(k==3){ p+=root8(p); if(*p=='\\'||*p=='/') p++; sst(o,p); }
   else { WCHAR *w=utf8_to_w(b.p,b.n); if(k==4) CharUpperW(w); else if(k==5) CharLowerW(w); else { BOOL in=FALSE; for(WCHAR *c=w;*c;c++){ *c=(WCHAR)(ULONG_PTR)(in?CharLowerW((LPWSTR)(ULONG_PTR)*c):CharUpperW((LPWSTR)(ULONG_PTR)*c)); if(*c!='\'') in=*c!='_'&&((*c>='a'&&*c<='z')||(*c>='A'&&*c<='Z')||(*c>='0'&&*c<='9')||(*c&0x80)); } } int n; char *u=u8of(w,-1,&n); sst(o,u); mem_free(u); mem_free(w); }
   mem_free(b.p); }
  else if(*s=='%'){ s++; if(*s=='%'){ sch(o,'%'); s++; } else if(*s<'0'||*s>'9'){ if(!*s) return s; s++; } else { int i=*s++-'0'; if(cap[i]) sadd(o,cap[i],cl[i]); } }
  else sch(o,*s++); }
 return s; }
/* 00513870 */
static void novo15(SB *o,const char **cap,const int *cl,const char *s){ while(*s){ if(*s!='%'){ sch(o,*s++); continue; } s++; if(*s=='%') sch(o,*s++); else if(*s>='0'&&*s<='9'){ if(cap[*s-'0']) sadd(o,cap[*s-'0'],cl[*s-'0']); s++; } else sch(o,'%'); } }
/* 1.5: sem %0..%9 o formato antigo e' um texto a procurar; todas as ocorrencias sao trocadas */
static BOOL troca15(SB *o,const char *nm,const char *f,const char *nf){ SB p={0}; sst(&p,""); BOOL ac=FALSE; const char *cap[10]={0}; int cl[10]={0}; for(;*f;f++) if(*f=='%'&&f[1]) sch(&p,*++f); else sch(&p,*f); o->n=0; sst(o,""); while(*nm){ const char *s=nm,*q=p.p; while(*q&&*s){ int a=clen(s),b=clen(q); if(!ceq(s,a,q,b)) break; s+=a; q+=b; } if(p.n&&!*q){ ac=TRUE; novo15(o,cap,cl,nf); nm=s; } else { int a=clen(nm); sadd(o,nm,a); nm+=a; } } mem_free(p.p); return ac; }
static BOOL apply(SB *o,const char *nm,const char *f,BOOL cs,const char *nf){
 const char *cap[10]={0},*s=nm; int cl[10]={0}; o->n=0; sst(o,"");
 while(*f){ if(*f=='%'){ char c=f[1]; if(c=='%'){ if(*s!='%') goto no; s++; f+=2; } else if(c>='0'&&c<='9'){ int n=0; f+=2; cap[c-'0']=s; while(s[n]&&!tail(s+n,f,cs)) n++; cl[c-'0']=n; s+=n; } else { if(!c) break; f+=2; } }
  else if(!cs){ int a=clen(s),b=clen(f); if(!*s||!ceq(s,a,f,b)) goto no; s+=a; f+=b; } else { if(*s!=*f) goto no; s++; f++; } }
 if(!*s){ expand(o,cap,cl,nf,0); return TRUE; }
no: o->n=0; sst(o,nm); return FALSE; }
/* 005131a0 */
static BOOL apply_rx(SB *o,const char *nm,Regex *r,const char *nf){ BOOL ac=FALSE; o->n=0; sst(o,""); WCHAR *w=utf8_to_w(nm,-1),*f=utf8_to_w(nf,-1); int L=wlen(w),s=0; WBuf b={0}; wb_str(&b,L""); int c[20]; if(r) while(s<L){ if(!rx_exec(r,w+s,L-s,s!=0,c)||c[0]<0||c[1]<1) break; ac=TRUE; wb_add(&b,w+s,c[0]); for(const WCHAR *p=f;*p;p++){ if(*p=='\\'){ p++; if(!*p) break; if(*p>='0'&&*p<='9'){ int k=(*p-'0')*2; if(c[k]>=0&&c[k+1]>0) wb_add(&b,w+s+c[k],c[k+1]-c[k]); continue; } } wb_chr(&b,*p); } s+=c[1]; } wb_add(&b,w+s,L-s); int n; char *u=u8of(b.p,b.n,&n); sst(o,u); mem_free(u); wb_free(&b); mem_free(w); mem_free(f); return ac; }
static HWND fmt_ed(HWND h,int id){ HWND e=GetDlgItem(h,id);  return e; }
static int dtext(HWND h,int id,char **o){ WCHAR *t=dl_text(h,id); int n; *o=u8of(t,-1,&n); mem_free(t); return n; }
/* 005139d0 */
/* o ponto da extensao, ou 0 */
static char *ponto(char *s){ char *p=0; for(;*s;s++) if(*s=='\\') p=0; else if(*s=='.') p=s; return p; }
static void formula(RN *r,int i,SB *o){ BOOL tem=FALSE; for(const char *p=o->p;*p&&!tem;p++) tem=*p=='$'||*p=='<'||*p=='['||*p=='&'; if(!tem) return; if(!r->it) r->it=mem_zalloc((r->nf+1)*sizeof *r->it); Item *t=0; if(i<r->nf){ if(!r->it[i]){ WCHAR *f=*r->f[i].path?wfmt(L"%s\\%s",r->f[i].path,r->f[i].name):wdup(r->f[i].name); r->it[i]=item_solto(f); mem_free(f); } t=r->it[i]; } WCHAR *w=utf8_to_w(o->p,-1),*e=q_ren(w,t,i+1,r->nl); int n; char *u=u8of(e,-1,&n); o->n=0; sst(o,u); mem_free(u); mem_free(e); mem_free(w); }
static void preview(RN *r,HWND h){ char *f,*g; dtext(h,0x3ea,&f); dtext(h,0x3ef,&g); BOOL cs=dl_get(h,0x3f2),rx=dl_get(h,0x3f3); Regex *x=0; if(rx){ WCHAR *w=utf8_to_w(f,-1); x=rx_new(w,wlen(w),cs); mem_free(w); } SB o={0},q={0}; sst(&q,""); mdia=1; mcase=cs; BOOL ex=0; for(int i=0;i<r->nl;i++){ char *p=0,c=0; if(ex&&(p=ponto(r->l[i]))) c=*p,*p=0; BOOL ok=rx?apply_rx(&o,r->l[i],x,g):apply(&o,r->l[i],f,cs,g);  if(p){ *p=c; sst(&o,p); } if(i) sst(&q,"\r\n"); sst(&q,o.p); } if(x) rx_free(x); WCHAR *w=utf8_to_w(q.p,q.n); SetDlgItemTextW(h,0x3f1,w); SendDlgItemMessageW(h,0x3f1,EM_SETMODIFY,0,0); mem_free(w); mem_free(o.p); mem_free(q.p); mem_free(f); mem_free(g); }
/* 00513f30 */
static void lines(RN *r){ for(int i=0;i<r->nl;i++) mem_free(r->l[i]); mem_free(r->l); mem_free(r->ln); r->l=0; r->ln=0; r->nl=0; int n=GetWindowTextLengthW(r->o); WCHAR *t=mem_alloc((n+1)*2),*p=t; GetWindowTextW(r->o,t,n+1); int cap=0; for(;;){ WCHAR *q=p; while(*q&&!(*q==13&&q[1]==10)) q++; if(r->nl==cap){ cap=cap?cap*2:256; r->l=mem_realloc(r->l,cap*sizeof *r->l); r->ln=mem_realloc(r->ln,cap*4); } WCHAR *x=wndup(p,(int)(q-p)); int m; r->l[r->nl]=u8of(x,-1,&m); for(m=0;r->l[r->nl][m];m++) ; r->ln[r->nl++]=m; mem_free(x); p=*q?q+2:q; if(!*p) break; } mem_free(t); }
/* 005141e0 */
static BOOL oneext(RN *r,int a,int z){ for(int i=0;i<r->nl;i++){ const char *s=r->l[i],*d=s; while(*d&&*d!='.') d++; if(!*d||d-s<=a||s+r->ln[i]-d<=z) return FALSE; for(d++;*d;d++) if(*d=='.') return FALSE; } return TRUE; }
static void ph(SB *a,SB *b,int n,BOOL rx,BOOL dot){ char c=(char)('0'+n); if(rx){ sst(a,dot?"\\.(.*?)":"(.*?)"); if(dot) sch(b,'.'); sch(b,'\\'); sch(b,c); } else { if(dot){ sch(a,'.'); sch(b,'.'); } sch(a,'%'); sch(a,c); sch(b,'%'); sch(b,c); } }
static void lit(SB *a,SB *b,const char *p,int n,BOOL rx){ char c=*p; if(!rx){ if((c=='$'||c=='('||c==')')){ sch(a,c); sch(b,'$'); sch(b,c); } else if(c=='%'){ sst(a,"%%"); sst(b,"%%"); } else { sadd(a,p,n); sadd(b,p,n); } return; }
 for(const char *s="$()*+.?[\\^{|";*s;s++) if(c==*s){ sch(a,'\\'); sch(a,c); if(c=='\\') sst(b,"\\\\"); else sadd(b,p,n); return; } sadd(a,p,n); sadd(b,p,n); }
/* 00514f40: formato antigo e novo a partir do que ha em comum nos nomes */
static void generate(RN *r,HWND h){ BOOL rx=dl_get(h,0x3f3); SB a={0},b={0}; sst(&a,""); sst(&b,""); if(rx) sch(&a,'^'); int mn=0,mx=0,sf=0,k=1,ph1=0,lp=0; for(int i=0;i<r->nl;i++){ int n=r->ln[i]; if(!mn||n<mn) mn=n; if(n>mx) mx=n; } const char *f=r->l[0]; int fl=r->ln[0];
 while(mn&&sf!=mn){ const u8 *e=(const u8*)f+fl-sf; int s=1; if(e[-1]&0x80) s=mn>=sf+2&&(e[-2]&0xe0)==0xc0?2:mn>=sf+3&&(e[-3]&0xf0)==0xe0?3:mn>=sf+4&&(e[-4]&0xf8)==0xf0?4:1; BOOL ok=TRUE; for(int i=1;i<r->nl&&ok;i++) for(int j=0;j<s;j++) if((u8)r->l[i][r->ln[i]-sf-j-1]!=e[-1-j]) ok=FALSE; if(!ok) break; sf+=s; }
 mx-=sf; mn-=sf;
 for(int p=0;p!=mn&&p<mn;){ u8 c=(u8)f[p]; int s=1,m=0; if(c&0x80) s=(c&0xe0)==0xc0&&p+2<=mn?2:(c&0xf0)==0xe0&&p+3<=mn?3:(c&0xf8)==0xf0&&p+4<=mn?4:1; BOOL ok=TRUE; for(int j=0;j<s&&ok;j++){ for(int i=1;i<r->nl;i++) if(r->l[i][p+j]!=f[p+j]){ ok=FALSE; break; } if(ok) m++; } (void)m;
  if(ok){ lp=p; lit(&a,&b,f+p,s,rx); ph1=0; } else if(!ph1){ ph(&a,&b,k,rx,FALSE); ph1=1; if(++k==10) break; } p+=s; }
 if(mn!=mx&&!ph1){ ph(&a,&b,k,rx,FALSE); ph1=1; k++; } if(k!=10&&ph1&&oneext(r,lp,sf)) ph(&a,&b,k,rx,TRUE);
 for(int i=0;i<sf;i++) lit(&a,&b,f+fl-sf+i,1,rx); if(rx) sch(&a,'$'); WCHAR *w=utf8_to_w(a.p,a.n); SetDlgItemTextW(h,0x3ea,w); mem_free(w); w=utf8_to_w(b.p,b.n); SetDlgItemTextW(h,0x3ef,w); mem_free(w); mem_free(a.p); mem_free(b.p); }
/* 00514100: OK so com a mesma quantidade de linhas */
static void gerar(RN *r,HWND h){ { generate(r,h); return; } char **l=mem_alloc((r->nl+1)*sizeof *l),**a=r->l; int *n=mem_alloc((r->nl+1)*sizeof *n),*b=r->ln; for(int i=0;i<r->nl;i++){ char *p=ponto(a[i]); int k=p?(int)(p-a[i]):b[i]; l[i]=mem_alloc(k+1); CopyMemory(l[i],a[i],k); l[i][k]=0; n[i]=k; } r->l=l; r->ln=n; generate(r,h); for(int i=0;i<r->nl;i++) mem_free(l[i]); mem_free(l); mem_free(n); r->l=a; r->ln=b; }
static void okst(RN *r,HWND h){ int a=(int)SendMessageW(r->o,EM_GETLINECOUNT,0,0),b=(int)SendMessageW(r->n,EM_GETLINECOUNT,0,0); if(r->nf){ WCHAR t[17]; t[0]=16; if(a==r->nf+1&&!SendMessageW(r->o,EM_GETLINE,a-1,(LPARAM)t)) a--; t[0]=16; if(b==r->nf+1&&!SendMessageW(r->n,EM_GETLINE,b-1,(LPARAM)t)) b--; } dl_en(h,IDOK,a==r->nf&&b==r->nf); }
static void mv(HWND h,int id,int x,int y,int w,int c){ SetWindowPos(GetDlgItem(h,id),0,S(x),S(y),S(w),S(c),SWP_NOZORDER|SWP_NOACTIVATE); }
/* 00514bb0 */
static void lay(RN *r,HWND h){ RECT c; GetClientRect(h,&c); int g=GetSystemMetrics(SM_CXVSCROLL); SetWindowPos(GetDlgItem(h,0x3f4),0,c.right-g,c.bottom-g,g,g,SWP_NOZORDER|SWP_NOACTIVATE); int W=c.right*96/dpi-24,H=c.bottom*96/dpi-24,A=r->mode==1?1386:1630,l=dl_mx(h,0,A,A+2,0)+6,b=dl_mx(h,51,4,172,0)+24;
 if(H<177) H=177; if(W<b*2+6) W=b*2+6; int q=(H-177)/2;
 mv(h,0x3e8,12,12,W,15); mv(h,0x3ec,12,30,W,q); mv(h,0x3e9,12,q+39,l,15); mv(h,0x3ea,l+12,q+37,W-l-29,21); mv(h,0x3eb,W-11,q+36,23,23); mv(h,0x3ee,12,q+68,l,15); mv(h,0x3ef,l+12,q+66,W-l-29,21); mv(h,0x3f0,W-11,q+65,23,23); mv(h,0x3f2,12,q+94,dl_tw(h,T(1572))+22,15); mv(h,0x3f3,12,q+115,dl_tw(h,T(1574))+22,15); mv(h,0x3ed,12,q+136,W,15); mv(h,0x3f1,12,q+154,W,q); mv(h,IDCANCEL,W-b+12,H-11,b,23); mv(h,IDOK,W+(3-b)*2,H-11,b,23); }
/* 00514280: seta dos botoes */
static HICON arrow(void){ int s=dpi*16/96,q=s/4,o=q/2,x=s/2-1+o,k=1,B=(s+15)/16*2; u8 *m=mem_alloc(B*s); u32 *c=mem_zalloc(s*s*4),z=GetSysColor(COLOR_BTNTEXT); FillMemory(m,B*s,0xff); z=0xff000000|(z&255)<<16|(z&0xff00)|((z>>16)&255); int y=x-o; for(int i=0;i<q;i++,x--,y--,k+=2) for(int j=0;j<k;j++){ m[(y+j)*B+x/8]^=1<<(7-x%8); c[(y+j)*s+x]=z; } ICONINFO n={TRUE,0,0,CreateBitmap(s,s,1,1,m),CreateBitmap(s,s,1,32,c)}; HICON r=CreateIconIndirect(&n); DeleteObject(n.hbmMask); DeleteObject(n.hbmColor); mem_free(m); mem_free(c); return r; }
/* 00514ac0 */
static void olds(RN *r){ WBuf b={0}; wb_str(&b,L""); for(int i=0;i<r->nf;i++){ if(i) wb_str(&b,L"\r\n"); if(r->mode!=1&&*r->f[i].path){ wb_str(&b,r->f[i].path); wb_chr(&b,'\\'); } wb_str(&b,r->f[i].name); } SetWindowTextW(r->o,b.p); wb_free(&b); }
static void ttip(RN *r,HWND h,int id,int t){ if(!r->tip) return; TOOLINFOW i={0}; i.cbSize=TTTOOLINFOW_V1_SIZE; i.uFlags=TTF_IDISHWND|TTF_SUBCLASS; i.hwnd=h; i.uId=(UINT_PTR)GetDlgItem(h,id); i.lpszText=(WCHAR*)T(t); SendMessageW(r->tip,TTM_DELTOOLW,0,(LPARAM)&i); SendMessageW(r->tip,TTM_ADDTOOLW,0,(LPARAM)&i); }
static void tips(RN *r,HWND h){ BOOL x=dl_get(h,0x3f3); int A=r->mode==1?1386:1630; ttip(r,h,0x3ea,x?1576:A+1); ttip(r,h,0x3ef,x?1577:A+3); }
/* 00514520 / 00514720 */
static void put(HWND h,int id,const WCHAR *a,const WCHAR *z){ HWND e=fmt_ed(h,id); if(!z) SendMessageW(e,EM_REPLACESEL,TRUE,(LPARAM)a); else { DWORD s,n; WCHAR *t=dl_text(h,id); SendMessageW(e,EM_GETSEL,(WPARAM)&s,(LPARAM)&n); WCHAR *m=wndup(t+s,n-s),*w=wfmt(L"%s%s%s",a,m,z); SendMessageW(e,EM_REPLACESEL,TRUE,(LPARAM)w); mem_free(t); mem_free(m); mem_free(w); SendMessageW(e,EM_GETSEL,(WPARAM)&s,(LPARAM)&n); SendMessageW(e,EM_SETSEL,0,n-1); SendMessageW(e,EM_SETSEL,n-1,n-1); } SetFocus(e); }
static void mk(HMENU m,int id,const WCHAR *t){ AppendMenuW(m,id?MF_STRING:MF_SEPARATOR,id,t); }
static void popup(RN *r,HWND h,int id){ BOOL nw=id==0x3f0,rx=dl_get(h,0x3f3); HMENU m=CreatePopupMenu();
 if(rx&&!nw){ static const short K[]={0x413,1593,0x414,1594,0,0,0x415,1595,0x416,1596,0x417,1597,0x418,1598,0x419,1599,0x41a,1600,0,0,0x41b,1601,0x41c,1602,0x41d,1603,0x41e,1604,0x41f,1605,0,0,0x420,1606,-1}; for(const short *k=K;*k>=0;k+=2) mk(m,*k,*k?T(k[1]):0); }
 else { if(nw&&r->mode!=1){ mk(m,0x3ff,T(1592)); mk(m,0,0); } if(rx){ mk(m,0x421,T(1607)); for(int i=1;i<10;i++){ WCHAR *t=wfmt(T(1608),i,i); mk(m,0x421+i,t); mem_free(t); } mk(m,0,0); mk(m,0x42b,T(1604)); mk(m,0,0); mk(m,0x420,T(1609)); }
  else { for(int i=1;i<10;i++){ WCHAR *t=wfmt(T(nw?1612:1610),i,i); mk(m,(nw?0x3ff:0x3f4)+i,t); mem_free(t); } mk(m,0,0); if(!nw) mk(m,0x3fe,T(1611)); else { for(int i=0;i<6;i++) mk(m,0x40d+i,T(1613+i)); mk(m,0,0); for(int i=0;i<4;i++) mk(m,0x409+i,T(1619+i)); } } }
 RECT q; GetWindowRect(GetDlgItem(h,id),&q); SetForegroundWindow(h); TrackPopupMenu(m,0,q.left,q.bottom,0,h,0); PostMessageW(h,WM_NULL,0,0); DestroyMenu(m); }
static void rsave(RN *r,HWND h){ WINDOWPLACEMENT p={sizeof p}; GetWindowPlacement(h,&p); RECT c=p.rcNormalPosition; int k=r->mode==1?I_rename_x:r->mode==2?I_advanced_move_to_x:I_advanced_copy_to_x; iv[k]=c.left; iv[k+1]=c.top; iv[k+2]=c.right-c.left; iv[k+3]=c.bottom-c.top; iv[k+4]=dl_get(h,0x3f2); iv[k+5]=dl_get(h,0x3f3);
 }
static void mkdirs(const WCHAR *f){ WCHAR *d=wdup(f); int n=wlen(d); while(n>0&&d[n-1]!='\\') n--; if(n) d[n-1]=0; else *d=0; if(*d){ DWORD a=GetFileAttributesW(d); if(a==INVALID_FILE_ATTRIBUTES||!(a&16)){ for(WCHAR *p=d;*p;p++) if(*p=='\\'||*p=='/'){ *p=0; CreateDirectoryW(d,0); *p='\\'; } CreateDirectoryW(d,0); } } mem_free(d); }
static BOOL go(RN *r,HWND h){ int n=GetWindowTextLengthW(r->n); WCHAR *t=mem_alloc((n+2)*2),*p=t; GetWindowTextW(r->n,t,n+1); t[n]=t[n+1]=0; BOOL ok=TRUE;
 if(r->mode!=1){ WBuf a={0},b={0}; for(int i=0;i<r->nf;i++){ if(*r->f[i].path){ wb_str(&a,r->f[i].path); wb_chr(&a,'\\'); } wb_str(&a,r->f[i].name); wb_chr(&a,0); } wb_chr(&a,0); for(;*p;p++) if(*p==13&&p[1]==10){ wb_chr(&b,0); p++; } else wb_chr(&b,*p); wb_chr(&b,0); wb_chr(&b,0); SHFILEOPSTRUCTW s={0}; s.hwnd=h; s.wFunc=r->mode==3?FO_COPY:FO_MOVE; s.pFrom=a.p; s.pTo=b.p; s.fFlags=FOF_MULTIDESTFILES|FOF_ALLOWUNDO|FOF_NOCONFIRMMKDIR; if(!SHFileOperationW(&s)&&!s.fAnyOperationsAborted){
  } wb_free(&a); wb_free(&b); mem_free(t); return TRUE; }
 for(int i=0;*p&&i<=r->nf;i++){ WCHAR *q=p; while(*q&&!(*q==13&&q[1]==10)) q++; WCHAR *l=wndup(p,(int)(q-p)); p=*q?q+2:q; if(i<r->nf&&*l){ const WCHAR *d=r->f[i].path; WCHAR *a=wfmt(L"%s\\%s",d,r->f[i].name),*b,x[2048]; b=l[0]&&l[1]==':'?wdup(l):l[0]=='\\'&&l[1]=='\\'?wdup(l):l[0]=='\\'?wfmt(L"%c%c%s",d[0],d[1],l):wfmt(L"%s\\%s",d,l); if(GetFullPathNameW(b,2048,x,0)&&wlen(x)<2047){ mem_free(b); b=wdup(x); }
   while(ok&&lstrcmpW(a,b)){ mkdirs(b); if(MoveFileExW(a,b,MOVEFILE_COPY_ALLOWED)){ DWORD at=GetFileAttributesW(b); SHChangeNotify(at!=INVALID_FILE_ATTRIBUTES&&(at&16)?SHCNE_RENAMEFOLDER:SHCNE_RENAMEITEM,SHCNF_PATHW,a,b);
    break; } WCHAR *e=wfmt(T(1394),GetLastError(),a,b); int z=MessageBoxW(h,e,T(1385),MB_YESNOCANCEL|MB_ICONERROR); mem_free(e); if(z==IDCANCEL) ok=FALSE; else if(z!=IDYES) break; } mem_free(a); mem_free(b); } mem_free(l); if(!ok) break; }
 mem_free(t); return ok; }
static void addf(RN *r,const WCHAR *f){ int n=wlen(f),k=n; while(k>0&&f[k-1]!='\\') k--; r->f=mem_realloc(r->f,(r->nf+1)*sizeof(RF)); RF *x=&r->f[r->nf++]; x->name=wdup(f+k); x->path=wndup(f,k?k-1:0); x->attr=0; }
static void reset(RN *r,HWND h){ r->guard=TRUE; olds(r); lines(r); if(r->it){ mem_free(r->it); r->it=0; } gerar(r,h); r->guard=FALSE; preview(r,h); okst(r,h); }
static WNDPROC oed; static LRESULT CALLBACK fproc(HWND e,UINT m,WPARAM a,LPARAM b){
 if((m==WM_KEYDOWN||m==WM_SYSKEYDOWN)&&a==VK_F1&&GetKeyState(VK_CONTROL)>=0&&GetKeyState(VK_SHIFT)>=0&&GetKeyState(VK_MENU)>=0&&dl_get(GetParent(e),0x3f3)){ dlg_text(GetParent(e),931,932); return 0; } return CallWindowProcW(oed,e,m,a,b); }
static const WCHAR *const OI[]={L"(.*?)",L"(.*)",L".",L"*",L"+",L"^",L"$",L"\\b",L"[",L"[^",L"|",L"\\",L"("},*const FN[]={L"$pathpart(",L"$strippath(",L"$striproot(",L"$uppercase(",L"$lowercase(",L"$titlecase("},*const LT[]={L"%%",L"$$",L"$(",L"$)"};
static int rcmd(Dlg *d,int id,int c){ RN *r=d->u; HWND h=d->h; if(!id){ if(c==WM_SIZE) lay(r,h); return 1; }
 switch(id){
 case IDOK: if(go(r,h)){ rsave(r,h); d->done=1; } return 1; case IDCANCEL: rsave(r,h); d->done=2; return 1;
 case 0x3eb: case 0x3f0: popup(r,h,id); return 1; case 0x3ec: if(c==EN_CHANGE){ if(!r->guard){ lines(r); preview(r,h); okst(r,h); } } return 1; case 0x3f1: if(c==EN_CHANGE&&!r->guard) okst(r,h); return 1; case 0x3ea: case 0x3ef: if(c==EN_CHANGE&&!r->guard) preview(r,h); return 1;
 case 0x3f2: preview(r,h); return 1; case 0x3f3: tips(r,h); r->guard=TRUE; gerar(r,h); r->guard=FALSE; preview(r,h); return 1; case 0x420: dlg_text(h,931,932); return 1;
 case 0x3ff: { WCHAR *t=pick_folder(h,1591); if(t){ BOOL rx=dl_get(h,0x3f3); WBuf b={0}; for(WCHAR *p=t;*p;p++){ if(rx?*p=='\\':(*p=='%'||(*p=='$'))) wb_chr(&b,*p); else if(!rx&&(*p=='('||*p==')')) wb_chr(&b,'$'); wb_chr(&b,*p); } wb_str(&b,L""); put(h,0x3ef,b.p,0); wb_free(&b); mem_free(t); } return 1; } }
 WCHAR v[3]={'%',0,0}; if(id>=0x3f5&&id<=0x3fd){ v[1]=(WCHAR)('1'+id-0x3f5); put(h,0x3ea,v,0); } else if(id==0x3fe) put(h,0x3ea,L"%%",0); else if(id>=0x400&&id<=0x408){ v[1]=(WCHAR)('1'+id-0x400); put(h,0x3ef,v,0); } else if(id>=0x409&&id<=0x40c) put(h,0x3ef,LT[id-0x409],0); else if(id>=0x40d&&id<=0x412) put(h,0x3ef,FN[id-0x40d],L")");
 else if(id>=0x413&&id<=0x41f) put(h,0x3ea,OI[id-0x413],id==0x41b||id==0x41c?L"]":id==0x41f?L")":0); else if(id>=0x421&&id<=0x42a){ v[0]='\\'; v[1]=(WCHAR)('0'+id-0x421); put(h,0x3ef,v,0); } else if(id==0x42b) put(h,0x3ef,L"\\",0); return 1; }
static INT_PTR rmsg(Dlg *d,UINT m,WPARAM a,LPARAM b){ (void)b; RN *r=d->u; if(m!=WM_DROPFILES||!r->drop) return 0; HDROP q=(HDROP)a; int n=DragQueryFileW(q,0xffffffff,0,0); if(n){ for(int i=0;i<n;i++){ int L=DragQueryFileW(q,i,0,0); WCHAR *t=mem_alloc((L+1)*2); DragQueryFileW(q,i,t,L+1); addf(r,t); mem_free(t); } reset(r,d->h); } DragFinish(q); return 1; }
/* mode: 1 renomear, 2 mover, 3 copiar; w=0: linha de comando, aceita arquivos arrastados */
void dlg_rename(Win *w,int mode,WCHAR **files,int n){ if(!iv[mode==1?I_allow_rename:mode==2?I_allow_cut:I_allow_copy]) return; RN r={0}; r.mode=mode; r.cli=!w; r.drop=0; for(int i=0;i<n;i++) addf(&r,files[i]);
 Dlg d={0}; d.u=&r; d.cmd=rcmd; d.msg=rmsg; HWND own=w?w->h:0,h;
 h=dl_open(&d,own,T(mode==1?1385:mode==2?1566:1565),512,-459);
 d.minw=0; int k=mode==1?I_rename_x:mode==2?I_advanced_move_to_x:I_advanced_copy_to_x,A=mode==1?1386:1630; if(iv[k+2]>0&&iv[k+3]>0){ RECT c={iv[k],iv[k+1],iv[k]+iv[k+2],iv[k+1]+iv[k+3]}; if(MonitorFromRect(&c,MONITOR_DEFAULTTONULL)) SetWindowPos(h,0,c.left,c.top,c.right-c.left,c.bottom-c.top,SWP_NOZORDER|SWP_NOACTIVATE); }
 r.ic=arrow(); r.guard=TRUE; dl_raw(h,0,L"Static",T(A+2),0x5600000c,0x3ee,0,0,0,0); dl_ed(h,0x3ef,L"",0,0,0,0); dl_btn(h,0x3f0,4,0,0,0,BS_ICON); SetDlgItemTextW(h,0x3f0,L">"); dl_chk(h,0x3f2,iv[k+4],1572,0,0,0); dl_chk(h,0x3f3,iv[k+5],1574,0,0,0); dl_raw(h,0,L"Static",T(A+6),0x5600000c,0x3ed,0,0,0,0); r.n=dl_ed(h,0x3f1,L"",0x301004,0,0,0); SendMessageW(r.n,EM_LIMITTEXT,0x7ffffffe,0); dl_btn(h,IDOK,4,0,0,0,0); dl_btn(h,IDCANCEL,172,0,0,0,0);
 dl_raw(h,0,L"ScrollBar",L"",0x56000010,0x3f4,0,0,0,0); dl_raw(h,0,L"Static",T(A+4),0x5600000c,0x3e8,0,0,0,0); r.o=dl_ed(h,0x3ec,L"",0x301004,0,0,0); SendMessageW(r.o,EM_LIMITTEXT,0x7ffffffe,0); dl_raw(h,0,L"Static",T(A),0x5600000c,0x3e9,0,0,0,0); dl_ed(h,0x3ea,L"",0,0,0,0); dl_btn(h,0x3eb,4,0,0,0,BS_ICON); SetDlgItemTextW(h,0x3eb,L">"); for(int i=0;i<2;i++) SendDlgItemMessageW(h,i?0x3eb:0x3f0,BM_SETIMAGE,IMAGE_ICON,(LPARAM)r.ic); for(int i=0;i<2;i++) oed=(WNDPROC)SetWindowLongPtrW(GetDlgItem(h,i?0x3ea:0x3ef),GWLP_WNDPROC,(LONG_PTR)fproc);
 if(iv[I_tooltips]){ r.tip=CreateWindowExW(0,TOOLTIPS_CLASSW,L"",0x80000003,0,0,0,0,h,0,inst,0); tip_larg(r.tip); SendMessageW(r.tip,TTM_SETDELAYTIME,TTDT_AUTOPOP,MAKELPARAM(32767,0)); ttip(&r,h,0x3ec,A+5); ttip(&r,h,0x3f2,1573); ttip(&r,h,0x3f3,1575); ttip(&r,h,0x3f1,A+7);  tips(&r,h); } lay(&r,h); reset(&r,h);
 HWND e=fmt_ed(h,0x3ef); d.foc=e; WCHAR *t=dl_text(h,0x3ef),*x=0; if(mode!=1){ for(WCHAR *p=t;*p;p++) if(*p=='\\') x=p; } else if(iv[I_rename_select_filepart_only]!=2){ for(WCHAR *p=t;*p;p++) if(*p=='.') x=p; } d.sel=x?(int)(x-t)+1:0; mem_free(t); if(r.drop) DragAcceptFiles(h,TRUE);
 dl_run(&d,own); for(int i=0;i<r.nf;i++){ mem_free(r.f[i].name); mem_free(r.f[i].path); } mem_free(r.f); for(int i=0;i<r.nl;i++) mem_free(r.l[i]); mem_free(r.l); mem_free(r.ln); DestroyIcon(r.ic); }
