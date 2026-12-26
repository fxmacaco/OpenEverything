/* Everything.ini, Filters.csv, Bookmarks.csv, Search History.csv e Run History.csv */
#include "app.h"
#include <shlwapi.h>
#include "app.h"
BOOL so_leitura; /* -read-only, para o titulo da janela */
WCHAR *data_dir,*exe_dir,*ini_path,*db_path,*instance; int iv[I_COUNT]; WCHAR *isv[I_COUNT]; ColCfg cols[NCOL]; FolderCfg *folders; int nfolders; ConHist *chist; int nchist; Rewr *rew; int nrew; FListCfg *flists; int nflists; VolCfg *volc[2]; int nvolc[2]; WCHAR **exfold; int nexfold; Key *keys; int nkeys; Filter *filters; int nfilters; Bookmark *marks; int nmarks; Hist *shist,*rhist; int nshist,nrhist; int run_as_admin,allow_http=1,allow_etp=1,appdata; struct FontCfg fontcfg[4]; struct StyleCfg styles[26]; int excolor[4]={-1,-1,-1,-1};
/* ordem das colunas no arquivo: nome no ini, coluna interna e largura inicial */
static const struct { const char *n; int c,w,v; } CD[13]={{"name",S_NAME,256,1},{"path",S_PATH,256,1},{"size",S_SIZE,96,1},{"extension",S_EXT,96,0},{"type",S_TYPE,96,0},{"last_write_time",S_DM,153,1},{"creation_time",S_DC,153,0},{"date_accessed",S_DA,153,0},{"attribute",S_ATTR,70,0},{"date_recently_changed",S_RC,153,0},{"run_count",S_RUNS,EV_VER==15?70:96,0},{"date_run",S_DR,153,0},{EV_VER==15?"file_list_name":"file_list_filename",S_FLIST,EV_VER==15?256:96,0}};
static const char *FN[4]={"result_list","search_edit","status_bar","header"}; static const char *SN[26]={"normal","highlighted","current_sort","current_sort_highlighted","selected","selected_highlighted","selected_inactive","selected_inactive_highlighted","drop_target","drop_target_highlighted","mouseover","mouseover_highlighted","mouseover_current_sort","mouseover_current_sort_highlighted","alternate_row","alternate_row_highlighted","current_sort_alternate_row","current_sort_alternate_row_highlighted","hot","hot_highlighted","selected_hot","selected_hot_highlighted","selected_inactive_hot","selected_inactive_hot_highlighted","thumbnail_mouseover","thumbnail_mouseover_highlighted"};
/* FUN_00499710: os oito filtros de fabrica aparecem traduzidos */
const WCHAR *filter_name(int i){ static const WCHAR *N[8]={L"EVERYTHING",L"AUDIO",L"COMPRESSED",L"DOCUMENT",L"EXECUTABLE",L"FOLDER",EV_VER==15?L"IMAGE":L"PICTURE",L"VIDEO"}; for(int k=0;k<8;k++) if(!lstrcmpW(filters[i].name,N[k])) return !k&&*isv[I_filter_everything_name]?isv[I_filter_everything_name]:EV_VER==15&&k==6?Traw(2005):T(993+k); return filters[i].name; }
static const char *XC[4]={"translucent_selection_rectangle_background_color","translucent_selection_rectangle_border_color","thumbnail_mouseover_border_color","preview_background_color"};
void iset(int i,const WCHAR *v){ WCHAR *o=isv[i]; isv[i]=wdup(v); mem_free(o); }
static BOOL lite_skip(const char *n){
#ifdef LITE
  static const char *P[]={"etp_server_","ftp_","http_",0}; for(int i=0;P[i];i++){ int k=0; while(P[i][k]&&n[k]==P[i][k]) k++; if(!P[i][k]) return TRUE; }
#endif
  (void)n; return FALSE; }
void ini_defaults(void){ for(int i=0;i<I_COUNT;i++){ iv[i]=INI[i].def; iset(i,L""); }
#ifdef LITE
  iv[I_index_recent_changes]=0;
#endif
  for(int i=0;i<13;i++){ cols[CD[i].c].vis=CD[i].v; cols[CD[i].c].wide=CD[i].w; cols[CD[i].c].pos=i; }
#if EV_VER==15
  for(int p=13;p<px_n();p++){ ColCfg *c=&cols[S_N+p]; c->vis=0; c->pos=p; c->wide=px_w(p); }
#endif
  mem_free(keys); keys=mem_alloc((NKEYS+1)*sizeof(Key)); nkeys=NKEYS; for(int i=0;i<NKEYS;i++){ keys[i].cmd=KEYS[i].cmd; keys[i].mod=KEYS[i].mod; keys[i].vk=KEYS[i].vk; } for(int i=0;i<4;i++){ fontcfg[i].font=wdup(L""); fontcfg[i].size=0; } for(int i=0;i<26;i++){ styles[i].fg=styles[i].bg=-1; styles[i].bold=-1; } }
