/* Plug-ins of 1.5 (plug15.c) */
#ifndef PLUG15_H
#define PLUG15_H
typedef struct PSet { struct PSet *next; char *k,*v; } PSet;
typedef void *(*PlugProc)(int msg,void *data);
typedef struct { WCHAR *name; HMODULE mod; PlugProc proc; PSet *set; int on,sig,allow; } Plug; /* sig: signed by voidtools; allow: in the administrator's list */
typedef struct PlugPage { struct PlugPage *next; Plug *p; void *u; WCHAR *name; int dup; } PlugPage;
extern Plug *plugs; extern int nplugs;
void plug_load(void); void plug_start(void); void plug_save(void); void plug_unload(Plug *p); void plug_list(WBuf *b); /* name, version and file of the loaded ones */
void *plug_call(Plug *p,int m,void *d); WCHAR *plug_text(Plug *p,int m); int plug_enabled(const WCHAR *n); void plug_pages(Plug *p,PlugPage **l);
BOOL plug_there(const WCHAR *n); BOOL plug_del(const WCHAR *n); BOOL plug_add(const WCHAR *n,const WCHAR *exe,int id); void plug_allow(const WCHAR *names,BOOL add); /* names separated by ; */
WCHAR *fmt_expand_str(const WCHAR *f,Win *w,Item *item,int mode); u32 db_versao(void); int g15get(const char *k);
#endif
