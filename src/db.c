#include "db.h"
#include <shellapi.h>
u16 fold_case[65536],fold_mark[65536],fold_all[65536],fold_win[65536];
#if EV_VER==15
#include "dobra15.h"
#else
#include "dobra14.h"
#endif
/* minuscula, sem acento e as duas juntas; na 1.5 o valor 0x36f quer dizer "ignorar" (sinais combinantes) */
static void dobra(u16 *t,const u16 (*r)[3],int n,BOOL az){ for(int i=0;i<65536;i++) t[i]=(u16)i; for(int i=0;i<n;i++) for(int k=0;k<(r[i][1]&255);k++) t[r[i][0]+k*(r[i][1]>>8&15)]=(u16)(r[i][2]+k*(r[i][1]>>12)); if(az) for(int i='A';i<='Z';i++) t[i]=(u16)(i+32); }
#define DB(t,r,az) dobra(t,r,sizeof r/sizeof *r,az)
#if EV_VER==15
static void peso_init(void);
#endif
void fold_init(void){ if(fold_case[1]) return; for(int i=0;i<65536;i++) fold_win[i]=(u16)i; for(int i=1;i<65536;i++) if(i<0xd800||i>0xdfff) fold_win[i]=(u16)(ULONG_PTR)CharLowerW((LPWSTR)(ULONG_PTR)i); DB(fold_mark,D_ace,FALSE); DB(fold_all,D_amb,TRUE); DB(fold_case,D_min,TRUE);
#if EV_VER==15
  peso_init();
#endif
}
void vec_add(Vec *v,Item *i){ if(v->n>=v->cap){ v->cap=v->cap*2+256; v->v=mem_realloc(v->v,v->cap*sizeof(Item*)); } v->v[v->n++]=i; }
int db_fdirty=1; /* mudou algum tamanho ou parentesco */
static u32 db_ver; /* muda quando entra ou sai item; ordens guardadas de outra versao nao valem */
void db_muda(void){ db_ver++; }
/* itens e nomes em blocos de 64 KB: vizinhos na memoria e sem cabecalho por item. O inicio do bloco conta os pedacos vivos; o ultimo a sair devolve o bloco */
static struct { u8 *b; u32 u; } bl[2]; static volatile LONG bl_lk;
static void bl_menos(u8 *b){ if(!--*(LONG*)b) VirtualFree(b,0,MEM_RELEASE); }
static void *bl_pega(int k,u32 z){ u8 *p; while(InterlockedExchange(&bl_lk,1)) Sleep(0); if(z>65536-16){ p=VirtualAlloc(0,z+16,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE); if(!p) ExitProcess(0xE0000001u); *(LONG*)p=1; p+=16; } else { if(!bl[k].b||bl[k].u+z>65536){ if(bl[k].b) bl_menos(bl[k].b); bl[k].b=VirtualAlloc(0,65536,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE); if(!bl[k].b) ExitProcess(0xE0000001u); *(LONG*)bl[k].b=1; bl[k].u=16; } p=bl[k].b+bl[k].u; bl[k].u+=z; ++*(LONG*)bl[k].b; } InterlockedExchange(&bl_lk,0); return p; }
static void bl_solta(void *p){ if(!p) return; while(InterlockedExchange(&bl_lk,1)) Sleep(0); bl_menos((u8*)((ULONG_PTR)p&~(ULONG_PTR)65535)); InterlockedExchange(&bl_lk,0); }
static WCHAR *bl_nome(const WCHAR *s,int n){ WCHAR *d=bl_pega(1,(n+1)*2); CopyMemory(d,s,n*2); d[n]=0; return d; }
void item_nome(Item *x,const WCHAR *s,int n){ WCHAR *v=x->name; x->name=bl_nome(s,n); x->len=n; bl_solta(v); db_ver++; }
/* a soma das pastas acompanha cada mudanca; sem soma pronta, fica para db_fsizes */
void db_soma(Item *p,long long d){ if(!p||!p->hs){ db_fdirty=1; return; } if(d) for(;p&&!p->dead;p=p->parent) p->size+=d; }
Item *db_add(Db *d,Item *p,const WCHAR *nm,int n,BOOL folder,u32 attr,u64 size,u64 dm,u64 dc,u64 da){ Item *i=bl_pega(0,(sizeof(Item)+7)&~7); if(folder&&p&&p->hs) size=0,i->hs=1; else db_soma(p,folder?0:(long long)size); db_ver++; i->parent=p; i->name=bl_nome(nm,n); i->len=n; i->folder=folder!=0; i->root=!p; i->attr=attr; i->size=size; i->dm=dm; i->dc=dc; i->da=da; i->seq=d->nseq++; if(p){ if(folder) p->nfold++; else p->nfile++; } vec_add(folder?&d->folders:&d->files,i); return i; }
/* o nome da lista de origem e um so para todos os itens dela; fica ate o fim do programa */
WCHAR *fl_share(const WCHAR *s,int n){ static struct FlS { struct FlS *nx; int n; WCHAR *s; } *L; static volatile LONG k; while(InterlockedExchange(&k,1)) Sleep(0); struct FlS *f=L; for(;f;f=f->nx){ if(f->n!=n) continue; int i=0; while(i<n&&f->s[i]==s[i]) i++; if(i==n) break; } if(!f){ f=mem_alloc(sizeof *f); f->n=n; f->s=wndup(s,n); f->nx=L; L=f; } WCHAR *r=f->s; InterlockedExchange(&k,0); return r; }
static void ifree(Item *i){ bl_solta(i->name); mem_free(i->nhost); bl_solta(i); }
void db_clear(Db *d){ db_ver++; for(int i=0;i<d->folders.n;i++) ifree(d->folders.v[i]); for(int i=0;i<d->files.n;i++) ifree(d->files.v[i]); mem_free(d->folders.v); mem_free(d->files.v); ZeroMemory(d,sizeof *d); }
void db_kill(Db *d,Item *x){ (void)d; if(x->dead) return; x->dead=1; if(x->folder&&!x->hs) db_fdirty=1; else db_soma(x->parent,-(long long)x->size); db_ver++; if(x->parent){ if(x->folder) x->parent->nfold--; else x->parent->nfile--; } }
void db_compact(Db *d){ db_ver++; /* propaga remocao aos descendentes e libera */
  for(int again=1;again;){ again=0; for(int i=0;i<d->folders.n;i++){ Item *f=d->folders.v[i]; if(!f->dead&&f->parent&&f->parent->dead){ f->dead=1; again=1; } } }
  Vec *vv[2]={&d->files,&d->folders}; for(int k=0;k<2;k++) for(int i=0;i<vv[k]->n;i++){ Item *f=vv[k]->v[i]; if(f->parent&&f->parent->dead) f->dead=1; }
  for(int k=0;k<2;k++){ int o=0; for(int i=0;i<vv[k]->n;i++){ Item *f=vv[k]->v[i]; if(f->dead) f->mark=0xDD; else vv[k]->v[o++]=f; } vv[k]->n=o; } }
