/* Integracao com o Windows: menu de pastas, atalhos, protocolo ES:, associacao EFU, inicio com o sistema e servico.
   Estado 0 = ausente, 1 = aponta para este executavel, 2 = existe mas aponta para outro (caixa indeterminada). */
#include "dlg.h"
#include <winsvc.h>
#include "servico.h"
#include <shlwapi.h>
#define RUNK L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run"
static WCHAR *rget(HKEY r,const WCHAR *k,const WCHAR *n){ HKEY h; WCHAR *v=0; if(RegOpenKeyExW(r,k,0,KEY_READ,&h)) return 0; DWORD z=0,t; if(!RegQueryValueExW(h,n,0,&t,0,&z)&&(t==REG_SZ||t==REG_EXPAND_SZ)){ v=mem_zalloc(z+4); if(RegQueryValueExW(h,n,0,0,(BYTE*)v,&z)){ mem_free(v); v=0; } } RegCloseKey(h); return v; }
static BOOL rset(HKEY r,const WCHAR *k,const WCHAR *n,const WCHAR *v){ HKEY h; if(RegCreateKeyExW(r,k,0,0,0,KEY_WRITE,0,&h,0)) return FALSE; BOOL ok=!RegSetValueExW(h,n,0,REG_SZ,(const BYTE*)v,(wlen(v)+1)*2); RegCloseKey(h); return ok; }
static BOOL req(HKEY r,const WCHAR *k,const WCHAR *n,const WCHAR *v,int *any){ WCHAR *q=rget(r,k,n); if(!q) return FALSE; ++*any; BOOL e=!lstrcmpW(q,v); mem_free(q); return e; }
extern WCHAR *cfg_arg; WCHAR *cfg_arg; /* -config recebido na linha de comando */
/* 1.4: "exe" resto -instance -config; 1.5: "exe" -instance -config resto */
static WCHAR *cmdl(const WCHAR *rest){ WCHAR me[1024]; GetModuleFileNameW(0,me,1024); WBuf b={0}; wb_fmt(&b,L"\"%s\"",me); if(EV_VER==14) wb_str(&b,rest); if(instance&&*instance) wb_fmt(&b,L" -instance \"%s\"",instance); if(cfg_arg) wb_fmt(&b,L" -config \"%s\"",cfg_arg); if(EV_VER==15) wb_str(&b,rest); return b.p; }
static BOOL lnk(int cs,const WCHAR *sub,WCHAR *f){ WCHAR d[MAX_PATH]; if(FAILED(SHGetFolderPathW(0,cs,0,0,d))) return FALSE; WCHAR *s=wfmt(L"%s%s\\Everything.lnk",d,sub); wcpyn(f,s,MAX_PATH); mem_free(s); return GetFileAttributesW(f)!=INVALID_FILE_ATTRIBUTES; }
#define QL L"\\Microsoft\\Internet Explorer\\Quick Launch"
static WCHAR *svname(void){ return EV_VER==15?wdup(L"Everything"):instance&&*instance?wfmt(L"Everything (%s)",instance):wdup(L"Everything"); }
static int svc_state(void){ SC_HANDLE m=OpenSCManagerW(0,0,SC_MANAGER_ENUMERATE_SERVICE); if(!m) return 0; WCHAR *n=svname(); int r=2; SC_HANDLE s=OpenServiceW(m,n,SERVICE_QUERY_STATUS); if(!s) r=GetLastError()==ERROR_SERVICE_DOES_NOT_EXIST?0:2; else { SERVICE_STATUS q; if(QueryServiceStatus(s,&q)&&q.dwCurrentState==SERVICE_RUNNING){ SC_HANDLE c=OpenServiceW(m,n,SERVICE_QUERY_CONFIG); if(c){ DWORD z; QUERY_SERVICE_CONFIGW *cf=mem_zalloc(8192); if(QueryServiceConfigW(c,cf,8192,&z)){ WCHAR me[1024]; GetModuleFileNameW(0,me,1024); if(StrStrIW(cf->lpBinaryPathName,me)) r=1; } mem_free(cf); CloseServiceHandle(c); } } CloseServiceHandle(s); } mem_free(n); CloseServiceHandle(m); return r; }
static int cmp1(HKEY r,const WCHAR *k,const WCHAR *n,const WCHAR *f,int *any){ WCHAR *c=cmdl(f); int e=req(r,k,n,c,any); mem_free(c); return e; }
#if EV_VER==15
#define EFUK L"Everything.efu"
#define EFUI L"%s,0"
#define EFUO L" -filelist \"%1\""
#define KC L"SOFTWARE\\Classes\\"
#define ROOT(all) ((all)?HKEY_LOCAL_MACHINE:HKEY_CURRENT_USER)
static WCHAR *runn(void){ return instance&&*instance?wfmt(L"Everything-%s",instance):wdup(L"Everything"); }
#else
#define EFUK L"Everything.FileList"
#define EFUI L"%s, 1"
#define EFUO L" \"%1\""
#define KC L""
#define ROOT(all) HKEY_CLASSES_ROOT
static WCHAR *runn(void){ return wdup(L"Everything"); }
#endif
static const WCHAR *const FR[2]={L"Folder\\shell\\%s",L"Directory\\background\\shell\\%s"},*const FA[2]={L" -path \"%1\"",L" -path \"%V\""};
int assoc_state(int k){ WCHAR f[MAX_PATH]; int any=0,ok=0; switch(k){
  case AS_STARTMENU: return lnk(CSIDL_COMMON_PROGRAMS,L"",f)?1:lnk(CSIDL_PROGRAMS,L"",f)?2:0;
  case AS_DESKTOP: return EV_VER==15?(lnk(CSIDL_DESKTOPDIRECTORY,L"",f)?1:lnk(CSIDL_COMMON_DESKTOPDIRECTORY,L"",f)?2:0):lnk(CSIDL_COMMON_DESKTOPDIRECTORY,L"",f)?1:lnk(CSIDL_DESKTOPDIRECTORY,L"",f)?2:0;
  case AS_QUICK: return lnk(CSIDL_APPDATA,QL,f);
  case AS_STARTUP: { WCHAR *n=runn(); ok=cmp1(EV_VER==15?HKEY_CURRENT_USER:HKEY_LOCAL_MACHINE,RUNK,n,L" -startup",&any); if(!any&&EV_VER==15) ok=cmp1(HKEY_LOCAL_MACHINE,RUNK,n,L" -startup",&any); mem_free(n); return ok?1:any?2:0; }
  case AS_SERVICE: return svc_state();
  case AS_URL: { WCHAR *t=rget(HKEY_CLASSES_ROOT,L"ES",0); if(t) any++; BOOL n=t&&!lstrcmpW(t,L"URL:Everything Search Protocol"); mem_free(t); int z=0; if(n&&cmp1(HKEY_CLASSES_ROOT,L"ES\\shell\\open\\command",0,L" -url \"%1\"",&z)) return 1; return any?2:0; }
  case AS_FOLDER: { const WCHAR *N[2]={L"Search Everything...",T(1522)}; for(int j=0;j<(lstrcmpW(N[0],N[1])?2:1);j++) for(int i=0;i<2;i++){ WCHAR *a=wfmt(FR[i],N[j]),*q=wfmt(L"%s\\command",a); ok+=cmp1(HKEY_CLASSES_ROOT,q,0,FA[i],&any); mem_free(q); mem_free(a); } return ok==2&&any==2?1:any?2:0; }
  case AS_EFU: ok+=req(HKEY_CLASSES_ROOT,L".efu",0,EFUK,&any); ok+=req(HKEY_CLASSES_ROOT,L".efu",L"Content Type",L"text/plain",&any); ok+=req(HKEY_CLASSES_ROOT,L".efu",L"PerceivedType",L"text",&any); ok+=req(HKEY_CLASSES_ROOT,EFUK,0,T(909),&any); { WCHAR me[1024]; GetModuleFileNameW(0,me,1024); WCHAR *q=wfmt(EFUI,me); ok+=req(HKEY_CLASSES_ROOT,EFUK L"\\DefaultIcon",0,q,&any); mem_free(q); } ok+=cmp1(HKEY_CLASSES_ROOT,EFUK L"\\shell\\open\\command",0,EFUO,&any); ok+=cmp1(HKEY_CLASSES_ROOT,EFUK L"\\shell\\edit\\command",0,L" -edit \"%1\"",&any); return ok==7?1:any?2:0; }
 return 0; }
