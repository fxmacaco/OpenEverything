/* Instalador: extrai o pacote (RCDATA 107) para uma pasta temporaria e chama Everything.exe. Sem pacote, e o desinstalador da 1.4.
   1.4: /S (silencioso) e /D=pasta, como no NSIS.  1.5: repassa a linha e chama Everything.exe -setup. */
#include "wizard.h"
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
static WCHAR tmp[MAX_PATH],sub[MAX_PATH]; static WCHAR *names[16]; static int nn;
static DWORD run(WCHAR *c,BOOL wait){ STARTUPINFOW s={sizeof s}; PROCESS_INFORMATION p; if(!CreateProcessW(0,c,0,0,FALSE,0,0,0,&s,&p)) return (DWORD)-1; DWORD r=0; if(wait){ WaitForSingleObject(p.hProcess,INFINITE); GetExitCodeProcess(p.hProcess,&r); } CloseHandle(p.hThread); CloseHandle(p.hProcess); return r; }
static BOOL put(const WCHAR *f,const void *d,u32 n){ HANDLE h=CreateFileW(f,GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0); DWORD w; if(h==INVALID_HANDLE_VALUE) return FALSE; BOOL ok=WriteFile(h,d,n,&w,0)&&w==n; CloseHandle(h); return ok; }
static BOOL extract(void){ HRSRC r=FindResourceW(0,MAKEINTRESOURCEW(107),(LPCWSTR)RT_RCDATA); if(!r) return FALSE; const u8 *p=LockResource(LoadResource(0,r)); u32 n=SizeofResource(0,r),o=8; if(n<8||*(u32*)p!=0x31505645) return FALSE; WCHAR b[MAX_PATH],px[4]={EV_VER==15?'e':'n','s',(WCHAR)('a'+GetTickCount()%26),0}; GetTempPathW(MAX_PATH,b); if(!GetTempFileNameW(b,px,0,tmp)) return FALSE; DeleteFileW(tmp); if(!CreateDirectoryW(tmp,0)) return FALSE; wcpyn(sub,tmp,MAX_PATH);
#if EV_VER==14
  { WCHAR *s=wfmt(L"%s\\Everything",tmp); wcpyn(sub,s,MAX_PATH); mem_free(s); if(!CreateDirectoryW(sub,0)) return FALSE; }
#endif
  for(u32 i=0;i<*(u32*)(p+4)&&i<16;i++){ u32 L=*(u32*)(p+o),raw=*(u32*)(p+o+4),cz=*(u32*)(p+o+8); o+=12; WCHAR *nm=utf8_to_w((char*)p+o,L); o+=L; u8 *d; u32 dn; if(bz2_decompress(p+o,cz,&d,&dn)||dn!=raw) return FALSE; o+=cz; WCHAR *f=wfmt(L"%s\\%s",sub,nm); names[nn++]=f; BOOL ok=put(f,d,raw); mem_free(d); if(!ok) return FALSE; } return TRUE; }
