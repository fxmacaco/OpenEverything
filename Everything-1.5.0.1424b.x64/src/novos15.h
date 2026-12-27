/* 1.5: no-new-results:, new-results-only: e requery:. Medido no original (novos_lado.py) e lido em 0x1400b06b0 (item que muda) e 0x1400b6b40 (relogio).
   So valem para as mudancas da pasta com a pesquisa aberta; uma pesquisa feita de novo mostra tudo.
   nv -1: item que nao estava na lista nao entra. nv 1: a cada mudanca, o que estava sai e o que nao estava entra. */
#include <shlwapi.h>
extern void (*nv_aviso)(Item *x,const WCHAR *mod);
typedef struct NvS { Item **k; u8 *on; int cap,n; } NvS;
static int nv_abertas; /* janelas com a opcao: sem nenhuma, o vigia nao gasta nada */
static int nv_lugar(NvS *s,const Item *x){ int h=(int)(((ULONG_PTR)x>>4)*2654435761u)&(s->cap-1); while(s->k[h]&&s->k[h]!=x) h=(h+1)&(s->cap-1); return h; }
static void nv_poe(NvS *s,Item *x,BOOL on){ if(s->n*2>=s->cap){ NvS a=*s; s->cap=a.cap?a.cap*2:1024; s->k=mem_zalloc(s->cap*sizeof *s->k); s->on=mem_zalloc(s->cap); s->n=0; for(int i=0;i<a.cap;i++) if(a.k[i]){ int h=nv_lugar(s,a.k[i]); s->k[h]=a.k[i]; s->on[h]=a.on[i]; s->n++; } mem_free(a.k); mem_free(a.on); } int h=nv_lugar(s,x); if(!s->k[h]){ s->k[h]=x; s->n++; } s->on[h]=(u8)on; }
static void nv_solta(Win *w){ if(!w->nvs) return; mem_free(w->nvs->k); mem_free(w->nvs->on); mem_free(w->nvs); w->nvs=0; }
static NvS *nv_faz(Win *w){ if(!w->nvs){ w->nvs=mem_zalloc(sizeof *w->nvs); nv_poe(w->nvs,(Item*)w,FALSE); for(int i=0;i<w->r.n;i++) nv_poe(w->nvs,w->r.v[i],TRUE); } return w->nvs; }
/* um item mudou, foi criado ou trocou de nome */
static WCHAR **nv_f; static u32 *nv_h; static int nv_n;
static void nv_conta(Item *x){ for(Win *w=wins;w;w=w->next) if(w->nv>0&&!w->fdb&&!w->net){ NvS *s=nv_faz(w); int h=nv_lugar(s,x); if(s->k[h]&&s->on[h]) s->on[h]=0; else if(!w->q||q_match(w->q,x,&db)) nv_poe(s,x,TRUE); } }
/* a alteracao de um arquivo espera um segundo e as do mesmo arquivo contam uma vez, como no original */
static void nv_mudou(Item *x,const WCHAR *mod){ if(!nv_abertas||!x||x->dead) return; if(!mod){ nv_conta(x); return; } u32 h=5381; for(const WCHAR *p=mod;*p;p++) h=h*33+*p; for(int i=0;i<nv_n;i++) if(nv_h[i]==h&&!lstrcmpW(nv_f[i],mod)) return;
  if(!(nv_n&63)){ nv_f=mem_realloc(nv_f,(nv_n+64)*sizeof *nv_f); nv_h=mem_realloc(nv_h,(nv_n+64)*sizeof *nv_h); } nv_f[nv_n]=wdup(mod); nv_h[nv_n++]=h; if(nv_n==1) SetTimer(appwnd,0x5252,1000,0); }
static void nv_vence(void){ KillTimer(appwnd,0x5252); int n=nv_n; nv_n=0; for(int i=0;i<n;i++){ Item *x=nv_abertas?db_find(&db,nv_f[i]):0; if(x) nv_conta(x); mem_free(nv_f[i]); } mem_free(nv_f); mem_free(nv_h); nv_f=0; nv_h=0; if(nv_abertas) SetTimer(appwnd,7,1,0); }
/* le as opcoes na pesquisa: vale a ultima; em a:b: juntos, a primeira */
static void nv_le(Win *w){ w->mx=-1; w->ff=0; int nv=0; u32 rq=0; const WCHAR *s=w->search; BOOL q=FALSE,at=TRUE; if(s&&!w->o.regex) for(;*s;s++){ if(*s=='"') q=!q; if(!q&&at&&(*s|32)>='a'&&(*s|32)<='z'){ char n[32]; int m=0; const WCHAR *p=s; for(;*p&&*p!=':'&&*p<0x80&&(*p=='-'||((*p|32)>='a'&&(*p|32)<='z'));p++) if(*p!='-'&&m<31) n[m++]=(char)(*p|32); n[m]=0; if(*p==':'){ if(!lstrcmpA(n,"nonewresults")) nv=-1; else if(!lstrcmpA(n,"newresultsonly")) nv=1; else if(!lstrcmpA(n,"mixsort")||!lstrcmpA(n,"sortmix")) w->mx=1; else if(!lstrcmpA(n,"nomixsort")||!lstrcmpA(n,"nosortmix")) w->mx=0; else if(!lstrcmpA(n,"foldersfirst")||!lstrcmpA(n,"nofolderslast")) w->ff=3; else if(!lstrcmpA(n,"folderslast")||!lstrcmpA(n,"nofoldersfirst")) w->ff=4; else if(!lstrcmpA(n,"foldersfirstascending")) w->ff=0; else if(!lstrcmpA(n,"foldersfirstdescending")) w->ff=2; else if(!lstrcmpA(n,"requery")) for(p++,rq=0;*p>='0'&&*p<='9';p++) rq=rq<200000000?rq*10+*p-'0':rq; } } at=*s==' '||*s=='|'||*s=='<'||*s=='>'||*s=='!'||*s=='\t'||*s=='('; }
  nv_abertas+=(nv!=0)-(w->nv!=0); nv_aviso=nv_mudou; w->nv=nv; if(rq&&rq<1000) rq=1000; if(rq!=w->rq){ w->rq=rq; if(rq) SetTimer(w->h,0x5251,rq,0); else KillTimer(w->h,0x5251); } }
/* pastas e arquivos nesta janela: as opcoes da pesquisa valem mais que sort_mix */
static void ff_ap(Win *w){ db_mix=(w->mx<0?x15("sort_mix")!=0:w->mx)?1:w->ff; }
/* espaco a mais no fim nao e outra pesquisa: a lista fica como esta */
static BOOL nv_mesma(Win *w,const WCHAR *t){ if(!w->nv||w->rq||!w->search||StrStrIW(t,L"count:")) return FALSE; int a=wlen(t),b=wlen(w->search); while(a&&t[a-1]==' ') a--; while(b&&w->search[b-1]==' ') b--; return a==b&&CompareStringOrdinal(t,a,w->search,b,FALSE)==CSTR_EQUAL; }
/* depois da busca que segue uma mudanca: fica so o que a opcao deixa */
static void nv_filtra(Win *w){ if(w->nvs){ int m=0; for(int i=0;i<w->r.n;i++){ Item *x=w->r.v[i]; int h=nv_lugar(w->nvs,x); if(w->nvs->k[h]&&w->nvs->on[h]) w->r.v[m++]=x; else if(!x->folder) w->r.total-=x->size; } w->r.n=m; } nv_solta(w); }