BOOL assoc_get(int k){ return assoc_state(k)!=0; }
/* estado gravado para a proxima instalacao. 1.4: HKLM, so se a chave ja existe; 1.5: HKCU. Nunca com -instance. */
void assoc_mark(const WCHAR *n,int v){ HKEY h; if(instance&&*instance) return; DWORD d=v;
#if EV_VER==15
  if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\voidtools\\Everything",0,0,0,KEY_WRITE,0,&h,0)) return;
#else
  if(!is_admin()||RegOpenKeyExW(HKEY_LOCAL_MACHINE,L"Software\\voidtools\\Everything",0,KEY_READ|KEY_WRITE,&h)) return;
#endif
  RegSetValueExW(h,n,0,REG_DWORD,(BYTE*)&d,4); RegCloseKey(h); }
static BOOL mklnk(const WCHAR *f){ WCHAR me[1024]; GetModuleFileNameW(0,me,1024); WCHAR *d=wdup(f); PathRemoveFileSpecW(d); SHCreateDirectoryExW(0,d,0); static const GUID CL={0x00021401,0,0,{0xC0,0,0,0,0,0,0,0x46}},IL={0x000214F9,0,0,{0xC0,0,0,0,0,0,0,0x46}},IP={0x0000010b,0,0,{0xC0,0,0,0,0,0,0,0x46}}; IShellLinkW *s; CoInitialize(0); if(FAILED(CoCreateInstance(&CL,0,CLSCTX_INPROC_SERVER,&IL,(void**)&s))){ mem_free(d); return FALSE; } s->lpVtbl->SetPath(s,me); WCHAR w[1024]; wcpyn(w,me,1024); PathRemoveFileSpecW(w); s->lpVtbl->SetWorkingDirectory(s,w); mem_free(d); WBuf a={0}; if(instance&&*instance) wb_fmt(&a,L" -instance \"%s\"",instance); if(cfg_arg) wb_fmt(&a,L" -config \"%s\"",cfg_arg); if(a.p) s->lpVtbl->SetArguments(s,a.p);
#if EV_VER==15
  { static const GUID PS={0x886d8eeb,0x8cf2,0x4446,{0x8d,0x02,0xcd,0xba,0x1d,0xbd,0xcf,0x99}}; static const PROPERTYKEY AI={{0x9f4c2855,0x9f79,0x4b39,{0xa8,0xd0,0xe1,0xd4,0x2d,0xe1,0xd5,0xf3}},5}; IPropertyStore *ps; if(SUCCEEDED(s->lpVtbl->QueryInterface(s,&PS,(void**)&ps))){ WCHAR *id=instance&&*instance?wfmt(L"voidtools.Everything.%s",instance):wdup(L"voidtools.Everything"); PROPVARIANT v; ZeroMemory(&v,sizeof v); v.vt=VT_LPWSTR; v.pwszVal=id; ps->lpVtbl->SetValue(ps,&AI,&v); ps->lpVtbl->Commit(ps); ps->lpVtbl->Release(ps); mem_free(id); } }
#endif
  IPersistFile *p; BOOL ok=FALSE; if(SUCCEEDED(s->lpVtbl->QueryInterface(s,&IP,(void**)&p))){ ok=SUCCEEDED(p->lpVtbl->Save(p,f,TRUE)); p->lpVtbl->Release(p); } s->lpVtbl->Release(s); return ok; }
