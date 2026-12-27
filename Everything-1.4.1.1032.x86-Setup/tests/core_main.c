/* Executavel de teste do nucleo. Comandos lidos de um arquivo UTF-8, um por linha; resposta em UTF-8.
   scan <pasta> | opt <letras> | sort <n> <0/1> | q <consulta> | bz2 <entrada> <saida> | hl <0/1> <texto> TAB <consulta> | type <nome> */
#include "db.h"
#include <objbase.h>
#include <shellapi.h>
static WBuf out; static Db db; static QOpt opt; static int gs=S_NAME; static BOOL ga=TRUE;
static void line(WCHAR *s){ WCHAR *a=s; while(*a&&*a!=' ') a++; if(*a) *a++=0; 
  if(!lstrcmpW(s,L"scan")){ db_clear(&db); wb_fmt(&out,L"%d\n",db_scan(&db,a,0,0));  }
  else if(!lstrcmpW(s,L"opt")){ ZeroMemory(&opt,sizeof opt); opt.path_sep=opt.wild_whole=TRUE; for(;*a;a++) switch(*a){ case 'c': opt.mcase=1; break; case 'w': opt.mword=1; break; case 'p': opt.mpath=1; break; case 'd': opt.mdia=1; break; case 'r': opt.regex=1; break; case 'l': opt.lit_ops=1; break; case 'b': opt.round_br=1; break; case 'a': opt.and_first=1; break; case 'S': opt.path_sep=0; break; case 'W': opt.wild_whole=0; break; } }
  else if(!lstrcmpW(s,L"sort")){ gs=0; while(*a>='0'&&*a<='9') gs=gs*10+*a++-'0'; ga=a[0]&&a[1]=='1'; }
  else if(!lstrcmpW(s,L"q")){ static const QMacro M[]={{L"audio",L"ext:mp3;wav"},{L"pic",L"ext:png;bmp"}}; Query *q=q_parse(a,&opt,M,2); q_prepare(q,&db); Vec r={0}; for(int k=0;k<2;k++){ Vec *v=k?&db.files:&db.folders; for(int i=0;i<v->n;i++) if(q_match(q,v->v[i],&db)) vec_add(&r,v->v[i]); }  db_sort(r.v,r.n,gs,ga); int n=r.n,m=q_max(q); if(m>=0&&n>m) n=m; for(int i=0;i<n;i++){ if(i) wb_chr(&out,'\t'); item_full(r.v[i],&out); } wb_chr(&out,'\n'); q_free(q); mem_free(r.v); }
  else if(!lstrcmpW(s,L"bz2")){ WCHAR *b=a; while(*b&&*b!='|') b++; *b++=0; u32 n; u8 *p=file_read(a,&n),*o=0; u32 on=0; int e=p?bz2_decompress(p,n,&o,&on):-9; if(!e){ HANDLE h=CreateFileW(b,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); DWORD w; WriteFile(h,o,on,&w,0); CloseHandle(h); } wb_fmt(&out,L"%d %u\n",e,on); mem_free(p); mem_free(o); }
  else if(!lstrcmpW(s,L"hl")){ BOOL pt=*a=='1'; a+=2; WCHAR *b=a; while(*b&&*b!='\t') b++; int L=(int)(b-a); if(*b) *b++=0; Query *q=q_parse(b,&opt,0,0); u8 *m=mem_alloc(L+1); q_highlight(q,a,L,pt,m); for(int i=0;i<L;i++) wb_chr(&out,'0'+m[i]); wb_chr(&out,'\n'); mem_free(m); q_free(q); }
  else wb_str(&out,L"?\n"); }
void entry(void){ CoInitialize(0); fold_init(); opt.path_sep=opt.wild_whole=TRUE; int n; LPWSTR *av=CommandLineToArgvW(GetCommandLineW(),&n); if(n<3) ExitProcess(2); WCHAR *t=file_read_text_utf8(av[1]); if(!t) ExitProcess(3); for(WCHAR *p=t;*p;){ WCHAR *e=p; while(*e&&*e!='\n') e++; WCHAR c=*e; *e=0; if(e>p&&e[-1]=='\r') e[-1]=0; if(*p) line(p); p=c?e+1:e; } file_write_utf8(av[2],out.p?out.p:L"",out.n,FALSE); ExitProcess(0); }
