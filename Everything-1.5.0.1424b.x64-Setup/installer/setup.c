/* Instalador: extrai o pacote (RCDATA 107) para uma pasta temporaria e chama Everything.exe. Sem pacote, e o desinstalador da 1.4.
   1.4: /S (silencioso) e /D=pasta, como no NSIS.  1.5: repassa a linha e chama Everything.exe -setup. */
#include "wizard.h"
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
static WCHAR tmp[MAX_PATH],sub[MAX_PATH]; static WCHAR *names[16]; static int nn;
static DWORD run(WCHAR *c,BOOL wait){ STARTUPINFOW s={sizeof s}; PROCESS_INFORMATION p; if(!CreateProcessW(0,c,0,0,FALSE,0,0,0,&s,&p)) return (DWORD)-1; DWORD r=0; if(wait){ WaitForSingleObject(p.hProcess,INFINITE); GetExitCodeProcess(p.hProcess,&r); } CloseHandle(p.hThread); CloseHandle(p.hProcess); return r; }
static BOOL put(const WCHAR *f,const void *d,u32 n){ HANDLE h=CreateFileW(f,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); DWORD w; if(h==INVALID_HANDLE_VALUE) return FALSE; BOOL ok=WriteFile(h,d,n,&w,0)&&w==n; CloseHandle(h); return ok; }
static BOOL extract(void){ HRSRC r=FindResourceW(0,MAKEINTRESOURCEW(107),(LPCWSTR)RT_RCDATA); if(!r) return FALSE; const u8 *p=LockResource(LoadResource(0,r)); u32 n=SizeofResource(0,r),o=8; if(n<8||*(u32*)p!=0x31505645) return FALSE; WCHAR b[MAX_PATH],px[4]={'e','s',(WCHAR)('a'+GetTickCount()%26),0}; GetTempPathW(MAX_PATH,b); if(!GetTempFileNameW(b,px,0,tmp)) return FALSE; DeleteFileW(tmp); if(!CreateDirectoryW(tmp,0)) return FALSE; wcpyn(sub,tmp,MAX_PATH);
  for(u32 i=0;i<*(u32*)(p+4)&&i<16;i++){ u32 L=*(u32*)(p+o),raw=*(u32*)(p+o+4),cz=*(u32*)(p+o+8); o+=12; WCHAR *nm=utf8_to_w((char*)p+o,L); o+=L; u8 *d; u32 dn; if(bz2_decompress(p+o,cz,&d,&dn)||dn!=raw) return FALSE; o+=cz; WCHAR *f=wfmt(L"%s\\%s",sub,nm); names[nn++]=f; BOOL ok=put(f,d,raw); mem_free(d); if(!ok) return FALSE; } return TRUE; }
static void clean(void){ for(int i=0;i<nn;i++) DeleteFileW(names[i]); if(*sub) RemoveDirectoryW(sub); if(*tmp) RemoveDirectoryW(tmp); }
void entry(void){ WCHAR *cl=GetCommandLineW(); int c; WCHAR **v=CommandLineToArgvW(cl,&c); BOOL has=FindResourceW(0,MAKEINTRESOURCEW(107),(LPCWSTR)RT_RCDATA)!=0; DWORD rc=0; CoInitialize(0); const WCHAR *a=cl; if(*a=='"'){ a++; while(*a&&*a!='"') a++; if(*a) a++; } else while(*a&&*a!=' ') a++;
  if(!has||!extract()){ clean(); MessageBoxW(0,L"Error",L"Everything Setup",MB_ICONERROR); ExitProcess(1); } WBuf q={0}; wb_fmt(&q,L"\"%s\\Everything.exe\" -setup",sub); for(const WCHAR *p=a;*p;) if(p[0]=='/'&&(p[1]|32)=='s'&&(p[2]==' '||!p[2])){ wb_str(&q,L"-silent"); p+=2; } else if(p[0]=='/'&&(p[1]|32)=='d'&&p[2]=='='){ /* pasta: o resto da linha, como no NSIS, ou ate fechar as aspas */ p+=3; BOOL as=*p=='"'; p+=as; wb_str(&q,L"-setup-location \""); while(*p&&!(as&&*p=='"')) wb_chr(&q,*p++); wb_chr(&q,'"'); if(*p) p++; } else wb_chr(&q,*p++); rc=run(q.p,TRUE); if(rc==(DWORD)-1) MessageBoxW(0,L"Failed to run Everything.exe -setup",L"Everything Setup",MB_ICONERROR);
  clean(); ExitProcess(rc); }