/* apaga tambem os nomes usados por versoes antigas, na pasta e na subpasta Everything */
static void dellnk(int cs,const WCHAR *sub,BOOL dir){ WCHAR f[MAX_PATH]; if(FAILED(SHGetFolderPathW(0,cs,0,0,f))) return; const WCHAR *N[]={L"Everything",L"Search Everything",L"Uninstall Everything",T(0)}; for(int j=0;j<(dir?2:1);j++){ for(int i=0;i<4;i++){ WCHAR *q=wfmt(L"%s%s%s\\%s.lnk",f,sub,j?L"\\Everything":L"",N[i]); DeleteFileW(q); mem_free(q); } } if(dir){ WCHAR *q=wfmt(L"%s%s\\Everything",f,sub); if(RemoveDirectoryW(q)) SHChangeNotify(SHCNE_RMDIR,SHCNF_PATHW|SHCNF_FLUSHNOWAIT,q,0); mem_free(q); } }
static void delk(int all,const WCHAR *k){ WCHAR *q=wfmt(L"%s%s",KC,k); SHDeleteKeyW(ROOT(all),q); mem_free(q); }
static BOOL ck(int all,const WCHAR *k,const WCHAR *n,const WCHAR *v){ WCHAR *q=wfmt(L"%s%s",KC,k); BOOL r=rset(ROOT(all),q,n,v); mem_free(q); return r; }
static BOOL cc(int all,const WCHAR *k,const WCHAR *rest){ WCHAR *c=cmdl(rest); BOOL r=ck(all,k,0,c); mem_free(c); return r; }
static const WCHAR *const MK[]={L"InstallFolderContextMenu",L"InstallStartMenuShortcuts",L"InstallDesktopShortcut",L"InstallQuickLaunchShortcut",L"InstallURLProtocol",L"InstallEFUAssociation",L"InstallRunOnStartup"};
/* all: 1 = todos os usuarios. Na 1.5 so um dos lados grava o estado (o menu Iniciar e de todos; o resto, do usuario). */
static void mk1(int k,int all,int v){ if(EV_VER==15?(k==AS_STARTMENU?all:!all):k!=AS_QUICK) assoc_mark(MK[k],v); }
void assoc_del(int k,int all,BOOL mk){ switch(k){
  case AS_STARTMENU: dellnk(all?CSIDL_COMMON_PROGRAMS:CSIDL_PROGRAMS,L"",TRUE); break;
  case AS_DESKTOP: dellnk(all?CSIDL_COMMON_DESKTOPDIRECTORY:CSIDL_DESKTOPDIRECTORY,L"",FALSE); break;
  case AS_QUICK: dellnk(CSIDL_APPDATA,QL,FALSE); break;
  case AS_STARTUP: { HKEY h; if(!RegOpenKeyExW(EV_VER==15&&!all?HKEY_CURRENT_USER:HKEY_LOCAL_MACHINE,RUNK,0,KEY_WRITE,&h)){ WCHAR *n=runn(); RegDeleteValueW(h,n); mem_free(n); RegCloseKey(h); } break; }
  case AS_FOLDER: { const WCHAR *N[2]={L"Search Everything...",T(1522)}; for(int j=0;j<2;j++) for(int i=0;i<2;i++){ WCHAR *q=wfmt(FR[i],N[j]); delk(all,q); mem_free(q); } break; }
  case AS_URL: delk(all,L"ES"); break;
  case AS_EFU: delk(all,L".efu"); delk(all,EFUK); if(EV_VER==15) delk(all,L"Everything.FileList"); SHChangeNotify(SHCNE_ASSOCCHANGED,0,0,0); break; }
 if(mk) mk1(k,all,0); }
