/* Instalacao e desinstalacao: -install <pasta> -install-options "<opcoes>", -uninstall <pasta>, -uninstall-user, -setup, -unsetup. */
#include "app.h"
#include "wizard.h"
#include "servico.h"
#include <shlwapi.h>
#include <shellapi.h>
#define UK L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Everything"
#define VK L"Software\\voidtools\\Everything"
static const WCHAR *F[]={L"Everything.exe",L"Changes.txt",L"License.txt",L"Everything.lng",
#if EV_VER==15
 L"Everything.chm"
#else
 L"Uninstall.exe"
#endif
};
static void sz(HKEY k,const WCHAR *n,const WCHAR *v){ RegSetValueExW(k,n,0,REG_SZ,(BYTE*)v,(wlen(v)+1)*2); }
static void dw(HKEY k,const WCHAR *n,DWORD v){ RegSetValueExW(k,n,0,REG_DWORD,(BYTE*)&v,4); }
BOOL runsh(const WCHAR *exe,const WCHAR *args,int show,BOOL wait,DWORD *rc){ SHELLEXECUTEINFOW s={sizeof s}; s.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_FLAG_NO_UI; s.lpFile=exe; s.lpParameters=args; s.nShow=show; if(!ShellExecuteExW(&s)) return FALSE; if(s.hProcess){ if(wait){ DWORD c=0; WaitForSingleObject(s.hProcess,INFINITE); GetExitCodeProcess(s.hProcess,&c); if(rc) *rc=c; } CloseHandle(s.hProcess); } return TRUE; }
/* fecha o programa aberto (pede; depois de 60 s, encerra) */
static void fecha(const WCHAR *in){ WCHAR *c=in&&*in?wfmt(L"EVERYTHING_TASKBAR_NOTIFICATION_(%s)",in):wdup(L"EVERYTHING_TASKBAR_NOTIFICATION"); HWND h=FindWindowW(c,0); mem_free(c); if(!h) return; DWORD pid=0; GetWindowThreadProcessId(h,&pid); if(pid==GetCurrentProcessId()) return; HANDLE p=OpenProcess(SYNCHRONIZE|PROCESS_TERMINATE,FALSE,pid); PostMessageW(h,WM_CLOSE,0,0); if(p){ if(WaitForSingleObject(p,60000)!=WAIT_OBJECT_0) TerminateProcess(p,0); CloseHandle(p); } }
static void fechatudo(void){ fecha(instance); if(EV_VER==15) fecha(L"1.5a"); }
static BOOL copia(const WCHAR *s,const WCHAR *d){ for(int i=0;i<10;i++){ if(CopyFileW(s,d,FALSE)) return TRUE; DWORD e=GetLastError(); if(e!=ERROR_ACCESS_DENIED&&e!=ERROR_SHARING_VIOLATION&&e!=ERROR_USER_MAPPED_FILE) break; Sleep(500); } return FALSE; }
BOOL install_to(const WCHAR *dir,const WCHAR *opt,BOOL c15){ (void)c15; fechatudo(); svc_stop(FALSE); int e=SHCreateDirectoryExW(0,dir,0); if(e&&e!=ERROR_ALREADY_EXISTS&&e!=ERROR_FILE_EXISTS) return FALSE; u64 tam=0; for(int i=0;i<5;i++){ WCHAR *s=wfmt(L"%s\\%s",exe_dir,F[i]),*d=wfmt(L"%s\\%s",dir,F[i]); BOOL ok=TRUE; WIN32_FILE_ATTRIBUTE_DATA a; if(GetFileAttributesExW(s,0,&a)){ tam+=a.nFileSizeLow; if(lstrcmpiW(s,d)) ok=copia(s,d); } mem_free(s); mem_free(d); if(!ok) return FALSE; }
  WCHAR *ex=wfmt(L"%s\\Everything.exe",dir); HKEY k; if(!RegCreateKeyExW(HKEY_LOCAL_MACHINE,UK,0,0,0,KEY_WRITE,0,&k,0)){
#if EV_VER==15
    WCHAR *q=wfmt(L"%s\\Everything.exe -unsetup",dir); sz(k,L"DisplayName",L"Everything 1.5.0.1424b (x64)"); sz(k,L"DisplayVersion",L"1.5.0.1424"); sz(k,L"HelpLink",L"https://www.voidtools.com/"); sz(k,L"URLInfoAbout",L"https://www.voidtools.com/"); dw(k,L"VersionMajor",1); dw(k,L"VersionMinor",5); dw(k,L"EstimatedSize",(DWORD)((tam+1023)/1024));
#else
    WCHAR *q=wfmt(L"%s\\Uninstall.exe",dir); sz(k,L"DisplayVersion",L"1.4.1.1032"); dw(k,L"EstimatedSize",3072);
#ifdef LITE
    sz(k,L"DisplayName",L"Everything 1.4.1.1032 Lite (x86)");
#else
    sz(k,L"DisplayName",L"Everything 1.4.1.1032 (x86)");
#endif
#endif
    sz(k,L"DisplayIcon",ex); sz(k,L"InstallLocation",dir); sz(k,L"Publisher",L"voidtools"); sz(k,L"UninstallString",q); dw(k,L"NoModify",1); dw(k,L"NoRepair",1); RegCloseKey(k); mem_free(q); }
  if(!RegCreateKeyExW(HKEY_LOCAL_MACHINE,VK,0,0,0,KEY_WRITE,0,&k,0)){ sz(k,L"InstallLocation",dir); if(EV_VER==15) sz(k,L"ExePath",ex); RegCloseKey(k); }
  if(EV_VER==15&&!RegCreateKeyExW(HKEY_CURRENT_USER,VK,0,0,0,KEY_WRITE,0,&k,0)){ sz(k,L"InstallLocation",dir); RegCloseKey(k); }
  DWORD rc=0; if(opt&&*opt&&!runsh(ex,opt,SW_SHOWNORMAL,TRUE,&rc)) rc=1; mem_free(ex); return rc==0; }
