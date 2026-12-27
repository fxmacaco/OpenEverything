/* Plug-in host of 1.5: loads the DLLs of the Plugins folder and gives them the 234 functions
   that the original offers by name (table at 0x1404a1510, names at 0x1403f0b90).
   Each DLL exports only everything_plugin_proc(msg,data). */
#include "app.h"

typedef intptr_t ip; typedef uintptr_t up;
#define PTRMAX ((up)-1)
typedef struct { char *buf; up len,size; char st[260]; } U8B;      /* utf8_buf_t and ansi_buf_t */
typedef struct { WCHAR *buf; up len,size; WCHAR st[260]; } W16B;   /* wchar_buf_t */
typedef struct { u64 size,dc,dm,da; u32 attr; } Fd;                 /* fileinfo_fd_t */
typedef struct { const char *p; up n; } CStr;
Plug *plugs; int nplugs; static BOOL loaded,read_ok;
static HMODULE ws2; static HWND pw;
#define S(v) MulDiv(v,dpi,96)

/* ---- text buffers ---- */
static up sl(const char *s){ up n=0; if(s) while(s[n]) n++; return n; }
static void u_init(U8B *b){ b->buf=b->st; b->len=0; b->size=260; b->st[0]=0; }
static void u_kill(U8B *b){ if(b->buf!=b->st&&b->size) mem_free(b->buf); }
static void u_grow(U8B *b,up n){ if(n+1>b->size){ up z=n+1; char *p=mem_alloc(z); up k=b->len<n?b->len:n; if(k) CopyMemory(p,b->buf,k); u_kill(b); b->buf=p; b->size=z; } b->len=n; b->buf[n]=0; }
static void u_empty(U8B *b){ if(!b->size) u_init(b); b->len=0; b->buf[0]=0; }
static void u_setn(U8B *b,const char *s,up n){ if(n==PTRMAX) n=sl(s); char *t=0; if(s>=b->buf&&s<=b->buf+b->len&&b->size){ t=mem_alloc(n+1); CopyMemory(t,s,n); s=t; } u_grow(b,n); if(n) CopyMemory(b->buf,s,n); b->buf[n]=0; mem_free(t); }
static void u_set(U8B *b,const char *s){ u_setn(b,s?s:"",sl(s)); }
static void u_catn(U8B *b,const char *s,up n){ up l=b->len; u_grow(b,l+n); CopyMemory(b->buf+l,s,n); b->buf[l+n]=0; }
static void u_cat(U8B *b,const char *s){ u_catn(b,s?s:"",sl(s)); }
static void u_w(U8B *b,const WCHAR *w,int n){ int k; char *u=w_to_utf8(w?w:L"",n<0?wlen(w?w:L""):n,&k); u_setn(b,u,k); mem_free(u); }
static void u_wb(U8B *b,WBuf *w){ u_w(b,w->p?w->p:L"",w->n); wb_free(w); }
static WCHAR *W(const char *s){ return utf8_to_w(s?s:"",(int)sl(s)); }
static void a_set(U8B *b,const char *s){ WCHAR *w=W(s); int n=WideCharToMultiByte(CP_ACP,0,w,-1,0,0,0,0); u_grow(b,n>0?n-1:0); WideCharToMultiByte(CP_ACP,0,w,-1,b->buf,n,0,0); mem_free(w); }
static void w_init(W16B *b){ b->buf=b->st; b->len=0; b->size=260; b->st[0]=0; }
static void w_kill(W16B *b){ if(b->buf!=b->st&&b->size) mem_free(b->buf); }
static void w_set(W16B *b,const char *s){ WCHAR *w=W(s); up n=wlen(w); if(n+1>b->size){ w_kill(b); b->buf=w; b->size=n+1; } else { CopyMemory(b->buf,w,(n+1)*2); mem_free(w); } b->len=n; }

/* printf over UTF-8 text */
static void vfm(U8B *o,const char *f,va_list a){ u_empty(o); while(*f){ const char *q=f; while(*q&&*q!='%') q++; if(q>f){ u_catn(o,f,q-f); f=q; continue; } f++; if(*f=='%'){ u_catn(o,"%",1); f++; continue; }
  int left=0,zero=0,wd=0,pr=-1,big=0; for(;;f++) if(*f=='-') left=1; else if(*f=='0') zero=1; else if(*f!='+'&&*f!=' '&&*f!='#') break;
  if(*f=='*'){ wd=va_arg(a,int); f++; } else while(*f>='0'&&*f<='9') wd=wd*10+*f++-'0'; if(*f=='.'){ f++; pr=0; if(*f=='*'){ pr=va_arg(a,int); f++; } else while(*f>='0'&&*f<='9') pr=pr*10+*f++-'0'; }
  if(f[0]=='I'&&f[1]=='6'&&f[2]=='4'){ big=1; f+=3; } else if(f[0]=='l'&&f[1]=='l'){ big=1; f+=2; } else if(*f=='z'){ big=1; f++; } else if(*f=='l'||*f=='h') f++;
  char t[72]; const char *s=t; up n=0; int neg=0; WCHAR *w=0; char *u=0; char c=*f; if(!c) break; f++;
  if(c=='s'){ s=va_arg(a,const char*); if(!s) s="(null)"; n=sl(s); if(pr>=0&&n>(up)pr) n=pr; zero=0; }
  else if(c=='S'){ int k; w=va_arg(a,WCHAR*); u=w_to_utf8(w?w:L"",wlen(w?w:L""),&k); s=u; n=k; zero=0; }
  else if(c=='t'){ s=va_arg(a,const char*); n=va_arg(a,up); zero=0; } else if(c=='T'){ int k; w=va_arg(a,WCHAR*); u=w_to_utf8(w,(int)va_arg(a,up),&k); s=u; n=k; zero=0; }
  else if(c=='c'){ t[0]=(char)va_arg(a,int); n=1; zero=0; }
  else { u64 v; int b=c=='x'||c=='X'||c=='p'?16:10; if(c=='p'){ v=va_arg(a,u64); zero=1; wd=16; } else if(big) v=va_arg(a,u64); else if(c=='d'||c=='i') v=(u64)(i64)va_arg(a,int); else v=va_arg(a,u32);
    if((c=='d'||c=='i')&&(i64)v<0){ neg=1; v=0-v; } char *e=t+72,*p=e; do { int d=(int)(v%b); *--p=(char)(d<10?'0'+d:(c=='X'?'A':'a')+d-10); v/=b; } while(v); while(pr>e-p) *--p='0'; s=p; n=e-p; }
  int pad=wd-(int)n-neg; if(neg&&zero) u_catn(o,"-",1); if(!left) while(pad-->0) u_catn(o,zero?"0":" ",1); if(neg&&!zero) u_catn(o,"-",1); u_catn(o,s,n); if(left) while(pad-->0) u_catn(o," ",1); mem_free(u); } }
static void u_printf(U8B *b,const char *f,...){ U8B t; u_init(&t); va_list a; va_start(a,f); vfm(&t,f,a); va_end(a); u_setn(b,t.buf,t.len); u_kill(&t); }
static void u_vprintf(U8B *b,const char *f,va_list a){ U8B t; u_init(&t); vfm(&t,f,a); u_setn(b,t.buf,t.len); u_kill(&t); }
static void u_catf(U8B *b,const char *f,...){ U8B t; u_init(&t); va_list a; va_start(a,f); vfm(&t,f,a); va_end(a); u_catn(b,t.buf,t.len); u_kill(&t); }
static void dbv(u32 c,const char *f,va_list a){ if(!dbg_on) return; U8B t; u_init(&t); vfm(&t,f,a); WCHAR *w=W(t.buf); dbg(c,L"%s",w); mem_free(w); u_kill(&t); }
static void d_printf(const char *f,...){ va_list a; va_start(a,f); dbv(0,f,a); va_end(a); }
static void d_error(const char *f,...){ va_list a; va_start(a,f); dbv(0xffff0000,f,a); va_end(a); }
static void d_color(u32 c,const char *f,...){ va_list a; va_start(a,f); dbv(c,f,a); va_end(a); }
static void d_fatal(const char *file,int line,const char *fn,const char *f,...){ U8B t; u_init(&t); va_list a; va_start(a,f); vfm(&t,f,a); va_end(a); d_error("FATAL ERROR: %s(%d): %s: %s\n",file,line,fn,t.buf); WCHAR *w=W(t.buf); MessageBoxW(0,w,L"Everything",MB_ICONERROR); ExitProcess(1); }
static int d_verbose(void){ return dbg_verbose; }

