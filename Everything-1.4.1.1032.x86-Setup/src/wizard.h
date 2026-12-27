#ifndef WIZARD_H
#define WIZARD_H
#include "rt.h"
/* dados do assistente. dir = pasta, opt = opcoes do administrador, opt2 = opcoes do usuario, st = estado das telas de opcoes */
typedef struct { WCHAR *dir,*opt,*opt2; BOOL run,uninst; BOOL (*go)(WCHAR *dir,WCHAR *opt,BOOL un); u32 kb; int st[16],lang; } Wiz;
BOOL wizard(Wiz *w);
/* 1.5 (install.c) */
void w15_cmds(Wiz *w,WCHAR **e1,WCHAR **a1,WCHAR **e2,WCHAR **a2); int w15_mark(const WCHAR *n,int def); BOOL w15_marks(const WCHAR *n,WCHAR **v); BOOL runsh(const WCHAR *exe,const WCHAR *args,int show,BOOL wait,DWORD *rc);
/* 1.4 (assist14.c, no instalador) */
BOOL a14_load(void); BOOL a14_ask(void); void a14_lang(int id); int a14_id(void); const u8 *a14_lic(u32 *n); WCHAR *a14_opts(int *st,WCHAR **o2); void a14_step(int kind,const WCHAR *t,int pc); void a14_err(int usuario);
#endif