static void clean(void){ for(int i=0;i<nn;i++) DeleteFileW(names[i]); if(*sub) RemoveDirectoryW(sub); if(*tmp) RemoveDirectoryW(tmp); }
#if EV_VER==14
#define RK L"SOFTWARE\\voidtools\\Everything"
static int rnum(const WCHAR *n,int def){ HKEY k; DWORD v,c=4,t; int r=def; if(!RegOpenKeyExW(HKEY_LOCAL_MACHINE,RK,0,KEY_READ,&k)){ if(!RegQueryValueExW(k,n,0,&t,(BYTE*)&v,&c)&&t==REG_DWORD) r=(int)v; RegCloseKey(k); } return r; }
static int inum(const WCHAR *f,const WCHAR *k){ WCHAR b[32]; if(!GetPrivateProfileStringW(L"Everything",k,L"",b,32,f)||!*b) return -1; return lstrcmpW(b,L"0")!=0; }
/* estado inicial das telas a partir da instalacao anterior */
static void padrao(Wiz *w){ int *s=w->st; static const int DF[11]={0,0,0,1,0,1,1,0,0,1,1}; for(int i=0;i<11;i++) s[i]=DF[i]; s[0]=rnum(L"InstallAppData",1)==0; if(rnum(L"InstallService",1)==0) s[1]=rnum(L"InstallRunAsAdmin",1)==0?2:1; s[2]=rnum(L"InstallUpdateNotification",0)==1; s[3]=rnum(L"InstallRunOnStartup",1)!=0; s[4]=rnum(L"InstallFolderContextMenu",0)==1; s[5]=rnum(L"InstallStartMenuShortcuts",1)!=0; s[6]=rnum(L"InstallDesktopShortcut",1)!=0; s[7]=rnum(L"InstallQuickLaunchShortcut",0)==1; s[8]=rnum(L"InstallURLProtocol",0)==1; s[9]=rnum(L"InstallEFUAssociation",1)!=0; s[10]=rnum(L"InstallChooseVolumes",0)!=1;
  WCHAR d[1024]; DWORD c=sizeof d,t; HKEY k; *d=0; if(!RegOpenKeyExW(HKEY_LOCAL_MACHINE,RK,0,KEY_READ,&k)){ if(RegQueryValueExW(k,L"InstallLocation",0,&t,(BYTE*)d,&c)||t!=REG_SZ) *d=0; d[1023]=0; RegCloseKey(k); } if(!*d) return; w->dir=wdup(d); WCHAR *f=wfmt(L"%s\\Everything.ini",d); if(inum(f,L"app_data")==1){ s[0]=0; WCHAR a[MAX_PATH]=L""; SHGetFolderPathW(0,CSIDL_APPDATA,0,0,a); mem_free(f); f=wfmt(L"%s\\Everything\\Everything.ini",a); } int v; if((v=inum(f,L"check_for_updates_on_startup"))>=0) s[2]=v; if((v=inum(f,L"auto_include_fixed_volumes"))>=0) s[10]=v; mem_free(f); }
static BOOL sil; extern WCHAR *xop;
static BOOL go(WCHAR *dir,WCHAR *opt,BOOL un){ static Wiz *W_; if(!dir){ W_=(Wiz*)opt; return TRUE; } WCHAR *c,t[MAX_PATH]; DWORD r;
  if(un){ GetTempPathW(MAX_PATH,t); WCHAR *cp=wfmt(L"%sEverything.exe",t),*ex=wfmt(L"%s\\Everything.exe",dir); c=wfmt(L"\"%s\" -uninstall-user",ex); a14_step(0,c,20); run(c,TRUE); mem_free(c); CopyFileW(ex,cp,FALSE); c=wfmt(L"\"%s\" -uninstall \"%s\"",cp,dir); a14_step(0,c,60); run(c,TRUE); DeleteFileW(cp); a14_step(0,c,100); mem_free(c); return TRUE; }
  a14_step(2,sub,5); u32 n; const u8 *l=a14_lic(&n); WCHAR *lf=wfmt(L"%s\\License.txt",sub); put(lf,l,n); names[nn++]=lf; for(int i=0;i<nn;i++) a14_step(1,PathFindFileNameW(names[i]),10+i*8);
  c=wfmt(L"\"%s\\Everything.exe\" -install \"%s\" -install-options \"%s\"",sub,dir,opt); a14_step(0,c,60); r=run(c,TRUE); mem_free(c); if(r) a14_err(0);
  c=wfmt(L"\"%s\\Everything.exe\" %s",dir,W_->opt2); a14_step(0,c,90); r=run(c,TRUE); mem_free(c); if(r) a14_err(1); a14_step(3,L"",100); return TRUE; }