/* ---- UTF-8 strings ---- */
static int asl(int c){ return c>='A'&&c<='Z'?c+32:c; }
static u32 cp(const char **pp,const char *e){ const u8 *s=(const u8*)*pp; up n=e?(up)(e-*pp):4; u32 c=*s; int k=1; if(c<128); else if((c&0xe0)==0xc0&&n>1&&s[1]) c=(c&31)<<6|(s[1]&63),k=2; else if((c&0xf0)==0xe0&&n>2&&s[1]&&s[2]) c=((c&15)<<6|(s[1]&63))<<6|(s[2]&63),k=3; else if((c&0xf8)==0xf0&&n>3&&s[1]&&s[2]&&s[3]) c=(((c&7)<<6|(s[1]&63))<<6|(s[2]&63))<<6|(s[3]&63),k=4; else c=0; *pp+=k; return c; }
static u32 lo(u32 c){ return c<65536?fold_case[c]:c; }
static int s_cmp(const char *a,const char *b){ while(*a&&*a==*b) a++,b++; return (u8)*a-(u8)*b; }
static int s_icmp(const char *a,const char *b){ for(;;){ if(!*a||!*b) return (u8)*a-(u8)*b; u32 x=lo(cp(&a,0)),y=lo(cp(&b,0)); if(x!=y) return x<y?-1:1; } }
static int s_icmpn(const char *a,up n,const char *b,up m){ const char *e=a+n,*g=b+m; for(;;){ if(a>=e) return b<g?-1:0; if(b>=g) return 1; u32 x=lo(cp(&a,e)),y=lo(cp(&b,g)); if(x!=y) return x<y?-1:1; } }
static int s_nice(const char *a,up n,const char *b,up m){ WCHAR *x=utf8_to_w(a,(int)n),*y=utf8_to_w(b,(int)m); int r=cmp_nn(x,wlen(x),y,wlen(y)); mem_free(x); mem_free(y); if(r) return r; for(;;){ if(!n) return m?-1:0; if(!m) return 1; if(*a!=*b) return (u8)*a-(u8)*b; a++; b++; n--; m--; } }
static int s_sla(const char *a,const char *b){ for(;*b;b++){ if(!*a) return -(int)(u8)*b; u32 c=lo(cp(&a,0)); if(c!=(u8)*b) return (int)c-(u8)*b; } return *a!=0; }
static char *s_dupn(const char *s,up n){ char *r=mem_alloc(n+1); CopyMemory(r,s,n); r[n]=0; return r; }
static char *s_dup(const char *s){ return s_dupn(s,sl(s)); }
static char *s_rep(char *o,const char *s){ char *r=s?s_dup(s):0; mem_free(o); return r; }
static char *s_repn(char *o,const char *s,up n){ char *r=s_dupn(s,n); mem_free(o); return r; }
static char *s_copy(char *d,const char *s){ while(*s) *d++=*s++; *d=0; return d; }
static const char *s_ext(const char *s){ const char *r=""; for(;*s;s++) if(*s=='.') r=s+1; else if(*s=='\\'||*s=='/') r=""; return r; }
static up plen(const char *s){ up n=0; for(up i=0;s[i];i++) if(s[i]=='\\'||s[i]=='/') n=i; return n; }
static void s_path(const char *s,U8B *o){ u_setn(o,s,plen(s)); }
static void s_ns(const char *s,U8B *o){ if(s[0]!='\\'||s[1]!='\\') u_printf(o,"\\\\?\\%s",s); else if((s[2]=='?'||s[2]=='.')&&s[3]=='\\') u_set(o,s); else u_printf(o,"\\\\?\\UNC\\%s",s+2); }
static int s_url(const char *s){ if(!*s||*s==':') return 0; for(;*s!=':';s++) if(!*s||!((asl(*s)>='a'&&asl(*s)<='z')||*s=='+'||*s=='-'||*s=='.')) return 0; return s[1]=='/'&&s[2]=='/'; }
static int s_check(const char **pp,const char *s){ const char *p=*pp; for(;*s;s++,p++) if(*p!=*s) return 0; *pp=p; return 1; }
static u64 s_pq(const char **pp){ u64 v=0; const char *p=*pp; while(*p>='0'&&*p<='9') v=v*10+*p++-'0'; *pp=p; return v; }
static u64 s_q(const char *s){ u64 v=0; if(s[0]=='0'&&(s[1]|32)=='x'){ for(s+=2;*s;s++){ int c=asl(*s); if(c>='0'&&c<='9') c-='0'; else if(c>='a'&&c<='f') c-='a'-10; else break; v=v*16+c; } return v; } int g=*s=='-'; if(g) s++; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; return g?0-v:v; }
static u32 s_d(const char *s){ return (u32)s_q(s); } static int s_i(const char *s){ return (int)(u32)s_q(s); }
static const char *s_ws(const char *s){ while(*s==' '||*s=='\t'||*s=='\r'||*s=='\n'||*s==11) s++; return s; }
static const char *s_item(const char *s,U8B *o,int semi){ if(!s||!*s){ u_empty(o); return 0; } U8B t; u_init(&t); while(*s&&*s!=','&&!(semi&&*s==';')){ if(*s=='"'){ s++; while(*s){ if(*s=='"'){ if(s[1]!='"'){ s++; break; } s++; } u_catn(&t,s,1); s++; } } else { u_catn(&t,s,1); s++; } } if(*s) s++; u_setn(o,t.buf,t.len); u_kill(&t); return s; }
static const char *s_csv(const char *s,U8B *o){ return s_item(s,o,1); }
/* items of a "C" list, separated by ; or , : quoted when needed, with C escapes inside the quotes */
static int hx(int c){ return c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1; }
static void u_cp(U8B *o,u32 c){ char t[4]; int n; if(c<0x80){ t[0]=(char)c; n=1; } else if(c<0x800){ t[0]=(char)(0xc0|c>>6); t[1]=(char)(0x80|(c&63)); n=2; } else if(c<0x10000){ t[0]=(char)(0xe0|c>>12); t[1]=(char)(0x80|(c>>6&63)); t[2]=(char)(0x80|(c&63)); n=3; } else { t[0]=(char)(0xf0|(c>>18&7)); t[1]=(char)(0x80|(c>>12&63)); t[2]=(char)(0x80|(c>>6&63)); t[3]=(char)(0x80|(c&63)); n=4; } u_catn(o,t,n); }
static const char *esc(const char *s,U8B *o){ static const char A[]="abefnrtv",B[]={7,8,27,12,10,13,9,11}; int c=*s; if(!c) return s; for(int i=0;i<8;i++) if(c==A[i]){ u_catn(o,B+i,1); return s+1; }
  if(c>='0'&&c<='7'){ u32 v=0; for(int i=0;i<3&&*s>='0'&&*s<='7';i++) v=v*8+*s++-'0'; u_cp(o,v); return s; } if(c=='x'){ int a=hx(s[1]),b; if(a<0) return s; s+=2; if((b=hx(*s))>=0){ a=a*16+b; s++; } char t=(char)a; u_catn(o,&t,1); return s; }
  if(c=='u'||c=='U'){ int n=c=='u'?4:8; u32 v=0; for(int i=1;i<=n;i++){ int a=hx(s[i]); if(a<0) return s; v=v*16+a; } u_cp(o,v); return s+n+1; } u_catn(o,s,1); return s+1; }
static const char *s_citem(const char *s,U8B *o){ if(!s||!*s){ u_empty(o); return 0; } U8B t; u_init(&t); int q=0; while(*s){ if(q&&*s=='\\') s=esc(s+1,&t); else if(*s=='"'){ q=!q; s++; } else { if(!q&&(*s==';'||*s==',')) break; u_catn(&t,s++,1); } } if(*s) s++; u_setn(o,t.buf,t.len); u_kill(&t); return s; }
static void u_citem(U8B *o,const char *s){ const char *p=s; while(*p&&*p!='"'&&*p!=';'&&*p!=','&&*p!='\r'&&*p!='\n') p++; if(!*p){ u_catn(o,s,p-s); return; } u_catn(o,"\"",1); for(;*s;s++){ const char *e=0; switch(*s){ case 7: e="\\a"; break; case 8: e="\\b"; break; case 9: e="\\t"; break; case 10: e="\\n"; break; case 11: e="\\v"; break; case 12: e="\\f"; break; case 13: e="\\r"; break; case '"': e="\\\""; break; case '\\': e="\\\\"; } if(e) u_catn(o,e,2); else u_catn(o,s,1); } u_catn(o,"\"",1); }
static const char *ip4(const char *s,u8 *o){ int v=0; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; *o=(u8)v; return *s=='.'?s+1:s; }
static void s_in4(const char *s,u8 *a){ ZeroMemory(a,16); for(int i=0;i<4;i++) s=ip4(s,a+4+i); *(u16*)a=2; }
static void s_in6(const char *s,u8 *a){ ZeroMemory(a,28); *(u16*)a=23; u16 v[8]={0}; int n=0,z=-1; if(*s=='[') s++; while(*s&&*s!=']'&&n<8){ if(*s==':'){ s++; if(*s==':'){ z=n; s++; } continue; } int k=0,c; u32 x=0; while((c=asl(*s))&&((c>='0'&&c<='9')||(c>='a'&&c<='f'))){ x=x*16+(c<='9'?c-'0':c-'a'+10); s++; k++; } if(!k) break; v[n++]=(u16)x; if(s[0]==':'&&s[1]==':'){ z=n; s+=2; } } if(z>=0&&n<8){ int t=n-z; for(int i=0;i<t;i++) v[7-i]=v[n-1-i]; for(int i=z;i<8-t;i++) v[i]=0; } for(int i=0;i<8;i++){ a[8+i*2]=(u8)(v[i]>>8); a[9+i*2]=(u8)v[i]; } }
static int c_b64(int c){ return c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1; }
static int c_hex(int v){ return v<10?'0'+v:'A'+v-10; } static int c_ws(int c){ return c==' '||(c>=9&&c<=11)||c==13; } static int c_dig(int c){ return c>='0'&&c<='9'; }

/* ---- formats ---- */
static void f_qword(U8B *b,u64 v){ WBuf w={0}; wb_commas(&w,v); u_wb(b,&w); }
static void f_size(U8B *b,u64 v){ WBuf w={0}; if(v!=~0ull) fmt_size(v,iv[I_size_format],&w); u_wb(b,&w); }
static void f_time(U8B *b,u64 v){ WBuf w={0}; fmt_date(v,&w); u_wb(b,&w); }
static void f_html(U8B *b,const char *s){ U8B t; u_init(&t); for(;*s;s++) switch(*s){ case '&': u_cat(&t,"&amp;"); break; case '<': u_cat(&t,"&lt;"); break; case '>': u_cat(&t,"&gt;"); break; case '"': u_cat(&t,"&quot;"); break; default: u_catn(&t,s,1); } u_setn(b,t.buf,t.len); u_kill(&t); }
static void f_title(U8B *b,const char *prog,const char *search,const char *fmt){ (void)prog; Win *w=mem_zalloc(sizeof *w); w->search=W(search); WCHAR *f=W(fmt),*r=fmt_expand_str(f,w,0,1); u_w(b,r?r:f,-1); mem_free(r); mem_free(f); mem_free(w->search); mem_free(w); }
static void f_canon(U8B *b){ char *s=b->buf; if((s[0]=='\\'&&s[1]=='\\'&&s[2]=='.'&&s[3]=='\\')||(s[0]=='/'&&s[1]=='/'&&s[2]=='.'&&s[3]=='/')) s+=4; char *d=s,*p=s,sp=0; for(;;){ char *q=p,nx=0; while(*q&&*q!='\\'&&*q!='/') q++; nx=*q; int k=0; while(p+k<q&&p[k]=='.') k++;
  if(k&&p+k==q){ for(int i=1;i<k;i++){ if(d>b->buf){ while(d>b->buf&&d[-1]!='\\'&&d[-1]!='/') d--; if(d>b->buf) d--; } else nx=0; } } else { if(sp) *d++=sp; MoveMemory(d,p,q-p); d+=q-p; } if(!*q){ *d=0; b->len=d-b->buf; return; } p=q+1; sp=nx; } }
static void f_join(U8B *b,const char *p,const char *f){ U8B t; u_init(&t); up n=sl(p); if(!n) u_set(&t,f); else if(!*f) u_set(&t,p); else { if(*f=='\\'||*f=='/') f++; u_setn(&t,p,n); if(p[n-1]!='\\'&&p[n-1]!='/'){ char c='\\'; for(up i=0;i<n;i++) if(p[i]=='/'){ c='/'; break; } else if(p[i]=='\\') break; u_catn(&t,&c,1); } u_cat(&t,f); } u_setn(b,t.buf,t.len); u_kill(&t); }
static void f_peer(U8B *b,up s){ int (WINAPI *g)(up,void*,int*)=(void*)GetProcAddress(ws2,"getpeername"); u8 a[28]={0}; int n=28; if(!g||g(s,a,&n)){ u_empty(b); return; } if(*(u16*)a==2){ u_printf(b,"%u.%u.%u.%u",a[4],a[5],a[6],a[7]); return; } if(*(u16*)a!=23){ u_empty(b); return; }
  u_set(b,"["); int k=0; while(k<8&&!a[8+k*2]&&!a[9+k*2]) k++; if(k) u_cat(b,"::"); for(int i=k;i<8;i++) u_catf(b,i>k?":%x":"%x",a[8+i*2]<<8|a[9+i*2]); u_cat(b,"]"); }
static void f_version(U8B *b){ u_set(b,"1.5.0.1424b (x64)"); } static int v_1(void){ return 1; } static int v_5(void){ return 5; } static int v_0(void){ return 0; } static int v_b(void){ return 1424; }