static void del1(const WCHAR *d,const WCHAR *n,const WCHAR *x){ WCHAR *f=wfmt(L"%s\\%s%s",d,n,x); if(!DeleteFileW(f)&&GetLastError()==ERROR_ACCESS_DENIED&&GetFileAttributesW(f)!=INVALID_FILE_ATTRIBUTES){ SetFileAttributesW(f,FILE_ATTRIBUTE_NORMAL); DeleteFileW(f); } mem_free(f); }
/* arquivos que o programa cria ou instala na pasta d; exe = inclui Everything.exe */
static void dados(const WCHAR *d,BOOL exe){ WCHAR *nm=instance&&*instance?wfmt(L"Everything-%s",instance):wdup(L"Everything"); static const WCHAR *const A[]={L"Logs\\ETP_Server_Log.txt",L"Logs\\HTTP_Server_Log.txt",L"HTTP Server\\everything.png",L"HTTP Server\\favicon.ico",L"HTTP Server\\file.png",L"HTTP Server\\folder.png",L"HTTP Server\\main.css",L"HTTP Server\\drive.png",L"HTTP Server\\icon.png",L"Settings.c",L"Merge.c",L"Merge.ini",L"Merge2.ini"},*const B[]={L"Everything.chm",L"Everything.lng",L"Uninstall.exe",L"Changes.txt",L"License.txt",L"Errorlog.txt"},*const C[]={L"Bookmarks",L"Filters",L"Search History",L"Run History",L"Macros",L"Omit Results"},*const N[]={L".db",L".db.tmp",L".ini",L".ini.tmp",L".backup.db",L".backup.ini"};
  if(EV_VER==14){ for(int i=0;i<13;i++) del1(d,A[i],L""); WCHAR *q=wfmt(L"%s\\Logs",d); RemoveDirectoryW(q); mem_free(q); q=wfmt(L"%s\\HTTP Server",d); RemoveDirectoryW(q); mem_free(q); }
  for(int i=0;i<6;i++) del1(d,B[i],L""); for(int i=0;i<(EV_VER==15?6:4);i++){ del1(d,nm,N[i]); del1(d,C[i],L".csv.tmp"); del1(d,C[i],L".csv"); if(EV_VER==15) del1(d,C[i],L".backup.csv"); } if(EV_VER==15){ del1(d,nm,N[4]); del1(d,nm,N[5]); static const WCHAR *const E[]={L".json.tmp",L".json",L".backup.json"},*const P[]={L".ini.tmp",L".ini",L".backup.ini"}; for(int i=0;i<3;i++){ del1(d,L"Session",E[i]); del1(d,L"Plugins",P[i]); } }
  if(exe){ WCHAR *q=wfmt(L"%s\\Everything.exe",d); for(int i=0;i<5;i++){ if(DeleteFileW(q)||GetLastError()!=ERROR_ACCESS_DENIED) break; Sleep(1000); } mem_free(q); } RemoveDirectoryW(d); mem_free(nm); }
