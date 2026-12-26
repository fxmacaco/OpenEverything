/* Formatacao de colunas, execucao da busca e exportacao. */
#include "app.h"
static WCHAR dfm[80],tfm[80]; static BOOL seconds_cut;
/* colunas visiveis na ordem da posicao */
int col_row; const short *col_t; int col_tn; int col_ord(int *o){ int n=0; if(col_t){ for(;n<col_tn;n++) o[n]=col_t[n]; return n; } for(int c=0;c<NCOL;c++) if(cols[c].vis||c==S_NAME){ int i=n++; for(;i>0&&cols[o[i-1]].pos>cols[c].pos;i--) o[i]=o[i-1]; o[i]=c; } return n; }
#if EV_VER==15
extern const WCHAR *const SORTN[]; int col_key(int c){ return c<S_N?c:px_key(c-S_N); }
const WCHAR *col_en(int c){ static WCHAR t[64]; if(c<S_N) return SORTN[c]; int m=0; for(const char *e=px_en(c-S_N);*e&&m<63;) t[m++]=(u8)*e++; t[m]=0; return t; }
#else
extern const WCHAR *const SORTN[]; int col_key(int c){ return c; } const WCHAR *col_en(int c){ return SORTN[c]; }
#endif
const WCHAR *col_name(int c){
#if EV_VER==15
  if(c>=S_N) return T(px_txt(c-S_N));
#endif
  static const int N[S_N]={101,102,103,348,349,159,160,162,1126,1164,1165,161,1228}; /* ordem do enum S_* */ return T(N[c]); }
void fmt_size(u64 v,int m,WBuf *b){ if(m==1){ wb_commas(b,v); return; } if(m==2||m==3||m==4){ int sh=m==2?10:m==3?20:30; u64 r=(v>>sh)+((v&((1ull<<sh)-1))?1:0); wb_commas(b,r); wb_chr(b,' '); wb_str(b,T(m==2?114:m==3?437:438)); return; }
  WCHAR dp[8]=L"."; GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_SDECIMAL,dp,8); static const int U[]={114,437,438,1260,1261}; if(v<1000){ wb_u64(b,v); wb_chr(b,' '); wb_str(b,T(1171)); return; } int k=0; u64 q=v; int sh=10; while(k<4&&(v>>sh)>=1000) sh+=10,k++; (void)q; u64 h=sh>=40?((v>>(sh-10))*100)>>10:(v*100)>>sh; const WCHAR *un=T(U[k]); if(h<10) wb_fmt(b,L"0%s0%u %s",dp,(u32)h,un); else if(h<100) wb_fmt(b,L"0%s%u %s",dp,(u32)h,un); else if(h<1000) wb_fmt(b,L"%u%s%02d %s",(u32)(h/100),dp,(int)(h%100),un); else if(h<10000) wb_fmt(b,L"%u%s%u %s",(u32)(h/100),dp,(u32)(h/10%10),un); else { wb_commas(b,h/100); wb_chr(b,' '); wb_str(b,un); } }