/* ---- localization: the ids are the ones of the program's text table ---- */
static char **loc,**loce; static int locid=-1;
static const char *l_get(int i){ if(i<0||i>=NSTR) return ""; if(locid!=lang_id||!loc){ locid=lang_id; loc=mem_zalloc(NSTR*sizeof *loc); /* strings of the previous language stay: plug-ins may hold them */ } if(!loc[i]){ int n; const WCHAR *w=Traw(i); loc[i]=w_to_utf8(w,wlen(w),&n); } return loc[i]; }
static const char *l_en(int i){ if(i<0||i>=NSTR) return ""; if(!loce) loce=mem_zalloc(NSTR*sizeof *loce); if(!loce[i]) loce[i]=s_dup(EN[i]?EN[i]:""); return loce[i]; }
static void lsub(U8B *o,const char *t,const char *n1,const char *v1,const char *n2,const char *v2){ U8B r; u_init(&r); while(*t){ if(t[0]=='{'&&t[1]=='{'){ const char *e=t+2; while(*e&&!(e[0]=='}'&&e[1]=='}')) e++; if(*e){ up k=e-t-2; const char *v=0; if(k==sl(n1)&&!s_icmpn(t+2,k,n1,k)) v=v1; else if(n2&&k==sl(n2)&&!s_icmpn(t+2,k,n2,k)) v=v2; if(v){ u_cat(&r,v); t=e+2; continue; } } } u_catn(&r,t,1); t++; } u_setn(o,r.buf,r.len); u_kill(&r); }
static void l_sub1(int id,const char *n,const char *v,U8B *o){ lsub(o,l_get(id),n,v,0,0); }
static void l_sub2(int id,const char *n,const char *v,const char *n2,const char *v2,U8B *o){ lsub(o,l_get(id),n,v,n2,v2); }

/* ---- memory and small helpers ---- */
static void m_copy(void *d,const void *s,up n){ CopyMemory(d,s,n); } static void m_move(void *d,const void *s,up n){ MoveMemory(d,s,n); } static void m_zero(void *d,up n){ ZeroMemory(d,n); }
static up p_add(up a,up b){ return a+b<a?PTRMAX:a+b; } static up p_mul(up a){ return a>PTRMAX/sizeof(void*)?PTRMAX:a*sizeof(void*); }
static void o_sort(void **v,up n,int (*f)(const void*,const void*)){ ptr_sort(v,(int)n,f); }
static u64 o_now(void){ FILETIME f; GetSystemTimeAsFileTime(&f); return (u64)f.dwHighDateTime<<32|f.dwLowDateTime; }
static int o_local(SYSTEMTIME *o,u64 t){ FILETIME f={(DWORD)t,(DWORD)(t>>32)}; SYSTEMTIME u; return FileTimeToSystemTime(&f,&u)&&SystemTimeToTzSpecificLocalTime(0,&u,o); }

/* ---- files ---- */
static HANDLE o_open(const char *s){ WCHAR *w=W(s); HANDLE h=CreateFileW(w,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0); mem_free(w); return h; }
static int o_seek(HANDLE h,u64 p,int m){ LONG hi=(LONG)(p>>32); if(SetFilePointer(h,(LONG)p,&hi,m)==0xffffffff){ DWORD e=GetLastError(); if(e){ d_error("Seek failed %u %d %I64u\n",e,m,p); return 0; } } return 1; }
static void mkdirs(WCHAR *w){ for(WCHAR *p=w;*p;p++) if((*p=='\\'||*p=='/')&&p>w&&p[-1]!=':'){ WCHAR c=*p; *p=0; CreateDirectoryW(w,0); *p=c; } }
static void o_mkpath(const char *s){ if(!plen(s)) return; WCHAR *w=W(s); mkdirs(w); mem_free(w); }
/* relative names are joined to dir; %VARIABLES% are expanded */
static void o_full(U8B *o,const char *f,const WCHAR *dir){ WCHAR *w=W(f),x[2048]; if(!ExpandEnvironmentStringsW(w,x,2048)) wcpyn(x,w,2048); mem_free(w); if(!*x) u_w(o,dir,-1); else if(x[0]=='\\'||x[0]=='/'||x[1]==':') u_w(o,x,-1); else { WCHAR *j=wfmt(L"%s\\%s",dir,x); u_w(o,j,-1); mem_free(j); } f_canon(o); }
static void o_appdata(const char *f,U8B *o){ o_full(o,f,data_dir); }
static WCHAR *ldir(void){ static WCHAR *d; if(!d){ WCHAR p[MAX_PATH]; if(appdata&&SHGetSpecialFolderPathW(0,p,CSIDL_LOCAL_APPDATA,FALSE)) d=wfmt(L"%s\\Everything",p); else d=wdup(exe_dir); } return d; }
static int o_local_app(const char *f,U8B *o){ o_full(o,f,ldir()); return 1; }
static void o_local_make(const char *n,const char *e,U8B *o){ U8B t; u_init(&t); u_set(&t,n); if(instance&&*instance){ U8B i; u_init(&i); u_w(&i,instance,-1); u_catf(&t,"-%s",i.buf); u_kill(&i); } u_cat(&t,e); o_local_app(t.buf,o); u_kill(&t); }
static void o_label(const char *v,U8B *o){ WCHAR *w=W(v),b[MAX_PATH]=L""; if(GetVolumeInformationW(w,b,MAX_PATH,0,0,0,0,0)&&*b) u_w(o,b,-1); else { UINT t=GetDriveTypeW(w); u_set(o,l_get(t==DRIVE_REMOVABLE?885:t==DRIVE_REMOTE?0:884)); } mem_free(w); }
static int o_reg(HKEY r,const char *k,const char *n,U8B *o){ WCHAR *a=W(k),*b=n?W(n):0,t[2048]; DWORD z=sizeof t-2; HKEY h; int ok=0; if(!RegOpenKeyExW(r,a,0,KEY_READ,&h)){ if(!RegQueryValueExW(h,b,0,0,(BYTE*)t,&z)){ t[z/2]=0; u_w(o,t,-1); ok=1; } RegCloseKey(h); } mem_free(a); mem_free(b); return ok; }
/* text files: UTF-16 in either order, UTF-8 with or without mark, or the ANSI code page */
static up *o_text(const char *f){ WCHAR *w=W(f); u32 n; u8 *d=file_read(w,&n); mem_free(w); if(!d) return 0; char *t=0; up m=0; if(n>=2&&((d[0]==0xff&&d[1]==0xfe)||(d[0]==0xfe&&d[1]==0xff))){ int k=(n-2)/2,z; WCHAR *x=mem_alloc((k+1)*2); CopyMemory(x,d+2,k*2); if(d[0]==0xfe) for(int i=0;i<k;i++) x[i]=(WCHAR)(x[i]<<8|x[i]>>8); t=w_to_utf8(x,k,&z); m=z; mem_free(x); }
  else { u8 *s=d; m=n; if(n>=3&&d[0]==0xef&&d[1]==0xbb&&d[2]==0xbf) s+=3,m-=3; if(m&&!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,(char*)s,(int)m,0,0)){ int k=MultiByteToWideChar(CP_ACP,0,(char*)s,(int)m,0,0),z; WCHAR *x=mem_alloc((k+1)*2); MultiByteToWideChar(CP_ACP,0,(char*)s,(int)m,x,k); t=w_to_utf8(x,k,&z); m=z; mem_free(x); } else t=s_dupn((char*)s,m); }
  mem_free(d); up *r=mem_alloc(sizeof(up)+m+1); r[0]=m; CopyMemory(r+1,t,m); ((char*)(r+1))[m]=0; mem_free(t); return r; }
static u32 o_crc(const char *f){ HANDLE h=o_open(f); if(h==INVALID_HANDLE_VALUE) return 0; u32 c=~0u; u8 *b=mem_alloc(65536); DWORD k; while(ReadFile(h,b,65536,&k,0)&&k) for(DWORD i=0;i<k;i++){ c^=b[i]; for(int j=0;j<8;j++) c=c&1?c>>1^0xedb88320:c>>1; } mem_free(b); CloseHandle(h); return ~c; }
/* keeps the last max-delta bytes of a log, starting at a line */
static void o_shrink(const char *f,up mx,up dl){ if(!mx||!dl||dl>mx) return; WCHAR *w=W(f); WIN32_FILE_ATTRIBUTE_DATA a; if(GetFileAttributesExW(w,GetFileExInfoStandard,&a)&&((u64)a.nFileSizeHigh<<32|a.nFileSizeLow)>=mx){ up *t=o_text(f); if(t){ const char *p=(char*)(t+1); up n=t[0]; while(n){ while(n&&!(p[0]=='\r'&&p[1]=='\n')) p++,n--; if(!n) break; p+=2; n-=2; if(n<=mx-dl) break; } if(n){ WCHAR *q=wfmt(L"%s.tmp",w); HANDLE h=CreateFileW(q,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); DWORD k=0; if(h!=INVALID_HANDLE_VALUE){ BOOL ok=WriteFile(h,p,(DWORD)n,&k,0)&&k==n; CloseHandle(h); if(ok) MoveFileExW(q,w,MOVEFILE_REPLACE_EXISTING); else DeleteFileW(q); } mem_free(q); } mem_free(t); } } mem_free(w); }
/* output streams: 64 KB buffer over a file */
typedef struct { HANDLE h; int n,bad; u8 b[65536]; } Out;
static void ow(Out *o,const char *s,up n){ while(n){ if(o->n==65536||(o->n&&n>=65536)){ DWORD k; if(!WriteFile(o->h,o->b,o->n,&k,0)||(int)k!=o->n) o->bad=1; o->n=0; } int k=65536-o->n; if((up)k>n) k=(int)n; CopyMemory(o->b+o->n,s,k); o->n+=k; s+=k; n-=k; } }
static Out *o_out(const WCHAR *f,DWORD disp){ HANDLE h=CreateFileW(f,GENERIC_WRITE,FILE_SHARE_READ,0,disp,0,0); if(h==INVALID_HANDLE_VALUE) return 0; Out *o=mem_alloc(sizeof *o); o->h=h; o->n=o->bad=0; if(disp==OPEN_ALWAYS&&!o_seek(h,0,FILE_END)){ CloseHandle(h); mem_free(o); return 0; } return o; }
static Out *o_append(const char *f){ WCHAR *w=W(f); Out *o=o_out(w,OPEN_ALWAYS); mem_free(w); return o; }
static BOOL oclose(Out *o){ DWORD k; if(o->n&&(!WriteFile(o->h,o->b,o->n,&k,0)||(int)k!=o->n)) o->bad=1; CloseHandle(o->h); BOOL r=!o->bad; mem_free(o); return r; }
static void o_close(Out *o){ oclose(o); }
static int o_flush(Out *o){ DWORD k; if(o->n&&(!WriteFile(o->h,o->b,o->n,&k,0)||(int)k!=o->n)) o->bad=1; o->n=0; return !o->bad; }
static void o_printf(Out *o,const char *f,...){ U8B t; u_init(&t); va_list a; va_start(a,f); vfm(&t,f,a); va_end(a); ow(o,t.buf,t.len); u_kill(&t); }

/* ---- ini text given by the plug-in: one section, first key wins ---- */
typedef struct { char *s; } Ini;
static Ini *i_open(char *s,const char *sec){ Ini *i=mem_alloc(sizeof *i); i->s=0; for(char *p=s;*p;){ if(*p=='['){ const char *q=sec; char *r=p+1; while(*q&&asl(*r)==*q) q++,r++; if(!*q&&*r==']'){ while(*r&&*r!='\n') r++; i->s=r; break; } } while(*p&&*p!='\n') p++; if(*p) p++; } return i; }
static int i_find(Ini *i,const char *k,CStr *v){ for(const char *p=i->s;p&&*p;){ if(*p=='\n'){ p++; continue; } if(*p=='[') break; const char *a=p,*q=k; while(*q&&asl(*a)==*q) a++,q++; if(!*q&&*a=='='){ v->p=++a; while(*a&&*a!='\n'&&*a!='\r') a++; v->n=a-v->p; return 1; } while(*p&&*p!='\n') p++; } return 0; }

