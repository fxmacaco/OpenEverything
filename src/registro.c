/* Registro de depuracao: arquivo "Everything Debug Log.txt" na pasta temporaria e console. (0048ed30, 0048f100, 0048f440, 0048f550) */
#include "app.h"
#include <shlwapi.h>
static CRITICAL_SECTION cs; static HANDLE arq; static BOOL con,pronto; BOOL dbg_on,dbg_verbose; static BOOL servico;
static void ini(void){ if(!pronto){ InitializeCriticalSection(&cs); pronto=TRUE; } }
static void escreve(HANDLE h,const WCHAR *s,int n){ int k; char *u=w_to_utf8(s,n,&k); DWORD g; WriteFile(h,u,k,&g,0); mem_free(u); }
/* cor: 0 = a do console; senao 0xAARRGGBB, como no original */
void dbg(u32 cor,const WCHAR *f,...){ if(!dbg_on) return; WBuf b={0}; va_list a; va_start(a,f); wb_vfmt(&b,f,a); va_end(a); EnterCriticalSection(&cs);
  if(arq){ SYSTEMTIME t; GetLocalTime(&t); char h[64]; int k=wsprintfA(h,"%04d-%02d-%02d %02d:%02d:%02d.%03d: ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds); DWORD g; WriteFile(arq,h,k,&g,0); int n=b.n; BOOL nl=n>1&&b.p[n-1]=='\n'&&b.p[n-2]!='\r'; escreve(arq,b.p,n-nl); if(nl) WriteFile(arq,"\r\n",2,&g,0); FlushFileBuffers(arq); }
  if(con){ HANDLE o=GetStdHandle(STD_OUTPUT_HANDLE); BOOL tela=GetFileType(o)==FILE_TYPE_CHAR; for(int i=0;i<b.n;){ int j=i,nl=0; while(j<b.n&&b.p[j]!='\n'&&!(b.p[j]=='\r'&&j+1<b.n&&b.p[j+1]=='\n')) j++; int p=j; if(p<b.n){ nl=1; p+=b.p[p]=='\r'?2:1; }
      if(tela){ CONSOLE_SCREEN_BUFFER_INFO ci; WORD v=7; DWORD g; if(cor&0xff000000){ WORD w=8; if(cor&0xff0000) w=12; if(cor&0xff00) w|=2; if(cor&0xff) w|=1; if(GetConsoleScreenBufferInfo(o,&ci)) v=ci.wAttributes; SetConsoleTextAttribute(o,w); } WriteConsoleW(o,b.p+i,j-i,&g,0); if(nl) WriteConsoleW(o,L"\r\n",2,&g,0); if(cor&0xff000000) SetConsoleTextAttribute(o,v); }
      else { DWORD g; escreve(o,b.p+i,j-i); if(nl) WriteFile(o,"\r\n",2,&g,0); } i=p; } }
  LeaveCriticalSection(&cs); wb_free(&b); }
void dbg_file(void){ ini(); if(arq) return; WCHAR p[MAX_PATH+40]; GetTempPathW(MAX_PATH,p); PathAppendW(p,servico?L"Everything Service Debug Log.txt":L"Everything Debug Log.txt"); HANDLE h=CreateFileW(p,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(h!=INVALID_HANDLE_VALUE){ arq=h; dbg_on=TRUE; } }
void dbg_console(BOOL on){ ini(); EnterCriticalSection(&cs); if(!on){ if(con){ FreeConsole(); con=FALSE; dbg_on=arq!=0; } } else if(!con){ HANDLE o=GetStdHandle(STD_OUTPUT_HANDLE); DWORD t=GetFileType(o); FreeConsole(); if(!AllocConsole()){ WCHAR m[64]; wsprintfW(m,L"AllocConsole failed %d",GetLastError()); MessageBoxW(0,m,L"Everything",MB_ICONERROR); } if(t==FILE_TYPE_DISK||t==FILE_TYPE_PIPE) SetStdHandle(STD_OUTPUT_HANDLE,o); COORD z={80,4096}; SetConsoleScreenBufferSize(GetStdHandle(STD_OUTPUT_HANDLE),z); con=TRUE; dbg_on=TRUE;
#if EV_VER==15
  { WCHAR *t=instance&&*instance?wfmt(L"%s - Everything (%s)",Traw(2786),instance):wfmt(L"%s - Everything",Traw(2786)); SetConsoleTitleW(t); mem_free(t); }
#endif
 } LeaveCriticalSection(&cs); }
BOOL dbg_has_console(void){ return con; }
void dbg_service(void){ servico=TRUE; }
void dbg_head(void){ if(!dbg_on) return; OSVERSIONINFOW v={sizeof v}; GetVersionExW(&v); SYSTEM_INFO s; GetSystemInfo(&s); BOOL ad=FALSE; HANDLE t; if(OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&t)){ TOKEN_ELEVATION e={0}; DWORD n; if(GetTokenInformation(t,TokenElevation,&e,sizeof e,&n)) ad=e.TokenIsElevated!=0; CloseHandle(t); }
  dbg(0,L"Everything\n"); dbg(0,L"Version %s\n",
#if EV_VER==15
    L"1.5.0.1424b (x64)"
#elif defined(LITE)
    L"1.4.1.1032 Lite (x86)"
#else
    L"1.4.1.1032 (x86)"
#endif
  ); dbg(0,L"Windows%s %d.%d\n",v.dwPlatformId==2?L" NT":L"",(int)v.dwMajorVersion,(int)v.dwMinorVersion); dbg(0,L"Processors %d\n",(int)s.dwNumberOfProcessors); dbg(0,L"IsAdmin %d\n",ad); dbg(0,L"AppData %d\n",appdata); dbg(0,L"Service %d\n",servico); dbg(0,L"cmdline %s\n",GetCommandLineW()); }
/* segundos com seis casas, para as medidas do registro */
const WCHAR *dbg_sec(LONGLONG t0){ static WCHAR r[4][24]; static LONG k; LARGE_INTEGER n,f; QueryPerformanceCounter(&n); QueryPerformanceFrequency(&f); u64 u=(u64)(n.QuadPart-t0)*1000000/f.QuadPart; WCHAR *p=r[InterlockedIncrement(&k)&3]; wsprintfW(p,L"%d.%06d",(int)(u/1000000),(int)(u%1000000)); return p; }
LONGLONG dbg_now(void){ LARGE_INTEGER n; QueryPerformanceCounter(&n); return n.QuadPart; }