static int up(const Item *i,WBuf *b){ if(i->parent){ up(i->parent,b); if(b->n&&b->p[b->n-1]!='\\') wb_chr(b,'\\'); } wb_add(b,i->name,i->len); return b->n; }
int item_full(const Item *i,WBuf *b){ int s=b->n; up(i,b); return b->n-s; }
int item_path(const Item *i,WBuf *b){ if(!i->parent) return 0; return item_full(i->parent,b); }
const WCHAR *item_ext(const Item *i){ if(i->folder) return L""; for(int k=i->len-1;k>=0;k--) if(i->name[k]=='.') return i->name+k+1; return L""; }
Item *db_find(Db *d,const WCHAR *full){ WBuf b={0}; Item *r=0; int L=wlen(full); const WCHAR *nm=full+L; while(nm>full&&nm[-1]!='\\') nm--; for(int k=0;k<2&&!r;k++){ Vec *v=k?&d->files:&d->folders; for(int i=0;i<v->n;i++){ Item *x=v->v[i]; if(x->dead||(x->parent&&wcmpi_ascii(x->name,nm))) continue; b.n=0; item_full(x,&b); if(!lstrcmpiW(b.p?b.p:L"",full)){ r=x; break; } } } wb_free(&b); return r; }
BOOL wild_match(const WCHAR *p,int pn,const WCHAR *s,int n,BOOL cs,BOOL dia){ int i=0,j=0,sp=-1,sj=0; while(j<n){ if(i<pn&&p[i]=='*'){ sp=i++; sj=j; continue; } if(i<pn){ WCHAR a=p[i],b=s[j]; if(!cs||!dia){ const u16 *t=cs?fold_mark:dia?fold_case:fold_all; a=t[a]; b=t[b]; } if(p[i]=='?'||a==b){ if(EV_VER!=15&&p[i]=='?'&&b>=0xd800&&b<0xdc00&&j+1<n) j++; /* 1.4 conta caracteres UTF-8 */ i++; j++; continue; } } if(sp<0) return FALSE; i=sp+1; j=++sj; } while(i<pn&&p[i]=='*') i++; return i==pn; }
static BOOL wild_list(const WCHAR *l,const WCHAR *s,const WCHAR *full){ for(;l&&*l;){ const WCHAR *e=l; while(*e&&*e!=';') e++; int bs=0; for(const WCHAR *q=l;q<e;q++) bs|=*q=='\\'; const WCHAR *t=bs?full:s; if(e>l&&wild_match(l,(int)(e-l),t,wlen(t),FALSE,TRUE)) return TRUE; l=*e?e+1:e; } return FALSE; }
static BOOL excluded(const DbExcl *x,const WCHAR *nm,const WCHAR *full,BOOL folder,u32 at){ if(!x) return FALSE; if(x->ex_hidden&&(at&FILE_ATTRIBUTE_HIDDEN)) return TRUE; if(x->ex_system&&(at&FILE_ATTRIBUTE_SYSTEM)) return TRUE;
  if(folder){ if(x->ex_enabled) for(int i=0;i<x->nexf;i++) if(!lstrcmpiW(x->ex_folders[i],full)||wild_list(x->ex_folders[i],nm,full)) return TRUE; return FALSE; }
  if(x->inc_files&&*x->inc_files&&!wild_list(x->inc_files,nm,full)) return TRUE; return x->ex_files&&*x->ex_files&&wild_list(x->ex_files,nm,full); }
