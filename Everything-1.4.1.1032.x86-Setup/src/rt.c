#include "rt.h"
void *mem_alloc(size_t n){ void *p=HeapAlloc(GetProcessHeap(),0,n?n:1); if(!p) ExitProcess(0xE0000001u); return p; }
void *mem_zalloc(size_t n){ void *p=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,n?n:1); if(!p) ExitProcess(0xE0000001u); return p; }
void *mem_realloc(void *p,size_t n){ if(!p) return mem_alloc(n); p=HeapReAlloc(GetProcessHeap(),0,p,n?n:1); if(!p) ExitProcess(0xE0000001u); return p; }
void mem_free(void *p){ if(p) HeapFree(GetProcessHeap(),0,p); }
int wlen(const WCHAR *s){ int n=0; if(s) while(s[n]) n++; return n; }
WCHAR *wndup(const WCHAR *s,int n){ WCHAR *d=mem_alloc((n+1)*sizeof(WCHAR)); for(int i=0;i<n;i++) d[i]=s[i]; d[n]=0; return d; }
WCHAR *wdup(const WCHAR *s){ return wndup(s?s:L"",wlen(s)); }
void wcpyn(WCHAR *d,const WCHAR *s,int cap){ int i=0; if(s) for(;i<cap-1&&s[i];i++) d[i]=s[i]; d[i]=0; }
static WCHAR lo(WCHAR c){ return c>='A'&&c<='Z'?c+32:c; }
int wcmpi_ascii(const WCHAR *a,const WCHAR *b){ while(*a&&lo(*a)==lo(*b)) a++,b++; return (int)lo(*a)-lo(*b); }
int wncmpi_ascii(const WCHAR *a,const WCHAR *b,int n){ while(n>0&&*a&&lo(*a)==lo(*b)) a++,b++,n--; return n<=0?0:(int)lo(*a)-lo(*b); }
int cmpia(const char *a,const char *b){ for(;;a++,b++){ int x=*a>='A'&&*a<='Z'?*a+32:*a,y=*b>='A'&&*b<='Z'?*b+32:*b; if(x!=y||!x) return x-y; } }
/* mesma regra do original (FUN_00527c10): sem validar bytes de continuacao; sequencia impossivel vira NUL */
WCHAR *utf8_to_w(const char *q,int n){ const u8 *s=(const u8*)q; if(n<0) n=lstrlenA(q); WCHAR *w=mem_alloc((n+1)*2),*d=w; for(int i=0;i<n;){ u32 b=s[i],c1=i+1<n?s[i+1]:0,c2=i+2<n&&c1?s[i+2]:0,c3=i+3<n&&c2?s[i+3]:0; if(b<0x80){ *d++=(WCHAR)b; i++; } else if((b&0xe0)==0xc0&&c1){ *d++=(WCHAR)((b&0x1f)<<6|(c1&0x3f)); i+=2; } else if((b&0xf0)==0xe0&&c1&&c2){ *d++=(WCHAR)((b<<6|(c1&0x3f))<<6|(c2&0x3f)); i+=3; } else if((b&0xf8)==0xf0&&c1&&c2&&c3){ u32 u=(((b&7)<<6|(c1&0x3f))<<6|(c2&0x3f))<<6|(c3&0x3f); if(u>0xffff){ *d++=(WCHAR)(((u-0x10000)>>10)+0xd800); u=((u-0x10000)&0x3ff)+0xdc00; } *d++=(WCHAR)u; i+=4; } else { *d++=0; i++; } } *d=0; return w; }
char *w_to_utf8(const WCHAR *s,int n,int *outn){ if(n<0) n=wlen(s); int k=n?WideCharToMultiByte(CP_UTF8,0,s,n,0,0,0,0):0; char *c=mem_alloc(k+1); if(k) WideCharToMultiByte(CP_UTF8,0,s,n,c,k,0,0); c[k]=0; if(outn)*outn=k; return c; }
void wb_add(WBuf *b,const WCHAR *s,int n){ if(b->n+n+1>b->cap){ b->cap=(b->n+n+1)*2+32; b->p=mem_realloc(b->p,b->cap*sizeof(WCHAR)); } for(int i=0;i<n;i++) b->p[b->n+i]=s[i]; b->n+=n; b->p[b->n]=0; }
void wb_str(WBuf *b,const WCHAR *s){ wb_add(b,s?s:L"",wlen(s)); }
void wb_chr(WBuf *b,WCHAR c){ wb_add(b,&c,1); }
void wb_free(WBuf *b){ mem_free(b->p); b->p=0; b->n=b->cap=0; }
static void num(WBuf *b,u64 v,int base,int width,WCHAR pad,int neg){ WCHAR t[72]; int k=0; do{ int d=(int)(v%base); t[k++]=d<10?'0'+d:'a'+d-10; v/=base; }while(v); if(neg&&pad!='0') t[k++]='-'; while(k<width&&k<70) t[k++]=pad; if(neg&&pad=='0') t[k++]='-'; while(k) wb_chr(b,t[--k]); }
void wb_u64(WBuf *b,u64 v){ num(b,v,10,0,' ',0); }
void wb_commas(WBuf *b,u64 v){ /* agrupamento do usuario, como GetNumberFormat sem casas decimais */
  WCHAR sep[8]=L",",grp[16]=L"3;0"; GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_STHOUSAND,sep,8); GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_SGROUPING,grp,16);
  WCHAR t[32]; int k=0; do{ t[k++]='0'+(int)(v%10); v/=10; }while(v);
  int g=grp[0]>='0'&&grp[0]<='9'?grp[0]-'0':3; for(int i=k-1;i>=0;i--){ wb_chr(b,t[i]); if(i&&g&&i%g==0) wb_str(b,sep); } }
