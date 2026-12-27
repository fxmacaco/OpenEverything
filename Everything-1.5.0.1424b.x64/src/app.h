#ifndef APP_H
#define APP_H
#include "db.h"
#define NONET
#include "tab.h"
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
/* idioma */
extern int lang_id; void lang_init(void); BOOL lang_set(int id); const WCHAR *T(int i); const WCHAR *Traw(int i); BOOL falta(int i); int lang_count(void); int lang_get(int i,const WCHAR **name);
/* configuracoes */
typedef struct { int vis,pos,wide; } ColCfg; typedef struct { WCHAR *path; int monitor,buf,full,type,day,at,interval,itype; u64 next; int nosub,fast; } FolderCfg; typedef struct { WCHAR *path; int monitor; } FListCfg;
typedef struct { WCHAR *guid,*path,*root,*only; int include,recent,monitor,offline; } VolCfg; /* volumes NTFS (0) e ReFS (1) */
typedef struct { u16 cmd; u8 mod,vk; } Key;
typedef struct { WCHAR *name,*search,*macro; int mcase,mword,mpath,mdia,regex,key; WCHAR *columns,*sort; int mpre,msuf,npunc,nspace,desc,view; } Filter;
typedef struct { WCHAR *name,*search,*filter,*sort,*flist,*host,*macro; int mcase,mword,mpath,mdia,regex,desc,index,link,key,view; WCHAR *columns,*icon,*folder; int mpre,msuf,npunc,nspace,type; } Bookmark;
typedef struct { WCHAR *txt; u32 count; u64 date; } Hist;
extern int iv[]; extern WCHAR *isv[];
/* colunas: 0..S_N-1 sao as basicas; na 1.5 vem depois todas as propriedades (S_N+indice) */
#define NCOL (S_N+413)
extern ColCfg cols[NCOL]; int col_ord(int *o); extern const short *col_t; extern int col_tn; extern int col_row; extern struct Query *col_q; int col_key(int c); const WCHAR *col_en(int c); extern FolderCfg *folders; extern int nfolders; extern FListCfg *flists; extern int nflists; extern VolCfg *volc[2]; extern int nvolc[2]; int vol_enum(int refs,VolCfg **out); void vol_autoinc(void); extern WCHAR **exfold; extern int nexfold; extern Key *keys; extern int nkeys; extern Filter *filters; extern int nfilters; extern Bookmark *marks; extern int nmarks; void runs_apply(void); extern Hist *shist,*rhist; extern int nshist,nrhist; extern int run_as_admin,allow_http,allow_etp; extern int scol[13]; extern struct FontCfg { WCHAR *font; int size; } fontcfg[4]; extern struct StyleCfg { int fg,bg,bold; } styles[26]; extern int excolor[4];
extern WCHAR *data_dir,*exe_dir,*ini_path,*db_path,*instance; extern int appdata; extern const char *COLN[S_N];
extern BOOL dbg_on,dbg_verbose; void dbg(u32 cor,const WCHAR *f,...); void dbg_file(void); void dbg_console(BOOL on); BOOL dbg_has_console(void); void dbg_service(void); void dbg_head(void); const WCHAR *dbg_sec(LONGLONG t0); LONGLONG dbg_now(void);
#define DY 0xffffff00
void ini_defaults(void); BOOL ini_load(const WCHAR *fn); BOOL ini_save(const WCHAR *fn); BOOL ini_curto(const WCHAR *fn); extern BOOL ini_bk; void g15set(const char *k,int v); void iset(int i,const WCHAR *v); WCHAR *datafile(const WCHAR *name);
const WCHAR *filter_name(int i); void filters_load(void); void filters_save(void); void filters_default(void); void marks_load(void); void marks_save(void); void hist_load(void); void hist_save(void); void hist_add(Hist **h,int *n,const WCHAR *t); int hist_find(Hist *h,int n,const WCHAR *t);
WCHAR **csv_row(const WCHAR **p,int *n); void csv_free(WCHAR **r,int n); void csv_put(WBuf *b,const WCHAR *s);
/* indice */
extern Db db; extern volatile LONG indexing; extern WCHAR *idx_status; void index_swap(Db *n); u32 runs_set(const WCHAR *f,u32 n,BOOL inc); void index_events(void *batch); enum { WM_IDX_DONE=WM_APP+1,WM_IDX_EV,WM_TRAY,WM_NET,WM_IDX_STATUS,WM_IDX_FOLD }; void index_start(BOOL rebuild); void index_stop(void); void folder_rescan(const WCHAR *path); void folder_done(void *r); void folder_tick(void); extern WCHAR *fscan_cur; void opt_folders(void); void mon_reload(void); COLORREF style_fg(const struct StyleCfg *s,int i); COLORREF style_bg(const struct StyleCfg *s,int i); BOOL style_bold(const struct StyleCfg *s,int i); BOOL db_save(void); BOOL db_load(void); int efu_load(Db *d,const WCHAR *fn,Item *root); void list_aviso(void); BOOL efu_create(const WCHAR *out,const WCHAR *path,const DbExcl *x,int modo,const WCHAR *sop); int ntfs_load(Db *d,HANDLE vol,const WCHAR *root,volatile LONG *cancel); BOOL is_admin(void);
typedef struct Results { Item **v; int n; u64 total; } Results;
/* busca que le arquivos (content:, fotos, musicas...): feita em fatias, com a janela livre. b: resposta de cada item; m: respostas da busca anterior, reaproveitadas quando so o indice mudou */
typedef struct { Item *x; u64 dm,size; int v; } BgM; typedef struct { u8 *b; int nt,i; u32 ver,h; Db *d; BgM *m; int nm; } BgJ;
extern BgJ *bg_j; extern int bg_ms; extern BOOL bg_so; void bg_larga(BgJ *j,BOOL tudo); BOOL search_ask(const WCHAR *s,const QOpt *o,const Filter *f,int sort,BOOL asc,Db *d,Results *r,Query **keep); void search_run(const WCHAR *s,const QOpt *o,const Filter *f,int sort,BOOL asc,Db *d,Results *r,Query **keep); void qopt_defaults(QOpt *o);
/* texto */
void fmt_size(u64 v,int mode,WBuf *b); void fmt_date(u64 v,WBuf *b); void fmt_attr(u32 a,WBuf *b); void item_col(Item *i,int c,WBuf *b); const WCHAR *col_name(int c);
int export_file(const WCHAR *fn,int type,Results *r); /* 0 csv 1 efu 2 txt */ void efu_header(WBuf *b); void efu_row(WBuf *b,const WCHAR *full,BOOL folder,u64 sz,u64 dm,u64 dc,u32 at);
/* janela */
typedef struct Etp Etp; typedef struct { WCHAR *host,*user; int port,link; } ConHist; extern ConHist *chist; extern int nchist; typedef struct { WCHAR *a,*b; } Rewr; extern Rewr *rew; extern int nrew; /* historico de conexoes e trocas de caminho do cliente ETP */
typedef struct { WCHAR *s; QOpt o; int filter; /* 1.5: nav15.h */ WCHAR *own; int sel,nsel,sort,asc,view,foc; DWORD c0,c1; WCHAR *pa; int np,rz,psub; } Snap;
typedef struct Win { struct Win *next; int rtm,hcol; BgJ bj; DWORD bjt; HWND h,bar,edit,filt,list,stat,prev; WCHAR *search; QOpt o; int filter,sort,asc,view,ontop; Results r; Query *q; WCHAR *flist; Db *fdb; int focus,nohist; HIMAGELIST il; HMENU menu; Snap *back; int nback,iback; HFONT font,bold; Etp *net; int pgask; int edh,etp; WCHAR *flash; int hot,rowh,fh; LPARAM sp; int dhot,full,fzoom,aw[NCOL]; short *tc,*tb; int ntc,ntb,tv,bv,bz; RECT frc; HMENU mbar;
  int bsort,basc;
   ColCfg *cl; u8 fvis,svis; /* colunas e barras desta janela */ u32 mvm; u8 mvo[16],mnu,fmnu,hdr,malt; int mgr,mgl,mgc; int dpu,dqu,nqk; short qk[8]; /* mudancas pedidas pela busca (header:, preview:...), menu, cabecalho e linhas; modo de duplicatas da coluna e da busca */
  int ndp,dpk,dpm,ndph; u64 *dph; /* duplicatas por coluna: ligado, propriedade e modo da etapa pendente, e os caminhos que ficaram na lista */
int fs1,fsa,navl,tocado,fz,fesq,fcol,bmi; HWND uf[8]; u8 pid[24]; int dpv; WCHAR *jt; int jn,ja,jr,jb;
  struct OmitEntry *temp_list; int omit_init,omit_on,temp_on;
  int nv,mx,ff,svd,scl; u32 rq; struct NvS *nvs; HWND mbw,xb,sav; WCHAR *srt; int stmp,tsort,tasc; HMENU mm; int mhot,mopen,mnext,mkey,xhot,vhot,vdn,htrk; struct Pn *pn; struct Ab *ab; void *stack; int nstack,stacksel;
} Win; void win_home(Win *w); void win_flash(Win *w,WCHAR *m); void mon_pause(BOOL p); extern BOOL restart;
extern HINSTANCE inst; extern int dpi; extern Win *wins; extern BOOL quitting; Win *win_new(const WCHAR *search,const WCHAR *flist); void win_search(Win *w,BOOL now); void win_status(Win *w); void win_title(Win *w); void win_apply(Win *w); void win_apply_ini(Win *w); void app_exit(void); void refresh_all(void); void win_cmd(Win *w,int id); BOOL session_restore_cmd(Win *w); BOOL session_restore_file(Win *w,const WCHAR *path); BOOL session_restore_from(Win *w,const WCHAR *path); BOOL session_can_restore(void); void session_startup(Win *w); BOOL session_restore_closed_window(Win *w,int i); BOOL session_restore_closed_tab(Win *w,int i); void session_reopen_all_tabs(Win *w); void session_reopen_all_windows(Win *w); void session_rotate_backup(void); int session_closed_tabs(Win *w); int session_closed_windows(void); int S(int v); extern HWND appwnd; void tray_update(void); HFONT ui_font(void); void item_open(Item *i,HWND h); void copy_text(HWND h,const WCHAR *s); void win_layout(Win *w); void win_set_search(Win *w,const WCHAR *s);
/* FUN_1401c12f0: todo menu solto traz a janela para a frente antes e deixa um WM_NULL depois */
static inline BOOL pop15(HMENU m,UINT f,int x,int y,int z,HWND h,const RECT *r){ SetForegroundWindow(h); BOOL k=(TrackPopupMenu)(m,f,x,y,z,h,r); PostMessageW(h,WM_NULL,0,0); return k; }
#define TrackPopupMenu(m,f,x,y,z,h,r) pop15(m,f,x,y,z,h,r)
extern BOOL ini_arg; /* the settings file came from -config */ void dlg_options(HWND own); void dlg_about(HWND own); void dlg_text(HWND own,int title,int body); void dlg_organize(HWND own,BOOL marks); int dlg_filter_edit(HWND own,Filter *f); int dlg_mark_edit(HWND own,Bookmark *b); void dlg_advanced(Win *w); void dlg_rename(Win *w,int mode,WCHAR **files,int n); WCHAR *pick_folder(HWND own,int title); void dlg_editor(const WCHAR *fn); BOOL dlg_input(HWND own,const WCHAR *title,const WCHAR *label,WCHAR **v); BOOL dlg_connect(HWND own); void dlg_history(HWND own,BOOL run);
extern WCHAR *sw_fnm; void sw15_def(const WCHAR *v); int sw15_lido(const WCHAR *a,const WCHAR *v); void sw15_ini(void); void sw15_janela(Win *w); void ini_def15(void); const WCHAR *x15s(const char *k); int x15(const char *k); void x15set(const char *k,int v); const WCHAR *k15def(const char *k); WCHAR *k15get(const char *k); int k15int(const char *k); void k15set(const char *k,const WCHAR *v); BOOL k15has(const char *k); void k15seti(const char *k,int v); int k15list(const char *k,WCHAR ***o); void k15setl(const char *k,WCHAR **v,int n,BOOL q); void styles15(BOOL dark); void keys15(void); void theme15(void); WCHAR *dlg_property(HWND own,int filtro); int dlg_orgcols(HWND own,int *v,int n); int px_id(int c); int px_cid(int id); int q_dup1(Item **v,int k,int key,BOOL asc,int m); extern int q_ord,q_oasc; int dlg_select(HWND own,int cmd); int dlg_advsort(HWND own,int *v); int dlg_goto(HWND own,int *v); void dlg_undo(HWND own,BOOL diario); void stat15(int k,LONGLONG t0,u64 v); void dlg_info15(HWND own,int cmd); void dlg_wizard15(HWND own); void reinicia15(void); void help_win(HWND own,int id,const WCHAR *s,int w,int h); void ini_text(WCHAR *t); void mudancas15(WBuf *b); extern u32 jcont[8]; u32 jorn_bytes(void); void oper15(int act,const WCHAR *a,const WCHAR *b); BOOL undo15(int i,BOOL refaz);  typedef struct { int act; u64 date; WCHAR *a,*b; } Oper15; typedef struct { u32 id; int act; u64 date,size; WCHAR *a,*b; u64 dc,dm,pd,nd; /* dates of the item, of its folder and of the new folder */ u32 attr; } Jorn15; u64 jor_criado(void); u64 jor_prim(void); u64 jor_prox(void); extern void (*jor_aviso)(void),(*idx_pronto)(void),(*jor_pipe)(void); void pipe_update(void); void omit_results(struct Results *r); void q_sortn(struct Item **v,int n,const short *k,const u8 *a,int nk); BOOL px_index(int p); extern BOOL px_raw; BOOL px_fast(int p); BOOL col_right(int c); BOOL col_desc(int c); extern Oper15 *ops15; extern int nops15,uops15; extern Jorn15 *jor15; extern int njor15; WCHAR *fmt_expand_str(const WCHAR *f,Win *w,Item *item,int mode); void filter_new(Win *w,Filter *f); WCHAR *cols15(void); extern const u8 G_FECHAR[],G_LUPA[],G_FUNDO[],G_DETALHES[],G_MINIATURAS[],G_VOLTAR[],G_AVANCAR[];
int WINAPI msg15(HWND own,const WCHAR *t,const WCHAR *tit,UINT f);
#undef MessageBoxW
#define MessageBoxW msg15
/* rede */
#ifndef NONET
void http_restart(void); void etp_restart(void); void net_stop(void); int http_reply(const char *req,WBuf *dummy,u8 **out,int *n);
#endif
int shell_mode(int argc,WCHAR **argv);
BOOL assoc_get(int what); int assoc_state(int what); int assoc_asked(int what); BOOL assoc_set(int what,BOOL on); void assoc_queue(WBuf *q,int k,BOOL on); BOOL assoc_elevate(WBuf *q,HWND h); void assoc_del(int k,int all,BOOL mk); BOOL assoc_add(int k,int all); void assoc_mark(const WCHAR *n,int v); BOOL assoc_admin(int k); enum { AS_FOLDER,AS_STARTMENU,AS_DESKTOP,AS_QUICK,AS_URL,AS_EFU,AS_STARTUP,AS_SERVICE };
#include "plug15.h"
#endif