BOOL db_excluded(const DbExcl *x,const WCHAR *nm,const WCHAR *full,BOOL folder,u32 at){ return excluded(x,nm,full,folder,at); }
static u64 ft(FILETIME f){ return ((u64)f.dwHighDateTime<<32)|f.dwLowDateTime; }
/* juncoes sao percorridas (1.4 sempre, 1.5 conforme follow_reparse_points). O original nao tem defesa contra laco e varre sem fim;
   aqui a juncao que aponta para uma pasta acima dela mesma e a unica nao percorrida */
int db_follow=1; static BOOL laco(const WCHAR *f){ BOOL r=FALSE; WCHAR *t=mem_alloc(0x8000*2),*p=mem_alloc(0x8000*2); int k=wlen(f); while(k>0&&f[k-1]!='\\') k--; WCHAR *pai=wndup(f,k); HANDLE a=CreateFileW(f,0,7,0,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,0),b=CreateFileW(pai,0,7,0,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,0); if(a!=INVALID_HANDLE_VALUE&&b!=INVALID_HANDLE_VALUE){ DWORD n=GetFinalPathNameByHandleW(a,t,0x7fff,0),m=GetFinalPathNameByHandleW(b,p,0x7fff,0); if(n&&n<0x7fff&&m&&m<0x7fff){ if(t[n-1]=='\\') n--; if(p[m-1]=='\\') m--; r=n<=m&&CompareStringOrdinal(t,(int)n,p,(int)n,TRUE)==CSTR_EQUAL&&(m==n||p[n]=='\\'); } } if(a!=INVALID_HANDLE_VALUE) CloseHandle(a); if(b!=INVALID_HANDLE_VALUE) CloseHandle(b); mem_free(t); mem_free(p); mem_free(pai); return r; }
static int scan(Db *d,Item *p,WBuf *path,const DbExcl *x,volatile LONG *cancel){ int base=path->n,c=0; if(base&&path->p[base-1]!='\\') wb_chr(path,'\\'); int b2=path->n; wb_chr(path,'*'); WIN32_FIND_DATAW *f=mem_alloc(sizeof *f); WBuf pre={0}; if(path->n>=248&&path->p[0]!='\\') wb_str(&pre,L"\\\\?\\"); wb_add(&pre,path->p,path->n);
  HANDLE h=FindFirstFileW(pre.p,f);
#if EV_VER==15
  /* pasta que existe mas nao abre porque o destino sumiu: o original espera por ela ("Scanning ...") */
  while(h==INVALID_HANDLE_VALUE&&cancel&&!*cancel&&GetLastError()==ERROR_PATH_NOT_FOUND){ path->p[b2-1]=0; DWORD at=GetFileAttributesW(path->p); path->p[b2-1]='\\'; if(at==INVALID_FILE_ATTRIBUTES||!(at&FILE_ATTRIBUTE_REPARSE_POINT)) break; for(int z=0;z<10&&!*cancel;z++) Sleep(100); h=FindFirstFileW(pre.p,f); }
#endif
  wb_free(&pre); if(h!=INVALID_HANDLE_VALUE){ do{ if(cancel&&*cancel) break; const WCHAR *n=f->cFileName; if(n[0]=='.'&&(!n[1]||(n[1]=='.'&&!n[2]))) continue; path->n=b2; wb_str(path,n); BOOL fo=(f->dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0; if(excluded(x,n,path->p,fo,f->dwFileAttributes)) continue;
      Item *i=db_add(d,p,n,wlen(n),fo,f->dwFileAttributes,fo?0:((u64)f->nFileSizeHigh<<32)|f->nFileSizeLow,ft(f->ftLastWriteTime),ft(f->ftCreationTime),ft(f->ftLastAccessTime)); c++; if(fo&&(!(f->dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||(db_follow&&!laco(path->p)))){ c+=scan(d,i,path,x,cancel); if((f->dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&d->folders.n&&d->folders.v[d->folders.n-1]==i&&GetFileAttributesW(path->p)==INVALID_FILE_ATTRIBUTES){ d->folders.n--; if(p) p->nfold--; c--; /* sumiu durante a espera */ } } }while(FindNextFileW(h,f)); FindClose(h); } mem_free(f); path->n=base; path->p[base]=0; return c; }
int db_scan(Db *d,const WCHAR *root,const DbExcl *x,volatile LONG *cancel){ WBuf b={0}; int n=wlen(root); while(n>0&&root[n-1]=='\\') n--; wb_add(&b,root,n); WIN32_FILE_ATTRIBUTE_DATA a={0}; if(!GetFileAttributesExW(n==2?root:b.p,GetFileExInfoStandard,&a)&&n!=2){ wb_free(&b); return -1; }
  Item *r=db_add(d,0,b.p,n,TRUE,a.dwFileAttributes,0,ft(a.ftLastWriteTime),ft(a.ftCreationTime),ft(a.ftLastAccessTime)); int c=1+scan(d,r,&b,x,cancel); wb_free(&b); return c; }
#if EV_VER==15
/* comparacao de nomes do original: pesos proprios, simbolos de peso 0 ignorados, letras duplas expandidas e
   grupos de algarismos (de qualquer escrita) valendo pelo numero; no empate, mais zeros a esquerda vem antes */
#include "pesos15.h"
static u16 peso[65536]; static void peso_init(void){ int k=0; for(int i=0;i<(int)(sizeof PESO/sizeof *PESO);i++) for(int n=0;n<PESO[i][1]&&k<65536;n++) peso[k++]=PESO[i][0]?(u16)(PESO[i][0]+n):0; }
typedef struct { const WCHAR *p,*e,*x; int nx; } NPos;
#define NZ 0x19e4
#define NDIG(w) ((w)>=NZ&&(w)<0x1cda)
/* proximo peso; "so" = dentro de um numero, onde letra dupla encerra sem ser consumida */
static int npeso(NPos *s,BOOL so){ if(s->nx){ s->nx--; return PESO_A[(u8)*s->x++]; } if(s->p>=s->e) return 0; u32 c=*s->p; if(c<0x80){ s->p++; return PESO_A[c]; } int k=1; if(c>=0xd800&&c<0xdc00&&s->p+1<s->e&&s->p[1]>=0xdc00&&s->p[1]<0xe000){ s->p+=2; return ((c-0xd800)<<10)+(s->p[-1]-0xdc00)+0x10000; }
  c=fold_all[c]; if(c==0xfb03||c==0xfb04||(c>=0x300&&c<0x370)){ if(so) return 0; s->p+=k; if(c==0x36f) return 0; static const WCHAR ffi[]=L"ffi",ffl[]=L"ffl"; static WCHAR ex[0x6f*2]; if(!ex[0]) for(int i=0;i<(int)sizeof EXPAN-1&&i<0x6f*2;i++) ex[i]=(u8)EXPAN[i]; if(c>=0xfb03){ s->x=c==0xfb03?ffi:ffl; s->nx=3; } else { s->x=ex+(c-0x300)*2; s->nx=2; } return 0; } s->p+=k; return peso[c]; }
#define NFIM(s) ((s).p>=(s).e&&!(s).nx)
int cmp_nn(const WCHAR *a,int la,const WCHAR *b,int lb){ NPos A={a,a+la,0,0},B={b,b+lb,0,0}; for(;;){ int x=0,y=0; while(!x&&!NFIM(A)) x=npeso(&A,FALSE); while(!y&&!NFIM(B)) y=npeso(&B,FALSE); if(!x&&!y) return 0; if(!NDIG(x)||!NDIG(y)){ if(x!=y) return x-y; continue; }
    int za=0,zb=0,c=0; NPos sa=A,sb=B; while(x==NZ){ za++; sa=A; x=NFIM(A)?0:npeso(&A,TRUE); } while(y==NZ){ zb++; sb=B; y=NFIM(B)?0:npeso(&B,TRUE); }
    while(NDIG(x)){ if(!NDIG(y)) return 1; if(x!=y&&!c) c=x-y; sa=A; sb=B; x=NFIM(A)?0:npeso(&A,TRUE); y=NFIM(B)?0:npeso(&B,TRUE); } if(NDIG(y)) return -1; if(c) return c; if(za!=zb) return za<zb?1:-1; A=sa; B=sb; } }
int cmp_names(const WCHAR *a,const WCHAR *b){ return cmp_nn(a,wlen(a),b,wlen(b)); }
/* ordem dos bytes em UTF-8: igual a dos codigos, com os pares substitutos por ultimo */
int cmp_by(const WCHAR *a,int la,const WCHAR *b,int lb){ for(int i=0;;i++){ if(i>=la||i>=lb) return (i<la)-(i<lb); if(a[i]!=b[i]){ BOOL p=(a[i]&0xf800)==0xd800,q=(b[i]&0xf800)==0xd800; return p!=q?(p?1:-1):a[i]<b[i]?-1:1; } } }
static int tiporaiz(const Item *r){ const WCHAR *s=r->name; if(r->len>1){ if((s[0]|32)>='a'&&(s[0]|32)<='z') return s[1]==':'?0:255; if(s[0]=='\\'&&s[1]=='\\') return 1; } return 255; }
/* caminhos de cima para baixo; "sep" divide tambem o nome da raiz ("C:\a\b") nas pastas que o formam */
int cpath(const Item *a,const Item *b,BOOL sep,BOOL by){ if(a==b) return 0; const Item *va[128],*vb[128],**x=va,**y=vb; int na=0,nb=0; for(const Item *q=a;q;q=q->parent) na++; for(const Item *q=b;q;q=q->parent) nb++; if(na>128) x=mem_alloc(na*sizeof *x); if(nb>128) y=mem_alloc(nb*sizeof *y); int i=0,j=0,c=0; for(const Item *q=a;q;q=q->parent) x[i++]=q; for(const Item *q=b;q;q=q->parent) y[j++]=q;
  if(i&&j){ int p=tiporaiz(x[i-1]),q=tiporaiz(y[j-1]); if(p!=q) c=p<q?-1:1; } if(!c) while(i&&j&&x[i-1]==y[j-1]) i--,j--; const WCHAR *s=0,*t=0; int ls=0,lt=0; while(!c){ if(!ls){ if(!i){ c=lt||j?-1:0; break; } i--; s=x[i]->name; ls=x[i]->len; } if(!lt){ if(!j){ c=1; break; } j--; t=y[j]->name; lt=y[j]->len; } int k=ls,m=lt,dk=0,dm=0; if(sep){ for(k=0;k<ls&&s[k]!='\\'&&s[k]!='/';k++); for(m=0;m<lt&&t[m]!='\\'&&t[m]!='/';m++); dk=k<ls; dm=m<lt; } c=by?cmp_by(s,k,t,m):cmp_nn(s,k,t,m); s+=k+dk; ls-=k+dk; t+=m+dm; lt-=m+dm; }
  if(x!=va) mem_free(x); if(y!=vb) mem_free(y); return c; }
static int cp(const Item *a,const Item *b){ return cpath(a,b,FALSE,FALSE); }
#else
int cmp_names(const WCHAR *a,const WCHAR *b){ for(;;a++,b++){ u16 x=fold_all[*a],y=fold_all[*b]; if(x!=y||!x){ if(x!=y) return (int)x-(int)y; return 0; } } }
static int cpx(const Item *a,const Item *b,BOOL bin){ /* 1.4: o caminho e comparado como um texto so; a barra vale o proprio caractere */ if(a==b) return 0; const Item *va[64],*vb[64]; int na=0,nb=0; for(const Item *q=a;q&&na<64;q=q->parent) va[na++]=q; for(const Item *q=b;q&&nb<64;q=q->parent) vb[nb++]=q; while(na&&nb&&va[na-1]==vb[nb-1]) na--,nb--; if(!na||!nb) return na-nb; int i=na-1,j=nb-1; const WCHAR *x=va[i]->name,*y=vb[j]->name; for(;;){ WCHAR c=*x,d=*y; if(c) x++; else if(i){ c='\\'; x=va[--i]->name; } if(d) y++; else if(j){ d='\\'; y=vb[--j]->name; } if(c!=d){ if(bin) return c<d?-1:1; u16 u=fold_all[c],v=fold_all[d]; if(u!=v) return (int)u-(int)v; } if(!c||!d) break; } return 0; }
static int cp(const Item *a,const Item *b){ return cpx(a,b,FALSE); }
#endif
static int gsort; static BOOL gasc;
void type_name(const Item *i,WCHAR *o,int cap){ static struct { WCHAR e[24],t[80]; } c[256]; static int nc; WCHAR k[24]; if(i->folder) lstrcpyW(k,L"\\"); else { k[0]='.'; wcpyn(k+1,item_ext(i),23); } for(int q=0;q<nc;q++) if(!lstrcmpiW(c[q].e,k)){ wcpyn(o,c[q].t,cap); return; }
  SHFILEINFOW s={0}; SHGetFileInfoW(i->folder?L"x":k[1]?k:L"x",i->folder?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL,&s,sizeof s,SHGFI_TYPENAME|SHGFI_USEFILEATTRIBUTES); wcpyn(o,s.szTypeName,cap); if(nc<256){ lstrcpyW(c[nc].e,k); wcpyn(c[nc].t,s.szTypeName,80); nc++; } }
#define CMP(x,y) ((x)<(y)?-1:(x)>(y)?1:0)
#if EV_VER==15
static int g_path; /* ordenando por caminho, o desempate compara os bytes do caminho antes dos do nome */
static int base(const Item *a,const Item *b){ int c=cmp_nn(a->name,a->len,b->name,b->len); if(c) return c; const Item *p=a->parent,*q=b->parent; if(!g_path&&(c=cpath(p,q,TRUE,FALSE))) return c; if(g_path&&(c=cpath(p,q,FALSE,TRUE))) return c; if((c=cmp_by(a->name,a->len,b->name,b->len))) return c; return g_path?0:cpath(p,q,TRUE,TRUE); }
#else
static int base(const Item *a,const Item *b){ /* 1.4: nome, pasta e, no empate, maiusculas primeiro */ int c=cmp_names(a->name,b->name); if(c) return c; BOOL p=a->parent&&b->parent; if(p&&(c=cp(a->parent,b->parent))) return c; const WCHAR *x=a->name,*y=b->name; while(*x&&*x==*y) x++,y++; if(*x!=*y) return *x<*y?-1:1; return p?cpx(a->parent,b->parent,TRUE):0; }
#endif
int db_mix; u32 db_seed; /* 0 pastas primeiro na ordem crescente, 1 misturadas, 2 primeiro na decrescente, 3 sempre primeiro, 4 sempre por ultimo */
int db_pastas(int asc){ return db_mix==3||(!db_mix&&asc)||(db_mix==2&&!asc); } void item_col(Item *i,int c,WBuf *b);
/* 1.5: tamanho das pastas = soma dos arquivos de toda a arvore */
void db_fsizes(Db *d){ if(!db_fdirty) return; db_fdirty=0; db_ver++; for(int i=0;i<d->folders.n;i++){ d->folders.v[i]->size=0; d->folders.v[i]->hs=1; } for(int i=0;i<d->files.n;i++){ Item *x=d->files.v[i]; if(!x->dead) for(Item *p=x->parent;p;p=p->parent) p->size+=x->size; } }
/* lista de arquivos aberta na janela: a soma so muda quando a lista muda */
void db_fsizes_lista(Db *d){ static Db *u; static u32 v; static int n; if(u==d&&v==db_ver&&n==d->files.n) return; int k=db_fdirty; db_fdirty=1; db_fsizes(d); db_fdirty=k; u=d; v=db_ver; n=d->files.n; }
static int kcmp(const Item *a,const Item *b,int gs){ int c=0;
#if EV_VER==15
  if(gs>=0x50) return q_kcmp(a,b,gs);
#endif
  switch(gs){ case S_PATH: if(a->parent&&b->parent) c=cp(a->parent,b->parent); else c=(a->parent!=0)-(b->parent!=0); break; case S_SIZE: c=CMP(a->size,b->size); break; case S_EXT: c=cmp_names(item_ext(a),item_ext(b)); break;
    case S_TYPE: { WCHAR x[80],y[80]; type_name(a,x,80); type_name(b,y,80); c=cmp_names(x,y); break; } case S_DM: c=CMP(a->dm,b->dm); break; case S_DC: c=CMP(a->dc,b->dc); break; case S_DA: c=CMP(a->da,b->da); break; case S_ATTR: if(EV_VER==15){ WBuf p={0},q={0}; item_col((Item*)a,S_ATTR,&p); item_col((Item*)b,S_ATTR,&q); c=lstrcmpW(p.p?p.p:L"",q.p?q.p:L""); wb_free(&p); wb_free(&q); break; } c=CMP(a->attr,b->attr); break;
    case S_FLIST: c=cmp_names(a->flist?a->flist:L"",b->flist?b->flist:L""); break; case S_RUNS: c=CMP(b->runs,a->runs); break; case S_RC: c=CMP(b->rc,a->rc); break; case S_DR: c=CMP(b->dr,a->dr); break; } return c; }
int item_kcmp(const Item *a,const Item *b,int s){ return kcmp(a,b,s); } int item_base(const Item *a,const Item *b){ return base(a,b); }
int db_lv[4]={-1,1,-1,1}; /* segundo e terceiro niveis: coluna e sentido */
static int cmpi(const void *pa,const void *pb){ const Item *a=pa,*b=pb; int c=0; if(db_mix!=1&&a->folder!=b->folder) return db_pastas(gasc)?(a->folder?-1:1):(a->folder?1:-1); if(gsort==S_RND){ u32 x=((u32)a->seq*2+a->folder^db_seed)*2654435761u,y=((u32)b->seq*2+b->folder^db_seed)*2654435761u; x^=x>>15; y^=y>>15; x*=2246822519u; y*=2246822519u; return x<y?-1:x>y; }
  c=kcmp(a,b,gsort); if(!c&&gsort==S_NAME&&db_lv[0]>=0) c=cmp_names(a->name,b->name); /* o nome tambem vale antes do segundo nivel */ if(!c&&db_lv[0]>=0) for(int k=0;k<4&&!c;k+=2) if(db_lv[k]>=0){ int g=db_lv[k]; c=kcmp(a,b,g); if(c) return (g==S_RUNS||g==S_RC||g==S_DR?!db_lv[k+1]:db_lv[k+1])?c:-c; if(g==S_NAME&&(c=cmp_names(a->name,b->name))) return db_lv[k+1]?c:-c; }
  if(!c) c=base(a,b); return gasc?c:-c; }
/* chaves que se comparam sem guardar estado: podem ir para varias linhas de execucao */
static BOOL rapida(int s){ return s>=0&&s<S_N&&s!=S_TYPE&&s!=S_ATTR; }
static BOOL ord_par(void){ return rapida(gsort)&&(db_lv[0]<0||rapida(db_lv[0]))&&(db_lv[2]<0||rapida(db_lv[2])); }
void db_sort(Item **v,int n,int s,BOOL asc){
#if EV_VER==15
  g_path=s==S_PATH; q_kprep(0,0,-1); q_kprep(v,n,s); if(db_lv[0]>=0) q_kprep(v,n,db_lv[0]); if(db_lv[2]>=0) q_kprep(v,n,db_lv[2]);
#endif
  gsort=s; gasc=s==S_RUNS||s==S_RC||s==S_DR?!asc:asc; /* a ordem natural destas tres e decrescente */ (ord_par()?ptr_sort_par:ptr_sort)((void**)v,n,cmpi); }
/* o indice inteiro na ordem pedida, guardado entre pesquisas: o resultado sai dele ja ordenado. A ordem estavel de uma parte e a parte da ordem estavel do todo */
typedef struct { Item **v; int *pos; int n,nf,s,mix,lv[4]; BOOL asc; u32 ver; void *pf,*pa; Db *d; } Ord; static Ord ords[3]; static int nord;
static BOOL prep(int s,BOOL asc){ gsort=s; gasc=s==S_RUNS||s==S_RC||s==S_DR?!asc:asc;
#if EV_VER==15
  g_path=s==S_PATH;
#endif
  return ord_par(); }
void db_ordem_fora(void){ for(int i=0;i<3;i++){ Ord *o=&ords[i]; mem_free(o->v); mem_free(o->pos); ZeroMemory(o,sizeof *o); } }
static void ofora(Ord *o){ mem_free(o->v); mem_free(o->pos); ZeroMemory(o,sizeof *o); }
Item **db_ordem(Db *d,int s,BOOL asc,int *n,int *g,const int **pos){ if(!prep(s,asc)) return 0; int k=d->folders.n+d->files.n; if(!k) return 0;
  for(int i=0;i<3;i++){ Ord *o=&ords[i]; if(o->v&&o->ver!=db_ver) ofora(o); if(o->v&&o->d==d&&o->n==k&&o->nf==d->folders.n&&o->pf==d->folders.v&&o->pa==d->files.v&&o->s==s&&o->asc==asc&&o->mix==db_mix&&o->lv[0]==db_lv[0]&&o->lv[1]==db_lv[1]&&o->lv[2]==db_lv[2]&&o->lv[3]==db_lv[3]){ *n=k; *g=1; *pos=o->pos; return o->v; } }
  Ord *o=&ords[nord++%3]; ofora(o); u32 z=db_ver; Item **v=mem_alloc(k*sizeof *v); CopyMemory(v,d->folders.v,d->folders.n*sizeof *v); CopyMemory(v+d->folders.n,d->files.v,d->files.n*sizeof *v); db_sort(v,k,s,asc);
  o->v=v; o->n=k; o->nf=d->folders.n; o->s=s; o->asc=asc; o->mix=db_mix; CopyMemory(o->lv,db_lv,sizeof o->lv); o->ver=z; o->pf=d->folders.v; o->pa=d->files.v; o->d=d; /* lugar de cada item: vale se seq for unico, o que a volta confere */
  int nq=d->nseq,ok=nq>0; int *r=mem_alloc((nq+1)*sizeof *r); o->pos=mem_alloc(k*sizeof *o->pos); for(int i=0;i<k&&ok;i++){ int q=v[i]->seq; if(q<0||q>=nq) ok=0; else r[q]=i; } for(int i=0;i<k&&ok;i++){ Item *x=i<d->folders.n?d->folders.v[i]:d->files.v[i-d->folders.n]; if(v[o->pos[i]=r[x->seq]]!=x) ok=0; } mem_free(r); if(!ok){ mem_free(o->pos); o->pos=0; }
  *n=k; *g=0; *pos=o->pos; return v; }
typedef struct { Item **v; int n; volatile LONG mal; } Conf;
static void conf(void *u,int k,int nk){ Conf *c=u; int t=c->n/nk+1,a=k*t,b=a+t; if(b>c->n-1) b=c->n-1; for(;a<b&&!c->mal;a++) if(cmpi(c->v[a+1],c->v[a])<0) c->mal=1; }
/* confere: tamanho, data ou nome pode ter mudado depois que a ordem foi guardada */
static BOOL sem_aviso(int s){ return s==S_RUNS||s==S_RC||s==S_DR; } BOOL db_solta(int s){ return sem_aviso(s)||sem_aviso(db_lv[0])||sem_aviso(db_lv[2]); }
BOOL db_em_ordem(Item **v,int n,int s,BOOL asc){ if(!prep(s,asc)) return FALSE; Conf c={v,n,0}; par_run(conf,&c,n<4096?1:32); return !c.mal; }
const Leve *db_leves(Db *d){ static Leve *v; static int n; static u32 ver; static Db *u; static void *pf,*pa; int k=d->folders.n+d->files.n; if(v&&n==k&&ver==db_ver&&u==d&&pf==d->folders.v&&pa==d->files.v) return v; mem_free(v); v=mem_alloc((k+1)*sizeof *v); ver=db_ver; n=k; u=d; pf=d->folders.v; pa=d->files.v;
  for(int i=0;i<k;i++){ Item *x=i<d->folders.n?d->folders.v[i]:d->files.v[i-d->folders.n]; Leve *l=&v[i]; l->name=x->name; l->size=x->size; l->len=x->len; l->folder=x->folder; l->hs=x->hs; l->fora=x->dead||x->imp; SO15(l->raiz=!x->parent;) } return v; }
