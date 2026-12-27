/* Comandos digitados na caixa de busca (FUN_004d38e0 da 1.4.1.1032): "/comando", "/nome=valor" e "about:pagina" + Enter. */
#include "app.h"
#include <commdlg.h>
#include <shellapi.h>
BOOL restart;
static BOOL pre(const WCHAR *s,const WCHAR *p){ while(*p) if(*s++!=*p++) return FALSE; return TRUE; }
static BOOL is(const WCHAR *a,const char *b){ while(*b) if(*a++!=(u8)*b++) return FALSE; return !*a; }
static BOOL askini(Win *w,WCHAR *p,BOOL save){ static WCHAR fn[1024]; WBuf f={0}; *fn=0; if(*p){ lstrcpynW(fn,p,1024); return *fn?(mem_free(w->flash),w->flash=wdup(fn),TRUE):FALSE; } wb_str(&f,L"INI Files (*.ini)"); wb_chr(&f,0); wb_str(&f,L"*.ini"); wb_chr(&f,0); wb_fmt(&f,L"%s (*.*)",T(113)); wb_chr(&f,0); wb_str(&f,L"*.*"); wb_chr(&f,0); wb_chr(&f,0); OPENFILENAMEW o={0}; o.lStructSize=sizeof o; o.hwndOwner=w->h; o.lpstrFilter=f.p; o.lpstrFile=fn; o.nMaxFile=1024; o.lpstrDefExt=L"ini"; o.Flags=OFN_HIDEREADONLY|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST); BOOL r=save?GetSaveFileNameW(&o):GetOpenFileNameW(&o); wb_free(&f); if(r){ mem_free(w->flash); w->flash=wdup(fn); } return r; }
static BOOL ini_get(const WCHAR *k,WBuf *b){ for(int i=0;i<I_COUNT;i++) if(is(k,INI[i].name)){ if(INI[i].type==2) wb_str(b,isv[i]); else if(INI[i].type==3) wb_fmt(b,L"0x%08x",iv[i]); else wb_fmt(b,L"%d",iv[i]); if(!b->p) wb_str(b,L""); return TRUE; } return FALSE; }
static int num(const WCHAR *v){ int s=1,n=0; if(*v=='-'){ s=-1; v++; } if(v[0]=='0'&&(v[1]=='x'||v[1]=='X')){ for(v+=2;;v++){ int c=*v>='0'&&*v<='9'?*v-'0':*v>='a'&&*v<='f'?*v-87:*v>='A'&&*v<='F'?*v-55:-1; if(c<0) break; n=n*16+c; } return n; } while(*v>='0'&&*v<='9') n=n*10+*v++-'0'; return s*n; }
static BOOL ini_put(const WCHAR *k,const WCHAR *v){ for(int i=0;i<I_COUNT;i++) if(is(k,INI[i].name)){ if(INI[i].type==2) iset(i,v); else iv[i]=num(v); return TRUE; } return FALSE; }
BOOL search_command(Win *w){ int n=GetWindowTextLengthW(w->edit); WCHAR *s=mem_alloc((n+1)*2); GetWindowTextW(w->edit,s,n+1); const WCHAR *px=*isv[I_search_command_prefix]?isv[I_search_command_prefix]:L"/"; int pl=wlen(px); BOOL ok=FALSE,vivo=TRUE;
  if(pre(s,L"about:")){ const WCHAR *a=s+6; ok=TRUE; if(!*a||is(a,"credits")) dlg_about(w->h); else if(is(a,"config")){ ini_save(ini_path); ShellExecuteW(w->h,0,ini_path,0,0,SW_SHOWNORMAL); } else if(is(a,"license")||is(a,"licence")) dlg_text(w->h,1570,1571); else if(is(a,"home")) win_home(w); else if(is(a,"preferences")||is(a,"options")) dlg_options(w->h); else ok=FALSE; }
  else if(pre(s,px)){ WCHAR *c=s+pl,*a=c; while(*a&&*a!=' ') a++; WCHAR *nm=wndup(c,(int)(a-c)); while(*a==' ') a++; ok=TRUE;
    if(is(nm,"verbose")) dbg_verbose=!dbg_verbose; else if(is(nm,"debug_log")||is(nm,"debuglog")) dbg_file(); else if(is(nm,"debug")||is(nm,"console")){ dbg_console(!dbg_has_console()); dbg_head(); }
    else if(is(nm,"rebuild")||is(nm,"reindex")) index_start(TRUE); else if(is(nm,"update")) index_start(FALSE);
    else if(is(nm,"quit")||is(nm,"exit")){ app_exit(); vivo=FALSE; } else if(is(nm,"restart")){ restart=TRUE; app_exit(); vivo=FALSE; }
    else if(is(nm,"close")){ PostMessageW(w->h,WM_CLOSE,0,0); vivo=FALSE; } else if(is(nm,"closeall")){ for(Win *q=wins;q;q=q->next) PostMessageW(q->h,WM_CLOSE,0,0); vivo=FALSE; }
    else if(is(nm,"help")){ WCHAR *f=wfmt(L"%s\\Everything.chm",exe_dir); static HWND (WINAPI *hh)(HWND,const WCHAR*,UINT,DWORD_PTR);
      if(GetFileAttributesW(f)==INVALID_FILE_ATTRIBUTES) ShellExecuteW(w->h,0,L"https://www.voidtools.com/forum/viewtopic.php?f=12&t=12666",0,0,SW_SHOWNORMAL);
      else { if(!hh){ HMODULE m=LoadLibraryW(L"hhctrl.ocx"); if(m) hh=(void*)GetProcAddress(m,"HtmlHelpW"); } if(hh) hh(0,f,0,0); } mem_free(f); }
    else if(is(nm,"command")){ int k=0; for(const WCHAR *p=a;*p>='0'&&*p<='9';p++) k=k*10+*p-'0'; if(k) win_cmd(w,k); }
    else if(is(nm,"monitor_pause")){ if(!iv[I_monitor_pause]){ mon_pause(TRUE); win_flash(w,wdup(L"monitors paused.")); } } else if(is(nm,"monitor_resume")){ if(iv[I_monitor_pause]){ mon_pause(FALSE); win_flash(w,wdup(L"monitors resumed.")); } }
    else if(is(nm,"config_save")){ if(askini(w,a,TRUE)) win_flash(w,ini_save(w->flash)?wdup(L"Config saved"):wfmt(L"Error %u: Failed to save config",GetLastError())); }
    else if(is(nm,"config_load")){ if(askini(w,a,FALSE)){ WCHAR *f=wdup(w->flash); if(ini_load(f)){ refresh_all(); win_flash(w,wdup(L"Config loaded")); } else win_flash(w,wfmt(L"Error %u: Failed to load config %s",GetLastError(),f)); mem_free(f); } }
    else { WCHAR *k=c,*v; while(*k&&*k!=' '&&*k!='=') k++; BOOL eq=*k=='='; WCHAR *nn=wndup(c,(int)(k-c)); v=k; if(eq) v++; else while(*v==' ') v++; if(eq||*v) ini_put(nn,v); WBuf b={0}; ok=ini_get(nn,&b); if(ok) win_flash(w,wfmt(L"%s=%s",nn,b.p)); wb_free(&b); mem_free(nn); } mem_free(nm); }
  if(ok&&vivo&&!quitting){ hist_add(&shist,&nshist,s); SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,0,-1); RedrawWindow(w->h,0,0,RDW_INVALIDATE|RDW_ALLCHILDREN); } mem_free(s); return ok; }