void wb_vfmt(WBuf *b,const WCHAR *f,va_list a){
  for(;*f;f++){ if(*f!='%'){ wb_chr(b,*f); continue; } f++; WCHAR pad=' '; int w=0,l64=0; if(*f=='0'){ pad='0'; f++; } while(*f>='0'&&*f<='9') w=w*10+*f++-'0';
    if(f[0]=='I'&&f[1]=='6'&&f[2]=='4'){ l64=1; f+=3; } else if(*f=='l') f++;
    switch(*f){ case 's': case 'S': wb_str(b,va_arg(a,const WCHAR*)); break; case 'c': wb_chr(b,(WCHAR)va_arg(a,int)); break;
      case 'd': { i64 v=l64?va_arg(a,i64):va_arg(a,int); num(b,v<0?(u64)-v:(u64)v,10,w,pad,v<0); break; }
      case 'u': num(b,l64?va_arg(a,u64):va_arg(a,u32),10,w,pad,0); break; case 'x': num(b,l64?va_arg(a,u64):va_arg(a,u32),16,w,pad,0); break;
      case '%': wb_chr(b,'%'); break; case 0: return; default: wb_chr(b,'%'); wb_chr(b,*f); } } }
void wb_fmt(WBuf *b,const WCHAR *f,...){ va_list a; va_start(a,f); wb_vfmt(b,f,a); va_end(a); }
WCHAR *wfmt(const WCHAR *f,...){ WBuf b={0}; va_list a; va_start(a,f); wb_vfmt(&b,f,a); va_end(a); if(!b.p) return wdup(L""); return b.p; }
u8 *file_read(const WCHAR *fn,u32 *n){ HANDLE h=CreateFileW(fn,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0); if(h==INVALID_HANDLE_VALUE) return 0;
  LARGE_INTEGER z; if(!GetFileSizeEx(h,&z)||z.QuadPart>0x7fffffff){ CloseHandle(h); return 0; } u8 *p=mem_alloc(z.LowPart+2); DWORD got=0; if(z.LowPart&&!ReadFile(h,p,z.LowPart,&got,0)){ CloseHandle(h); mem_free(p); return 0; } CloseHandle(h); p[got]=p[got+1]=0; *n=got; return p; }
