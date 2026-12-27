/* Named-pipe IPC of 1.5, used by es.exe 1.1.1 and by version 3 of the SDK.
   One thread owns the pipes; the commands run on the program's thread, like in the original (0x14019a020, 0x14019b350).
   Every message is { u32 code, u32 size } and the data. The client side is in extras/es/source/src/ipc3.c. */
#include "app.h"
#include "plug15.h"
#include <sddl.h>
#ifndef PIPE_REJECT_REMOTE_CLIENTS
#define PIPE_REJECT_REMOTE_CLIENTS 8
#endif
enum { R_MORE=100,R_OK=200,R_BAD=400,R_CANCELLED,R_NOTFOUND=404,R_MEMORY=500,R_COMMAND };
#define WP_PIPE (WM_APP+1)
#define PINK 0xffff00ff
#define MSGMAX 0x10000000                                     /* larger messages end the connection */
#define CHUNK 0xfff8                                          /* data bytes in each part of a long answer */
typedef struct Msg { struct Msg *next; u32 code,len; u8 d[]; } Msg; /* code, len and d are sent as they are */
typedef struct { int p; u32 fl; u8 ty; } Col;                 /* requested property */
typedef struct Cli {
  /* pipe thread */
  struct Cli *inext; HANDLE h; OVERLAPPED ro,wo; int nio; BOOL cl; u32 hdr[2]; Msg *in,*wr; u8 *rp,*wp; u32 rn,wn;
  /* under the lock */
  struct Cli *next; BOOL dead; Msg *rq,**rt,*sq,**st;
  /* program thread */
  WCHAR *s; QOpt o; int mix,omit,ns,sp[8]; u8 sa[8]; Results r; Query *q; u32 ver,hash; BOOL has,chg,wait; int pend;
  u32 fl; u64 off,max; Col *c; u64 nc; BOOL jr; u64 jid,jat; u32 jfl;
} Cli;
static CRITICAL_SECTION cs; static Cli *clis; static HWND mw; static HANDLE th,wake,stop; static DWORD sess; static BOOL hs,anys; static WCHAR *sddl;

static DWORD pol(const WCHAR *n){ HKEY k; DWORD v=0,z=4,t; if(!RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"Software\\Policies\\voidtools\\Everything",0,KEY_READ,&k)){ if(RegQueryValueExW(k,n,0,&t,(BYTE*)&v,&z)||t!=REG_DWORD) v=0; RegCloseKey(k); } return v; }

/* ---- pipe thread ---- */
static void rd(Cli *c);
static void CALLBACK rd_ok(DWORD e,DWORD n,OVERLAPPED *o){ Cli *c=o->hEvent; c->nio--; if(e||c->cl){ c->cl=TRUE; return; } c->rp+=n; c->rn-=n;
  if(!c->rn&&!c->in){ if(c->hdr[1]>MSGMAX){ c->cl=TRUE; return; } Msg *m=mem_alloc(sizeof *m+c->hdr[1]); m->next=0; m->code=c->hdr[0]; m->len=c->hdr[1]; c->in=m; c->rp=m->d; c->rn=m->len; }
  if(!c->rn){ EnterCriticalSection(&cs); *c->rt=c->in; c->rt=&c->in->next; LeaveCriticalSection(&cs); c->in=0; c->rp=(u8*)c->hdr; c->rn=8; PostMessageW(mw,WP_PIPE,0,0); } rd(c); }
static void rd(Cli *c){ ZeroMemory(&c->ro,sizeof c->ro); c->ro.hEvent=c; if(ReadFileEx(c->h,c->rp,c->rn,&c->ro,rd_ok)) c->nio++; else c->cl=TRUE; }
static void wr(Cli *c);
static void CALLBACK wr_ok(DWORD e,DWORD n,OVERLAPPED *o){ Cli *c=o->hEvent; c->nio--; if(e||c->cl){ c->cl=TRUE; return; } c->wp+=n; c->wn-=n; if(!c->wn){ mem_free(c->wr); c->wr=0; } wr(c); }
static void wr(Cli *c){ if(!c->wr){ EnterCriticalSection(&cs); Msg *m=c->sq; if(m&&!(c->sq=m->next)) c->st=&c->sq; LeaveCriticalSection(&cs); if(!m) return; c->wr=m; c->wp=(u8*)&m->code; c->wn=m->len+8; }
  ZeroMemory(&c->wo,sizeof c->wo); c->wo.hEvent=c; if(WriteFileEx(c->h,c->wp,c->wn,&c->wo,wr_ok)) c->nio++; else c->cl=TRUE; }