/* o desinstalador se copia para %TEMP%\~nsuA.tmp\Un_A.exe e continua de la, para poder apagar a propria pasta */
static BOOL renasce(const WCHAR *args,const WCHAR *dir){ WCHAR t[MAX_PATH],me[MAX_PATH]; GetTempPathW(MAX_PATH,t); GetModuleFileNameW(0,me,MAX_PATH); for(WCHAR l='A';l<='Z';l++){ WCHAR *d=wfmt(L"%s~nsu%c.tmp",t,l),*f=wfmt(L"%s\\Un_%c.exe",d,l); CreateDirectoryW(d,0); if((GetFileAttributesW(f)==INVALID_FILE_ATTRIBUTES||DeleteFileW(f))&&CopyFileW(me,f,FALSE)){ MoveFileExW(f,0,MOVEFILE_DELAY_UNTIL_REBOOT); MoveFileExW(d,0,MOVEFILE_DELAY_UNTIL_REBOOT); SetCurrentDirectoryW(t); WCHAR *c=wfmt(L"\"%s\" %s _?=%s\\",f,args,dir); return run(c,FALSE)==0; } mem_free(d); mem_free(f); } return FALSE; }
#endif
void entry(void){ WCHAR *cl=GetCommandLineW(); int c; WCHAR **v=CommandLineToArgvW(cl,&c); BOOL has=FindResourceW(0,MAKEINTRESOURCEW(107),(LPCWSTR)RT_RCDATA)!=0; DWORD rc=0; CoInitialize(0); const WCHAR *a=cl; if(*a=='"'){ a++; while(*a&&*a!='"') a++; if(*a) a++; } else while(*a&&*a!=' ') a++;
#if EV_VER==15
  if(!has||!extract()){ clean(); MessageBoxW(0,L"Error",L"Everything Setup",MB_ICONERROR); ExitProcess(1); } WBuf q={0}; wb_fmt(&q,L"\"%s\\Everything.exe\" -setup",sub); for(const WCHAR *p=a;*p;) if(p[0]=='/'&&(p[1]|32)=='s'&&(p[2]==' '||!p[2])){ wb_str(&q,L"-silent"); p+=2; } else if(p[0]=='/'&&(p[1]|32)=='d'&&p[2]=='='){ /* pasta: o resto da linha, como no NSIS, ou ate fechar as aspas */ p+=3; BOOL as=*p=='"'; p+=as; wb_str(&q,L"-setup-location \""); while(*p&&!(as&&*p=='"')) wb_chr(&q,*p++); wb_chr(&q,'"'); if(*p) p++; } else wb_chr(&q,*p++); rc=run(q.p,TRUE); if(rc==(DWORD)-1) MessageBoxW(0,L"Failed to run Everything.exe -setup",L"Everything Setup",MB_ICONERROR);
#else
  Wiz w={0}; w.go=go; go(0,(WCHAR*)&w,0);
#ifdef LITE
  w.kb=2760;
#else
  w.kb=2860;
#endif
  for(int i=1;i<c;i++) if(!lstrcmpW(v[i],L"/S")) sil=TRUE; if(!has){ WCHAR *q=0; for(WCHAR *p=cl;*p;p++) if(p[0]=='_'&&p[1]=='?'&&p[2]=='=') q=p+3; if(!q){ WCHAR me[MAX_PATH]; GetModuleFileNameW(0,me,MAX_PATH); PathRemoveFileSpecW(me); ExitProcess(renasce(a,me)?0:2); } w.uninst=TRUE; w.dir=wdup(q); int n=wlen(w.dir); while(n>3&&w.dir[n-1]=='\\') w.dir[--n]=0; WCHAR t[MAX_PATH]; GetTempPathW(MAX_PATH,t); SetCurrentDirectoryW(t); }
  if(!a14_load()||(has&&!extract())){ clean(); MessageBoxW(0,L"Error",L"Everything Setup",MB_ICONERROR); ExitProcess(2); }
  { int l=rnum(L"InstallLanguage",0); a14_lang(l?l:GetUserDefaultUILanguage()); }
  if(has){ WCHAR pf[MAX_PATH]=L""; SHGetFolderPathW(0,CSIDL_PROGRAM_FILES,0,0,pf); w.dir=wfmt(L"%s\\Everything",pf); padrao(&w); for(WCHAR *p=cl;*p;p++) if(p[0]=='/'&&p[1]=='D'&&p[2]=='='&&p>cl&&p[-1]==' '){ w.dir=wdup(p+3); p[-1]=0; break; } int n=wlen(w.dir); while(n>3&&w.dir[n-1]=='\\') w.dir[--n]=0; for(int i=1;i+1<c;i++) if(!wcmpi_ascii(v[i],L"-install-options")) xop=v[i+1]; }
  if(sil){ if(has) w.opt=a14_opts(w.st,&w.opt2); go(w.dir,w.opt,w.uninst); } else if(!a14_ask()) rc=2; else if(wizard(&w)){ if(w.run){ WCHAR *q=wfmt(L"\"%s\\Everything.exe\"",w.dir); run(q,FALSE); } } else rc=1;
#endif
  clean(); ExitProcess(rc); }