#if EV_VER==15
/* data curta e hora sem segundos de um SYSTEMTIME ja local ou UTC (formulas) */
void fmt_dh(const SYSTEMTIME *t,WBuf *b){ WCHAR d[80],h[80]; const WCHAR *df=*isv[I_date_format]?isv[I_date_format]:0,*tf=*isv[I_time_format]?isv[I_time_format]:0; if(!GetDateFormatW(LOCALE_USER_DEFAULT,df?0:DATE_SHORTDATE,t,df,d,80)||!GetTimeFormatW(LOCALE_USER_DEFAULT,tf?0:TIME_NOSECONDS,t,tf,h,80)) return; wb_str(b,iv[I_date_time_order]?h:d); wb_chr(b,' '); wb_str(b,iv[I_date_time_order]?d:h); }
#endif
void fmt_date(u64 v,WBuf *b){ if(!v||v==~0ull) return; FILETIME f={(DWORD)v,(DWORD)(v>>32)}; SYSTEMTIME u,l; if(!FileTimeToSystemTime(&f,&u)||!SystemTimeToTzSpecificLocalTime(0,&u,&l)) return; WCHAR d[80],t[80]; const WCHAR *df=*isv[I_date_format]?isv[I_date_format]:0,*tf=*isv[I_time_format]?isv[I_time_format]:0; if(!GetDateFormatW(LOCALE_USER_DEFAULT,df?0:DATE_SHORTDATE,&l,df,d,80)) *d=0; if(!GetTimeFormatW(LOCALE_USER_DEFAULT,tf?0:TIME_NOSECONDS,&l,tf,t,80)) *t=0; if(iv[I_date_time_order]){ wb_str(b,t); wb_chr(b,' '); wb_str(b,d); } else { wb_str(b,d); wb_chr(b,' '); wb_str(b,t); } (void)dfm; (void)tfm; (void)seconds_cut; }
void fmt_attr(u32 a,WBuf *b){ static const struct { u32 m; WCHAR c; } M[]={{1,'R'},{2,'H'},{4,'S'},{0x10,'D'},{0x20,'A'},{0x2000,'I'},{0x80,'N'},{0x100,'T'},{0x200,'P'},{0x400,'L'},{0x800,'C'},{0x1000,'O'},{0x4000,'E'},{0x8000,'V'}}; for(int i=0;i<14;i++) if(a&M[i].m) wb_chr(b,M[i].c); }
#if EV_VER==15
#include "pxfmt15.h"
#endif
void item_col(Item *i,int c,WBuf *b){
#if EV_VER==15
  if(c>=S_N){ px_col(i,c-S_N,b); if(!b->p) wb_str(b,L""); return; }
#endif
  switch(c){ case S_NAME: wb_add(b,i->name,i->len); break; case S_PATH: item_path(i,b); break; case S_SIZE: if(!i->folder||i->hs||iv[I_index_folder_size]) fmt_size(i->size,iv[I_size_format],b); break; case S_EXT: wb_str(b,item_ext(i)); break; case S_TYPE: { WCHAR t[80]; type_name(i,t,80); wb_str(b,t); break; } case S_DM: fmt_date(i->dm,b); break; case S_DC: fmt_date(i->dc,b); break; case S_DA: fmt_date(i->da,b); break; case S_ATTR: fmt_attr(i->attr,b); break; case S_FLIST: if(i->flist) wb_str(b,i->flist); break; case S_RUNS: if(i->runs) wb_commas(b,i->runs); break; case S_RC: fmt_date(i->rc,b); break; case S_DR: fmt_date(i->dr,b); break; } if(!b->p) wb_str(b,L""); }