/* only programs of the same session, unless the administrator allows any */
static BOOL same(HANDLE p){ if(anys) return TRUE; BOOL (WINAPI *f)(HANDLE,PULONG)=(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetNamedPipeClientSessionId"); ULONG s; if(!hs||!f||!f(p,&s)) return FALSE; return s==sess; }
static Cli *joined(HANDLE p,Cli *l){ dbg(PINK,L"IPC pipe connected %p\n",p); if(!same(p)){ CloseHandle(p); return l; } Cli *c=mem_zalloc(sizeof *c); c->h=p; c->rt=&c->rq; c->st=&c->sq; c->rp=(u8*)c->hdr; c->rn=8; c->inext=l; EnterCriticalSection(&cs); Cli **e=&clis; while(*e) e=&(*e)->next; *e=c; LeaveCriticalSection(&cs); rd(c); return c; }
static WCHAR *pname(BOOL s){ WBuf b={0}; wb_str(&b,L"\\\\.\\PIPE\\Everything IPC"); if(s) wb_fmt(&b,L" Session %u",sess); if(instance&&*instance){ int n; char *u=w_to_utf8(instance,wlen(instance),&n); WCHAR e[4]=L"%"; wb_str(&b,L" ("); for(const WCHAR *p=instance;*p;p++) if(*p=='%'||*p==':'||*p=='\\'){ e[1]=L"0123456789ABCDEF"[*p>>4]; e[2]=L"0123456789ABCDEF"[*p&15]; wb_add(&b,e,3); } else wb_chr(&b,*p); wb_chr(&b,')'); mem_free(u); } return b.p; }
static DWORD WINAPI serve3(void *u){ (void)u; SECURITY_ATTRIBUTES sa={sizeof sa,0,FALSE}; WCHAR *nm[2]={pname(FALSE),hs?pname(TRUE):0}; HANDLE lp[2]={INVALID_HANDLE_VALUE,INVALID_HANDLE_VALUE},ev[4]={stop,wake,CreateEventW(0,TRUE,FALSE,0),CreateEventW(0,TRUE,FALSE,0)}; OVERLAPPED co[2]; BOOL first=TRUE; Cli *l=0;
  if(!ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl&&*sddl?sddl:L"D:(A;OICI;GRGW;;;AU)",1,&sa.lpSecurityDescriptor,0)){ dbg(0xffff0000,L"convert security descriptor FAIL %u\n",GetLastError()); mem_free(nm[0]); mem_free(nm[1]); CloseHandle(ev[2]); CloseHandle(ev[3]); return 0; }
  for(;;){ DWORD t=INFINITE; for(int i=0;i<2;i++) while(nm[i]&&lp[i]==INVALID_HANDLE_VALUE){ HANDLE p=CreateNamedPipeW(nm[i],PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED|(!i&&first?FILE_FLAG_FIRST_PIPE_INSTANCE:0),PIPE_REJECT_REMOTE_CLIENTS,PIPE_UNLIMITED_INSTANCES,0,0,0,&sa); if(p==INVALID_HANDLE_VALUE){ DWORD e=GetLastError(); dbg(0xffff0000,L"CreateNamedPipe %s failed %u\n",nm[i],e); if(!i&&e==ERROR_ACCESS_DENIED){ mem_free(nm[0]); nm[0]=0; } else t=1000; break; }
      if(!i) first=FALSE; ZeroMemory(&co[i],sizeof co[i]); co[i].hEvent=ev[2+i]; ResetEvent(ev[2+i]); if(ConnectNamedPipe(p,&co[i])){ l=joined(p,l); continue; } DWORD e=GetLastError(); if(e==ERROR_PIPE_CONNECTED) l=joined(p,l); else if(e==ERROR_IO_PENDING) lp[i]=p; else { CloseHandle(p); t=1000; break; } }
    for(Cli **e=&l;*e;){ Cli *c=*e; if(!c->cl&&!c->wr) wr(c); if(!c->cl){ e=&c->inext; continue; } if(c->nio){ CancelIo(c->h); e=&c->inext; continue; } *e=c->inext; CloseHandle(c->h); mem_free(c->in); mem_free(c->wr); EnterCriticalSection(&cs); c->dead=TRUE; LeaveCriticalSection(&cs); PostMessageW(mw,WP_PIPE,0,0); }
    DWORD w=WaitForMultipleObjectsEx(4,ev,FALSE,t,TRUE); if(!w) break; if(w==2||w==3){ int i=(int)w-2; DWORD n; if(GetOverlappedResult(lp[i],&co[i],&n,FALSE)) l=joined(lp[i],l); else CloseHandle(lp[i]); ResetEvent(ev[w]); lp[i]=INVALID_HANDLE_VALUE; } }
  for(int i=0;i<2;i++){ if(lp[i]!=INVALID_HANDLE_VALUE){ DWORD n; CancelIo(lp[i]); GetOverlappedResult(lp[i],&co[i],&n,TRUE); CloseHandle(lp[i]); } mem_free(nm[i]); CloseHandle(ev[2+i]); }
  while(l){ Cli *c=l; l=c->inext; CancelIo(c->h); c->cl=TRUE; while(c->nio) SleepEx(INFINITE,TRUE); CloseHandle(c->h); mem_free(c->in); mem_free(c->wr); EnterCriticalSection(&cs); c->dead=TRUE; LeaveCriticalSection(&cs); } LocalFree(sa.lpSecurityDescriptor); return 0; }

/* ---- answers ---- */
static void put(Cli *c,Msg *m){ m->next=0; EnterCriticalSection(&cs); *c->st=m; c->st=&m->next; LeaveCriticalSection(&cs); SetEvent(wake); }
static void reply(Cli *c,u32 code,const void *d,u32 n){ Msg *m=mem_alloc(sizeof *m+n); m->code=code; m->len=n; if(n) CopyMemory(m->d,d,n); put(c,m); }
static void r32(Cli *c,u32 v){ reply(c,R_OK,&v,4); }
typedef struct { Cli *c; Msg *m; BOOL w64,err; } Out3; /* long answers go in parts of 0xfff8 bytes */
static void o_raw(Out3 *o,const void *p,u64 n){ const u8 *s=p; if(o->err) return; while(n){ if(o->m&&o->m->len==CHUNK){ put(o->c,o->m); o->m=0; } if(!o->m){ o->m=mem_alloc(sizeof(Msg)+CHUNK); o->m->code=R_MORE; o->m->len=0; } u32 k=CHUNK-o->m->len; if(k>n) k=(u32)n; CopyMemory(o->m->d+o->m->len,s,k); o->m->len+=k; s+=k; n-=k; } }
static void o_end(Out3 *o,u32 code){ if(o->err){ mem_free(o->m); reply(o->c,R_MEMORY,0,0); } else if(o->m){ o->m->code=code; put(o->c,o->m); } else reply(o->c,code,0,0); o->m=0; }
static void o8(Out3 *o,u32 v){ o_raw(o,&v,1); } static void o16(Out3 *o,u32 v){ o_raw(o,&v,2); } static void o32(Out3 *o,u32 v){ o_raw(o,&v,4); } static void o64(Out3 *o,u64 v){ o_raw(o,&v,8); }
static void o_sz(Out3 *o,u64 v){ if(o->w64) o64(o,v); else if(v>>32) o->err=TRUE; else o32(o,(u32)v); }
static void o_len(Out3 *o,u64 v){ if(v<0xff){ o8(o,(u32)v); return; } o8(o,0xff); v-=0xff; if(v<0xffff){ o16(o,(u32)v); return; } o16(o,0xffff); v-=0xffff; if(v<0xffffffff){ o32(o,(u32)v); return; } o32(o,0xffffffff); o64(o,v-0xffffffff); }
static void o_w(Out3 *o,const WCHAR *w,int n){ int k; char *u=w_to_utf8(w?w:L"",n,&k); o_len(o,k); o_raw(o,u,k); mem_free(u); }

/* ---- requests ---- */
typedef struct { const u8 *p; u32 n; BOOL err,w64; } In3;
static u64 i_n(In3 *i,int k){ u64 v=0; if(i->n<(u32)k){ i->err=TRUE; i->n=0; return ~0ull>>(64-8*k); } CopyMemory(&v,i->p,k); i->p+=k; i->n-=k; return v; }
static u64 i_len(In3 *i){ u64 v=i_n(i,1); if(v<0xff) return v; v=i_n(i,2); if(v<0xffff) return v+0xff; v=i_n(i,4); if(v<0xffffffff) return v+0x100fe; v=i_n(i,8); if(v==~0ull) i->err=TRUE; return v+0x1000100fdull; }

/* ---- properties ---- */
#define NP 0x1a8
/* kind of value that the client reads (0x1403efce0) */
static const char KIND[]="03030203020202020203030303010101010101010101010101010101010101010101010101040404040201010101010203030101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010101010102020202020101010101010101010101010101010101010101010101010101010101010101010101010101010101020303030303040404030404020202020202020202020202020202050505050505050505050505020105050505050005050501020202020203050106060606060606060606030303030103050401010101010203030303060103030404040101010101010101010101010101010101030302020203020304030303020202020202030203030301010101010101010101010101010101020101010104040404020202020202020202010104030101010103060606060606060606060606060606060202020403050503030306050602020202040404040404040404040404030303030303040404040404040404040404040404040404020201010101010301010201010303020000000000000000000000";
static BOOL p_ok(u32 p){ return p<(u32)px_n()&&p<NP; }
static u32 kind(u32 p){ return p*2+1<sizeof KIND?KIND[p*2+1]-'0':0; }
static BOOL texty(int t){ return (t>=8&&t<=10)||t==14||t==15; }
static int hexv(WCHAR c){ return c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1; }
/* the value that means "unknown" for each type (0x1401f0c90) */
static void o_null(Out3 *o,int t){ switch(t){ case 1: case 20: o8(o,0xff); break; case 2: case 18: o16(o,0xffff); break; case 3: case 4: case 17: o32(o,~0u); break; case 5: case 7: o64(o,~0ull); break; case 6: o64(o,~0ull); o64(o,~0ull); break; case 11: if(o->w64) o64(o,~0ull); else o32(o,~0u); break; case 12: case 13: o32(o,0x80000000); break; case 19: o16(o,0); break; default: o8(o,0); } }
static int raw(Item *i,int c,u64 *v,WBuf *b){ switch(c){ case S_SIZE: if(!TEMTAM(i)&&!(i->folder&&iv[I_index_folder_size])) return 0; if(i->folder) db_fsizes(&db); *v=i->size; return 'N'; case S_DM: *v=i->dm; return *v?'D':0; case S_DC: *v=i->dc; return *v?'D':0; case S_DA: *v=i->da; return *v?'D':0; case S_RC: *v=i->rc; return *v?'D':0; case S_DR: *v=i->dr; return *v?'D':0; case S_ATTR: *v=i->attr; return 'N'; case S_RUNS: *v=i->runs; return 'N'; case S_EXT: if(!i->folder) item_col(i,c,b); return 'T'; default: item_col(i,c,b); return 'T'; } }
/* the frequencies are only counted for a list in their order */
static BOOL sorted_by(Cli *c,int p){ for(int k=0;k<c->ns;k++) if(c->sp[k]==p) return TRUE; return FALSE; }
static void o_val(Out3 *o,Item *i,int row,int p,int t){ WBuf b={0}; u64 v=0; int c=px_cid(p),r; if(p==353){ o_sz(o,row+1); return; } if(c<S_N) r=raw(i,c,&v,&b); else if(p>=235&&p<=237&&!sorted_by(o->c,p)) r=0; else { px_raw=TRUE; r=px_get(i,p,&v,&b); px_raw=FALSE; }
  if(r=='N'&&p>=274&&p<=276) v/=10000; /* time of the day in milliseconds */ if(r&&p>=277&&p<=279){ FILETIME f={(DWORD)v,(DWORD)(v>>32)}; SYSTEMTIME u,l; if(FileTimeToSystemTime(&f,&u)&&SystemTimeToTzSpecificLocalTime(0,&u,&l)) v=(l.wYear*13+l.wMonth)*32+l.wDay; r='N'; }
   if(r&&r!='T'&&(texty(t)||t==16||t==19)){ b.n=0; item_col(i,c,&b); r='T'; }
  if(!r) o_null(o,t); else if(texty(t)) o_w(o,b.p,b.n); else if(t==16||t==19){ int n=0; for(int k=0;k+1<b.n;k+=2){ int x=hexv(b.p[k]),y=hexv(b.p[k+1]); if(x<0||y<0) break; b.p[n++]=(WCHAR)(x*16+y); } if(t==16) o8(o,n); else o16(o,n); for(int k=0;k<n;k++) o8(o,b.p[k]); }
  else { if(r=='T'){ if(t==20) v=b.n&&(b.p[0]=='Y'||b.p[0]=='1'); else for(int k=0;k<b.n&&b.p[k]>='0'&&b.p[k]<='9';k++) v=v*10+b.p[k]-'0'; } switch(t){ case 1: case 20: o8(o,(u32)v); break; case 2: case 18: o16(o,(u32)v); break; case 5: o64(o,v); break; case 6: o64(o,v); o64(o,0); break; case 7: o32(o,(u32)(v>>32)); o32(o,(u32)v); break; case 11: if(o->w64) o64(o,v); else o32(o,v>>32?~0u:(u32)v); break; default: o32(o,(u32)v); } } wb_free(&b); }
/* what the list shows; with the matches between asterisks when asked */
static void o_txt(Out3 *o,Item *i,int row,int p,BOOL hl){ WBuf b={0}; int c=px_cid(p); col_row=row; item_col(i,c,&b); if(!hl){ o_w(o,b.p,b.n); wb_free(&b); return; }
  u8 *m=mem_zalloc(b.n+1),*z=mem_zalloc(b.n+i->len+1); if(o->c->q&&b.n){ if(c==S_NAME) q_highlight(o->c->q,b.p,b.n,FALSE,m); else if(c==S_PATH) q_highlight(o->c->q,b.p,b.n,TRUE,m); else if(p==240||c==S_EXT){ if(p==240) q_highlight(o->c->q,b.p,b.n,TRUE,m); q_highlight(o->c->q,i->name,i->len,FALSE,z); int k=b.n<i->len?b.n:i->len; for(int j=1;j<=k;j++) m[b.n-j]|=z[i->len-j]; } }
  WBuf w={0}; for(int j=0;j<b.n;j++){ if(m[j]!=(j?m[j-1]:0)) wb_chr(&w,'*'); wb_chr(&w,b.p[j]); if(b.p[j]=='*') wb_chr(&w,'*'); } if(b.n&&m[b.n-1]) wb_chr(&w,'*'); o_w(o,w.p,w.n); wb_free(&w); wb_free(&b); mem_free(m); mem_free(z); }

/* indexed and quick to sort: the basic ones by their settings, the others by the list of Options > Indexes > Properties */
static BOOL px_lst(int p,const char *k){ WCHAR **v,**f=0; int n=k15list("properties",&v),m=k?k15list(k,&f):0; BOOL r=FALSE; for(int i=0;i<n&&!r;i++){ int c=col_named(v[i],wlen(v[i])); if(c>=0&&px_id(c)==p) r=!k||(i<m&&f[i][0]=='1'); } return r; }
BOOL px_index(int p){ static const short V[]={0x30,0x31,0x32,0x98,0x99,0x9a,0x9b,0x9c,0xa0,0xcf,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xdb,0xdc,0xdd,0xde,0xdf,0xe1,0xea,0xeb,0xec,0xed,0xee,0xf0,0x106,0x107,0x10b,0x10d,0x10f,0x110,0x111,0x118,0x11a,0x11b,0x11c,0x13e,0x142,0x147,0x148,0x149,0x14a,0x14b,0x14c,0x14d,0x14e,0x14f,0x150,0x151,0x152,0x153,0x154,0x155,0x156,0x157,0x15c,0x15f,0x160,0x161,0x162,0x164,0x194,0x19d}; switch(p){ case 0: case 1: case 3: case 9: case 10: case 11: return TRUE; case 4: return FALSE; case 2: return iv[I_index_size]!=0; case 5: return iv[I_index_date_modified]!=0; case 6: return iv[I_index_date_created]!=0; case 7: return iv[I_index_date_accessed]!=0; case 8: return iv[I_index_attributes]!=0; case 0x112: case 0x115: if(iv[I_index_date_modified]) return TRUE; break; case 0x113: case 0x116: if(iv[I_index_date_created]) return TRUE; break; }
  for(int i=0;i<(int)(sizeof V/sizeof *V);i++) if(V[i]==p) return TRUE; return px_lst(p,0); }
BOOL px_fast(int p){ switch(p){ case 0: case 1: case 9: case 10: case 11: case 0x142: case 0x15c: case 0x161: return TRUE; case 2: if(iv[I_fast_size_sort]&&iv[I_index_size]) return TRUE; break; case 3: if(iv[I_fast_extension_sort]) return TRUE; break; case 5: if(iv[I_fast_date_modified_sort]&&iv[I_index_date_modified]) return TRUE; break; case 6: if(iv[I_fast_date_created_sort]&&iv[I_index_date_created]) return TRUE; break; case 7: if(iv[I_fast_date_accessed_sort]&&iv[I_index_date_accessed]) return TRUE; break; case 8: if(iv[I_fast_attributes_sort]&&iv[I_index_attributes]) return TRUE; break; } return px_lst(p,"properties_fast_sort"); }

/* ---- searches ---- */
static BOOL loading(void){ return indexing&&!db.folders.n&&!db.files.n; }
static u32 hash(Results *r){ u32 h=r->n; for(int i=0;i<r->n;i++){ Item *x=r->v[i]; u64 a[]={(u64)(UINT_PTR)x,(u64)(UINT_PTR)x->name,(u64)(UINT_PTR)x->parent,x->size,x->dm,x->dc,x->attr,x->runs}; for(int k=0;k<8;k++) h=(h^(u32)a[k]^(u32)(a[k]>>32))*16777619u; } return h; }
static void run(Cli *c){ int m=db_mix; BOOL h=iv[I_hide_empty_search_results]; short k[8]; u8 a[8]; for(int i=0;i<c->ns;i++){ int y=px_key(c->sp[i]); k[i]=(short)(y<0?S_NAME:y); a[i]=c->sa[i]; } iv[I_hide_empty_search_results]=0; db_mix=c->mix; BOOL own=search_ask(c->s?c->s:L"",&c->o,0,c->ns?k[0]:S_NAME,c->ns?a[0]:1,&db,&c->r,&c->q); if(c->omit) omit_results(&c->r); if(c->ns>1&&!own) q_sortn(c->r.v,c->r.n,k,a,c->ns); db_mix=m; iv[I_hide_empty_search_results]=h; c->ver=db_versao(); c->hash=hash(&c->r); c->has=TRUE; }
/* the results follow the index: TRUE when they are no longer those that the client saw */
static BOOL moved(Cli *c){ if(c->has&&c->ver!=db_versao()&&!loading()){ u32 h=c->hash; run(c); if(c->hash!=h) c->chg=TRUE; } return c->chg; }
static void results(Cli *c){ moved(c); Out3 o={c,0,(c->fl&0x4000)!=0,FALSE}; u64 n=c->r.n,nf=0,off=c->off,cnt=off>n?0:n-off; for(u64 i=0;i<n;i++) nf+=c->r.v[i]->folder!=0; if(cnt>c->max) cnt=c->max; o32(&o,c->fl&0x7fff); o_sz(&o,nf); o_sz(&o,n-nf); if(c->fl&0x800) o64(&o,c->r.total); o_sz(&o,off); o_sz(&o,cnt);
  o_len(&o,c->ns); for(int i=0;i<c->ns;i++){ o32(&o,c->sp[i]); o32(&o,!c->sa[i]); } o_len(&o,c->nc); for(u64 i=0;i<c->nc;i++){ o32(&o,c->c[i].p); o32(&o,c->c[i].fl); o8(&o,c->c[i].ty); }
  col_q=c->q; for(u64 r=off;r<off+cnt&&!o.err;r++){ Item *x=c->r.v[r]; col_row=(int)r; o8(&o,(x->folder?1:0)|(x->root?2:0)); for(u64 i=0;i<c->nc;i++){ Col *k=&c->c[i]; if(k->fl&3) o_txt(&o,x,(int)r,k->p,(k->fl&2)!=0); else o_val(&o,x,(int)r,k->p,k->ty); } } col_q=0; o_end(&o,R_OK); c->chg=FALSE; }
static void search(Cli *c,Msg *m){ In3 in={m->d,m->len,FALSE,FALSE}; u32 fl=(u32)i_n(&in,4); in.w64=(fl>>14)&1; int sz=in.w64?8:4; u64 l=i_len(&in); if(l>in.n){ reply(c,l>0xffffffff?R_MEMORY:R_BAD,0,0); return; } WCHAR *s=utf8_to_w((char*)in.p,(int)l); in.p+=l; in.n-=(u32)l; u64 off=i_n(&in,sz),max=i_n(&in,sz),n=i_len(&in); int ns=0,sp[8]; u8 sa[8];
  while(n--&&!in.err){ u32 p=(u32)i_n(&in,4),f=(u32)i_n(&in,4); if(ns<8&&p_ok(p)&&!in.err){ sp[ns]=(int)p; sa[ns++]=!(f&1); } } if(!ns){ sp[0]=0; sa[0]=1; ns=1; }
  n=i_len(&in); if(!in.err&&n>in.n/8) in.err=TRUE; if(in.err){ mem_free(s); reply(c,R_BAD,0,0); return; } Col *k=mem_zalloc((size_t)(n+1)*sizeof *k); if(!n){ n=1; k[0].p=240; k[0].ty=(u8)px_ty(240); } else for(u64 i=0;i<n;i++){ u32 p=(u32)i_n(&in,4); k[i].fl=(u32)i_n(&in,4); if(!p_ok(p)){ in.err=TRUE; break; } k[i].p=(int)p; k[i].ty=(u8)px_ty((int)p); if((k[i].fl&3)&&!texty(k[i].ty)) k[i].ty=8; }
  if(in.err){ mem_free(s); mem_free(k); reply(c,R_BAD,0,0); return; }
  mem_free(c->c); c->c=k; c->nc=n; c->off=off; c->max=max; c->fl=fl; static const u8 FM[4]={0,3,4,2}; if(m->code!=22){ c->mix=fl&0x2000?1:FM[(fl>>9)&3]; c->ns=ns; CopyMemory(c->sp,sp,sizeof sp); CopyMemory(c->sa,sa,sizeof sa); }
  if(m->code==7){ mem_free(c->s); c->s=s; s=0; ZeroMemory(&c->o,sizeof c->o); qopt_defaults(&c->o); QOpt *o=&c->o; o->mcase=(fl&1)!=0; o->mword=(fl&2)!=0; o->mpath=(fl&4)!=0; o->regex=(fl&8)!=0; o->mdia=(fl&16)!=0; o->mpre=(fl&32)!=0; o->msuf=(fl&64)!=0; o->npunc=(fl&128)!=0; o->nspace=(fl&256)!=0; c->omit=(fl>>12)&1; }
  mem_free(s); if(m->code==22) results(c); else c->pend=1; }
static void go(Cli *c){ if(!c->pend) return; if(loading()){ SetTimer(mw,1,50,0); return; } c->pend=0; run(c); results(c); }

/* ---- journal ---- */
static void split(const WCHAR *f,int *d,int *s,int *n){ int k=wlen(f),e=k; if(e&&f[e-1]=='\\') e--; k=e; while(k&&f[k-1]!='\\') k--; *d=k?k-1:0; *s=k; *n=e-k; }
static void j_put(Out3 *o,Jorn15 *j,u32 f){ int t=j->act+1,d,s,n; split(j->a,&d,&s,&n); o8(o,t); if(f&1) o64(o,j->id-1); if(f&2) o64(o,j->date); if(f&4) o64(o,j->date); if(f&8) o64(o,j->pd); if(f&16) o_w(o,j->a,d); if(f&32) o_w(o,j->a+s,n);
  if(t!=2&&t!=7){ if(t>=6&&(f&64)) o64(o,j->size); if(f&128) o64(o,j->dc); if(f&256) o64(o,j->dm); if(f&512) o64(o,~0ull); if(f&1024) o32(o,j->attr); }
  if(j->b&&(t==3||t==4||t==8||t==9)){ split(j->b,&d,&s,&n); if(t==4||t==9){ if(f&2048) o64(o,j->nd); if(f&4096) o_w(o,j->b,d); } if(f&8192) o_w(o,j->b+s,n); } }
static void j_send(Cli *c){ Out3 o={c,0,FALSE,FALSE}; if(!x15("journal")||c->jid!=jor_criado()||(c->jat<jor_prox()&&c->jat<jor_prim())){ reply(c,R_NOTFOUND,0,0); c->jr=FALSE; } else while(c->jat<jor_prox()) j_put(&o,&jor15[c->jat++-jor_prim()],c->jfl); o_end(&o,R_MORE); }
static void j_new(void){ PostMessageW(mw,WP_PIPE,1,0); }

/* ---- commands ---- */
static WCHAR *text(Msg *m,u32 n){ WCHAR *w=utf8_to_w((char*)m->d,(int)n); return w; }
static WCHAR *path_(Msg *m,u32 n){ WCHAR *w=text(m,n); int k=wlen(w); if(k>1&&w[k-1]=='\\') w[k-1]=0; return w; }
static u32 runs_of(const WCHAR *f){ int k=hist_find(rhist,nrhist,f); return k<0?0:rhist[k].count; }
static void fd3(Item *x,u64 *d,u32 *a){ u64 v; d[0]=d[1]=d[2]=d[3]=~0ull; if(raw(x,S_SIZE,&v,0)&&(x->folder?iv[I_index_folder_size]:iv[I_index_size])) d[0]=v; if(iv[I_index_date_created]&&x->dc) d[1]=x->dc; if(iv[I_index_date_modified]&&x->dm) d[2]=x->dm; if(iv[I_index_date_accessed]&&x->da) d[3]=x->da; *a=iv[I_index_attributes]?x->attr:0; if(x->folder) *a|=16; }
static BOOL glob(const WCHAR *p,const WCHAR *s){ const WCHAR *sp=0,*ss=0; for(;;){ if(*p=='*'){ sp=++p; ss=s; continue; } if(!*s){ return !*p; } if(*p=='?'||(*p&&CharLowerW((LPWSTR)(UINT_PTR)*p)==CharLowerW((LPWSTR)(UINT_PTR)*s))){ p++; s++; continue; } if(!sp) return FALSE; p=sp; s=++ss; } }
static void found(Out3 *o,Item *x){ u64 d[4]; u32 a; fd3(x,d,&a); o64(o,d[1]); o64(o,d[3]); o64(o,d[2]); o64(o,d[0]); o32(o,a); o_w(o,x->name,x->len); }
/* a folder and a wildcard: its subfolders, then its files */
static void find(Cli *c,Msg *m){ WCHAR *w=text(m,m->len); int n=wlen(w),k=n; while(k&&w[k-1]!='\\') k--; const WCHAR *g=w+k; Item *b=0; if(k){ WCHAR *d=wndup(w,k-1); b=db_find(&db,d); mem_free(d); } if(loading()||(k&&!b)){ reply(c,R_NOTFOUND,0,0); mem_free(w); return; } Out3 o={c,0,FALSE,FALSE}; Item **v=0; int nv=0,cv=0; for(int q=0;q<2;q++){ Vec *l=q?&db.files:&db.folders; int a=nv; for(int i=0;i<l->n;i++){ Item *x=l->v[i]; if(x->dead||x->parent!=b) continue; if(nv==cv){ cv=cv*2+64; v=mem_realloc(v,cv*sizeof *v); } v[nv++]=x; } if(nv>a+1) db_sort(v+a,nv-a,S_NAME,TRUE); }
  if(!nv) reply(c,R_NOTFOUND,0,0); else { for(int i=0;i<nv;i++) if(glob(g,v[i]->name)) found(&o,v[i]); o_end(&o,R_OK); } mem_free(v); mem_free(w); }
static void command(Cli *c,Msg *m){ u32 p=m->len==4?*(u32*)m->d:0; dbg(PINK,L"IPC PIPE QUERY COMMAND %u\n",m->code);
  switch(m->code){ case 9: case 10: case 11: case 12: case 13: case 25: case 26: case 27: if(m->len!=4){ reply(c,R_BAD,0,0); return; } if(!p_ok(p)){ reply(c,R_NOTFOUND,0,0); return; } }
  switch(m->code){ case 0: case 1: r32(c,1); break; case 2: r32(c,5); break; case 3: r32(c,0); break; case 4: r32(c,1424); break; case 5: r32(c,sizeof(void*)==8?2:1); break;
    case 6: { WCHAR *w=text(m,m->len); int k=*w?col_named(w,wlen(w)):-1; mem_free(w); if(k<0) reply(c,R_NOTFOUND,0,0); else r32(c,(u32)px_id(k)); break; }
    case 7: case 22: case 23: search(c,m); break; case 8: r32(c,!loading()); break;
    case 9: r32(c,px_index((int)p)); break;
    case 10: r32(c,px_fast((int)p)!=0); break;
    case 11: case 12: { WCHAR *w=m->code==11?wdup(col_name(px_cid((int)p))):utf8_to_w(px_en((int)p),lstrlenA(px_en((int)p))); int n; char *u=w_to_utf8(w,wlen(w),&n); reply(c,R_OK,u,n); mem_free(u); mem_free(w); break; }
    case 13: r32(c,kind(p)); break; case 14: moved(c); r32(c,c->chg); break;
    case 15: case 17: case 18: { WCHAR *w=path_(m,m->len); if(m->code==15) r32(c,runs_of(w)); else if(m->code==17) r32(c,runs_set(w,1,TRUE)); else { Item *x=db_find(&db,w); u64 v=~0ull; if(x&&x->folder&&iv[I_index_folder_size]){ db_fsizes(&db); v=x->size; } reply(c,R_OK,&v,8); } mem_free(w); break; }
    case 16: if(m->len<4) reply(c,R_BAD,0,0); else { WCHAR *w=path_(m,m->len-4); u32 v; CopyMemory(&v,m->d+m->len-4,4); runs_set(w,v,FALSE); reply(c,R_OK,0,0); mem_free(w); } break;
    case 19: case 20: { WCHAR *w=text(m,m->len); Item *x=db_find(&db,w); mem_free(w); if(!x) reply(c,R_NOTFOUND,0,0); else { u64 d[4]; u32 a; fd3(x,d,&a); if(m->code==19) r32(c,a); else { int n; char *u=w_to_utf8(x->name,x->len,&n); u8 *b=mem_alloc(36+n); u64 e[4]={d[1],d[3],d[2],d[0]}; CopyMemory(b,e,32); CopyMemory(b+32,&a,4); CopyMemory(b+36,u,n); reply(c,R_OK,b,36+n); mem_free(b); mem_free(u); } } break; }
    case 21: find(c,m); break; case 24: c->wait=TRUE; SetTimer(mw,1,50,0); break; case 25: r32(c,col_right(px_cid((int)p))); break; case 26: r32(c,col_desc(px_cid((int)p))); break; case 27: r32(c,px_w((int)p)?px_w((int)p):256); break;
    case 28: if(m->len) reply(c,R_BAD,0,0); else if(!x15("journal")) reply(c,R_NOTFOUND,0,0); else { u64 d[5]={jor_criado(),njor15?jor_prim():0,jor_prox(),jorn_bytes(),(u64)(u32)x15("journal_max_size")}; reply(c,R_OK,d,40); } break;
    case 29: { u32 f; if(m->len!=20){ reply(c,R_BAD,0,0); break; } CopyMemory(&f,m->d+16,4); if(f&0xffffc000){ reply(c,R_BAD,0,0); break; } CopyMemory(&c->jid,m->d,8); CopyMemory(&c->jat,m->d+8,8); if(c->jat==~0ull) c->jat=jor_prim(); c->jfl=f; c->jr=TRUE; j_send(c); break; }
    default: reply(c,R_COMMAND,0,0); } }
static void cfree(Cli *c){ Msg *m; while((m=c->rq)){ c->rq=m->next; mem_free(m); } while((m=c->sq)){ c->sq=m->next; mem_free(m); } mem_free(c->s); mem_free(c->r.v); q_free(c->q); mem_free(c->c); mem_free(c); }
static void work(void){ static BOOL in; if(in) return; in=TRUE; for(;;){ Cli *c; Msg *l=0; EnterCriticalSection(&cs); for(Cli **e=&clis;*e;) if((*e)->dead){ c=*e; *e=c->next; cfree(c); } else e=&(*e)->next; for(c=clis;c&&!c->rq;) c=c->next; if(c){ l=c->rq; c->rq=0; c->rt=&c->rq; } LeaveCriticalSection(&cs); if(!c) break;
    /* a new request ends the one in progress */
    if(c->pend) reply(c,R_CANCELLED,0,0); if(c->wait) reply(c,R_CANCELLED,0,0); if(c->jr) reply(c,R_CANCELLED,0,0); c->pend=0; c->wait=c->jr=FALSE; while(l){ Msg *m=l; l=m->next; command(c,m); mem_free(m); } go(c); } in=FALSE; }
static LRESULT CALLBACK mwp(HWND h,UINT m,WPARAM a,LPARAM b){ if(m==WP_PIPE){ if(a) for(Cli *c=clis;c;c=c->next){ if(!c->dead&&c->jr&&c->jat<jor_prox()) j_send(c); } else work(); return 0; }
  if(m==WM_TIMER){ BOOL z=FALSE; for(Cli *c=clis;c;c=c->next) if(!c->dead){ if(c->pend) go(c); if(c->wait&&c->ver!=db_versao()&&moved(c)){ c->wait=FALSE; r32(c,1); } z|=c->pend||c->wait; } if(!z) KillTimer(h,1); return 0; } return DefWindowProcW(h,m,a,b); }

/* starts or ends the server as the settings say */
void pipe_update(void){ BOOL on=g15get("allow_ipc")&&g15get("allow_ipc_pipe")&&x15("ipc")&&x15("ipc_pipe");
  if(!mw){ if(!on) return; InitializeCriticalSection(&cs); WNDCLASSW w={0}; w.lpfnWndProc=mwp; w.hInstance=inst; w.lpszClassName=L"EVERYTHING_IPC_PIPE"; RegisterClassW(&w); mw=CreateWindowExW(0,w.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,0,inst,0); }
  if(!on){ if(th){ dbg(0,L"shutdown ipc pipe server\n"); SetEvent(stop); WaitForSingleObject(th,INFINITE); CloseHandle(th); CloseHandle(stop); CloseHandle(wake); th=0; mem_free(sddl); sddl=0; work(); } return; } if(th) return;
  dbg(0,L"start ipc pipe server\n"); BOOL (WINAPI *f)(DWORD,DWORD*)=(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"ProcessIdToSessionId"); hs=f&&f(GetCurrentProcessId(),&sess); anys=pol(L"ipc_pipe_server_allow_any_session")!=0; sddl=wdup(x15s("ipc_pipe_security_descriptor")); stop=CreateEventW(0,TRUE,FALSE,0); wake=CreateEventW(0,FALSE,FALSE,0); jor_pipe=j_new; th=CreateThread(0,0,serve3,0,0,0);
  WCHAR *n=instance&&*instance?wfmt(L"EVERYTHING_IPC_PIPE_CREATED_(%s)",instance):wdup(L"EVERYTHING_IPC_PIPE_CREATED"); PostMessageW(HWND_BROADCAST,RegisterWindowMessageW(n),0,0); mem_free(n); }