static void a8(WBuf *b,const char *s){ while(*s) wb_chr(b,(WCHAR)(u8)*s++); }
static void kname(int k,WBuf *b){ char t[256]; int n=0; const char *P[3]={EN[CMDS[k].menu],0,EN[CMDS[k].text]}; int tx=CMDS[k].menu; if(tx==0x3ad||tx==0x8e||tx==0x21a||tx==0x3f6||tx==0x46b) P[1]=P[0],P[0]=EN[469]; else if(tx==0x22c) P[1]=P[0],P[0]=EN[552]; else if(tx==0x62d) P[1]=P[0],P[0]=EN[122]; for(int q=0;q<3;q++) if(P[q]){ for(const char *s=P[q];*s&&n<250;s++){ char c=*s; if(c>='A'&&c<='Z') c+=32; if((c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='_') t[n++]=c==' '?'_':c; } t[n++]='_'; } t[n]=0; a8(b,t); a8(b,"keys"); }
static void quoted(WBuf *b,const WCHAR *s){ if(EV_VER==15&&s&&*s){ const WCHAR *q=s; while(*q&&*q!=','&&*q!=';'&&*q!='"'&&*q>=32) q++; if(!*q){ wb_str(b,s); return; } } wb_chr(b,'"'); for(;s&&*s;s++){ if(*s=='"'||*s=='\\') wb_chr(b,'\\'); wb_chr(b,*s); } wb_chr(b,'"'); }
static void color(WBuf *b,int c){ if(c!=-1) wb_fmt(b,L"#%06x",c); }
#define LISTI(name,arr,n,expr) do{ a8(&b,name "="); for(int i=0;i<n;i++){ if(i) wb_chr(&b,','); wb_fmt(&b,L"%d",(int)(expr)); } a8(&b,"\r\n"); }while(0)
#define LISTS(name,n,expr) do{ a8(&b,name "="); for(int i=0;i<n;i++){ if(i) wb_chr(&b,','); quoted(&b,expr); } a8(&b,"\r\n"); }while(0)
#if EV_VER==15
static void m15(WBuf *b); BOOL ini_puro; /* gravacao so pela linha de comando, antes de abrir a janela */ void ini_text(WCHAR *t); extern const char INI15[];
/* padroes da 1.5 lidos da propria lista */
#include "tecl15.h"
/* le os atalhos da lista completa da 1.5 (varios por comando, separados por virgula) */
void keys15(void){ mem_free(keys); keys=mem_alloc(512*sizeof *keys); nkeys=0; for(int i=0;i<(int)(sizeof TECL15/sizeof *TECL15);i++){ const WCHAR *s=x15s(TECL15[i].n); while(s&&*s){ int v=0; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; if(v&&nkeys<512){ keys[nkeys].cmd=TECL15[i].c; keys[nkeys].mod=v>>8; keys[nkeys++].vk=v&255; } while(*s&&(*s<'0'||*s>'9')) s++; } } }
void ini_def15(void){ WBuf b={0}; a8(&b,INI15); ini_text(b.p); keys15(); }
#endif
/* grava em .tmp e renomeia; na 1.5 a primeira gravacao guarda o .ini anterior em .backup.ini (menos com -config) */
static BOOL grava(const WCHAR *fn,WBuf *b){ extern BOOL ini_bk; extern WCHAR *cfg_arg; if(EV_VER==15&&!cfg_arg&&ini_bk){ ini_bk=FALSE; int n=wlen(fn); if(n>4){ WCHAR *c=wndup(fn,n-4),*k=wfmt(L"%s.backup.ini",c); MoveFileExW(fn,k,MOVEFILE_REPLACE_EXISTING); mem_free(k); mem_free(c); } } WCHAR *tmp=wfmt(L"%s.tmp",fn); BOOL ok=file_write_utf8(tmp,b->p,b->n,FALSE)&&MoveFileExW(tmp,fn,MOVEFILE_REPLACE_EXISTING); mem_free(tmp); wb_free(b); return ok; }
#if EV_VER==15
static void g15put(WBuf *b,int ap);
#endif
BOOL ini_save(const WCHAR *fn){ WBuf b={0}; if(EV_VER==15){ for(int i=1;i<nfolders;i++){ FolderCfg q=folders[i]; int j=i; for(;j&&lstrcmpiW(folders[j-1].path,q.path)>0;j--) folders[j]=folders[j-1]; folders[j]=q; } for(int i=1;i<nexfold;i++){ WCHAR *q=exfold[i]; int j=i; for(;j&&lstrcmpiW(exfold[j-1],q)>0;j--) exfold[j]=exfold[j-1]; exfold[j]=q; } } a8(&b,"; Please make sure Everything is not running before modifying this file.\r\n[Everything]\r\n"); if(!appdata&&EV_VER==14){ wb_fmt(&b,L"run_as_admin=%d\r\n",run_as_admin);
#ifndef LITE
    wb_fmt(&b,L"allow_http_server=%d\r\nallow_etp_server=%d\r\n",allow_http,allow_etp);
#endif
  }
  for(int i=0;i<I_COUNT;i++){ if(lite_skip(INI[i].name)) continue; a8(&b,INI[i].name); if(INI[i].type==2){ wb_chr(&b,'='); for(const WCHAR *s=isv[i];*s&&*s!='\n';s++) wb_chr(&b,*s); a8(&b,"\r\n"); } else if(INI[i].type==3&&(EV_VER==14||lstrcmpA(INI[i].name,"cancel_delay"))) wb_fmt(&b,L"=0x%08x\r\n",iv[i]); else wb_fmt(&b,L"=%d\r\n",iv[i]); }
  for(int i=0;i<13;i++){ ColCfg *c=&cols[CD[i].c]; if(i){ a8(&b,CD[i].n); wb_fmt(&b,L"_column_visible=%d\r\n",c->vis); } a8(&b,CD[i].n); wb_fmt(&b,L"_column_pos=%d\r\n",c->pos); a8(&b,CD[i].n); wb_fmt(&b,L"_column_width=%d\r\n",c->wide); }
#if EV_VER==15
  for(int p=13;p<px_n();p++) if(*px_ini(p)){ ColCfg *c=&cols[S_N+p]; a8(&b,px_ini(p)); wb_fmt(&b,L"_column_visible=%d\r\n",c->vis); a8(&b,px_ini(p)); wb_fmt(&b,L"_column_pos=%d\r\n",c->pos); a8(&b,px_ini(p)); wb_fmt(&b,L"_column_width=%d\r\n",c->wide); }
#endif
  for(int i=0;i<4;i++){ a8(&b,XC[i]); wb_chr(&b,'='); color(&b,excolor[i]); a8(&b,"\r\n"); }
  { static const char *V[2]={"ntfs","refs"},*K[7]={"guids","paths","roots","includes","load_recent_changes","include_onlys","monitors"}; for(int v=0;v<2;v++) for(int i=0;i<7;i++){ a8(&b,V[v]); a8(&b,"_volume_"); a8(&b,K[i]); wb_chr(&b,'='); for(int k=0;k<nvolc[v];k++){ VolCfg *c=&volc[v][k]; if(k) wb_chr(&b,','); if(i==3||i==4||i==6) wb_fmt(&b,L"%d",i==3?c->include:i==4?c->recent:c->monitor); else { const WCHAR *t=i==0?c->guid:i==1?c->path:i==2?c->root:c->only; if(EV_VER==14||*t) quoted(&b,t); } } a8(&b,"\r\n"); }
#if EV_VER==15
    static const char *X[6]={"label","multithreaded","drive_type","user_added","serial_number","real"}; for(int v=0;v<2;v++) for(int i=0;i<6;i++){ a8(&b,V[v]); a8(&b,"_volume_"); a8(&b,X[i]); wb_chr(&b,'='); for(int k=0;k<nvolc[v];k++){ WCHAR *p=wfmt(L"%s\\",volc[v][k].path),lb[64]=L""; DWORD sn=0; if(k) wb_chr(&b,','); if(i==0||i==4) GetVolumeInformationW(p,lb,64,&sn,0,0,0,0); if(i==0){ if(*lb) quoted(&b,lb); } else if(i==4) wb_fmt(&b,L"0x%08x",sn); else wb_fmt(&b,L"%d",i==2?(int)GetDriveTypeW(p):i==5); mem_free(p); } a8(&b,"\r\n"); }
#endif
  }
  LISTS("filelists",nflists,flists[i].path); LISTI("filelist_monitor_changes",flists,nflists,flists[i].monitor); LISTS("folders",nfolders,folders[i].path); LISTI("folder_monitor_changes",folders,nfolders,folders[i].monitor); LISTI("folder_buffer_size_list",folders,nfolders,folders[i].buf); LISTI("folder_rescan_if_full_list",folders,nfolders,folders[i].full); LISTI("folder_update_types",folders,nfolders,folders[i].type); LISTI("folder_update_days",folders,nfolders,folders[i].day); LISTI("folder_update_ats",folders,nfolders,folders[i].at); LISTI("folder_update_intervals",folders,nfolders,folders[i].interval); LISTI("folder_update_interval_types",folders,nfolders,folders[i].itype); if(EV_VER==15){ LISTI("folder_subfolders",folders,nfolders,!folders[i].nosub); LISTI("folder_fast_update",folders,nfolders,folders[i].fast); } LISTS("exclude_folders",nexfold,exfold[i]);
  LISTS("connect_history_hosts",nchist,chist[i].host); LISTI("connect_history_ports",chist,nchist,chist[i].port); LISTS("connect_history_usernames",nchist,chist[i].user); LISTI("connect_history_link_types",chist,nchist,chist[i].link); LISTS("etp_client_rewrite_patterns",nrew,rew[i].a); LISTS("etp_client_rewrite_substitutions",nrew,rew[i].b);
  if(EV_VER==14) for(int k=0;k<NCMDS;k++){ kname(k,&b); wb_chr(&b,'='); int f=0; for(int i=0;i<nkeys;i++) if(keys[i].cmd==CMDS[k].cmd){ if(f++) wb_chr(&b,','); wb_fmt(&b,L"%d",keys[i].mod<<8|keys[i].vk); } a8(&b,"\r\n"); }
  if(EV_VER==14) for(int i=0;i<4;i++){ a8(&b,FN[i]); wb_fmt(&b,L"_font=%s\r\n",fontcfg[i].font); a8(&b,FN[i]); a8(&b,"_font_size="); if(fontcfg[i].size) wb_fmt(&b,L"%d",fontcfg[i].size); a8(&b,"\r\n"); }
  if(EV_VER!=15) for(int i=0;i<26;i++){ a8(&b,SN[i]); a8(&b,"_background_color="); color(&b,styles[i].bg); a8(&b,"\r\n"); a8(&b,SN[i]); a8(&b,"_foreground_color="); color(&b,styles[i].fg); a8(&b,"\r\n"); a8(&b,SN[i]); a8(&b,"_bold="); if(styles[i].bold>=0) wb_fmt(&b,L"%d",styles[i].bold); a8(&b,"\r\n"); }
#if EV_VER==15
  { WCHAR **v; int n=k15list("folder_multithreaded",&v),m=nfolders?nfolders:0; WBuf z={0}; wb_str(&z,L""); for(int i=0;i<m;i++){ if(i) wb_chr(&z,','); wb_str(&z,i<n?v[i]:L"0"); } k15set("folder_multithreaded",z.p); wb_free(&z); } m15(&b); if(!appdata){ static const WCHAR H[]=L"[Everything]\r\n"; WCHAR *p=b.p; while(*p&&wncmpi_ascii(p,H,14)) p++; if(*p){ p+=14; WBuf z={0}; wb_add(&z,b.p,(int)(p-b.p)); g15put(&z,0); wb_str(&z,p); wb_free(&b); b=z; } }
#endif
  if(!fn){ wb_free(&b); return TRUE; } return grava(fn,&b); }
#if EV_VER==15
/* chaves que so valem no .ini da pasta do programa */
static const char G15[]=
"app_data=0\n"
"run_as_admin=0\n"
"index_as_admin=0\n"
"exit_indexing_process_on_exit=1\n"
"stop_service_on_exit=0\n"
"allow_lvm=1\n"
"allow_ipc=1\n"
"allow_ipc_pipe=1\n"
"allow_window_message_filter_ipc=1\n"
"allow_window_message_filter_dragdrop=0\n"
"localization_strings=\n"
"allow_open=1\n"
"allow_context_menu=1\n"
"allow_delete=1\n"
"allow_rename=1\n"
"allow_cut=1\n"
"allow_copy=1\n"
"allow_paste=1\n"
"allow_drag_drop=1\n"
"allow_options=1\n"
"allow_plugins=1\n"
"allow_run_on_system_startup=1\n"
"allow_everything_service=1\n"
"allow_folder_context_menu=1\n"
"allow_start_menu_shortcuts=1\n"
"allow_desktop_shortcut=1\n"
"allow_quick_launch_shortcut=1\n"
"allow_url_protocol=1\n"
"allow_efu_association=1\n"
"allow_export=1\n"
"allow_check_for_updates=1\n"
"allow_clear_search_history=1\n"
"allow_clear_run_history=1\n"
"allow_force_rebuild=1\n"
"allow_rescan_now=1\n"
"allow_admin_options=1\n"
"allow_advanced_settings=1\n"
"allow_dark_mode=1\n"
"allow_connect_to_etp_server=1\n"
"allow_filelist_editor=1\n"
"allow_debug=1\n"
"allow_set_file_time=1\n"
"search_command_allow_all=0\n"
"service_name=\n"
;
static char *g15v[64];
static int g15n(const WCHAR *k){ int i=0; for(const char *p=G15;*p;i++){ const char *q=p; const WCHAR *w=k; while(*q!='='&&*w==(WCHAR)(u8)*q) q++,w++; if(*q=='='&&!*w) return i; while(*p++!='\n'); } return -1; }
static void g15put(WBuf *b,int ap){ int i=0; for(const char *p=G15;*p;i++){ for(;*p!='=';p++) wb_chr(b,*p); p++; wb_chr(b,'='); if(!i) wb_fmt(b,L"%d",ap); else if(i==1) wb_fmt(b,L"%d",run_as_admin); else if(g15v[i]){ for(char *q=g15v[i];*q;q++) wb_chr(b,(u8)*q); } else for(const char *q=p;*q!='\n';q++) wb_chr(b,*q); while(*p++!='\n'); wb_str(b,L"\r\n"); } }
void g15set(const char *k,int v){ WCHAR *w=utf8_to_w(k,lstrlenA(k)); int i=g15n(w); mem_free(w); if(i<0) return; mem_free(g15v[i]); g15v[i]=mem_zalloc(16); wsprintfA(g15v[i],"%d",v); }
#endif
BOOL ini_bk;
/* o .ini da pasta do programa quando os dados ficam em %APPDATA% */
BOOL ini_curto(const WCHAR *fn){ WBuf b={0}; a8(&b,"; Please make sure Everything is not running before modifying this file.\r\n");
#if EV_VER==15
  a8(&b,"; User settings stored in %APPDATA%\\Everything\r\n[Everything]\r\n"); g15put(&b,1);
#else
  wb_fmt(&b,L"[Everything]\r\n; settings stored in %%APPDATA%%\\Everything\\Everything.ini\r\napp_data=1\r\nrun_as_admin=%d\r\n",run_as_admin);
#ifndef LITE
  wb_fmt(&b,L"allow_http_server=%d\r\nallow_etp_server=%d\r\n",allow_http,allow_etp);
#endif
#endif
  return grava(fn,&b); }
static BOOL eqa(const WCHAR *k,const char *s){ while(*s&&*k==(WCHAR)*s) k++,s++; return !*s&&!*k; }
static int geti(const WCHAR *v){ int n=0,s=0; if(*v=='#'){ for(v++;;v++){ int d=*v>='0'&&*v<='9'?*v-'0':*v>='a'&&*v<='f'?*v-'a'+10:*v>='A'&&*v<='F'?*v-'A'+10:-1; if(d<0) return n; n=n*16+d; } } if(v[0]=='0'&&v[1]=='x'){ for(v+=2;;v++){ int d=*v>='0'&&*v<='9'?*v-'0':*v>='a'&&*v<='f'?*v-'a'+10:*v>='A'&&*v<='F'?*v-'A'+10:-1; if(d<0) return n; n=n*16+d; } } if(*v=='-') s=1,v++; while(*v>='0'&&*v<='9') n=n*10+*v++-'0'; return s?-n:n; }
/* listas "a","b" ou 1,2 */
static int plist(const WCHAR *v,WCHAR ***o){ int n=0; WCHAR **r=0; while(*v){ WBuf b={0}; wb_str(&b,L""); if(*v=='"'){ v++; while(*v&&*v!='"'){ if(*v=='\\'&&v[1]) v++; wb_chr(&b,*v++); } if(*v) v++; } while(*v&&*v!=',') wb_chr(&b,*v++); if(*v) v++; r=mem_realloc(r,(n+1)*sizeof *r); r[n++]=b.p; } *o=r; return n; }
static BOOL volkey(const WCHAR *k,const WCHAR *v){ static const char *K[2][7]={{"ntfs_volume_guids","ntfs_volume_paths","ntfs_volume_roots","ntfs_volume_includes","ntfs_volume_load_recent_changes","ntfs_volume_include_onlys","ntfs_volume_monitors"},{"refs_volume_guids","refs_volume_paths","refs_volume_roots","refs_volume_includes","refs_volume_load_recent_changes","refs_volume_include_onlys","refs_volume_monitors"}}; for(int q=0;q<2;q++) for(int i=0;i<7;i++) if(eqa(k,K[q][i])){ WCHAR **r; int n=plist(v,&r); for(int j=0;j<n;j++){ if(j>=nvolc[q]){ volc[q]=mem_realloc(volc[q],(j+1)*sizeof **volc); VolCfg z={wdup(L""),wdup(L""),wdup(L""),wdup(L""),1,0,1,0}; volc[q][j]=z; nvolc[q]=j+1; } VolCfg *c=&volc[q][j]; if(i==3) c->include=geti(r[j]); else if(i==4) c->recent=geti(r[j]); else if(i==6) c->monitor=geti(r[j]); else { WCHAR **t=i==0?&c->guid:i==1?&c->path:i==2?&c->root:&c->only; *t=wdup(r[j]); } } return TRUE; } return FALSE; }
#define FOLD(f) for(int i=0;i<n;i++){ if(i>=nfolders){ folders=mem_realloc(folders,(i+1)*sizeof *folders); ZeroMemory(&folders[i],sizeof *folders); folders[i].path=wdup(L""); folders[i].monitor=1; folders[i].buf=65536; folders[i].full=0; folders[i].type=2; folders[i].at=3; folders[i].interval=6; folders[i].itype=1; nfolders=i+1; } f; }
#if EV_VER==15
/* 1.5: o arquivo tem 3661 chaves; todas sao mantidas na ordem do original, com o ultimo valor lido */
extern const char INI15[]; static struct K15 { const char *k; int n; WCHAR *v,*d; } *k15; static int nk15; static int hx[8192];
static UINT h15(const char *a,const WCHAR *w,int n){ UINT h=5381; for(int i=0;i<n;i++) h=h*33^(a?(u8)a[i]:w[i]); return h&8191; }
static struct K15 *f15(const char *a,const WCHAR *w,int n){ for(UINT h=h15(a,w,n);hx[h];h=(h+1)&8191){ struct K15 *q=&k15[hx[h]-1]; if(q->n!=n) continue; int i=0; while(i<n&&(WCHAR)q->k[i]==(a?(WCHAR)a[i]:w[i])) i++; if(i==n) return q; } return 0; }
static void i15(void){ if(k15) return; k15=mem_zalloc(4096*sizeof *k15); for(const char *p=INI15;*p;){ const char *e=p,*q=p; while(*e&&*e!='\n') e++; while(q<e&&*q!='=') q++; if(q<e&&*p!=';'&&nk15<4096){ struct K15 *z=&k15[nk15++]; z->k=p; z->n=(int)(q-p); UINT h=h15(p,0,z->n); while(hx[h]) h=(h+1)&8191; hx[h]=nk15; WBuf b={0}; wb_str(&b,L""); for(q++;q<e;q++) wb_chr(&b,(WCHAR)(u8)*q); z->v=b.p; z->d=wdup(b.p); } p=*e?e+1:e; } }
static void s15(const WCHAR *k,const WCHAR *v){ struct K15 *q=f15(0,k,wlen(k)); if(q){ mem_free(q->v); q->v=wdup(v); } }
const WCHAR *x15s(const char *k){ i15(); struct K15 *q=f15(k,0,lstrlenA(k)); return q?q->v:L""; }
int x15(const char *k){ return geti(x15s(k)); }
void x15set(const char *k,int v){ i15(); struct K15 *q=f15(k,0,lstrlenA(k)); if(q){ mem_free(q->v); q->v=wfmt(L"%d",v); } }
/* chaves diferentes do padrao; posicao das janelas e colunas ficam de fora */
void mudancas15(WBuf *b){ i15(); for(int i=0;i<nk15;i++){ struct K15 *q=&k15[i]; WCHAR k[128]; int n=q->n<127?q->n:127; for(int j=0;j<n;j++) k[j]=(WCHAR)(u8)q->k[j]; k[n]=0; if(!lstrcmpW(q->v,q->d)||StrStrW(k,L"window_")||StrStrW(k,L"_column")||StrStrW(k,L"column_")||!StrCmpNW(k,L"folder",6)||!StrCmpNW(k,L"last_",5)||!StrCmpNW(k,L"options_",8)||!lstrcmpW(k,L"auto_include_fixed_refs_volumes")) continue; wb_fmt(b,L"%s=%s\r\n",k,q->v); } }
/* acesso por nome: usa a variavel da 1.4 quando ela existe com o mesmo nome */
static int k14(const char *k){ for(int i=0;i<I_COUNT;i++) if(!lstrcmpA(INI[i].name,k)) return i; return -1; }
const WCHAR *k15def(const char *k){ i15(); struct K15 *q=f15(k,0,lstrlenA(k)); return q?q->d:L""; }
WCHAR *k15get(const char *k){ int i=k14(k); if(i>=0) return INI[i].type==2?wdup(isv[i]):wfmt(L"%d",iv[i]); return wdup(x15s(k)); }
int k15int(const char *k){ int i=k14(k); return i>=0&&INI[i].type!=2?iv[i]:x15(k); }
void k15set(const char *k,const WCHAR *v){ int i=k14(k); if(i>=0){ if(INI[i].type==2) iset(i,v); else iv[i]=geti(v); } i15(); struct K15 *q=f15(k,0,lstrlenA(k)); if(q){ WCHAR *o=q->v; q->v=wdup(v); mem_free(o); } }
BOOL k15has(const char *k){ i15(); return f15(k,0,lstrlenA(k))!=0; }
void k15seti(const char *k,int v){ WCHAR *t=wfmt(L"%d",v); k15set(k,t); mem_free(t); }
int k15list(const char *k,WCHAR ***o){ return plist(x15s(k),o); }
void k15setl(const char *k,WCHAR **v,int n,BOOL q){ WBuf b={0}; wb_str(&b,L""); for(int i=0;i<n;i++){ if(i) wb_chr(&b,','); if(q) quoted(&b,v[i]); else wb_str(&b,v[i]); } i15(); struct K15 *z=f15(k,0,lstrlenA(k)); if(z){ mem_free(z->v); z->v=b.p; } }
/* cores da lista: conjunto claro ou escuro */
void styles15(BOOL dark){ for(int i=0;i<26;i++){ char n[96]; const WCHAR *v; wsprintfA(n,"%s%s_foreground_color",dark?"dark_":"",SN[i]); v=x15s(n); styles[i].fg=*v?geti(v):-1; wsprintfA(n,"%s%s_background_color",dark?"dark_":"",SN[i]); v=x15s(n); styles[i].bg=*v?geti(v):-1; wsprintfA(n,"%s%s_bold",dark?"dark_":"",SN[i]); v=x15s(n); styles[i].bold=*v?geti(v):-1; } }
/* junta o texto no formato da 1.4 (t) com a lista completa */
/* o que a janela muda ao abrir; numa gravacao so pela linha de comando fica como foi lido, ou com o valor de fabrica */
static const char *const PU[10][2]={{"column_name_width_on_maximized_state_change","0"},{"column_path_width_on_maximized_state_change","0"},{"left_sidebar_wide_on_maximized_state_change","0"},{"right_sidebar_wide_on_maximized_state_change","0"},{"bookmarks_sidebar_expanded",""},{"sort",""},{"sort_ascending","1"},{"last_fast_sort",""},{"last_fast_sort_ascending","1"},{"last_write_time_column_pos","5"}}; static WCHAR *puv[10];
void ini_linha(BOOL lido){ i15(); for(int i=0;i<10;i++) puv[i]=lido?wdup(x15s(PU[i][0])):utf8_to_w(PU[i][1],-1); ini_puro=TRUE; }
static void m15(WBuf *b){ i15(); for(WCHAR *p=b->p;p&&*p;){ WCHAR *e=p; while(*e&&*e!='\r'&&*e!='\n') e++; WCHAR *nx=e; while(*nx=='\r'||*nx=='\n') nx++; *e=0; WCHAR *v=p; while(*v&&*v!='=') v++; if(*v){ *v++=0; s15(p,v); } p=nx; } b->n=0; if(ini_puro) for(int i=0;i<10;i++){ WCHAR *k=utf8_to_w(PU[i][0],-1); s15(k,puv[i]); mem_free(k); }
  for(const char *p=INI15;*p;){ const char *e=p,*q=p; while(*e&&*e!='\n') e++; while(q<e&&*q!='=') q++; if(q<e&&*p!=';'){ struct K15 *z=f15(p,0,(int)(q-p)); for(const char *c=p;c<=q;c++) wb_chr(b,(WCHAR)(u8)*c); if(z) wb_str(b,z->v); } else for(const char *c=p;c<e;c++) wb_chr(b,(WCHAR)(u8)*c); wb_str(b,L"\r\n"); p=*e?e+1:e; } }
#endif
void ini_text(WCHAR *t);
BOOL ini_load(const WCHAR *fn){ WCHAR *t=file_read_text_utf8(fn); if(!t) return FALSE; ini_text(t);
#if EV_VER==15
  keys15();
#endif
  return TRUE; }
void ini_text(WCHAR *t){ BOOL keyed[256]={0}; for(WCHAR *p=t;*p;){ WCHAR *e=p; while(*e&&*e!='\n') e++; WCHAR *nx=*e?e+1:e; if(e>p&&e[-1]=='\r') e[-1]=0; *e=0; WCHAR *k=p; p=nx; if(*k==';'||*k=='[') continue; WCHAR *v=k; while(*v&&*v!='=') v++; if(!*v) continue; *v++=0; int done=0;
#if EV_VER==15
    { int gi=g15n(k); if(gi>=2){ mem_free(g15v[gi]); int l=wlen(v); g15v[gi]=mem_zalloc(l*4+1); WideCharToMultiByte(CP_UTF8,0,v,-1,g15v[gi],l*4+1,0,0); continue; } }
    i15(); s15(k,v);
#endif
    for(int i=0;i<I_COUNT&&!done;i++) if(eqa(k,INI[i].name)){ done=1; if(INI[i].type==2) iset(i,v); else if(*v) iv[i]=geti(v); } if(done) continue; if(eqa(k,"app_data")){ appdata=geti(v); continue; } if(eqa(k,"run_as_admin")){ run_as_admin=geti(v); continue; } if(eqa(k,"allow_http_server")){ allow_http=geti(v); continue; } if(eqa(k,"allow_etp_server")){ allow_etp=geti(v); continue; }
    for(int i=0;i<13&&!done;i++){ int L=lstrlenA(CD[i].n),j=0; while(j<L&&k[j]==(WCHAR)CD[i].n[j]) j++; if(j<L||k[L]!='_') continue; ColCfg *c=&cols[CD[i].c]; if(eqa(k+L,"_column_visible")) c->vis=geti(v),done=1; else if(eqa(k+L,"_column_pos")) c->pos=geti(v),done=1; else if(eqa(k+L,"_column_width")) c->wide=geti(v),done=1; }
#if EV_VER==15
    { int q=0; for(int j=0;k[j];j++) if(k[j]=='_'&&eqa(k+j,"_column_visible")) q=1; else if(k[j]=='_'&&eqa(k+j,"_column_pos")) q=2; else if(k[j]=='_'&&eqa(k+j,"_column_width")) q=3;
      if(q&&!done) for(int p=13;p<px_n()&&!done;p++){ const char *n=px_ini(p); int L=lstrlenA(n),j=0; while(j<L&&k[j]==(WCHAR)n[j]) j++; if(!L||j<L||!(q==1?eqa(k+L,"_column_visible"):q==2?eqa(k+L,"_column_pos"):eqa(k+L,"_column_width"))) continue; ColCfg *c=&cols[S_N+p]; *(q==1?&c->vis:q==2?&c->pos:&c->wide)=geti(v); done=1; } }
#endif
    if(done) continue;
    for(int i=0;i<4;i++) if(eqa(k,XC[i])) excolor[i]=*v?geti(v):-1; WCHAR **r=0; int n=0; if(volkey(k,v)){} else if(eqa(k,"connect_history_hosts")||eqa(k,"connect_history_ports")||eqa(k,"connect_history_usernames")||eqa(k,"connect_history_link_types")){ n=plist(v,&r); int f=k[16]=='h'?0:k[16]=='p'?1:k[16]=='u'?2:3; if(n>nchist){ chist=mem_realloc(chist,n*sizeof *chist); for(int i=nchist;i<n;i++){ chist[i].host=wdup(L""); chist[i].user=wdup(L""); chist[i].port=21; chist[i].link=1; } nchist=n; } for(int i=0;i<n;i++) if(f==0) chist[i].host=wdup(r[i]); else if(f==2) chist[i].user=wdup(r[i]); else if(*r[i]){ if(f==1) chist[i].port=geti(r[i]); else chist[i].link=geti(r[i]); } } else if(eqa(k,"etp_client_rewrite_patterns")||eqa(k,"etp_client_rewrite_substitutions")){ n=plist(v,&r); if(n>nrew){ rew=mem_realloc(rew,n*sizeof *rew); for(int i=nrew;i<n;i++){ rew[i].a=wdup(L""); rew[i].b=wdup(L""); } nrew=n; } for(int i=0;i<n;i++) if(k[19]=='p') rew[i].a=wdup(r[i]); else rew[i].b=wdup(r[i]); } else if(eqa(k,"folders")){ n=plist(v,&r); FOLD(mem_free(folders[i].path); folders[i].path=wdup(r[i])) } else if(eqa(k,"filelists")){ n=plist(v,&r); flists=mem_zalloc((n+1)*sizeof *flists); nflists=n; for(int i=0;i<n;i++){ flists[i].path=wdup(r[i]); flists[i].monitor=1; } } else if(eqa(k,"filelist_monitor_changes")){ n=plist(v,&r); for(int i=0;i<n&&i<nflists;i++) flists[i].monitor=geti(r[i]); } else if(eqa(k,"exclude_folders")){ n=plist(v,&r); exfold=mem_alloc((n+1)*sizeof *exfold); nexfold=n; for(int i=0;i<n;i++) exfold[i]=wdup(r[i]); }
    #define FK(nm,fl) else if(eqa(k,nm)){ n=plist(v,&r); FOLD(folders[i].fl=geti(r[i])) }
    FK("folder_monitor_changes",monitor) FK("folder_buffer_size_list",buf) FK("folder_rescan_if_full_list",full) FK("folder_update_types",type) FK("folder_update_days",day) FK("folder_update_ats",at) FK("folder_update_intervals",interval) FK("folder_update_interval_types",itype) FK("folder_fast_update",fast) else if(eqa(k,"folder_subfolders")){ n=plist(v,&r); FOLD(folders[i].nosub=!geti(r[i])) }
    for(int i=0;i<n;i++) mem_free(r[i]); mem_free(r); int L=wlen(k); if(L>5&&!lstrcmpW(k+L-5,L"_keys")) for(int c=0;c<NCMDS;c++){ WBuf z={0}; kname(c,&z); int eq=!lstrcmpW(z.p,k); wb_free(&z); if(!eq) continue; int o=0; if(!keyed[c]) for(int i=0;i<nkeys;i++) if(keys[i].cmd!=CMDS[c].cmd) keys[o++]=keys[i]; else; else o=nkeys; keyed[c]=TRUE; nkeys=o; while(*v){ int x=geti(v); keys=mem_realloc(keys,(nkeys+2)*sizeof(Key)); if(x){ keys[nkeys].cmd=CMDS[c].cmd; keys[nkeys].mod=(u8)(x>>8); keys[nkeys++].vk=(u8)x; } while(*v&&*v!=',') v++; if(*v) v++; } break; }
    for(int i=0;i<4;i++){ int q=lstrlenA(FN[i]),j=0; while(j<q&&k[j]==(WCHAR)FN[i][j]) j++; if(j<q) continue; if(eqa(k+q,"_font")){ mem_free(fontcfg[i].font); fontcfg[i].font=wdup(v); } else if(eqa(k+q,"_font_size")) fontcfg[i].size=geti(v); }
    for(int i=0;i<26;i++){ int q=lstrlenA(SN[i]),j=0; while(j<q&&k[j]==(WCHAR)SN[i][j]) j++; if(j<q) continue; int x=*v?geti(v):-1; if(eqa(k+q,"_background_color")) styles[i].bg=x; else if(eqa(k+q,"_foreground_color")) styles[i].fg=x; else if(eqa(k+q,"_bold")) styles[i].bold=x; } } mem_free(t); }
WCHAR *datafile(const WCHAR *nm){ return instance&&*instance?wfmt(L"%s\\%s-%s.csv",data_dir,nm,instance):wfmt(L"%s\\%s.csv",data_dir,nm); }
/* ---- CSV ---- */
WCHAR **csv_row(const WCHAR **pp,int *n){ const WCHAR *p=*pp; if(!*p) return 0; WCHAR **r=0; *n=0; for(;;){ WBuf b={0}; wb_str(&b,L""); if(*p=='"'){ p++; while(*p){ if(*p=='"'){ if(p[1]=='"') p++; else { p++; break; } } wb_chr(&b,*p++); } } while(*p&&*p!=','&&*p!='\r'&&*p!='\n') wb_chr(&b,*p++); r=mem_realloc(r,(*n+1)*sizeof *r); r[(*n)++]=b.p; if(*p==','){ p++; continue; } if(*p=='\r') p++; if(*p=='\n') p++; break; } *pp=p; return r; }
void csv_free(WCHAR **r,int n){ for(int i=0;i<n;i++) mem_free(r[i]); mem_free(r); }
void csv_put(WBuf *b,const WCHAR *s){ wb_chr(b,'"'); for(;s&&*s;s++){ if(*s=='"') wb_chr(b,'"'); wb_chr(b,*s); } wb_chr(b,'"'); }
static int colix(WCHAR **h,int n,const WCHAR *nm){ for(int i=0;i<n;i++) if(!wcmpi_ascii(h[i],nm)) return i; return -1; }
#define G(nm) (cx[nm]>=0&&cx[nm]<n?r[cx[nm]]:L"")
static const WCHAR *FH[]={L"Name",L"Case",L"Whole Word",L"Path",L"Diacritics",L"Regex",L"Search",L"Macro",L"Key"};
static void fadd(const WCHAR *n,const WCHAR *s,const WCHAR *m,int c,int w,int p,int d,int x,int k){ filters=mem_realloc(filters,(nfilters+1)*sizeof *filters); Filter *f=&filters[nfilters++]; f->name=wdup(n); f->search=wdup(s); f->macro=wdup(m); f->mcase=c; f->mword=w; f->mpath=p; f->mdia=d; f->regex=x; f->key=k; f->columns=wdup(L""); f->sort=wdup(L""); f->mpre=f->msuf=f->npunc=f->nspace=f->desc=0; f->view=-1; }
static int fhas(const WCHAR *n){ for(int i=0;i<nfilters;i++) if(!wcmpi_ascii(filters[i].name,n)) return 1; return 0; }
void filters_default(void){ static const WCHAR *D[][3]={
#if EV_VER==15
  {L"EVERYTHING",L"",L""},{L"AUDIO",L"ext:aac;ac3;adt;adts;aif;aifc;aiff;amr;ape;au;cda;dts;ec3;fla;flac;lpcm;m1a;m2a;m3u;m3u8;m4a;m4b;m4p;mid;midi;mka;mp2;mp3;mpa;mpc;oga;ogg;opus;ra;rmi;snd;wav;wax;weba;wma",L"audio"},{L"COMPRESSED",L"ext:7z;ace;arj;bz2;cab;gz;gzip;jar;r00;r01;r02;r03;r04;r05;r06;r07;r08;r09;r10;r11;r12;r13;r14;r15;r16;r17;r18;r19;r20;r21;r22;r23;r24;r25;r26;r27;r28;r29;rar;tar;tgz;z;zip",L"zip"},{L"DOCUMENT",L"ext:asm;c;cc;chm;cpp;cs;css;csv;cxx;doc;docm;docx;dot;dotm;dotx;efu;epub;h;hpp;htm;html;hxx;ini;java;js;json;lua;md;mht;mhtml;mobi;odp;ods;odt;ofd;pdf;php;pl;potm;potx;ppam;pps;ppsm;ppsx;ppt;pptm;pptx;ps1xml;pssc;pub;py;rtf;sldm;sldx;sql;tsv;txt;vb;vsd;wpd;wps;wri;xlam;xls;xlsb;xlsm;xlsx;xltm;xltx;xml;xsl",L"doc"},{L"EXECUTABLE",L"ext:bat;cmd;exe;msi;msp;msu;ps1;scr;vbs",L"exe"},{L"FOLDER",L"folder:",L"dir"},{L"IMAGE",L"ext:ani;apng;avif;avifs;bmp;bpg;cur;dds;gif;heic;heics;heif;heifs;hif;ico;jfi;jfif;jif;jpe;jpeg;jpg;jxl;jxr;pcx;png;psb;psd;svg;tga;tif;tiff;wdp;webp;wmf",L"image"},{L"VIDEO",L"ext:3g2;3gp;3gp2;3gpp;amv;asf;asx;avi;bdmv;bik;d2v;divx;drc;dsa;dsm;dss;dsv;evo;f4v;flc;fli;flic;flv;hdmov;ifo;ivf;m1v;m2p;m2t;m2ts;m2v;m4v;mkv;mod;mov;mp2v;mp4;mp4v;mpe;mpeg;mpg;mpls;mpv2;mpv4;mts;ogm;ogv;ogx;pss;pva;qt;ram;ratdvd;rm;rmm;rmvb;roq;rpm;smil;smk;swf;tod;tp;tpr;ts;tts;uvu;vob;vp6;webm;wm;wmp;wmv;wmx;wvx",L"video"}
#else
  {L"EVERYTHING",L"",L""},{L"AUDIO",L"ext:aac;ac3;aif;aifc;aiff;au;cda;dts;fla;flac;it;m1a;m2a;m3u;m4a;m4b;m4p;mid;midi;mka;mod;mp2;mp3;mpa;ogg;ra;rmi;snd;spc;umx;voc;wav;wma;xm",L"audio"},{L"COMPRESSED",L"ext:7z;ace;arj;bz2;cab;gz;gzip;jar;r00;r01;r02;r03;r04;r05;r06;r07;r08;r09;r10;r11;r12;r13;r14;r15;r16;r17;r18;r19;r20;r21;r22;r23;r24;r25;r26;r27;r28;r29;rar;tar;tgz;z;zip",L"zip"},{L"DOCUMENT",L"ext:c;chm;cpp;csv;cxx;doc;docm;docx;dot;dotm;dotx;h;hpp;htm;html;hxx;ini;java;lua;mht;mhtml;odt;pdf;potx;potm;ppam;ppsm;ppsx;pps;ppt;pptm;pptx;rtf;sldm;sldx;thmx;txt;vsd;wpd;wps;wri;xlam;xls;xlsb;xlsm;xlsx;xltm;xltx;xml",L"doc"},{L"EXECUTABLE",L"ext:bat;cmd;exe;msi;msp;scr",L"exe"},{L"FOLDER",L"folder:",L""},{L"PICTURE",L"ext:ani;bmp;gif;ico;jpe;jpeg;jpg;pcx;png;psd;tga;tif;tiff;webp;wmf",L"pic"},{L"VIDEO",L"ext:3g2;3gp;3gp2;3gpp;amr;amv;asf;avi;bdmv;bik;d2v;divx;drc;dsa;dsm;dss;dsv;evo;f4v;flc;fli;flic;flv;hdmov;ifo;ivf;m1v;m2p;m2t;m2ts;m2v;m4v;mkv;mp2v;mp4;mp4v;mpe;mpeg;mpg;mpls;mpv2;mpv4;mov;mts;ogm;ogv;pss;pva;qt;ram;ratdvd;rm;rmm;rmvb;roq;rpm;smil;smk;swf;tp;tpr;ts;vob;vp6;webm;wm;wmp;wmv",L"video"}
#endif
 }; if(fhas(D[0][0])) return; for(int i=0;i<8;i++) if(!fhas(D[i][0])) fadd(D[i][0],D[i][1],D[i][2],0,0,0,EV_VER==14&&i>0,0,0); }
/* a 1.5 guarda o arquivo anterior em .backup.csv quando o conteudo muda (csv_backup) */
static void csv_grava(const WCHAR *f,WBuf *b){
#if EV_VER==15
  if(x15("csv_backup")){ WCHAR *v=file_read_text_utf8(f); if(v&&lstrcmpW(v,b->p?b->p:L"")){ int k=wlen(f); WBuf q={0}; wb_add(&q,f,k>4?k-4:k); wb_str(&q,L".backup.csv"); MoveFileExW(f,q.p,MOVEFILE_REPLACE_EXISTING); wb_free(&q); } mem_free(v); }
#endif
    file_write_utf8(f,b->p,b->n,FALSE); }
#if EV_VER==14
void filters_load(void){ WCHAR *f=datafile(L"Filters"),*t=file_read_text_utf8(f); mem_free(f); nfilters=0; if(t){ const WCHAR *p=t; int n,hn=0; WCHAR **h=csv_row(&p,&hn),**r; int cx[9]; for(int i=0;i<9;i++) cx[i]=h?colix(h,hn,FH[i]):-1; if(h) csv_free(h,hn); while((r=csv_row(&p,&n))){ if(n>1) fadd(G(0),G(6),G(7),geti(G(1)),geti(G(2)),geti(G(3)),geti(G(4)),geti(G(5)),geti(G(8))); csv_free(r,n); } mem_free(t); } filters_default(); }
void filters_save(void){ WBuf b={0}; for(int i=0;i<9;i++){ if(i) wb_chr(&b,','); wb_str(&b,FH[i]); } wb_str(&b,L"\r\n"); for(int i=0;i<nfilters;i++){ Filter *f=&filters[i]; csv_put(&b,f->name); wb_fmt(&b,L",%d,%d,%d,%d,%d,",f->mcase,f->mword,f->mpath,f->mdia,f->regex); csv_put(&b,f->search); wb_chr(&b,','); if(*f->macro) csv_put(&b,f->macro); wb_chr(&b,','); if(f->key) wb_fmt(&b,L"%d",f->key); wb_str(&b,L"\r\n"); } WCHAR *fn=datafile(L"Filters"); csv_grava(fn,&b); mem_free(fn); wb_free(&b); }
#else
/* Filters.csv e Bookmarks.csv da 1.5: 17 e 25 colunas */
static const WCHAR *F5[17]={L"Name",L"Case",L"Whole Word",L"Path",L"Diacritics",L"Prefix",L"Suffix",L"Ignore Punctuation",L"Ignore Whitespace",L"Regex",L"Search",L"Columns",L"Sort",L"Descending",L"View",L"Macro",L"Key"},*B5[25]={L"Name",L"Type",L"Folder",L"Case",L"Whole Word",L"Path",L"Diacritic",L"Prefix",L"Suffix",L"Ignore Punctuation",L"Ignore Whitespace",L"Regex",L"Search",L"Filter",L"Columns",L"Sort",L"Descending",L"View",L"Index",L"File List",L"Host",L"Link Type",L"Macro",L"Key",L"Icon"};
static int opt5(const WCHAR *v){ return *v?geti(v):-1; }
void filters_load(void){ WCHAR *fn=datafile(L"Filters"),*t=file_read_text_utf8(fn); mem_free(fn); nfilters=0; if(t){ const WCHAR *p=t; int n,hn=0; WCHAR **h=csv_row(&p,&hn),**r; int cx[17]; for(int i=0;i<17;i++) cx[i]=h?colix(h,hn,F5[i]):-1; if(h) csv_free(h,hn); while((r=csv_row(&p,&n))){ if(n>1){ fadd(G(0),G(10),G(15),geti(G(1)),geti(G(2)),geti(G(3)),geti(G(4)),geti(G(9)),geti(G(16))); Filter *f=&filters[nfilters-1]; f->mpre=geti(G(5)); f->msuf=geti(G(6)); f->npunc=geti(G(7)); f->nspace=geti(G(8)); f->columns=wdup(G(11)); f->sort=wdup(G(12)); f->desc=geti(G(13)); f->view=opt5(G(14)); } csv_free(r,n); } mem_free(t); } filters_default(); }
static void linha5(WBuf *b,const WCHAR **h,int n){ for(int i=0;i<n;i++){ if(i) wb_chr(b,','); wb_str(b,h[i]); } wb_str(b,L"\r\n"); }
void filters_save(void){ WBuf b={0}; linha5(&b,F5,17); for(int i=0;i<nfilters;i++){ Filter *f=&filters[i]; csv_put(&b,f->name); wb_fmt(&b,L",%d,%d,%d,%d,%d,%d,%d,%d,%d,",f->mcase,f->mword,f->mpath,f->mdia,f->mpre,f->msuf,f->npunc,f->nspace,f->regex); csv_put(&b,f->search); wb_chr(&b,','); csv_put(&b,f->columns); wb_chr(&b,','); csv_put(&b,f->sort); wb_fmt(&b,f->view>=0?L",%d,%d,":L",%d,,",f->desc>0,f->view); if(*f->macro) csv_put(&b,f->macro); wb_chr(&b,','); if(f->key) wb_fmt(&b,L"%d",f->key); wb_str(&b,L"\r\n"); } WCHAR *fn=datafile(L"Filters"); csv_grava(fn,&b); mem_free(fn); wb_free(&b); }
#endif
/* Bookmarks.csv: 17 colunas; campo vazio = "nao lembrar" (-1 / NULL) */
static const WCHAR *BH[17]={L"Name",L"Case",L"Whole Word",L"Path",L"Diacritic",L"Regex",L"Sort",L"Descending",L"Filter",L"Search",L"Index",L"File List",L"Host",L"Link Type",L"Macro",L"Key",L"View"};
static int opt3(const WCHAR *v){ return *v?geti(v):-1; } static WCHAR *optd(const WCHAR *v){ return *v?wdup(v):0; }
static void o3(WBuf *b,int v){ wb_chr(b,','); if(v>=0) wb_fmt(b,L"%d",v); }
static void oq(WBuf *b,const WCHAR *v){ wb_chr(b,','); if(v) csv_put(b,v); }
#if EV_VER==14
void marks_load(void){ WCHAR *f=datafile(L"Bookmarks"),*t=file_read_text_utf8(f); mem_free(f); nmarks=0; if(!t) return; const WCHAR *p=t; int n,hn=0; WCHAR **h=csv_row(&p,&hn),**r; int cx[17]; for(int i=0;i<17;i++) cx[i]=h?colix(h,hn,BH[i]):-1; if(h) csv_free(h,hn); while((r=csv_row(&p,&n))){ if(n>1){ marks=mem_realloc(marks,(nmarks+1)*sizeof *marks); Bookmark *b=&marks[nmarks++]; b->name=wdup(G(0)); b->mcase=opt3(G(1)); b->mword=opt3(G(2)); b->mpath=opt3(G(3)); b->mdia=opt3(G(4)); b->regex=opt3(G(5)); b->sort=optd(G(6)); b->desc=opt3(G(7)); b->filter=optd(G(8)); b->search=optd(G(9)); b->index=opt3(G(10)); b->flist=wdup(G(11)); b->host=wdup(G(12)); b->link=geti(G(13)); b->macro=wdup(G(14)); b->key=geti(G(15)); b->view=opt3(G(16)); } csv_free(r,n); } mem_free(t); }
void marks_save(void){ WBuf b={0}; for(int i=0;i<17;i++){ if(i) wb_chr(&b,','); wb_str(&b,BH[i]); } wb_str(&b,L"\r\n"); for(int i=0;i<nmarks;i++){ Bookmark *m=&marks[i]; csv_put(&b,m->name); o3(&b,m->mcase); o3(&b,m->mword); o3(&b,m->mpath); o3(&b,m->mdia); o3(&b,m->regex); oq(&b,m->sort); o3(&b,m->sort?(m->desc>0):-1); oq(&b,m->filter); oq(&b,m->search); o3(&b,m->index); oq(&b,m->flist?m->flist:L""); oq(&b,m->host?m->host:L""); o3(&b,m->link); oq(&b,m->macro&&*m->macro?m->macro:0); o3(&b,m->key?m->key:-1); o3(&b,m->view); wb_str(&b,L"\r\n"); } WCHAR *fn=datafile(L"Bookmarks"); csv_grava(fn,&b); mem_free(fn); wb_free(&b); }
#else
void marks_load(void){ WCHAR *f=datafile(L"Bookmarks"),*t=file_read_text_utf8(f); mem_free(f); nmarks=0; if(!t) return; const WCHAR *p=t; int n,hn=0; WCHAR **h=csv_row(&p,&hn),**r; int cx[25]; for(int i=0;i<25;i++) cx[i]=h?colix(h,hn,B5[i]):-1; if(h) csv_free(h,hn); while((r=csv_row(&p,&n))){ if(n>1){ marks=mem_realloc(marks,(nmarks+1)*sizeof *marks); Bookmark *b=&marks[nmarks++]; ZeroMemory(b,sizeof *b); b->name=wdup(G(0)); b->type=geti(G(1)); b->folder=wdup(G(2)); b->mcase=opt3(G(3)); b->mword=opt3(G(4)); b->mpath=opt3(G(5)); b->mdia=opt3(G(6)); b->mpre=opt3(G(7)); b->msuf=opt3(G(8)); b->npunc=opt3(G(9)); b->nspace=opt3(G(10)); b->regex=opt3(G(11)); b->search=wdup(G(12)); b->filter=optd(G(13)); b->columns=wdup(G(14)); b->sort=wdup(G(15)); b->desc=geti(G(16)); b->view=opt3(G(17)); b->index=opt3(G(18)); b->flist=optd(G(19)); b->host=optd(G(20)); b->link=*G(21)?geti(G(21)):1; b->macro=wdup(G(22)); b->key=geti(G(23)); b->icon=wdup(G(24)); } csv_free(r,n); } mem_free(t); }
void marks_save(void){ WBuf b={0}; linha5(&b,B5,25); for(int i=0;i<nmarks;i++){ Bookmark *m=&marks[i]; csv_put(&b,m->name); o3(&b,m->type); oq(&b,m->folder?m->folder:L""); o3(&b,m->mcase); o3(&b,m->mword); o3(&b,m->mpath); o3(&b,m->mdia); o3(&b,m->mpre); o3(&b,m->msuf); o3(&b,m->npunc); o3(&b,m->nspace); o3(&b,m->regex); oq(&b,m->search); oq(&b,m->filter); oq(&b,m->columns?m->columns:L""); oq(&b,m->sort?m->sort:L""); o3(&b,m->desc>0); o3(&b,m->view); o3(&b,m->index); oq(&b,m->flist&&*m->flist?m->flist:0); oq(&b,m->host&&*m->host?m->host:0); o3(&b,m->link); oq(&b,m->macro&&*m->macro?m->macro:0); o3(&b,m->key?m->key:-1); oq(&b,m->icon?m->icon:L""); wb_str(&b,L"\r\n"); } WCHAR *fn=datafile(L"Bookmarks"); csv_grava(fn,&b); mem_free(fn); wb_free(&b); }
#endif
static u64 getu(const WCHAR *v){ u64 n=0; while(*v>='0'&&*v<='9') n=n*10+*v++-'0'; return n; }
static void hload(const WCHAR *nm,Hist **h,int *cnt){ WCHAR *f=datafile(nm),*t=file_read_text_utf8(f); mem_free(f); *cnt=0; if(!t) return; const WCHAR *p=t; int n; WCHAR **r=csv_row(&p,&n); if(r) csv_free(r,n); while((r=csv_row(&p,&n))){ if(n>=3){ *h=mem_realloc(*h,(*cnt+1)*sizeof **h); (*h)[*cnt].txt=wdup(r[0]); (*h)[*cnt].count=(u32)getu(r[1]); (*h)[(*cnt)++].date=getu(r[2]); } csv_free(r,n); } mem_free(t); }
static int hord(const Hist *a,const Hist *b){ if(EV_VER!=15&&a->count!=b->count) return a->count>b->count?-1:1; return a->date==b->date?0:a->date>b->date?-1:1; }
static void hsave(const WCHAR *nm,const WCHAR *hd,Hist *h,int n){ WBuf b={0}; Hist **o=mem_alloc((n+1)*sizeof *o); for(int i=0;i<n;i++){ int j=i; if(h==shist||EV_VER==15) for(;j>0&&hord(o[j-1],&h[i])>0;j--) o[j]=o[j-1]; o[j]=&h[i]; } /* pesquisas: a 1.4 grava da mais usada para a menos usada, a 1.5 da mais recente para a mais antiga */ wb_str(&b,hd); for(int i=0;i<n;i++){ csv_put(&b,o[i]->txt); wb_fmt(&b,L",%u,%I64u\r\n",o[i]->count,o[i]->date); } mem_free(o); WCHAR *f=datafile(nm);
  csv_grava(f,&b); mem_free(f); wb_free(&b); }
void hist_load(void){ hload(L"Search History",&shist,&nshist); hload(L"Run History",&rhist,&nrhist); }
static BOOL hfile(const WCHAR *n){ WCHAR *f=datafile(n); BOOL r=GetFileAttributesW(f)!=INVALID_FILE_ATTRIBUTES; mem_free(f); return r; }
void hist_save(void){ if(iv[I_search_history_enabled]&&(nshist||hfile(L"Search History"))) hsave(L"Search History",L"Search,Search Count,Last Search Date\r\n",shist,nshist); if(iv[I_run_history_enabled]&&(nrhist||hfile(L"Run History"))) hsave(L"Run History",L"Filename,Run Count,Last Run Date\r\n",rhist,nrhist); }
int hist_find(Hist *h,int n,const WCHAR *t){ for(int i=0;i<n;i++) if(!lstrcmpiW(h[i].txt,t)) return i; return -1; }
void hist_add(Hist **h,int *n,const WCHAR *t){ FILETIME f; GetSystemTimeAsFileTime(&f); u64 d=((u64)f.dwHighDateTime<<32)|f.dwLowDateTime; int i=hist_find(*h,*n,t); if(i<0){ *h=mem_realloc(*h,(*n+1)*sizeof **h); i=(*n)++; (*h)[i].txt=wdup(t); (*h)[i].count=0; } (*h)[i].count++; (*h)[i].date=d; if(EV_VER==15&&h==&shist&&i){ Hist q=(*h)[i]; MoveMemory(*h+1,*h,i*sizeof q); (*h)[0]=q; } }