WCHAR *file_read_text_utf8(const WCHAR *fn){ u32 n; u8 *p=file_read(fn,&n); if(!p) return 0; int o=n>=3&&p[0]==0xEF&&p[1]==0xBB&&p[2]==0xBF?3:0; WCHAR *w=utf8_to_w((char*)p+o,n-o); mem_free(p); return w; }
/* the folders under AppData are created when the first file is saved, not when the program opens */
BOOL appdata_dirs; void dir_of_file(const WCHAR *f){ if(!appdata_dirs||!f) return; int n=wlen(f); while(n>0&&f[n-1]!='\\') n--; if(n<2) return; WCHAR *d=wndup(f,n-1); CreateDirectoryW(d,0); mem_free(d); }
BOOL file_write_utf8(const WCHAR *fn,const WCHAR *s,int n,BOOL bom){ int k; char *c=w_to_utf8(s,n,&k); HANDLE h=CreateFileW(fn,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); if(h==INVALID_HANDLE_VALUE){ mem_free(c); return FALSE; } DWORD w; BOOL ok=TRUE; if(bom) ok=WriteFile(h,"\xEF\xBB\xBF",3,&w,0); if(ok&&k) ok=WriteFile(h,c,k,&w,0)&&w==(DWORD)k; CloseHandle(h); mem_free(c); return ok; }
static void ord1(void **a,int n,cmpfn f){ if(n<2) return; void **t=mem_alloc(n*sizeof(void*)),**s=a,**d=t; for(int w=1;w<n;w*=2){ for(int i=0;i<n;i+=2*w){ int l=i,m=i+w<n?i+w:n,r=m,e=i+2*w<n?i+2*w:n,k=i; if(r>=e||f(s[r],s[r-1])>=0){ for(;k<e;k++) d[k]=s[k]; continue; } while(l<m&&r<e) d[k++]=f(s[r],s[l])<0?s[r++]:s[l++]; while(l<m) d[k++]=s[l++]; while(r<e) d[k++]=s[r++]; } void **x=s; s=d; d=x; if(w>0x3fffffff) break; } if(s!=a) for(int i=0;i<n;i++) a[i]=s[i]; mem_free(t); }
/* varias linhas de execucao: f(u,k,nk) para k=0..nk-1; quem chama tambem trabalha. Se ja houver um uso em andamento, faz tudo na propria linha */
static struct { ParFn f; void *u; int nk,nt; volatile LONG prox,falta,uso; HANDLE ini,fim; } par;
static void par_faz(void){ for(LONG k;(k=InterlockedIncrement(&par.prox)-1)<par.nk;) par.f(par.u,(int)k,par.nk); }
static DWORD WINAPI par_linha(void *a){ (void)a; for(;;){ WaitForSingleObject(par.ini,INFINITE); par_faz(); if(!InterlockedDecrement(&par.falta)) SetEvent(par.fim); } return 0; }
void par_run(ParFn f,void *u,int nk){ if(nk<2||InterlockedExchange(&par.uso,1)){ for(int k=0;k<nk;k++) f(u,k,nk); return; }
  if(!par.ini){ SYSTEM_INFO z; GetSystemInfo(&z); int q=(int)z.dwNumberOfProcessors-1; if(q>11) q=11; par.ini=CreateSemaphoreW(0,0,64,0); par.fim=CreateEventW(0,FALSE,FALSE,0); for(int i=0;i<q;i++){ HANDLE h=CreateThread(0,65536,par_linha,0,0,0); if(h){ par.nt++; CloseHandle(h); } } }
  par.f=f; par.u=u; par.nk=nk; par.prox=0; if(par.nt){ par.falta=par.nt; ReleaseSemaphore(par.ini,par.nt,0); } par_faz(); if(par.nt) WaitForSingleObject(par.fim,INFINITE); InterlockedExchange(&par.uso,0); }
