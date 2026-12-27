#ifndef DLG_H
#define DLG_H
#include "app.h"
void tip_larg(HWND t);
typedef struct Dlg { HWND h; int done; int (*cmd)(struct Dlg*,int id,int code); void *u; HWND page; NMHDR *nm; int (*ntf)(struct Dlg*,NMHDR*); int (*draw)(struct Dlg*,DRAWITEMSTRUCT*); int minw,minh; HWND foc; INT_PTR (*msg)(struct Dlg*,UINT,WPARAM,LPARAM); int sel; void (*fim)(struct Dlg*); } Dlg; void dl_tips(HWND h,const short *v); void bmark_new(Win *w,Bookmark *b); extern const WCHAR *const SORTN[];
INT_PTR CALLBACK dproc(HWND h,UINT m,WPARAM a,LPARAM b); HWND dl_open(Dlg *d,HWND own,const WCHAR *title,int cw,int ch); int dl_run(Dlg *d,HWND own);
HWND dl_ctl(HWND p,const WCHAR *cls,const WCHAR *t,DWORD st,int id,int x,int y,int w,int h);
int dl_tw(HWND p,const WCHAR *t); HWND dl_lbl(HWND p,int id,int t,int x,int y,int w); HWND dl_chk(HWND p,int id,int v,int t,int x,int y,int w); HWND dl_btn(HWND p,int id,int t,int x,int y,int w,int def); HWND dl_edit(HWND p,int id,const WCHAR *v,DWORD st,int x,int y,int w); HWND dl_combo(HWND p,int id,int x,int y,int w,int sel,...); /* ids de texto, terminado em 0 */
int dl_get(HWND p,int id); int dl_sel(HWND p,int id); WCHAR *dl_text(HWND p,int id); int dl_int(HWND p,int id); HWND dl_hot(HWND p,int id,int key,int x,int y,int w); int dl_hotv(HWND p,int id); void dl_hotset(HWND h,int k); WCHAR *key_name(int key);
/* criadores com os estilos do original (FUN_004b06f0, 004b07e0, 004b0920, 004b1800, 004b1b80, 004b1be0, 004b1740, 004b17a0) */
typedef struct { WCHAR *n,*o,*f; int c,d,r,e; } RPre; int rp_le(const char *k,RPre **v); void rp_grava(const char *k,const RPre *v,int n); BOOL rp_edita(HWND own,RPre *r,BOOL ed); void rp_organiza(HWND own,const char *k); extern const WCHAR *dl_cls; HWND dl_raw(HWND p,DWORD ex,const WCHAR *c,const WCHAR *t,DWORD st,int id,int x,int y,int w,int h); int dl_mx(HWND p,int base,...); int dl_scr(void); void dl_en(HWND p,int id,BOOL e);
HWND dl_st(HWND p,int id,const WCHAR *t,int x,int y,int w); HWND dl_grp(HWND p,int id,const WCHAR *t,int x,int y,int w,int h); HWND dl_rad(HWND p,int id,int t,int x,int y,int w,BOOL grp); HWND dl_cb(HWND p,int id,int x,int y,int w,int sel,...); HWND dl_ed(HWND p,int id,const WCHAR *v,DWORD st,int x,int y,int w); HWND dl_num(HWND p,int id,int v,DWORD st,int x,int y,int w); HWND dl_lb(HWND p,int id,DWORD st,int x,int y,int w,int h); void dl_addw(HWND p,int id,const WCHAR *t);
#endif
