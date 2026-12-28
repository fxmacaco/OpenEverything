/* Instalacao e desinstalacao: -install <pasta> -install-options "<opcoes>", -uninstall <pasta>, -uninstall-user, -setup, -unsetup. */
#include "app.h"
#include "wizard.h"
#include "servico.h"
#include <shlwapi.h>
#include <shellapi.h>
#define UK L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Everything"
#define VK L"Software\\voidtools\\Everything"
static const WCHAR *F[]={L"Everything.exe",L"Changes.txt",L"License.txt",L"Everything.lng",
 L"Uninstall.exe"
};
static void sz(HKEY k,const WCHAR *n,const WCHAR *v){ RegSetValueExW(k,n,0,REG_SZ,(BYTE*)v,(wlen(v)+1)*2); }
static void dw(HKEY k,const WCHAR *n,DWORD v){ RegSetValueExW(k,n,0,REG_DWORD,(BYTE*)&v,4); }
BOOL runsh(const WCHAR *exe,const WCHAR *args,int show,BOOL wait,DWORD *rc){ SHELLEXECUTEINFOW s={sizeof s}; s.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_FLAG_NO_UI; s.lpFile=exe; s.lpParameters=args; s.nShow=show; if(!ShellExecuteExW(&s)) return FALSE; if(s.hProcess){ if(wait){ DWORD c=0; WaitForSingleObject(s.hProcess,INFINITE); GetExitCodeProcess(s.hProcess,&c); if(rc) *rc=c; } CloseHandle(s.hProcess); } return TRUE; }
/* fecha o programa aberto (pede; depois de 60 s, encerra) */
void fecha(const WCHAR *in){ WCHAR *c=in&&*in?wfmt(L"EVERYTHING_TASKBAR_NOTIFICATION_(%s)",in):wdup(L"EVERYTHING_TASKBAR_NOTIFICATION"); HWND h=FindWindowW(c,0); mem_free(c); if(!h) return; DWORD pid=0; GetWindowThreadProcessId(h,&pid); if(pid==GetCurrentProcessId()) return; HANDLE p=OpenProcess(SYNCHRONIZE|PROCESS_TERMINATE,FALSE,pid); PostMessageW(h,WM_CLOSE,0,0); if(p){ if(WaitForSingleObject(p,60000)!=WAIT_OBJECT_0) TerminateProcess(p,0); CloseHandle(p); } }
static void fechatudo(void){ fecha(instance);  }
static BOOL copia(const WCHAR *s,const WCHAR *d){ for(int i=0;i<10;i++){ if(CopyFileW(s,d,FALSE)) return TRUE; DWORD e=GetLastError(); if(e!=ERROR_ACCESS_DENIED&&e!=ERROR_SHARING_VIOLATION&&e!=ERROR_USER_MAPPED_FILE) break; Sleep(500); } return FALSE; }
BOOL install_to(const WCHAR *dir,const WCHAR *opt,BOOL c15){ (void)c15; fechatudo(); svc_stop(FALSE); int e=SHCreateDirectoryExW(0,dir,0); if(e&&e!=ERROR_ALREADY_EXISTS&&e!=ERROR_FILE_EXISTS) return FALSE; u64 tam=0; for(int i=0;i<5;i++){ WCHAR *s=wfmt(L"%s\\%s",exe_dir,F[i]),*d=wfmt(L"%s\\%s",dir,F[i]); BOOL ok=TRUE; WIN32_FILE_ATTRIBUTE_DATA a; if(GetFileAttributesExW(s,0,&a)){ tam+=a.nFileSizeLow; if(lstrcmpiW(s,d)) ok=copia(s,d); } mem_free(s); mem_free(d); if(!ok) return FALSE; }
  WCHAR *ex=wfmt(L"%s\\Everything.exe",dir); HKEY k; if(!RegCreateKeyExW(HKEY_LOCAL_MACHINE,UK,0,0,0,KEY_WRITE,0,&k,0)){
    WCHAR *q=wfmt(L"%s\\Uninstall.exe",dir);
    sz(k,L"DisplayName",L"Everything 1.4.1.1032 Lite (x86)");
    /* the values are created in the order of the original */
    sz(k,L"UninstallString",q); dw(k,L"NoModify",1); dw(k,L"NoRepair",1); sz(k,L"Publisher",L"voidtools"); dw(k,L"EstimatedSize",3072); sz(k,L"DisplayIcon",ex); sz(k,L"DisplayVersion",L"1.4.1.1032"); sz(k,L"InstallLocation",dir);
    RegCloseKey(k); mem_free(q); }
  if(!RegCreateKeyExW(HKEY_LOCAL_MACHINE,VK,0,0,0,KEY_WRITE,0,&k,0)){ sz(k,L"InstallLocation",dir);  RegCloseKey(k); }

  DWORD rc=0; if(opt&&*opt&&!runsh(ex,opt,SW_SHOWNORMAL,TRUE,&rc)) rc=1; mem_free(ex); return rc==0; }