typedef struct { void **s,**d; int n,w,nk; cmpfn f; } POrd;
static void po_bloco(void *u,int k,int nk){ POrd *p=u; (void)nk; int a=k*p->w,b=a+p->w; if(b>p->n) b=p->n; if(a<b) ord1(p->s+a,b-a,p->f); }
/* quantos dos z primeiros da juncao saem da esquerda (empate: esquerda primeiro) */
static int po_corte(void **A,int na,void **B,int nb,int z,cmpfn f){ int l=z>nb?z-nb:0,h=z<na?z:na; while(l<h){ int m=(l+h)/2; if(f(B[z-m-1],A[m])<0) h=m; else l=m+1; } return l; }
static void po_junta(void *u,int k,int nk){ POrd *p=u; int c=p->n/nk+1,x=k*c,y=x+c; if(y>p->n) y=p->n; while(x<y){ int i=x/(2*p->w)*(2*p->w),m=i+p->w<p->n?i+p->w:p->n,e=i+2*p->w<p->n?i+2*p->w:p->n,t=y<e?y:e; void **A=p->s+i,**B=p->s+m; int na=m-i,nb=e-m; if(!nb||p->f(B[0],A[na-1])>=0){ for(;x<t;x++) p->d[x]=p->s[x]; continue; }
    int l=po_corte(A,na,B,nb,x-i,p->f),r=x-i-l; for(;x<t;x++) p->d[x]=l<na&&(r>=nb||p->f(B[r],A[l])>=0)?A[l++]:B[r++]; } }
void ptr_sort_par(void **a,int n,cmpfn f){ if(n<4096){ ord1(a,n,f); return; } POrd p={a,0,n,(n+31)/32,32,f}; void **t=mem_alloc(n*sizeof(void*)); par_run(po_bloco,&p,32); p.d=t; for(;p.w<n;p.w*=2){ par_run(po_junta,&p,32); void **x=p.s; p.s=p.d; p.d=x; } if(p.s!=a) CopyMemory(a,p.s,n*sizeof(void*)); mem_free(t); }
void ptr_sort(void **a,int n,cmpfn f){ ord1(a,n,f); }
/* auxiliares de 64 bits que normalmente viriam de libgcc i686 */
static u64 udm(u64 a,u64 b,u64 *r){ u64 q=0,x=0; if(!(a>>32)&&!(b>>32)){ if(r)*r=(u32)a%(u32)b; return (u32)a/(u32)b; } for(int i=63;i>=0;i--){ x=(x<<1)|((a>>i)&1); if(x>=b){ x-=b; q|=1ull<<i; } } if(r)*r=x; return q; }
u64 __udivdi3(u64 a,u64 b){ return udm(a,b,0); } u64 __umoddi3(u64 a,u64 b){ u64 r; udm(a,b,&r); return r; }
u64 __udivmoddi4(u64 a,u64 b,u64 *r){ return udm(a,b,r); }
i64 __divdi3(i64 a,i64 b){ int s=(a<0)^(b<0); u64 q=udm(a<0?-(u64)a:a,b<0?-(u64)b:b,0); return s?-(i64)q:(i64)q; }
i64 __moddi3(i64 a,i64 b){ u64 r; udm(a<0?-(u64)a:a,b<0?-(u64)b:b,&r); return a<0?-(i64)r:(i64)r; }
i64 __divmoddi4(i64 a,i64 b,i64 *r){ i64 q=__divdi3(a,b); *r=a-q*b; return q; }
#define GD(n,a,b,c,d,e,f,g,h,i,j,k) const GUID n={a,b,c,{d,e,f,g,h,i,j,k}};
GD(IID_IPersistStream,0x00000109,0,0,0xc0,0,0,0,0,0,0,0x46)
GD(IID_IFilter,0x89bcb740,0x6119,0x101a,0xbc,0xb7,0,0xdd,1,6,0x55,0xaf)
GD(IID_IShellItem,0x43826d1e,0xe718,0x42ee,0xbc,0x55,0xa1,0xe2,0x61,0xc3,0x7b,0xfe)
GD(IID_IShellItem2,0x7e9fb0d3,0x919f,0x4307,0xab,0x2e,0x9b,0x18,0x60,0x31,0x0c,0x93)