static void assocs(int all){ assoc_del(AS_STARTMENU,all,FALSE); assoc_del(AS_DESKTOP,all,FALSE); assoc_del(AS_EFU,all,FALSE); assoc_del(AS_FOLDER,all,FALSE); assoc_del(AS_STARTUP,all,FALSE); assoc_del(AS_URL,all,FALSE); }
void uninstall_user(void){ fecha(instance); assocs(0); assoc_del(AS_QUICK,0,FALSE); WCHAR a[MAX_PATH]=L""; SHGetFolderPathW(0,CSIDL_APPDATA,0,0,a); WCHAR *d=wfmt(L"%s\\Everything",a); dados(d,FALSE); mem_free(d); if(EV_VER==14){ *a=0; SHGetFolderPathW(0,CSIDL_LOCAL_APPDATA,0,0,a); d=wfmt(L"%s\\Everything",a); del1(d,L"Everything",L".db"); del1(d,L"Everything",L".db.tmp"); RemoveDirectoryW(d); mem_free(d); } dados(exe_dir,FALSE); }
static void vazia(const WCHAR *pai,const WCHAR *k){ HKEY h; DWORD s=1,v=1; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,pai,0,KEY_READ,&h)) return; RegQueryInfoKeyW(h,0,0,0,&s,0,0,&v,0,0,0,0); RegCloseKey(h); (void)k; if(!s&&!v) RegDeleteKeyW(HKEY_LOCAL_MACHINE,pai); }
BOOL uninstall_from(const WCHAR *dir){ fechatudo(); svc_uninstall(FALSE); assocs(0); assoc_del(AS_QUICK,0,FALSE); assocs(1); SHDeleteKeyW(HKEY_LOCAL_MACHINE,UK); SHDeleteKeyW(HKEY_LOCAL_MACHINE,VK); vazia(L"Software\\voidtools",0);
#if EV_VER==15
  SHDeleteKeyW(HKEY_CURRENT_USER,VK); { HKEY h; DWORD s=1,v=1; if(!RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\voidtools",0,KEY_READ,&h)){ RegQueryInfoKeyW(h,0,0,0,&s,0,0,&v,0,0,0,0); RegCloseKey(h); if(!s&&!v) RegDeleteKeyW(HKEY_CURRENT_USER,L"Software\\voidtools"); } }
#endif
  dados(dir,TRUE); HKEY h; WCHAR p[1024]=L"",x[MAX_PATH]; DWORD c=sizeof p-2,t; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\ProfileList",0,KEY_READ,&h)) return TRUE; if(RegQueryValueExW(h,L"ProfilesDirectory",0,&t,(BYTE*)p,&c)) *p=0; RegCloseKey(h); if(!*p||!ExpandEnvironmentStringsW(p,x,MAX_PATH)) return TRUE; WCHAR *q=wfmt(L"%s\\*",x); WIN32_FIND_DATAW f; HANDLE z=FindFirstFileW(q,&f); mem_free(q); BOOL xp=LOBYTE(LOWORD(GetVersion()))<6; if(z==INVALID_HANDLE_VALUE) return TRUE; do { if(!(f.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)||(f.cFileName[0]=='.'&&(!f.cFileName[1]||f.cFileName[1]=='.'))) continue;
    q=wfmt(xp?L"%s\\%s\\Local Settings\\Application Data\\Everything":L"%s\\%s\\AppData\\Local\\Everything",x,f.cFileName); if(GetFileAttributesW(q)!=INVALID_FILE_ATTRIBUTES){ del1(q,L"Everything",L".db"); if(EV_VER==15) del1(q,L"Everything",L".backup.db"); del1(q,L"Everything",L".db.tmp"); RemoveDirectoryW(q); } mem_free(q);
    if(EV_VER==15){ static const WCHAR *const E[]={L".ini",L".backup.ini",L".ini.tmp"},*const S[]={L".json",L".backup.json",L".json.tmp"}; q=wfmt(xp?L"%s\\%s\\Application Data\\Everything":L"%s\\%s\\AppData\\Roaming\\Everything",x,f.cFileName); if(GetFileAttributesW(q)!=INVALID_FILE_ATTRIBUTES){ for(int i=0;i<3;i++){ del1(q,L"Everything",E[i]); del1(q,L"Session",S[i]); } RemoveDirectoryW(q); } mem_free(q); q=wfmt(L"%s\\%s\\Desktop",x,f.cFileName); del1(q,L"Everything",L".lnk"); mem_free(q); q=wfmt(xp?L"%s\\%s\\Application Data\\Microsoft\\Internet Explorer\\Quick Launch":L"%s\\%s\\AppData\\Roaming\\Microsoft\\Internet Explorer\\Quick Launch",x,f.cFileName); del1(q,L"Everything",L".lnk"); mem_free(q); }
  } while(FindNextFileW(z,&f)); FindClose(z); return TRUE; }
#if EV_VER==15
/* marcas da instalacao anterior, na ordem do original */
static const struct { HKEY r; const WCHAR *k; } MR[4]={{HKEY_CURRENT_USER,VK},{HKEY_LOCAL_MACHINE,VK},{HKEY_CURRENT_USER,L"Software\\voidtools\\Everything 1.5a"},{HKEY_LOCAL_MACHINE,L"Software\\voidtools\\Everything 1.5a"}};
int w15_mark(const WCHAR *n,int def){ for(int i=0;i<4;i++){ HKEY h; DWORD v,c=4,t; if(RegOpenKeyExW(MR[i].r,MR[i].k,0,KEY_READ,&h)) continue; LSTATUS e=RegQueryValueExW(h,n,0,&t,(BYTE*)&v,&c); RegCloseKey(h); if(!e&&t==REG_DWORD) return (int)v; } return def; }
BOOL w15_marks(const WCHAR *n,WCHAR **o){ for(int i=0;i<4;i++){ HKEY h; WCHAR v[1024]; DWORD c=sizeof v-2,t; ZeroMemory(v,sizeof v); if(RegOpenKeyExW(MR[i].r,MR[i].k,0,KEY_READ,&h)) continue; LSTATUS e=RegQueryValueExW(h,n,0,&t,(BYTE*)v,&c); RegCloseKey(h); if(!e&&t==REG_SZ&&*v){ *o=wdup(v); return TRUE; } } return FALSE; }
static WCHAR *extra; /* -install-options da linha do -setup */
void w15_cmds(Wiz *w,WCHAR **e1,WCHAR **a1,WCHAR **e2,WCHAR **a2){ WCHAR me[1024]; GetModuleFileNameW(0,me,1024); WBuf a={0},b={0}; *e1=wdup(me); if(instance&&*instance){ wb_fmt(&a,L" -instance \"%s\"",instance); wb_fmt(&b,L" -instance \"%s\"",instance); } if(w->uninst){ wb_fmt(&a,L" -uninstall \"%s\"",w->dir); *a1=a.p; return; } int *s=w->st; *e2=wfmt(L"%s\\%s",w->dir,PathFindFileNameW(me)); wb_fmt(&a,L" -install \"%s\"",w->dir); if(s[11]) wb_str(&a,L" -install-copy15a"); wb_str(&a,L" -install-options \" -uninstall-all-users-desktop-shortcut -uninstall-all-users-efu-association -uninstall-all-users-run-on-system-startup -uninstall-all-users-folder-context-menu -uninstall-all-users-url-protocol"); wb_str(&a,s[0]?L" -no-app-data":L" -app-data"); if(s[11]) wb_str(&b,L" -copy15a");
#define IU(b_,c,n) wb_str(b_,(c)?L" -install-" n:L" -uninstall-" n)
#define ED(b_,c,n) wb_str(b_,(c)?L" -enable-" n:L" -disable-" n)
  IU(&b,s[3],L"run-on-system-startup"); ED(&b,s[2],L"update-notification"); IU(&b,s[12],L"quick-launch-shortcut"); IU(&a,s[1]==0,L"service"); ED(&a,s[1]==3,L"index-as-admin"); ED(&a,s[1]==1,L"run-as-admin"); wb_str(&b,s[1]==2||!s[9]?L" -choose-volumes":L" -no-choose-volumes"); ED(&b,s[10],L"auto-index-fat-volumes"); IU(&b,s[4],L"folder-context-menu"); IU(&a,s[5],L"start-menu-shortcuts"); IU(&b,s[6],L"desktop-shortcut"); IU(&b,s[7],L"url-protocol"); IU(&b,s[8],L"efu-association"); if(w->lang!=-1){ wb_fmt(&a,L" -language %d",w->lang); wb_fmt(&b,L" -install-language %d -language %d",w->lang,w->lang); } if(extra){ wb_chr(&a,' '); wb_str(&a,extra); } wb_chr(&a,'"'); *a1=a.p; *a2=b.p; }
int setup15(WCHAR *dir,const WCHAR *opt,BOOL silent){ Wiz w={0}; extra=opt&&*opt?wdup(opt):0; if(dir) w.dir=dir; else if(!w15_marks(L"InstallLocation",&w.dir)){ WCHAR pf[MAX_PATH]=L""; SHGetFolderPathW(0,CSIDL_PROGRAM_FILES,0,0,pf); w.dir=wfmt(L"%s\\Everything",pf); } int *s=w.st,sv=w15_mark(L"InstallService",-1),ix=w15_mark(L"InstallIndexAsAdmin",-1),ra=w15_mark(L"InstallRunAsAdmin",-1); BOOL xp=LOBYTE(LOWORD(GetVersion()))<6; s[0]=w15_mark(L"InstallAppData",1)==0; s[1]=sv>0?0:ix>0?3:ra>0?1:sv!=-1||ix!=-1||ra!=-1?2:xp?1:0; s[2]=w15_mark(L"InstallUpdateNotification",0)!=0; s[3]=w15_mark(L"InstallRunOnStartup",1)!=0; s[4]=w15_mark(L"InstallFolderContextMenu",0)!=0; s[5]=w15_mark(L"InstallStartMenuShortcuts",1)!=0; s[6]=w15_mark(L"InstallDesktopShortcut",1)!=0; s[12]=w15_mark(L"InstallQuickLaunchShortcut",0)!=0; s[7]=w15_mark(L"InstallURLProtocol",0)!=0; s[8]=w15_mark(L"InstallEFUAssociation",1)!=0; s[9]=w15_mark(L"InstallChooseVolumes",0)==0; s[10]=w15_mark(L"InstallAutoIndexFatVolumes",xp)!=0; w.lang=w15_mark(L"InstallLanguage",lang_id);
  if(silent){ WCHAR *e1,*a1,*e2,*a2; DWORD rc=0; w15_cmds(&w,&e1,&a1,&e2,&a2); return runsh(e1,a1,SW_SHOWNORMAL,TRUE,&rc)?(int)rc:1; } if(!wizard(&w)) return 1; if(w.run){ WCHAR *q=wfmt(L"%s\\Everything.exe",w.dir); runsh(q,L"",SW_SHOWNORMAL,FALSE,0); } return 0; }
/* -unsetup: copia-se para %TEMP%\es?*.tmp e continua de la */
int unsetup15(BOOL silent){ WCHAR t[MAX_PATH],d[MAX_PATH],me[1024]; GetTempPathW(MAX_PATH,t); GetModuleFileNameW(0,me,1024); for(int i=0;i<3;i++,Sleep(1)){ WCHAR p[4]={'e','s',(WCHAR)('a'+GetTickCount()%26),0}; if(!GetTempFileNameW(t,p,0,d)) return 1; if(!DeleteFileW(d)||!CreateDirectoryW(d,0)) continue; WCHAR *f=wfmt(L"%s\\%s",d,PathFindFileNameW(me)); if(!CopyFileW(me,f,TRUE)) return 1; WBuf a={0}; wb_fmt(&a,L" -unsetup-location \"%s\"",exe_dir); if(instance&&*instance) wb_fmt(&a,L" -instance \"%s\"",instance); if(silent) wb_str(&a,L" -silent"); MoveFileExW(f,0,MOVEFILE_DELAY_UNTIL_REBOOT); MoveFileExW(d,0,MOVEFILE_DELAY_UNTIL_REBOOT); SetCurrentDirectoryW(t); return runsh(f,a.p,SW_SHOWNORMAL,FALSE,0)?0:1; } return 1; }
int unsetuploc15(WCHAR *dir,BOOL silent){ Wiz w={0}; w.uninst=TRUE; w.dir=dir; w.lang=-1; if(silent){ WCHAR *e1,*a1; DWORD rc=0; w15_cmds(&w,&e1,&a1,0,0); return runsh(e1,a1,SW_SHOWNORMAL,TRUE,&rc)?(int)rc:1; } return wizard(&w)?0:1; }
#endif