/* ---- plug-in settings (Plugins.ini, one section per DLL) ---- */
static PSet *pset_(PSet *s,const char *n){ for(;s;s=s->next) if(!s_cmp(s->k,n)) return s; return 0; }
static int g_int(PSet **l,const char *n,int d){ PSet *s=pset_(*l,n); return s?s_i(s->v):d; }
static char *g_str(PSet **l,const char *n,char *d){ PSet *s=pset_(*l,n); return s?s_rep(d,s->v):d; }
static void p_str(Out *o,const char *n,const char *v){ ow(o,n,sl(n)); ow(o,"=",1); ow(o,v?v:"",sl(v)); ow(o,"\r\n",2); }
static void p_int(Out *o,const char *n,int v){ o_printf(o,"%s=%d\r\n",n,v); }
static int c_geti(const char *k){ return k15has(k)?k15int(k):0; } static int c_seti(const char *k,int v){ k15seti(k,v); return 1; }

/* ---- threads, events and timers ---- */
typedef struct { HANDLE h; DWORD (WINAPI *f)(void*); void *p; } Thr;
static DWORD WINAPI thr(void *a){ Thr *t=a; CoInitialize(0); DWORD r=t->f(t->p); CoUninitialize(); return r; }
static Thr *t_new(DWORD (WINAPI *f)(void*),void *p){ Thr *t=mem_alloc(sizeof *t); t->f=f; t->p=p; t->h=CreateThread(0,0,thr,t,0,0); if(!t->h) d_fatal("plug15.c",__LINE__,"os_thread_create","failed to create thread %u",GetLastError()); return t; }
static void t_close(Thr *t){ WaitForSingleObject(t->h,INFINITE); CloseHandle(t->h); mem_free(t); }
static void t_cancel(Thr *t){ BOOL (WINAPI *c)(HANDLE)=(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"CancelSynchronousIo"); if(c) c(t->h); }
static HANDLE e_new(void){ HANDLE h=CreateEventW(0,TRUE,FALSE,0); if(!h) d_fatal("plug15.c",__LINE__,"os_event_create","CreateEvent FAILED %u",GetLastError()); return h; }
static int e_set(HANDLE h){ return WaitForSingleObject(h,0)==WAIT_OBJECT_0; }
/* interlocked_t: pointer-size value at the aligned address inside 16 bytes */
static volatile LONG64 *il(void *p){ return (volatile LONG64*)(((up)p+7)&~(up)7); }
static up i_get(void *p){ return (up)InterlockedCompareExchange64(il(p),0,0); } static void i_set(void *p,up v){ InterlockedExchange64(il(p),(LONG64)v); } static up i_inc(void *p){ return (up)InterlockedIncrement64(il(p)); } static up i_dec(void *p){ return (up)InterlockedDecrement64(il(p)); }
/* events posted to the program's thread; removing cancels what has not run yet */
typedef struct PEv { struct PEv *next; void (*f)(void*); void *p; } PEv; static PEv *pev; static CRITICAL_SECTION pcs; enum { WP_QUERY=WM_USER+1,WP_EVENT };
static void v_post(void (*f)(void*),void *p){ EnterCriticalSection(&pcs); PEv **q=&pev; while(*q&&((*q)->f!=f||(*q)->p!=p)) q=&(*q)->next; if(*q){ LeaveCriticalSection(&pcs); return; } PEv *e=mem_alloc(sizeof *e); e->next=0; e->f=f; e->p=p; *q=e; LeaveCriticalSection(&pcs); PostMessageW(pw,WP_EVENT,0,0); }
static int v_remove(void (*f)(void*),void *p){ int k=0; EnterCriticalSection(&pcs); for(PEv **q=&pev;*q;){ PEv *x=*q; if(x->f==f&&x->p==p){ *q=x->next; mem_free(x); k=1; } else q=&x->next; } LeaveCriticalSection(&pcs); return k; }
static void v_run(void){ EnterCriticalSection(&pcs); PEv *e=pev; if(e) pev=e->next; LeaveCriticalSection(&pcs); if(e){ e->f(e->p); mem_free(e); } }
typedef struct { void (*f)(void*); void *p; } PTim;
static PTim *tm_new(void (*f)(void*),void *p,u32 ms){ PTim *t=mem_alloc(sizeof *t); t->f=f; t->p=p; SetTimer(pw,(UINT_PTR)t,ms,0); return t; }
static void tm_del(PTim *t){ if(t){ KillTimer(pw,(UINT_PTR)t); mem_free(t); } }

/* ---- network ---- */
static HMODULE ws(void){ if(!ws2) ws2=LoadLibraryW(L"ws2_32.dll"); return ws2; }
static int n_err(void){ int (WINAPI *f)(void)=(void*)GetProcAddress(ws(),"WSAGetLastError"); return f?f():0; }
static int n_recv(up s,void *b,up n){ static int (WINAPI *f)(up,void*,int,int); if(!f) f=(void*)GetProcAddress(ws(),"recv"); return f(s,b,n>0x7fffffff?0x7fffffff:(int)n,0); }
static int n_send(up s,const void *b,up n){ static int (WINAPI *f)(up,const void*,int,int); if(!f) f=(void*)GetProcAddress(ws(),"send"); return f(s,b,n>0x7fffffff?0x7fffffff:(int)n,0); }
static int nopt(up s,int l,int o){ int (WINAPI *f)(up,int,int,const void*,int)=(void*)GetProcAddress(ws(),"setsockopt"); int v=1; return f(s,l,o,&v,4); }
static int xdef(const char *k,int d){ return k15has(k)?k15int(k):d; }
static void n_keep(up s){ if(!xdef("tcp_keepalive",1)) return; int (WINAPI *f)(up,DWORD,void*,DWORD,void*,DWORD,DWORD*,void*,void*)=(void*)GetProcAddress(ws(),"WSAIoctl"); u32 a[3]={1,(u32)xdef("tcp_keepalive_time",60)*1000,(u32)xdef("tcp_keepalive_interval",1)*1000}; DWORD r; if(f(s,0x98000004,a,12,0,0,&r,0,0)==-1){ d_error("failed to set SIO_KEEPALIVE_VALS %d\n",n_err()); if(nopt(s,0xffff,8)==-1) d_error("failed to set SO_KEEPALIVE %d\n",n_err()); } }
static void n_delay(up s){ if(xdef("tcp_nodelay",1)&&nopt(s,0xffff,1)==-1) d_error("failed to set TCP_NODELAY %d\n",n_err()); }
static int n_block(up s){ int (WINAPI *f)(up,long,u32*)=(void*)GetProcAddress(ws(),"ioctlsocket"); u32 v=1; if(!f(s,(long)0x8004667e,&v)) return 1; d_error("failed to set FIONBIO %d\n",n_err()); return 0; }

/* ---- index ---- */
static Db *b_ref(void){ return &db; } static void b_rel(Db *d){ (void)d; }
static int b_fsz(Db *d){ (void)d; return iv[I_index_folder_size]!=0; }
static Item *b_find(const char *f){ WCHAR *w=W(f); int n=wlen(w); if(n>1&&w[n-1]=='\\') w[n-1]=0; Item *i=db_find(&db,w); mem_free(w); return i; }
static void fd_(Item *x,Fd *f){ f->size=f->dc=f->dm=f->da=~0ull; f->attr=0; if(!x) return; if(x->folder){ if(iv[I_index_folder_size]){ db_fsizes(&db); f->size=x->size; } } else if(iv[I_index_size]) f->size=x->size; if(iv[I_index_date_created]&&x->dc) f->dc=x->dc; if(iv[I_index_date_modified]&&x->dm) f->dm=x->dm; if(iv[I_index_date_accessed]&&x->da) f->da=x->da; if(iv[I_index_attributes]) f->attr=x->attr; if(x->folder) f->attr|=16; }
static int b_file(Db *d,const char *f){ (void)d; Item *i=b_find(f); return i&&!i->folder; } static int b_folder(Db *d,const char *f){ (void)d; Item *i=b_find(f); return i&&i->folder; }
static int b_fd(Db *d,const char *f,Fd *o){ (void)d; Item *i=b_find(f); if(!i) return 0; fd_(i,o); return 1; }
/* folder listing: folders first, then files, both by name; "" lists the roots */
typedef struct { Item **v; int n,i; } Fnd;
static int fnext_(Fnd *h,U8B *o,Fd *f){ if(h->i>=h->n) return 0; Item *x=h->v[h->i++]; u_w(o,x->name,x->len); fd_(x,f); return 1; }
static Fnd *b_first(Db *d,const char *p,U8B *o,Fd *f){ (void)d; Item *b=0; if(*p&&!(b=b_find(p))) return 0; Fnd *h=mem_zalloc(sizeof *h); int c=0; for(int k=0;k<2;k++){ Vec *v=k?&db.files:&db.folders; int a=h->n; for(int i=0;i<v->n;i++){ Item *x=v->v[i]; if(x->dead||x->parent!=b) continue; if(h->n==c){ c=c*2+64; h->v=mem_realloc(h->v,c*sizeof *h->v); } h->v[h->n++]=x; } if(h->n>a+1) db_sort(h->v+a,h->n-a,S_NAME,TRUE); } if(!fnext_(h,o,f)){ mem_free(h->v); mem_free(h); return 0; } return h; }
static void b_fclose(Fnd *h){ mem_free(h->v); mem_free(h); } static up b_count(Fnd *h){ return h->n; }

/* property types: the position in the table of properties is the id */
#define NPT 0x1a8
static u16 ptype[NPT]; static const u16 *y_get(int i){ return i>=0&&i<NPT?ptype+i:0; } static int y_id(const u16 *p){ return *p; }
static int y_fast(void *q,const u16 *p){ (void)q; return px_fast(*p); }