static void del1(const WCHAR *d,const WCHAR *n,const WCHAR *x){ WCHAR *f=wfmt(L"%s\\%s%s",d,n,x); if(!DeleteFileW(f)&&GetLastError()==ERROR_ACCESS_DENIED&&GetFileAttributesW(f)!=INVALID_FILE_ATTRIBUTES){ SetFileAttributesW(f,FILE_ATTRIBUTE_NORMAL); DeleteFileW(f); } mem_free(f); }
/* arquivos que o programa cria ou instala na pasta d; exe = inclui Everything.exe */
static void dados(const WCHAR *d,BOOL exe){ WCHAR *nm=instance&&*instance?wfmt(L"Everything-%s",instance):wdup(L"Everything"); static const WCHAR *const A[]={L"Logs\\ETP_Server_Log.txt",L"Logs\\HTTP_Server_Log.txt",L"HTTP Server\\everything.png",L"HTTP Server\\favicon.ico",L"HTTP Server\\file.png",L"HTTP Server\\folder.png",L"HTTP Server\\main.css",L"HTTP Server\\drive.png",L"HTTP Server\\icon.png",L"Settings.c",L"Merge.c",L"Merge.ini",L"Merge2.ini"},*const B[]={L"Everything.chm",L"Everything.lng",L"Uninstall.exe",L"Changes.txt",L"License.txt",L"Errorlog.txt"},*const C[]={L"Bookmarks",L"Filters",L"Search History",L"Run History",L"Macros",L"Omit Results"},*const N[]={L".db",L".db.tmp",L".ini",L".ini.tmp",L".backup.db",L".backup.ini"};
  { for(int i=0;i<13;i++) del1(d,A[i],L""); WCHAR *q=wfmt(L"%s\\Logs",d); RemoveDirectoryW(q); mem_free(q); q=wfmt(L"%s\\HTTP Server",d); RemoveDirectoryW(q); mem_free(q); }
  for(int i=0;i<6;i++) del1(d,B[i],L""); for(int i=0;i<(4);i++){ del1(d,nm,N[i]); del1(d,C[i],L".csv.tmp"); del1(d,C[i],L".csv");  }
  if(exe){ WCHAR *q=wfmt(L"%s\\Everything.exe",d); for(int i=0;i<5;i++){ if(DeleteFileW(q)||GetLastError()!=ERROR_ACCESS_DENIED) break; Sleep(1000); } mem_free(q); } RemoveDirectoryW(d); mem_free(nm); }
static void assocs(int all){ assoc_del(AS_STARTMENU,all,FALSE); assoc_del(AS_DESKTOP,all,FALSE); assoc_del(AS_EFU,all,FALSE); assoc_del(AS_FOLDER,all,FALSE); assoc_del(AS_STARTUP,all,FALSE); assoc_del(AS_URL,all,FALSE); }
void uninstall_user(void){ fecha(instance); assocs(0); assoc_del(AS_QUICK,0,FALSE); WCHAR a[MAX_PATH]=L""; SHGetFolderPathW(0,CSIDL_APPDATA,0,0,a); WCHAR *d=wfmt(L"%s\\Everything",a); dados(d,FALSE); mem_free(d); { *a=0; SHGetFolderPathW(0,CSIDL_LOCAL_APPDATA,0,0,a); d=wfmt(L"%s\\Everything",a); del1(d,L"Everything",L".db"); del1(d,L"Everything",L".db.tmp"); RemoveDirectoryW(d); mem_free(d); } dados(exe_dir,FALSE); }
static void vazia(const WCHAR *pai,const WCHAR *k){ HKEY h; DWORD s=1,v=1; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,pai,0,KEY_READ,&h)) return; RegQueryInfoKeyW(h,0,0,0,&s,0,0,&v,0,0,0,0); RegCloseKey(h); (void)k; if(!s&&!v) RegDeleteKeyW(HKEY_LOCAL_MACHINE,pai); }
BOOL uninstall_from(const WCHAR *dir){ fechatudo(); svc_uninstall(FALSE); assocs(0); assoc_del(AS_QUICK,0,FALSE); assocs(1); SHDeleteKeyW(HKEY_LOCAL_MACHINE,UK); SHDeleteKeyW(HKEY_LOCAL_MACHINE,VK); vazia(L"Software\\voidtools",0);
  dados(dir,TRUE); HKEY h; WCHAR p[1024]=L"",x[MAX_PATH]; DWORD c=sizeof p-2,t; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\ProfileList",0,KEY_READ,&h)) return TRUE; if(RegQueryValueExW(h,L"ProfilesDirectory",0,&t,(BYTE*)p,&c)) *p=0; RegCloseKey(h); if(!*p||!ExpandEnvironmentStringsW(p,x,MAX_PATH)) return TRUE; WCHAR *q=wfmt(L"%s\\*",x); WIN32_FIND_DATAW f; HANDLE z=FindFirstFileW(q,&f); mem_free(q); BOOL xp=LOBYTE(LOWORD(GetVersion()))<6; if(z==INVALID_HANDLE_VALUE) return TRUE; do { if(!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||(f.cFileName[0]=='.'&&(!f.cFileName[1]||f.cFileName[1]=='.'))) continue;
    q=wfmt(xp?L"%s\\%s\\Local Settings\\Application Data\\Everything":L"%s\\%s\\AppData\\Local\\Everything",x,f.cFileName); if(GetFileAttributesW(q)!=INVALID_FILE_ATTRIBUTES){ del1(q,L"Everything",L".db");  del1(q,L"Everything",L".db.tmp"); RemoveDirectoryW(q); } mem_free(q);

  } while(FindNextFileW(z,&f)); FindClose(z); return TRUE; }