void qopt_defaults(QOpt *o){ o->lit_ops=iv[I_allow_literal_operators]; o->round_br=iv[I_allow_round_bracket_parenthesis]; o->path_sep=iv[I_match_path_when_search_contains_path_separator]; o->wild_whole=iv[I_match_whole_filename_when_using_wildcards]; o->and_first=iv[I_operator_precedence]; o->slash=iv[I_convert_forward_slash_to_backslash]; o->env=iv[I_expand_environment_variables]; }
typedef struct { Item **s,**o; const int *pos; /* lugar de cada item na ordem: percorre na ordem da memoria, que e bem mais rapida */ int nf,n,m[64]; const Leve *l; u64 t[64]; Query *q,*fq; Db *d; } Var;
static void varre(void *u,int k,int nk){ Var *v=u; int c=v->n/nk+1,a=k*c,b=a+c,m=0; if(b>v->n) b=v->n; Item **o=v->o+a; u64 t=0; if(v->pos&&v->l){ Item z={0}; Item **ff=v->d->folders.v,**fa=v->d->files.v-v->nf; o=v->o; for(;a<b;a++){ const Leve *l=&v->l[a]; if(l->fora) continue; z.name=l->name; z.len=l->len; z.size=l->size; z.folder=l->folder; z.hs=l->hs; SO15(z.root=l->raiz;) if((!v->fq||q_match(v->fq,&z,v->d))&&q_match(v->q,&z,v->d)){ o[v->pos[a]]=a<v->nf?ff[a]:fa[a]; m++; if(!l->folder) t+=l->size; } } v->m[k]=m; v->t[k]=t; return; } if(v->pos) o=v->o; for(;a<b;a++){ Item *x=v->pos?a<v->nf?v->d->folders.v[a]:v->d->files.v[a-v->nf]:v->s[a]; if((!v->fq||q_match(v->fq,x,v->d))&&q_match(v->q,x,v->d)){ if(v->pos) o[v->pos[a]]=x; else o[m]=x; m++; if(!x->folder) t+=x->size; } } v->m[k]=m; v->t[k]=t; }
/* percorre o indice ja ordenado, em varias linhas de execucao. FALSE: a pesquisa ou a ordem pede o caminho comum */
/* tira os buracos do rascunho e o zera: primeiro conta por bloco, depois copia cada bloco no lugar certo */
typedef struct { Item **s,**d; int n,m[16]; } Junta;
static void junta_c(void *u,int k,int nk){ Junta *j=u; int a=(int)((i64)j->n*k/nk),b=(int)((i64)j->n*(k+1)/nk),m=0; for(;a<b;a++) m+=j->s[a]!=0; j->m[k]=m; }
static void junta_f(void *u,int k,int nk){ Junta *j=u; int a=(int)((i64)j->n*k/nk),b=(int)((i64)j->n*(k+1)/nk); Item **d=j->d+j->m[k]; for(;a<b;a++){ Item *x=j->s[a]; if(x){ *d++=x; j->s[a]=0; } } }
static BOOL varredura(Query *q,Query *fq,int sort,BOOL asc,Db *d,Vec *r,u64 *tot){ static volatile LONG uso; if(!q_puro(q)||!q_puro(fq)||InterlockedExchange(&uso,1)) return FALSE;
  for(int vez=0;vez<2;vez++){ int n,velha; const int *pos; Item **s=db_ordem(d,sort,asc,&n,&velha,&pos); if(!s) break; Var *v=mem_zalloc(sizeof *v); v->s=s; v->n=n; v->q=q; v->fq=fq; v->d=d; v->pos=pos; v->l=pos&&q_leve(q)&&q_leve(fq)?db_leves(d):0; v->nf=d->folders.n; /* rascunho reaproveitado, sempre deixado zerado */ static Item **rs; static int rn; if(pos&&(rn<n||rn>n*4+4096)){ mem_free(rs); rs=mem_zalloc(n*sizeof(Item*)); rn=n; } v->o=pos?rs:mem_alloc(n*sizeof(Item*)); int nk=n<2048?1:64; par_run(varre,v,nk);
    int m=0,c=n/nk+1; u64 t=0; if(pos){ for(int k=0;k<nk;k++) t+=v->t[k],m+=v->m[k]; Junta j={v->o,mem_alloc((m?m:1)*sizeof(Item*)),n,{0}}; par_run(junta_c,&j,n<16384?1:16); int z=0; for(int k=0;k<16;k++){ int q=j.m[k]; j.m[k]=z; z+=q; } par_run(junta_f,&j,n<16384?1:16); v->o=j.d; } else for(int k=0;k<nk;k++){ if(m!=k*c&&v->m[k]) MoveMemory(v->o+m,v->o+k*c,v->m[k]*sizeof(Item*)); m+=v->m[k]; t+=v->t[k]; } Item **o=v->o; mem_free(v);
    /* nome, pasta, tamanho e datas trocam db_ver quando mudam: nada a conferir */ if(velha&&db_solta(sort)&&!db_em_ordem(o,m,sort,asc)){ mem_free(o); db_ordem_fora(); continue; }
    r->v=pos?o:mem_realloc(o,(m?m:1)*sizeof(Item*)); r->n=r->cap=m; *tot=t; InterlockedExchange(&uso,0); return TRUE; }
  InterlockedExchange(&uso,0); return FALSE; }