/* searches: they run on the program's thread and answer with an event, like in the original */
typedef struct PQ { struct PQ *next; void (*ev)(void*,int); void *u; Results r; WCHAR *s; QOpt o; Filter f; int sort,asc,hide,pend; u32 ver; } PQ; static PQ *pqs;
static BOOL q_ok(PQ *q){ for(PQ *p=pqs;p;p=p->next) if(p==q) return TRUE; return FALSE; }
static void q_exec(PQ *q){ BOOL h=iv[I_hide_empty_search_results]; iv[I_hide_empty_search_results]=q->hide; search_ask(q->s?q->s:L"",&q->o,q->f.search?&q->f:0,q->sort,q->asc,&db,&q->r,0); iv[I_hide_empty_search_results]=h; q->ver=db_versao(); }
static void q_fresh(PQ *q){ if(q->s&&q->ver!=db_versao()) q_exec(q); }
static void q_go(PQ *q,int t){ if(q->pend) { q->pend=t; return; } q->pend=t; PostMessageW(pw,WP_QUERY,0,(LPARAM)q); }
static PQ *q_new(Db *d,void (*ev)(void*,int),void *u){ (void)d; PQ *q=mem_zalloc(sizeof *q); q->ev=ev; q->u=u; q->asc=1; q->next=pqs; pqs=q; return q; }
static void q_del(PQ *q){ for(PQ **p=&pqs;*p;p=&(*p)->next) if(*p==q){ *p=q->next; break; } mem_free(q->r.v); mem_free(q->s); mem_free(q->f.search); mem_free(q); }
static int q_cancel(PQ *q){ int r=q->pend!=0; q->pend=0; return r; }
static int skey(const u16 *p,int d){ if(!p) return d; int k=px_key(*p); return k<0?d:k; }
static void q_s2(PQ *q,int mc,int ww,int pa,int di,int pf,int sf,int np,int ns,int rx,int hide,int c1,int c2,const char *s,u32 ff,const char *fs,const char *fc,const u16 *fso,int fa,int fv,int fast,const u16 *p1,int a1,const u16 *p2,int a2,const u16 *p3,int a3,int ffst,int cx,int cy,int t1,int t2,int force,int aq,int ar,int ad,int om,int ss,int mt,int ts,int mix){
  (void)c1;(void)c2;(void)fc;(void)fso;(void)fa;(void)fv;(void)fast;(void)p2;(void)a2;(void)p3;(void)a3;(void)ffst;(void)cx;(void)cy;(void)t1;(void)t2;(void)force;(void)aq;(void)ar;(void)ad;(void)om;(void)ss;(void)mt;(void)ts;(void)mix;
  mem_free(q->s); q->s=W(s); ZeroMemory(&q->o,sizeof q->o); qopt_defaults(&q->o); q->o.mcase=mc!=0; q->o.mword=ww!=0; q->o.mpath=pa!=0; q->o.mdia=di!=0; q->o.regex=rx!=0; q->o.mpre=pf!=0; q->o.msuf=sf!=0; q->o.npunc=np!=0; q->o.nspace=ns!=0; q->hide=hide; q->sort=skey(p1,S_NAME); q->asc=a1!=0;
  mem_free(q->f.search); ZeroMemory(&q->f,sizeof q->f); if(fs&&*fs){ q->f.search=W(fs); q->f.mcase=ff&1; q->f.mword=(ff&2)!=0; q->f.mpath=(ff&4)!=0; q->f.mdia=(ff&8)!=0; q->f.regex=(ff&16)!=0; q->f.mpre=(ff&32)!=0; q->f.msuf=(ff&64)!=0; q->f.npunc=(ff&128)!=0; q->f.nspace=(ff&256)!=0; } q_go(q,5); }
static void q_s1(PQ *q,int mc,int ww,int pa,int di,int pf,int sf,int np,int ns,int rx,int hide,int c1,int c2,const char *s,int fast,const u16 *p1,int a1,const u16 *p2,int a2,const u16 *p3,int a3,int ffst,int t1,int t2,int force,int aq,int ar,int ad,int om,int ss,int mix){ q_s2(q,mc,ww,pa,di,pf,sf,np,ns,rx,hide,c1,c2,s,0,0,0,0,0,-1,fast,p1,a1,p2,a2,p3,a3,ffst,0,0,t1,t2,force,aq,ar,ad,om,ss,0,1,mix); }
static void q_srt(PQ *q,const u16 *p1,int a1,const u16 *p2,int a2,const u16 *p3,int a3,int ffst,int force,int dup,int mix){ (void)p2;(void)a2;(void)p3;(void)a3;(void)ffst;(void)force;(void)dup;(void)mix; q->sort=skey(p1,S_NAME); q->asc=a1!=0; q_go(q,6); }
static Item *q_at(PQ *q,up i){ q_fresh(q); return i<(up)q->r.n?q->r.v[i]:0; }
static up q_n(PQ *q){ q_fresh(q); return q->r.n; }
static u64 q_rc(PQ *q,up i){ Item *x=q_at(q,i); return x&&x->rc?x->rc:~0ull; }
static void q_fl(PQ *q,up i,U8B *o){ Item *x=q_at(q,i); u_w(o,x?x->flist:0,-1); }
static void q_fd(PQ *q,up i,Fd *o){ Item *x=q_at(q,i); if(x) fd_(x,o); }
static void q_name(PQ *q,up i,U8B *o){ Item *x=q_at(q,i); if(x) u_w(o,x->name,x->len); else u_empty(o); }
static void q_path(PQ *q,up i,U8B *o){ Item *x=q_at(q,i); WBuf b={0}; if(x) item_path(x,&b); u_wb(o,&b); }
static int q_fold(PQ *q,up i){ Item *x=q_at(q,i); return x&&x->folder; }
static LRESULT CALLBACK pwp(HWND h,UINT m,WPARAM a,LPARAM b){ if(m==WP_EVENT){ v_run(); return 0; } if(m==WM_TIMER){ PTim *t=(void*)a; if(a!=1) t->f(t->p); else { KillTimer(h,1); for(PQ *q=pqs;q;q=q->next) if(q->pend) PostMessageW(h,WP_QUERY,0,(LPARAM)q); } return 0; }
  if(m==WP_QUERY){ PQ *q=(PQ*)b; if(!q_ok(q)||!q->pend) return 0; if(indexing&&!db.folders.n&&!db.files.n){ SetTimer(h,1,50,0); return 0; } int t=q->pend; q->pend=0; q_exec(q); q->ev(q->u,t); return 0; } return DefWindowProcW(h,m,a,b); }

