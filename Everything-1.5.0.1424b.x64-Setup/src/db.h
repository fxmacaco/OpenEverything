#ifndef DB_H
#define DB_H
#include "rt.h"
typedef struct Item { struct Item *parent; WCHAR *name; u64 size,dm,dc,da,dr,rc,frn; WCHAR *flist; WCHAR *nhost; /* PX404: host do indice de rede (ETP) */ u32 attr,runs,nfold,nfile; int len,seq; u8 folder,root,dead,mark; u8 hs; /* pasta com tamanho conhecido */ u8 imp; /* 1.5: pasta que so aparece no caminho de uma lista de arquivos; fica fora dos resultados */ } Item;
/* o que as pesquisas mais comuns leem de cada item, lado a lado na memoria */
#define SO15(x) x
#define TEMTAM(i) ((i)->folder?(i)->hs==1:(i)->hs!=2) /* hs=2 em arquivo: linha de lista sem tamanho */
typedef struct { WCHAR *name; u64 size; int len; u8 folder,hs,fora; SO15(u8 raiz;) } Leve; void db_muda(void); BOOL db_solta(int s); /* db_muda: chamado de novo depois de gravar tamanho ou datas; assim a ordem guardada so precisa ser conferida por execucoes e mudanca recente */
 void item_nome(Item *x,const WCHAR *s,int n);
typedef struct { Item **v; int n,cap; } Vec;
typedef struct VolSt { struct VolSt *next; WCHAR *path; Item *root; u64 jid,usn; BOOL svc; } VolSt; /* volume lido pela MFT, com posicao no diario USN */
typedef struct { Vec folders,files; int nseq,semtam; /* 1.5: lista sem coluna de tamanho */ VolSt *vs; } Db;
enum { S_NAME=0,S_PATH,S_SIZE,S_EXT,S_TYPE,S_DM,S_DC,S_ATTR,S_FLIST,S_RUNS,S_RC,S_DA,S_DR,S_N,S_RND=0x40 /* 1.5: ordem aleatoria */ }; extern int db_mix; extern int q_fsz; int db_pastas(int asc); void db_soma(struct Item *p,long long d); extern int db_lv[4]; extern u32 db_seed; void db_fsizes(Db *d); void db_fsizes_lista(Db *d); extern int db_fdirty;
void vec_add(Vec *v,Item *i);
Item *db_add(Db *d,Item *parent,const WCHAR *name,int n,BOOL folder,u32 attr,u64 size,u64 dm,u64 dc,u64 da);
void db_clear(Db *d); void db_compact(Db *d); void db_kill(Db *d,Item *i);
int  item_path(const Item *i,WBuf *b);   /* pasta (coluna Path) */
int  item_full(const Item *i,WBuf *b);   /* caminho completo */
const WCHAR *item_ext(const Item *i);
Item *db_find(Db *d,const WCHAR *full);
typedef struct { WCHAR **ex_folders; int nexf; WCHAR *inc_files,*ex_files; BOOL ex_enabled,ex_hidden,ex_system; } DbExcl;
BOOL db_excluded(const DbExcl *x,const WCHAR *nm,const WCHAR *full,BOOL folder,u32 at);
extern int db_follow; int  db_scan(Db *d,const WCHAR *root,const DbExcl *x,volatile LONG *cancel); /* indice de pasta */
void db_sort(Item **v,int n,int sort,BOOL asc);
int  cmp_names(const WCHAR *a,const WCHAR *b); int cmp_nn(const WCHAR *a,int la,const WCHAR *b,int lb); int cpath(const Item *a,const Item *b,BOOL sep,BOOL by); int px_n(void); void px_db(Db *d); int px_get(Item *i,int p,u64 *v,WBuf *b); BOOL px_desc(int k); const char *px_ini(int p); int px_txt(int p); int px_ty(int p); int px_w(int p); const char *px_en(int p); int px_key(int p); int px_of(int k); void q_kprep(Item **v,int n,int k); int q_kcmp(const Item *a,const Item *b,int k); int cmp_by(const WCHAR *a,int la,const WCHAR *b,int lb);
void type_name(const Item *i,WCHAR *out,int cap);
extern u16 fold_case[65536],fold_mark[65536],fold_all[65536],fold_win[65536]; void fold_init(void);
/* consulta */
typedef struct { BOOL mcase,mword,mpath,mdia,regex; BOOL lit_ops,round_br,path_sep,wild_whole,and_first,slash,env,mpre,msuf,npunc,nspace; } QOpt;
typedef struct Query Query;
typedef struct { const WCHAR *macro,*search,*name; int fl; } QMacro; /* fl: 1 caixa, 2 palavra, 4 caminho, 8 acentos, 16 regex */
void q_fora(BOOL v); BOOL q_efora(void); BOOL q_lenta(const Query *q); const Leve *db_leves(Db *d); BOOL q_leve(const Query *q); Query *q_parse(const WCHAR *s,const QOpt *o,const QMacro *m,int nm); BOOL q_puro(const Query *q); Item **db_ordem(Db *d,int s,BOOL asc,int *n,int *g,const int **pos); void db_ordem_fora(void); BOOL db_em_ordem(Item **v,int n,int s,BOOL asc);
WCHAR *fl_share(const WCHAR *s,int n); void q_free(Query *q); BOOL q_match(Query *q,Item *i,Db *d); void q_prepare(Query *q,Db *d); int q_max(Query *q); int q_dupes(Query *q,Item **v,int n); WCHAR *q_resto15(const WCHAR *s,BOOL rx,BOOL cs); extern int q_ord,q_oasc,q_idx,q_sel,q_sdir,q_dup14; int q_sort15(const WCHAR *s,int *asc,BOOL *tmp,int *lv); int col_named(const WCHAR *s,int n); typedef struct { WBuf col,add,rem; BOOL hc; int view,px; u32 on,off; } Vista; extern int q_dmd,q_dkn; extern short q_dky[8]; void q_gtext(Item *i,int k,WBuf *b); void q_vista15(const WCHAR *s,Vista *v);
int q_highlight(Query *q,const WCHAR *txt,int n,BOOL is_path,u8 *mask); void q_marca(Query *q,Item *it,BOOL path,u8 *m,int L,int tot); /* 1.4 */
BOOL wild_lista(const WCHAR *l,const WCHAR *s); BOOL wild_match(const WCHAR *pat,int pn,const WCHAR *s,int n,BOOL cs,BOOL dia);
typedef struct Regex Regex; Regex *rx_new(const WCHAR *p,int n,BOOL cs); WCHAR *q_ren(const WCHAR *t,Item *i,int num,int cnt); int q_semsin(const WCHAR *s,int n,WCHAR *o); Item *item_solto(const WCHAR *f); Regex *rx_new15(const WCHAR *p,int n,BOOL cs); BOOL rx_em(Regex *r,const WCHAR *s,int n,int st,int *cap20); void rx_free(Regex *r);
BOOL rx_exec(Regex *r,const WCHAR *s,int n,BOOL notbol,int *cap20); BOOL rx_find(Regex *r,const WCHAR *s,int n,int start,int *b,int *e);
#endif