BOOL assoc_add(int k,int all){ WCHAR f[MAX_PATH],me[1024],*c; BOOL ok=TRUE; GetModuleFileNameW(0,me,1024); assoc_del(k,all,FALSE); switch(k){
  case AS_STARTMENU: lnk(all?CSIDL_COMMON_PROGRAMS:CSIDL_PROGRAMS,L"",f); ok=mklnk(f); break;
  case AS_DESKTOP: lnk(all?CSIDL_COMMON_DESKTOPDIRECTORY:CSIDL_DESKTOPDIRECTORY,L"",f); ok=mklnk(f); break;
  case AS_QUICK: lnk(CSIDL_APPDATA,QL,f); ok=mklnk(f); break;
  case AS_STARTUP: { WCHAR *n=runn(); c=cmdl(L" -startup"); ok=rset(EV_VER==15&&!all?HKEY_CURRENT_USER:HKEY_LOCAL_MACHINE,RUNK,n,c); mem_free(c); mem_free(n); break; }
  case AS_FOLDER: for(int i=0;i<2;i++){ WCHAR *q=wfmt(FR[i],EV_VER==15?L"Search Everything...":T(1522)),*z=wfmt(L"%s\\command",q); if(EV_VER==15) ck(all,q,0,T(1522)); ok&=cc(all,z,FA[i]); c=wfmt(L"%s,0",me); ck(all,q,L"Icon",c); mem_free(c); mem_free(z); mem_free(q); } break;
  case AS_URL: ok=ck(all,L"ES",0,L"URL:Everything Search Protocol"); ck(all,L"ES",L"URL Protocol",L""); cc(all,L"ES\\shell\\open\\command",L" -url \"%1\""); break;
  case AS_EFU: ok=ck(all,L".efu",0,EFUK); ck(all,L".efu",L"Content Type",L"text/plain"); ck(all,L".efu",L"PerceivedType",L"text"); ck(all,EFUK,0,T(909)); if(EV_VER==15) ck(all,EFUK,L"FriendlyTypeName",T(909)); c=wfmt(EFUI,me); ck(all,EFUK L"\\DefaultIcon",0,c); mem_free(c); cc(all,EFUK L"\\shell\\open\\command",EFUO); cc(all,EFUK L"\\shell\\edit\\command",L" -edit \"%1\""); SHChangeNotify(SHCNE_ASSOCCHANGED,0,0,0); break; }
 mk1(k,all,1); return ok; }