/* ---- windows and controls ---- */
static HWND w_mk(DWORD ex,const WCHAR *c,const char *t,DWORD st,int h,HWND p,int id){ WCHAR *w=W(t); HWND r=CreateWindowExW(ex,c,w,st,0,0,0,S(h),p,(HMENU)(ip)id,inst,0); mem_free(w); if(r) SendMessageW(r,WM_SETFONT,(WPARAM)ui_font(),0); return r; }
static HWND k_btn(HWND p,int id,DWORD s,const char *t){ return w_mk(4,L"Button",t,s|0x56010000,0x17,p,id); }
static HWND k_chk(HWND p,int id,DWORD s,int c,const char *t){ HWND h=w_mk(0,L"Button",t,s|0x56010003,15,p,id); CheckDlgButton(p,id,c!=0); return h; }
static HWND k_chk3(HWND p,int id,DWORD s,int c,const char *t){ if(c!=2) return k_chk(p,id,s,c,t); HWND h=w_mk(0,L"Button",t,s|0x56010006,15,p,id); CheckDlgButton(p,id,2); return h; }
static HWND k_edit(HWND p,int id,DWORD s,const char *t){ return w_mk(0x204,L"Edit",t,s|0x56010080,0x15,p,id); }
static HWND k_num(HWND p,int id,DWORD s,i64 v){ U8B b; u_init(&b); u_printf(&b,"%I64d",v); HWND h=k_edit(p,id,s|ES_NUMBER,b.buf); u_kill(&b); return h; }
static HWND k_pass(HWND p,int id,DWORD s,const char *t){ return k_edit(p,id,s|ES_PASSWORD,t); }
static HWND k_text(HWND p,int id,DWORD s,const char *t){ return w_mk(0,L"Static",t,s|0x56000000,15,p,id); }
static HWND k_group(HWND p,int id,const char *t){ return w_mk(0x20,L"Button",t,0x56020007,0,p,id); }
static HWND k_list(HWND p,int id,DWORD s){ return w_mk(0x200,L"ListBox","",s|0x56330000,0,p,id); }
static HWND k_tip(void){ HWND h=CreateWindowExW(8,TOOLTIPS_CLASSW,L"",0x80020013,0,0,0,0,0,0,inst,0); SendMessageW(h,TTM_SETMAXTIPWIDTH,0,S(320)); SendMessageW(h,TTM_SETDELAYTIME,TTDT_AUTOPOP,0x7fff); return h; }
static void k_addtip(HWND t,HWND p,int id,const char *s){ if(!t) return; WCHAR *w=W(s); TOOLINFOW o; ZeroMemory(&o,sizeof o); o.cbSize=TTTOOLINFOW_V2_SIZE; o.uFlags=TTF_IDISHWND|TTF_SUBCLASS|TTF_TRANSPARENT; o.hwnd=p; o.uId=(UINT_PTR)GetDlgItem(p,id); o.lpszText=w; SendMessageW(t,TTM_ADDTOOLW,0,(LPARAM)&o); mem_free(w); }
static void k_rect(HWND p,int id,int x,int y,int w,int h){ SetWindowPos(GetDlgItem(p,id),0,S(x),S(y),S(w<0?0:w),S(h<0?0:h),0x214); }
static int k_dpi(void){ return dpi; }
static int k_wide(HWND p,const char *t,int w){ HDC c=GetDC(p); if(!c) return w; HGDIOBJ o=SelectObject(c,ui_font()); WCHAR *s=W(t); RECT r={0}; int n=0; { int k=0; for(int q=0;s[q];q++) if(s[q]!=38||s[q+1]==38&&s[++q]) s[k++]=s[q]; s[k]=0; } if(*s&&DrawTextW(c,s,-1,&r,DT_CALCRECT|DT_NOCLIP|DT_NOPREFIX)) n=r.right*96/dpi; SelectObject(c,o); ReleaseDC(p,c); mem_free(s); return n>w?n:w; }
static void k_en(HWND p,int id,int e){ EnableWindow(GetDlgItem(p,id),e!=0); }
static void k_get(HWND p,int id,U8B *o){ HWND h=GetDlgItem(p,id); int n=h?GetWindowTextLengthW(h):0; WCHAR *w=mem_zalloc((n+2)*2); if(h) GetWindowTextW(h,w,n+1); u_w(o,w,-1); mem_free(w); }
static int k_set(HWND p,int id,const char *s){ WCHAR *w=W(s); int r=SetDlgItemTextW(p,id,w); mem_free(w); return r; }
static void k_class(UINT st,const char *n,WNDPROC f,up ex,HICON i,HICON is,HCURSOR c){ WCHAR *w=W(n); WNDCLASSEXW k={sizeof k}; if(!GetClassInfoExW(inst,w,&k)){ ZeroMemory(&k,sizeof k); k.cbSize=sizeof k; k.style=st; k.lpfnWndProc=f; k.cbWndExtra=(int)ex; k.hInstance=inst; k.hIcon=i; k.hIconSm=is; k.hCursor=c; k.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1); k.lpszClassName=w; if(!RegisterClassExW(&k)) d_fatal("plug15.c",__LINE__,"os_register_class","failed to register class %s %u",n,GetLastError()); } mem_free(w); }
static HWND k_window(DWORD ex,const char *c,const char *t,DWORD st,int x,int y,int w,int h,HWND p,HMENU m,HINSTANCE i,void *l){ WCHAR *a=W(c),*b=W(t); HWND r=CreateWindowExW(ex,a,b,st,x,y,w,h,p,m,i,l); mem_free(a); mem_free(b); return r; }
/* sizing: 0 fixed, 1 with a grip, 2 with minimize and maximize too; without modeless it returns only when the dialog has ended */
static INT_PTR k_dialog(HWND own,const char *c,const char *t,int sizing,int modeless,DWORD ex,DWORD st,DLGPROC f,void *u){ (void)c; DWORD s=0x86c800cc|st|(!sizing?0x800000:0x40000|(own?0:0x20000)|(sizing==2?0:0x10000)); WCHAR *w=W(t); int n=wlen(w); struct { DWORD st,ex; WORD n,x,y,w,h,z[600]; } *q=mem_zalloc(sizeof *q); q->st=s; q->ex=ex|0x10001; if(n>550) n=550; CopyMemory(q->z+2,w,n*2); /* no menu, no class, the title, the font */ { LOGFONTW l; GetObjectW(ui_font(),sizeof l,&l); WORD *z=q->z+2+n+1; *z++=(WORD)((-l.lfHeight*72+dpi/2)/dpi); for(int i=0;l.lfFaceName[i]&&i<31;i++) *z++=l.lfFaceName[i]; } mem_free(w); INT_PTR r=modeless?(INT_PTR)CreateDialogIndirectParamW(inst,(DLGTEMPLATE*)q,own,f,(LPARAM)u):DialogBoxIndirectParamW(inst,(DLGTEMPLATE*)q,own,f,(LPARAM)u); mem_free(q); return r; }
static void k_center(HWND o,HWND h,int w,int z){ RECT r,q; int x,y; if(!o||!GetWindowRect(o,&q)) x=GetSystemMetrics(SM_CXSCREEN)/2,y=GetSystemMetrics(SM_CYSCREEN)/2; else x=q.left+(q.right-q.left)/2,y=q.top+(q.bottom-q.top)/2; SetRect(&r,0,0,S(w),S(z)); AdjustWindowRectEx(&r,(DWORD)GetWindowLongW(h,GWL_STYLE),FALSE,(DWORD)GetWindowLongW(h,GWL_EXSTYLE)); w=r.right-r.left; z=r.bottom-r.top; x-=w/2; y-=z/2; { MONITORINFO m={sizeof m}; GetMonitorInfoW(MonitorFromWindow(o?o:h,MONITOR_DEFAULTTONEAREST),&m); if(x+w>m.rcWork.right) x=m.rcWork.right-w; if(y+z>m.rcWork.bottom) y=m.rcWork.bottom-z; if(x<m.rcWork.left) x=m.rcWork.left; if(y<m.rcWork.top) y=m.rcWork.top; } SetWindowPos(h,0,x,y,w,z,SWP_NOZORDER|SWP_NOACTIVATE); }
static void k_def(HWND p,int id){ SendMessageW(p,DM_SETDEFID,id,0); }
static void k_redraw(HWND p,int id,int on){ HWND h=GetDlgItem(p,id); SendMessageW(h,WM_SETREDRAW,on!=0,0); if(on) RedrawWindow(h,0,0,RDW_INVALIDATE|RDW_ALLCHILDREN); }
static void k_ltr(HWND p,int id){ (void)p; (void)id; } /* only matters to a right-to-left language */
static int l_add(HWND p,int id,const char *s,void *u){ WCHAR *w=W(s); HWND h=GetDlgItem(p,id); HDC c=GetDC(h); HGDIOBJ o=SelectObject(c,ui_font()); RECT r={0}; if(*w) DrawTextW(c,w,-1,&r,DT_CALCRECT|DT_NOCLIP|DT_NOPREFIX); SelectObject(c,o); ReleaseDC(h,c); r.right+=4*dpi/96; int i=(int)SendMessageW(h,LB_ADDSTRING,0,(LPARAM)w); mem_free(w); if(i>=0&&r.right>SendMessageW(h,LB_GETHORIZONTALEXTENT,0,0)) SendMessageW(h,LB_SETHORIZONTALEXTENT,r.right,0); if(i>=0) SendDlgItemMessageW(p,id,LB_SETITEMDATA,i,(LPARAM)u); return i; }
static void l_clear(HWND p,int id){ SendDlgItemMessageW(p,id,LB_RESETCONTENT,0,0); SendDlgItemMessageW(p,id,LB_SETHORIZONTALEXTENT,0,0); } static int l_cur(HWND p,int id){ return (int)SendDlgItemMessageW(p,id,LB_GETCURSEL,0,0); } static void l_sel(HWND p,int id,int i){ SendDlgItemMessageW(p,id,LB_SETCURSEL,i,0); if(!i) SendDlgItemMessageW(p,id,WM_VSCROLL,SB_TOP,0); }
static void *l_data(HWND p,int id,int i){ LRESULT r=SendDlgItemMessageW(p,id,LB_GETITEMDATA,i,0); return r==LB_ERR?0:(void*)r; }
static void *k_ud(HWND h){ return (void*)GetWindowLongPtrW(h,GWLP_USERDATA); } static void k_sud(HWND h,void *p){ SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)p); }
static int k_folder(HWND p,const char *t,const char *def,U8B *o){ WCHAR *w=W(t),*d=W(def),n[MAX_PATH]; BROWSEINFOW b={0}; b.hwndOwner=p; b.lpszTitle=w; b.pszDisplayName=n; b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE; PIDLIST_ABSOLUTE id=SHBrowseForFolderW(&b); int r=0; if(id){ WCHAR f[MAX_PATH]; if(SHGetPathFromIDListW(id,f)){ u_w(o,f,-1); r=1; } ILFree(id); } mem_free(w); mem_free(d); return r; }
static int fdlg(BOOL save,HWND p,const char *t,const char *ini,const char *fl,up fn,u32 fi,const char *ext,u32 *of,U8B *o){ WCHAR *w=W(t),*e=ext?W(ext):0,f[2048],*a=W(ini),*k=fl?utf8_to_w(fl,(int)fn):0; wcpyn(f,a,2048); OPENFILENAMEW n; ZeroMemory(&n,sizeof n); n.lStructSize=sizeof n; n.hwndOwner=p; n.lpstrTitle=w; n.lpstrFile=f; n.nMaxFile=2048; n.lpstrFilter=k; n.nFilterIndex=fi; n.lpstrDefExt=e; n.Flags=OFN_EXPLORER|OFN_HIDEREADONLY|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST:OFN_FILEMUSTEXIST); int r=save?GetSaveFileNameW(&n):GetOpenFileNameW(&n); if(r){ u_w(o,f,-1); if(of) *of=n.nFilterIndex; } mem_free(w); mem_free(e); mem_free(a); mem_free(k); return r; }
static int k_open(HWND p,const char *t,const char *i,const char *f,up n,u32 x,const char *e,u32 *of,U8B *o){ return fdlg(FALSE,p,t,i,f,n,x,e,of,o); } static int k_save(HWND p,const char *t,const char *i,const char *f,up n,u32 x,const char *e,u32 *of,U8B *o){ return fdlg(TRUE,p,t,i,f,n,x,e,of,o); }
static int k_task(HWND p,UINT fl,const char *cap,const char *mt,const char *f,...){ U8B t; u_init(&t); va_list a; va_start(a,f); vfm(&t,f,a); va_end(a); if(mt&&*mt){ U8B x; u_init(&x); u_printf(&x,"%s\n\n%s",mt,t.buf); u_setn(&t,x.buf,x.len); u_kill(&x); } if(fl&16) d_error("%s\n",t.buf); WCHAR *w=W(t.buf),*c=W(cap); int r=MessageBoxW(p,w,c,fl); mem_free(w); mem_free(c); u_kill(&t); return r; }
static void k_url(HWND p,const char *u){ WCHAR *w=W(u); ShellExecuteW(p,0,w,0,0,SW_SHOWNORMAL); mem_free(w); }
static HMODULE k_lib(const char *n){ WCHAR *w=W(n),d[MAX_PATH]; GetSystemDirectoryW(d,MAX_PATH); WCHAR *f=wfmt(L"%s\\%s",d,w); HMODULE m=LoadLibraryW(f); mem_free(f); mem_free(w); return m; }
/* page of a plug-in in the options tree */
static void *o_page(void **add,void *u,const char *name){ PlugPage *g=mem_zalloc(sizeof *g); g->p=add[0]; g->u=u; g->name=W(name); PlugPage **q=(PlugPage**)add[1]; while(*q) q=&(*q)->next; *q=g; return g; }