void search_run(const WCHAR *s,const QOpt *o0,const Filter *f,int sort,BOOL asc,Db *d,Results *r,Query **keep){
#if EV_VER==15
  px_db(d);
#endif
   q_idx=(iv[I_index_size]?1:0)|(iv[I_index_date_modified]?2:0)|(iv[I_index_date_created]?4:0)|(iv[I_index_date_accessed]?8:0)|(iv[I_index_attributes]?16:0); if(EV_VER!=15){ if(iv[I_index_folder_size]){ q_idx|=32; db_fsizes(&db); } BOOL z=iv[I_fast_size_sort]; q_dup14=(z&&iv[I_index_folder_size]?1:0)|(z&&iv[I_index_size]?2:0)|(iv[I_index_date_created]&&iv[I_fast_date_created_sort]?4:0)|(iv[I_index_date_modified]&&iv[I_fast_date_modified_sort]?8:0)|(iv[I_index_date_accessed]&&iv[I_fast_date_accessed_sort]?16:0)|(iv[I_index_attributes]&&iv[I_fast_attributes_sort]?32:0); } QOpt o=*o0; qopt_defaults(&o); QMacro *m=mem_alloc((nfilters+1)*sizeof *m); int nm=0; for(int i=0;i<nfilters;i++) if(*filters[i].macro){ m[nm].macro=filters[i].macro; m[nm++].search=filters[i].search; } Query *q=q_parse(s,&o,m,nm),*fq=0; if(f&&*f->search){ QOpt p=o; p.mcase=f->mcase; p.mword=f->mword; p.mpath=f->mpath; p.mdia=f->mdia; p.regex=f->regex; fq=q_parse(f->search,&p,m,nm); q_prepare(fq,d); } q_prepare(q,d);
#if EV_VER==15
  col_q=q;
#endif
  Vec v={0}; u64 tot=0; if(varredura(q,fq,sort,asc,d,&v,&tot)){ if(iv[I_hide_empty_search_results]&&!*s) v.n=0,tot=0; if(EV_VER==15&&v.n) q_dupes(q,(Item**)v.v,v.n); int mx=q_max(q); if(mx>=0&&v.n>mx){ v.n=mx; tot=0; for(int i=0;i<v.n;i++) if(!v.v[i]->folder) tot+=v.v[i]->size; } goto pronto; }
  for(int k=0;k<2;k++){ Vec *w=k?&d->files:&d->folders; for(int i=0;i<w->n;i++) if((!fq||q_match(fq,w->v[i],d))&&q_match(q,w->v[i],d)) vec_add(&v,w->v[i]); } if(iv[I_hide_empty_search_results]&&!*s) v.n=0; if(EV_VER==15&&v.n) v.n=q_dupes(q,(Item**)v.v,v.n); 
#if EV_VER==15
  if(v.n&&!(q_ord>=0&&q_ord==sort&&q_oasc==asc))
#else
  if(v.n)
#endif
    db_sort(v.v,v.n,sort,asc); int mx=q_max(q); if(mx>=0&&v.n>mx) v.n=mx; for(int i=0;i<v.n;i++) if(!v.v[i]->folder) tot+=v.v[i]->size;
pronto: mem_free(r->v); r->v=v.v; r->n=v.n; r->total=tot; q_free(fq); mem_free(m); if(keep){ q_free(*keep); *keep=q; } else q_free(q); }
int export_file(const WCHAR *fn,int type,Results *r){ WBuf b={0},f={0}; int ord[NCOL],n=col_ord(ord); if(type==1) efu_header(&b); else if(type==0){ for(int i=0;i<n;i++){ if(i) wb_chr(&b,','); wb_str(&b,col_name(ord[i])); } wb_str(&b,L"\r\n"); } for(int i=0;i<r->n;i++){ Item *x=r->v[i]; f.n=0; item_full(x,&f); if(type==1) efu_row(&b,f.p,x->folder,x->size,x->dm,x->dc,x->attr); else if(type==2){ wb_str(&b,f.p); wb_str(&b,L"\r\n"); } else { for(int k=0;k<n;k++){ if(k) wb_chr(&b,','); int c=ord[k]; f.n=0; if(c==S_SIZE){ if(!x->folder) wb_u64(&b,x->size); } else if(c==S_RUNS){ if(x->runs) wb_u64(&b,x->runs); } else { item_col(x,c,&f); if(c==S_NAME||c==S_PATH||c==S_FLIST||c==S_TYPE) csv_put(&b,f.p); else wb_str(&b,f.p); } } wb_str(&b,L"\r\n"); } } BOOL ok=file_write_utf8(fn,b.p?b.p:L"",b.n,FALSE); wb_free(&b); wb_free(&f); return ok; }