/* o lado "principal" de cada item: 1.4 sempre a maquina; 1.5 o usuario, menos o menu Iniciar */
static int mainside(int k){ return EV_VER==14||k==AS_STARTMENU; }
BOOL assoc_set(int k,BOOL on){ if(k==AS_SERVICE) return on?svc_install(TRUE,0,0):svc_uninstall(TRUE); int m=mainside(k); BOOL two=k==AS_STARTMENU||k==AS_DESKTOP||(EV_VER==15&&k!=AS_QUICK); if(on){ if(two&&(m||is_admin())) assoc_del(k,!m,EV_VER==15&&!m?TRUE:FALSE); return assoc_add(k,m); } if(two) assoc_del(k,!m,FALSE); assoc_del(k,m,TRUE); return TRUE; }
/* precisa de administrador? */
static BOOL alllnk(int k){ WCHAR f[MAX_PATH]; int any=0; if(k==AS_DESKTOP) return lnk(CSIDL_COMMON_DESKTOPDIRECTORY,L"",f); if(k==AS_STARTUP){ WCHAR *n=runn(); mem_free(rget(HKEY_LOCAL_MACHINE,RUNK,n)); cmp1(HKEY_LOCAL_MACHINE,RUNK,n,L" -startup",&any); mem_free(n); return any; } HKEY h; const WCHAR *q=k==AS_URL?L"SOFTWARE\\Classes\\ES":k==AS_EFU?L"SOFTWARE\\Classes\\.efu":L"SOFTWARE\\Classes\\Folder\\shell\\Search Everything..."; if(RegOpenKeyExW(HKEY_LOCAL_MACHINE,q,0,KEY_READ,&h)) return FALSE; RegCloseKey(h); return TRUE; }
BOOL assoc_admin(int k){ return k==AS_QUICK?FALSE:mainside(k)||k==AS_SERVICE||alllnk(k); }
/* nas Opcoes: aplica direto se for administrador; senao junta as opcoes para um unico relancamento elevado (FUN_00503360) */
static const WCHAR *ON[]={L"folder-context-menu",L"start-menu-shortcuts",L"desktop-shortcut",L"quick-launch-shortcut",L"url-protocol",L"efu-association",L"run-on-system-startup",L"service"};
void assoc_queue(WBuf *q,int k,BOOL on){ if(is_admin()||!assoc_admin(k)){ assoc_set(k,on); return; } wb_fmt(q,L" -%s-%s",on?L"install":L"uninstall",ON[k]); }
BOOL assoc_elevate(WBuf *q,HWND h){ if(!q->n) return TRUE; WCHAR me[1024]; GetModuleFileNameW(0,me,1024); if(instance&&*instance) wb_fmt(q,L" -instance \"%s\"",instance); if(cfg_arg) wb_fmt(q,L" -config \"%s\"",cfg_arg); SHELLEXECUTEINFOW s={sizeof s}; s.fMask=SEE_MASK_NOCLOSEPROCESS; s.hwnd=h; s.lpVerb=L"runas"; s.lpFile=me; s.lpParameters=q->p; s.nShow=SW_SHOWNORMAL; BOOL r=ShellExecuteExW(&s); if(r&&s.hProcess){ DWORD c=1; WaitForSingleObject(s.hProcess,60000); GetExitCodeProcess(s.hProcess,&c); CloseHandle(s.hProcess); r=!c; } wb_free(q); return r; }