#include "plugsrv15.h"
/* ---- table of functions, in the order of the original ---- */
#define F(n,f) {n,(void*)f}
static const struct { const char *n; void *f; } API[]={
 F("ansi_buf_copy_utf8_string",a_set),F("ansi_buf_init",u_init),F("ansi_buf_kill",u_kill),F("config_get_int_value",c_geti),F("config_set_int_value",c_seti),
 F("db_add_local_ref",b_ref),F("db_file_exists",b_file),F("db_find_close",b_fclose),F("db_find_first_file",b_first),F("db_find_get_count",b_count),F("db_find_next_file",fnext_),F("db_folder_exists",b_folder),F("db_get_indexed_fd",b_fd),F("db_is_index_folder_size",b_fsz),
 F("db_query_cancel",q_cancel),F("db_query_create",q_new),F("db_query_destroy",q_del),F("db_query_get_result_count",q_n),F("db_query_get_result_date_recently_changed",q_rc),F("db_query_get_result_file_list_filename",q_fl),F("db_query_get_result_indexed_fd",q_fd),F("db_query_get_result_name",q_name),F("db_query_get_result_path",q_path),F("db_query_is_fast_sort",y_fast),F("db_query_is_folder_result",q_fold),F("db_query_search",q_s1),F("db_query_search2",q_s2),F("db_query_sort",q_srt),F("db_release",b_rel),
 SRV15
 F("debug_color_printf",d_color),F("debug_error_printf",d_error),F("debug_fatal2",d_fatal),F("debug_is_verbose",d_verbose),F("debug_printf",d_printf),F("event_post",v_post),F("event_remove",v_remove),F("file_content_compute_crc32",o_crc),
 F("ini_close",mem_free),F("ini_find_keyvalue",i_find),F("ini_open",i_open),F("interlocked_dec",i_dec),F("interlocked_get",i_get),F("interlocked_inc",i_inc),F("interlocked_set",i_set),
 F("localization_get_en_us_string",l_en),F("localization_get_string",l_get),F("localization_substitute1",l_sub1),F("localization_substitute2",l_sub2),F("mem_alloc",mem_alloc),F("mem_calloc",mem_zalloc),F("mem_free",mem_free),
 F("network_recv",n_recv),F("network_send",n_send),F("network_set_keepalive",n_keep),F("network_set_nonblocking",n_block),F("network_set_tcp_nodelay",n_delay),
 F("os_add_listbox_string_and_data",l_add),F("os_add_tooltip",k_addtip),F("os_browse_for_folder",k_folder),F("os_center_dialog",k_center),F("os_clear_listbox",l_clear),F("os_copy_memory",m_copy),F("os_create_3state_checkbox",k_chk3),F("os_create_blank_dialog",k_dialog),F("os_create_button",k_btn),F("os_create_checkbox",k_chk),F("os_create_edit",k_edit),F("os_create_group_box",k_group),F("os_create_listbox",k_list),F("os_create_number_edit",k_num),F("os_create_password_edit",k_pass),F("os_create_static",k_text),F("os_create_tooltip",k_tip),F("os_create_window",k_window),
 F("os_enable_or_disable_dlg_item",k_en),F("os_event_create",e_new),F("os_event_is_set",e_set),F("os_expand_dialog_text_logical_wide_no_prefix",k_wide),F("os_filetime_to_localtime",o_local),F("os_force_ltr_edit",k_ltr),F("os_get_app_data_path_cat_filename",o_appdata),F("os_get_dlg_text",k_get),F("os_get_listbox_cur_sel",l_cur),F("os_get_listbox_data",l_data),F("os_get_local_app_data_path_cat_filename",o_local_app),F("os_get_local_app_data_path_cat_make_filename",o_local_make),F("os_get_logical_high",k_dpi),F("os_get_logical_wide",k_dpi),F("os_get_open_file_name",k_open),F("os_get_save_file_name",k_save),F("os_get_system_time_as_file_time",o_now),F("os_get_volume_label",o_label),F("os_get_window_user_data",k_ud),
 F("os_load_system_library",k_lib),F("os_make_sure_path_to_file_exists",o_mkpath),F("os_move_memory",m_move),F("os_open_file",o_open),F("os_open_url",k_url),F("os_register_class",k_class),F("os_registry_get_string",o_reg),F("os_resize_file",o_shrink),F("os_set_default_button",k_def),F("os_set_dlg_rect",k_rect),F("os_set_dlg_redraw",k_redraw),F("os_set_dlg_text",k_set),F("os_set_file_pointer",o_seek),F("os_set_listbox_cur_sel",l_sel),F("os_set_window_user_data",k_sud),F("os_sort_MT",o_sort),F("os_thread_cancel_synchronous_io",t_cancel),F("os_thread_create",t_new),F("os_thread_wait_and_close",t_close),F("os_zero_memory",m_zero),
 F("output_stream_append_file",o_append),F("output_stream_close",o_close),F("output_stream_flush",o_flush),F("output_stream_write_printf",o_printf),F("plugin_get_setting_int",g_int),F("plugin_get_setting_string",g_str),F("plugin_get_version",v_1),F("plugin_set_setting_int",p_int),F("plugin_set_setting_string",p_str),F("property_get_builtin_type",y_get),F("property_get_type",y_id),F("safe_uintptr_add",p_add),F("safe_uintptr_mul_sizeof_pointer",p_mul),
 F("timer_create",tm_new),F("timer_destroy",tm_del),F("ui_options_add_plugin_page",o_page),F("ui_task_dialog_show",k_task),F("unicode_base64_index",c_b64),F("unicode_hex_char",c_hex),F("unicode_is_ascii_ws",c_ws),F("unicode_is_digit",c_dig),
 F("utf8_basic_string_free",mem_free),F("utf8_basic_string_get_text_plain_file",o_text),F("utf8_buf_cat_c_list_utf8_string",u_citem),F("utf8_buf_cat_utf8_string",u_cat),F("utf8_buf_copy_utf8_string",u_set),F("utf8_buf_copy_utf8_string_n",u_setn),F("utf8_buf_empty",u_empty),F("utf8_buf_escape_html",f_html),F("utf8_buf_format_filetime",f_time),F("utf8_buf_format_peername",f_peer),F("utf8_buf_format_qword",f_qword),F("utf8_buf_format_size",f_size),F("utf8_buf_format_title",f_title),F("utf8_buf_grow_length",u_grow),F("utf8_buf_init",u_init),F("utf8_buf_kill",u_kill),F("utf8_buf_path_canonicalize",f_canon),F("utf8_buf_path_cat_filename",f_join),F("utf8_buf_printf",u_printf),F("utf8_buf_vprintf",u_vprintf),
 F("utf8_string_alloc_utf8_string",s_dup),F("utf8_string_alloc_utf8_string_n",s_dupn),F("utf8_string_compare",s_cmp),F("utf8_string_compare_nice_n_n",s_nice),F("utf8_string_compare_nocase_n_n",s_icmpn),F("utf8_string_compare_nocase_s_sla",s_sla),F("utf8_string_copy_utf8_string",s_copy),F("utf8_string_get_extension",s_ext),F("utf8_string_get_length_in_bytes",sl),F("utf8_string_get_path_part",s_path),F("utf8_string_get_win32_file_namespace",s_ns),F("utf8_string_icompare",s_icmp),F("utf8_string_is_url_scheme_name_with_double_forward_slash",s_url),F("utf8_string_parse_c_item",s_citem),F("utf8_string_parse_check",s_check),F("utf8_string_parse_csv_item",s_csv),F("utf8_string_parse_qword",s_pq),F("utf8_string_parse_sockaddr_in",s_in4),F("utf8_string_parse_sockaddr_in6",s_in6),F("utf8_string_realloc_utf8_string",s_rep),F("utf8_string_realloc_utf8_string_n",s_repn),F("utf8_string_skip_ascii_ws",s_ws),F("utf8_string_to_dword",s_d),F("utf8_string_to_int",s_i),F("utf8_string_to_qword",s_q),
 F("version_get_build",v_b),F("version_get_major",v_1),F("version_get_minor",v_5),F("version_get_revision",v_0),F("version_get_text",f_version),F("wchar_buf_copy_utf8_string",w_set),F("wchar_buf_init",w_init),F("wchar_buf_kill",w_kill)};
static void *host(const char *n){ for(int i=0;i<(int)(sizeof API/sizeof *API);i++) if(!s_cmp(API[i].n,n)) return API[i].f; { const char *k=n; if(s_check(&k,"os_winsock_")){ void *f=(void*)GetProcAddress(ws(),k); if(f) return f; } } d_error("unknown plugin proc %s\n",n); return 0; }

/* ---- which DLLs may load: signed by voidtools (two known certificates) or listed by the administrator ---- */
static BOOL voidtools(const WCHAR *f){ static const u8 K[2][32]={{0x48,0x78,0x8c,0x44,0x30,0x34,0x3f,0xed,0xf4,0xcf,0xe9,0x1e,0xdc,0x46,0x83,0x86,0xd9,0x6e,0x10,0xa4,0x17,0xb8,0x86,0x62,0x11,0xfd,0x38,0xf9,0xf2,0xb5,0x17,0x56},{0xb6,0x76,0x52,0x75,0xa4,0x9e,0x20,0x36,0x41,0xc6,0x1d,0xe7,0x4f,0x15,0x92,0x74,0x2d,0x2c,0x67,0xdf,0x8e,0x26,0xab,0x5d,0xa5,0xa6,0x7f,0x73,0x0e,0xcf,0xb4,0x96}};
  HMODULE c=LoadLibraryW(L"crypt32.dll"),t=LoadLibraryW(L"wintrust.dll"); if(!c||!t) return FALSE; BOOL (WINAPI *qo)(DWORD,const void*,DWORD,DWORD,DWORD,DWORD*,DWORD*,DWORD*,void**,void**,const void**)=(void*)GetProcAddress(c,"CryptQueryObject"),(WINAPI *gp)(void*,DWORD,DWORD,void*,DWORD*)=(void*)GetProcAddress(c,"CryptMsgGetParam"),(WINAPI *cp_)(const void*,DWORD,void*,DWORD*)=(void*)GetProcAddress(c,"CertGetCertificateContextProperty"),(WINAPI *fc_)(const void*)=(void*)GetProcAddress(c,"CertFreeCertificateContext"),(WINAPI *cs)(void*,DWORD)=(void*)GetProcAddress(c,"CertCloseStore"),(WINAPI *mc)(void*)=(void*)GetProcAddress(c,"CryptMsgClose"); const void *(WINAPI *ff)(void*,DWORD,DWORD,DWORD,const void*,const void*)=(void*)GetProcAddress(c,"CertFindCertificateInStore"); LONG (WINAPI *vt)(HWND,GUID*,void*)=(void*)GetProcAddress(t,"WinVerifyTrust"); if(!qo||!gp||!cp_||!ff||!vt||!fc_||!cs||!mc) return FALSE;
  void *st=0,*mg=0; BOOL ok=FALSE; if(qo(1,f,0x400,2,0,0,0,0,&st,&mg,0)){ DWORD n=0; if(gp(mg,6,0,0,&n)&&n){ struct { up ver; u32 ni; u8 *pi; u32 ns; u8 *ps; } *si=mem_zalloc(n+64); if(gp(mg,6,0,si,&n)){ u8 inf[208]; ZeroMemory(inf,sizeof inf); /* CERT_INFO: serial at 8, issuer at 48 */ *(u32*)(inf+8)=si->ns; *(u8**)(inf+16)=si->ps; *(u32*)(inf+48)=si->ni; *(u8**)(inf+56)=si->pi; const void *x=ff(st,0x10001,0,0xb0000,inf,0); if(x){ u8 h[32]; DWORD z=32; if(cp_(x,107,h,&z)&&z==32) for(int i=0;i<2;i++){ int k=0; while(k<32&&h[k]==K[i][k]) k++; ok|=k==32; } fc_(x); } } mem_free(si); } if(mg) mc(mg); if(st) cs(st,0); }
  if(!ok) return FALSE; GUID a={0xaac56b,0xcd44,0x11d0,{0x8c,0xc2,0,0xc0,0x4f,0xc2,0x95,0xee}}; struct { DWORD cb; const WCHAR *f; HANDLE h; GUID *g; } fi={sizeof fi,f,0,0}; struct { DWORD cb; void *a,*b; DWORD ui,rev,un; void *file; DWORD act; HANDLE st; WCHAR *url; DWORD pf,uc; void *ss; } d; ZeroMemory(&d,sizeof d); d.cb=sizeof d; d.ui=2; d.un=1; d.file=&fi; d.act=1; d.pf=0x1100; LONG r=vt(0,&a,&d); if(r) d_error("WinVerifyTrust failed %08x\n",r); d.act=2; vt(0,&a,&d); return !r; }
/* HKLM policy "plugins_allowed_list" or HKLM\Software\voidtools\Everything "AllowedPlugins": names separated by ; (%xx is one character) */
static int xcmp(const WCHAR *a,const WCHAR *b){ while(*a&&*a==*b) a++,b++; return *a-*b; }
static int hexd(int c){ return c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1; }
static BOOL allowed(const WCHAR *n){ static WCHAR *l; if(!l){ U8B b; u_init(&b); if(!o_reg(HKEY_LOCAL_MACHINE,"Software\\Policies\\voidtools\\Everything","plugins_allowed_list",&b)) o_reg(HKEY_LOCAL_MACHINE,"Software\\voidtools\\Everything","AllowedPlugins",&b); l=W(b.buf); u_kill(&b); }
#ifdef PLUGINS_TRUST_ALL
  return TRUE;
#endif
  for(const WCHAR *p=l;*p;){ const WCHAR *e=p; while(*e&&*e!=';') e++; WBuf b={0}; wb_str(&b,L""); while(p<e){ int x,y; if(*p=='%'&&e-p>2&&(x=hexd(p[1]))>=0&&(y=hexd(p[2]))>=0){ wb_chr(&b,(WCHAR)(x*16+y)); p+=3; } else wb_chr(&b,*p++); } BOOL k=b.n&&!xcmp(b.p,n); wb_free(&b); if(k) return TRUE; p=*e?e+1:e; } return FALSE; }

/* ---- loading, starting, saving ---- */
void *plug_call(Plug *p,int m,void *d){ return p->proc?p->proc(m,d):0; }
/* beside the program, or Program Files\Everything 1.5a\Plugins */
static WCHAR *pdir(void){ WCHAR *d=wfmt(L"%s\\Plugins",exe_dir),p[MAX_PATH]; DWORD a=GetFileAttributesW(d); if((a==INVALID_FILE_ATTRIBUTES||!(a&16))&&SHGetSpecialFolderPathW(0,p,CSIDL_PROGRAM_FILES,FALSE)){ mem_free(d); d=wfmt(L"%s\\Everything 1.5a\\Plugins",p); } return d; }
static WCHAR *pini(const WCHAR *x){ return instance&&*instance?wfmt(L"%s\\Plugins-%s%s",data_dir,instance,x):wfmt(L"%s\\Plugins%s",data_dir,x); }
/* plugin_filename / plugin_enabled of Everything.ini: "1" on, "0" off, not listed on */
int plug_enabled(const WCHAR *n){ WCHAR **a,**b; int na=k15list("plugin_filename",&a),nb=k15list("plugin_enabled",&b),r=1; for(int i=0;i<na;i++) if(!lstrcmpiW(a[i],n)&&i<nb) r=b[i][0]!='0'; return r; }
static void pload(Plug *p,const WCHAR *f){ dbg(0,L"loading plugin %s...\n",p->name); HMODULE m=LoadLibraryExW(f,0,LOAD_WITH_ALTERED_SEARCH_PATH); if(!m){ d_error("load plugin %S failed %u\n",p->name,GetLastError()); return; } PlugProc q=(PlugProc)(void*)GetProcAddress(m,"everything_plugin_proc"); if(!q){ d_error("plugin %S missing proc\n",p->name); FreeLibrary(m); return; } if(!q(1,(void*)host)){ d_error("plugin %S init failed\n",p->name); FreeLibrary(m); return; } p->mod=m; p->proc=q; }
static BOOL pread(const WCHAR *fn){ U8B n; u_init(&n); u_w(&n,fn,-1); up *t=o_text(n.buf); u_kill(&n); if(!t) return FALSE; char *s=(char*)(t+1); BOOL ok=*s!=0; Plug *cur=0; while(*s){ char *e=s; while(*e&&*e!='\n'&&*e!='\r') e++; char *nx=e; if(*nx=='\r') nx++; if(*nx=='\n') nx++; if(e>s){ if(*s=='['){ char *z=0; for(char *k=s+1;k<e;k++) if(*k==']') z=k; if(z){ WCHAR *w=utf8_to_w(s+1,(int)(z-s-1)); cur=0; for(int i=0;i<nplugs;i++) if(!lstrcmpiW(plugs[i].name,w)) cur=&plugs[i]; mem_free(w); } } else if(*s!='#'&&*s!=';'&&cur){ char *q=s; while(q<e&&*q!='=') q++; if(q<e){ PSet *x=mem_alloc(sizeof *x); x->next=0; x->k=s_dupn(s,q-s); x->v=s_dupn(q+1,e-q-1); PSet **l=&cur->set; while(*l) l=&(*l)->next; *l=x; } } } s=nx; } mem_free(t); return ok; }
void plug_load(void){ InitializeCriticalSection(&pcs); for(int i=0;i<NPT;i++) ptype[i]=(u16)i; WNDCLASSW c={0}; c.lpfnWndProc=pwp; c.hInstance=inst; c.lpszClassName=L"EVERYTHING_PLUGIN_HOST"; RegisterClassW(&c); pw=CreateWindowExW(0,c.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,0,inst,0);
  if(!x15("plugins")||!g15get("allow_plugins")) return; WCHAR *d=pdir(),*g=wfmt(L"%s\\*",d); WIN32_FIND_DATAW w; HANDLE h=FindFirstFileW(g,&w); mem_free(g); if(h!=INVALID_HANDLE_VALUE){ do { int n=wlen(w.cFileName); if(n<5||lstrcmpiW(w.cFileName+n-4,L".dll")) continue; WCHAR *f=wfmt(L"%s\\%s",d,w.cFileName); plugs=mem_realloc(plugs,(nplugs+1)*sizeof *plugs); Plug *p=&plugs[nplugs++]; ZeroMemory(p,sizeof *p); p->name=wdup(w.cFileName); p->sig=voidtools(f); p->allow=!p->sig&&allowed(p->name); if(p->sig||p->allow) pload(p,f); mem_free(f); } while(FindNextFileW(h,&w)); FindClose(h); }
  for(int i=1;i<nplugs;i++) for(int j=i;j>0&&lstrcmpiW(plugs[j-1].name,plugs[j].name)>0;j--){ Plug t=plugs[j]; plugs[j]=plugs[j-1]; plugs[j-1]=t; } mem_free(d); loaded=TRUE; if(!nplugs) return; WCHAR *f=pini(L".ini"); read_ok=pread(f); mem_free(f); if(!read_ok){ f=pini(L".backup.ini"); pread(f); mem_free(f); } }
void plug_start(void){ if(!loaded) return; dbg(DY,L"start plugins\n"); for(int i=0;i<nplugs;i++){ Plug *p=&plugs[i]; if(!p->proc||!plug_enabled(p->name)) continue; plug_call(p,8,&p->set); p->on=1; while(p->set){ PSet *s=p->set; p->set=s->next; mem_free(s->k); mem_free(s->v); mem_free(s); } } }
void plug_save(void){ if(!loaded||!nplugs) return; WCHAR *t=pini(L".ini.tmp"),*f=pini(L".ini"); { WCHAR *z=wdup(t); mkdirs(z); mem_free(z); } if(read_ok&&x15("ini_backup")){ WCHAR *b=pini(L".backup.ini"); MoveFileExW(f,b,MOVEFILE_REPLACE_EXISTING); mem_free(b); read_ok=FALSE; } Out *o=o_out(t,CREATE_ALWAYS); if(o){ if(x15("utf8_bom")) ow(o,"\xef\xbb\xbf",3); ow(o,"; Please make sure Everything is not running before modifying this file.\r\n",74); for(int i=0;i<nplugs;i++){ Plug *p=&plugs[i]; U8B n; u_init(&n); u_w(&n,p->name,-1); o_printf(o,"\r\n[%s]\r\n",n.buf); u_kill(&n); if(p->on) plug_call(p,19,o); else for(PSet *s=p->set;s;s=s->next) p_str(o,s->k,s->v); } if(oclose(o)) MoveFileExW(t,f,MOVEFILE_REPLACE_EXISTING); } mem_free(t); mem_free(f); }
/* removing a plug-in is the only moment in which it hears stop, uninstall and kill; at exit nothing is sent, like in the original */
void plug_unload(Plug *p){ if(!p->proc) return; plug_call(p,9,0); plug_call(p,11,0); plug_call(p,10,0); FreeLibrary(p->mod); p->proc=0; p->mod=0; p->on=0; }
WCHAR *plug_text(Plug *p,int m){ const char *s=plug_call(p,m,0); return s?W(s):0; }
void plug_list(WBuf *b){ for(int i=0;i<nplugs;i++){ Plug *p=&plugs[i]; if(!p->mod) continue; for(int m=3;m<=6;m+=3){ WCHAR *t=plug_text(p,m); if(t){ wb_str(b,t); wb_chr(b,' '); mem_free(t); } } wb_fmt(b,L"(%s)\r\n",p->name); } }
void plug_pages(Plug *p,PlugPage **l){ if(p->on){ void *a[2]={p,l}; plug_call(p,12,a); } }
/* ---- files and the administrator's list, for the options page and the command line ---- */
static WCHAR *pfile(const WCHAR *n){ int k=wlen(n); if(k<5||lstrcmpiW(n+k-4,L".dll")) return 0; for(int i=0;i<k;i++) if(n[i]=='/'||n[i]=='\\'||n[i]==':') return 0; return wfmt(L"%s\\Plugins\\%s",exe_dir,n); }
BOOL plug_there(const WCHAR *n){ WCHAR *f=pfile(n); BOOL r=f&&GetFileAttributesW(f)!=INVALID_FILE_ATTRIBUTES; mem_free(f); return r; }
BOOL plug_del(const WCHAR *n){ WCHAR *f=pfile(n); BOOL r=f&&DeleteFileW(f); mem_free(f); return r; }
/* takes the DLL (bzip2) from a resource of an installer */
BOOL plug_add(const WCHAR *n,const WCHAR *exe,int id){ WCHAR *f=pfile(n); BOOL r=FALSE; HMODULE m=f?LoadLibraryExW(exe,0,LOAD_LIBRARY_AS_DATAFILE):0; HRSRC q=m?FindResourceW(m,MAKEINTRESOURCEW(id&0xffff),(LPCWSTR)RT_RCDATA):0; DWORD z=q?SizeofResource(m,q):0; HGLOBAL g=z?LoadResource(m,q):0; u8 *o=0; u32 k=0; if(g&&!bz2_decompress(LockResource(g),z,&o,&k)){ WCHAR *d=wdup(f); mkdirs(d); mem_free(d); HANDLE h=CreateFileW(f,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); if(h!=INVALID_HANDLE_VALUE){ DWORD w; r=WriteFile(h,o,k,&w,0)&&w==k; CloseHandle(h); } mem_free(o); } if(m) FreeLibrary(m); mem_free(f); return r; }
static int acmp(const WCHAR *a,const WCHAR *b){ int r=lstrcmpiW(a,b); return r?r:xcmp(a,b); }
static int alist(const WCHAR *l,WCHAR ***v,int c){ for(const WCHAR *p=l;*p;){ const WCHAR *e=p; while(*e&&*e!=';') e++; WBuf b={0}; wb_str(&b,L""); while(p<e){ int x,y; if(*p=='%'&&e-p>2&&(x=hexd(p[1]))>=0&&(y=hexd(p[2]))>=0){ wb_chr(&b,(WCHAR)(x*16+y)); p+=3; } else wb_chr(&b,*p++); } int i=0,s=1; while(i<c&&(s=acmp((*v)[i],b.p))<0) i++; if(b.n&&s){ *v=mem_realloc(*v,(c+1)*sizeof **v); MoveMemory(*v+i+1,*v+i,(c-i)*sizeof **v); (*v)[i]=b.p; c++; } else wb_free(&b); p=*e?e+1:e; } return c; }
void plug_allow(const WCHAR *names,BOOL add){ static const char *const K[2]={"Software\\Policies\\voidtools\\Everything","Software\\voidtools\\Everything"}; HKEY h; if(!add&&!lstrcmpW(names,L"*")){ if(!RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"Software\\voidtools\\Everything",0,KEY_SET_VALUE,&h)){ RegDeleteValueW(h,L"AllowedPlugins"); RegCloseKey(h); } return; }
  U8B b; u_init(&b); if(!o_reg(HKEY_LOCAL_MACHINE,K[0],"plugins_allowed_list",&b)) o_reg(HKEY_LOCAL_MACHINE,K[1],"AllowedPlugins",&b); WCHAR *l=W(b.buf),**v=0,**x=0; u_kill(&b); int n=alist(l,&v,0),m=0; mem_free(l); if(add) n=alist(names,&v,n); else m=alist(names,&x,0); WBuf o={0}; wb_str(&o,L""); BOOL first=TRUE; for(int i=0;i<n;i++){ BOOL out=FALSE; for(int j=0;j<m;j++) out|=!xcmp(v[i],x[j]); if(out) continue; if(!first) wb_chr(&o,';'); first=FALSE; for(WCHAR *p=v[i];*p;p++) if(*p=='%'||*p==';'||*p=='"'||*p=='*') { wb_chr(&o,'%'); wb_chr(&o,L"0123456789ABCDEF"[*p>>4]); wb_chr(&o,L"0123456789ABCDEF"[*p&15]); } else wb_chr(&o,*p); }
  if(!RegCreateKeyExW(HKEY_LOCAL_MACHINE,L"Software\\voidtools\\Everything",0,0,0,KEY_SET_VALUE,0,&h,0)){ RegSetValueExW(h,L"AllowedPlugins",0,REG_SZ,(BYTE*)o.p,(DWORD)(o.n+1)*2); RegCloseKey(h); } wb_free(&o); for(int i=0;i<n;i++) mem_free(v[i]); mem_free(v); for(int i=0;i<m;i++) mem_free(x[i]); mem_free(x); }
