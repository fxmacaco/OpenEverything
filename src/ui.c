/* Janela principal: barra de busca, filtros, lista, cabecalho, barra de status, menus, bandeja, atalhos. */
#include "dlg.h"
#include <shlwapi.h>
#include "etpcli.h"
#if defined(LITE)&&!defined(TESTE_LISTA) /* mensagens do proprio programa a lista valem mesmo dentro de um envio externo */
static int own; static LRESULT lsend(HWND h,UINT m,WPARAM a,LPARAM b){ own++; LRESULT r=SendMessageW(h,m,a,b); own--; return r; }
#define SendMessageW lsend
#endif
static int fver=1; static void grid(Win *w,int *cols,int *cw,int *ch); void win_status(Win *w);
HINSTANCE inst; int dpi=96; Win *wins; BOOL quitting; HWND appwnd; static HFONT uif; static HIMAGELIST sil; static UINT taskmsg; static BOOL trayon; static WNDPROC oedit,olist;
#define ID_BAR 0x2716
#define ID_EDIT 0x2717
#define ID_STAT 0x271a
#define ID_LIST 0x2724
#define ID_FILT 0x2718
#define ID_HEAD 0x2719
int S(int v){ return v*dpi/96; }
#if EV_VER==15
static int zdpi=96; static int zoomp(void){ int z=x15("zoom"); return z<25?25:z>500?500:z; } static int zS(int v){ return v*zdpi/96; }
#define S(v) zS(v)
#endif
#if EV_VER==15
#include "tema15.h"
#include "menuescuro15.h"
static int fonth(HFONT f); static Win *of(HWND h); static BOOL dropped(Win *w);
static int selcount(Win *w); static int nextsel(Win *w,int i); static int focused(Win *w); static int abn(Win *w);
#include "formato15.h"
static int tabh(Win *w); static BOOL pan_vis(Win *w,int k); void iconmix(HIMAGELIST il,HDC d,int ix,int x,int y,COLORREF bg,COLORREF to,int amt,int al); void focusrc(HDC d,int x,int y,int cx,int cy,int ox,int oy,COLORREF c); static BOOL pan_on(Win *w); static void pan_filter(Win *w); static void pan_names(Win *w,WBuf *b); static void fil_names(Win *w,WBuf *b); static const Filter *fil_multi(Win *w); static void pan_layout(Win *w,int y,int *bot,int *left,int *right); static void fil_one(Win *w,int i); static void vista_ap(Win *w); static WCHAR *srt_de(Win *w); static void lb_fill(Win *w); static void pan_theme(Win *w); static void pan_show(Win *w,int k,BOOL on,BOOL foc); static void find_show(Win *w,BOOL on); static void find_go(Win *w,BOOL prev,BOOL step); static void bm_all(void); static void pan_db(void);
#include "barras15.h"
static int prev_layout(Win *w,int wd,int y,int b); static void rtl_lay(Win *w); static BOOL rtlon(Win *w); static void rtl_set(Win *w,BOOL on);
#define TB (dk()||GetDlgItem(w->h,0x277e)?1:0) /* folga extra da barra no tema escuro */
#else
#define TB 0
#define dk() 0
#define menuh(w) 0
#define barfont() ui_font()
#endif
/* FUN_004aeb40: a fonte padrao vem de um dialogo com a fonte do idioma (textos 787-791) */
static int tnum(int i){ int n=0; for(const WCHAR *p=T(i);*p>='0'&&*p<='9';p++) n=n*10+*p-'0'; return n; }
static INT_PTR CALLBACK fontproc(HWND h,UINT m,WPARAM a,LPARAM b){ (void)h;(void)b; LOGFONTW l; if(m==WM_SETFONT&&GetObjectW((HFONT)a,sizeof l,&l)) uif=CreateFontIndirectW(&l); return 0; }
HFONT ui_font(void){ if(!uif){ WORD *b=mem_zalloc(256); b[0]=1; b[1]=0xffff; *(DWORD*)(b+6)=0x800800c8; b[16]=(WORD)tnum(787); b[17]=(WORD)tnum(788); ((BYTE*)b)[36]=(BYTE)tnum(789); ((BYTE*)b)[37]=(BYTE)tnum(790); wcpyn((WCHAR*)b+19,T(791),64); HWND d=CreateDialogIndirectParamW(inst,(LPCDLGTEMPLATEW)b,0,fontproc,0); if(d) DestroyWindow(d); mem_free(b); if(!uif) uif=GetStockObject(DEFAULT_GUI_FONT); } return uif; }
WCHAR *key_name(int key); static HFONT fcfg(int k,BOOL bold){ LOGFONTW l; if(k||!SystemParametersInfoW(SPI_GETICONTITLELOGFONT,sizeof l,&l,0)) GetObjectW(ui_font(),sizeof l,&l); if(fontcfg[k].font&&*fontcfg[k].font) wcpyn(l.lfFaceName,fontcfg[k].font,LF_FACESIZE); if(fontcfg[k].size>0) l.lfHeight=-MulDiv(fontcfg[k].size,dpi,72); 
#if EV_VER==15
 if(k<2||k>3) l.lfHeight=l.lfHeight*zoomp()/100;
#else
 if(k==0&&iv[I_text_size]) l.lfHeight-=MulDiv(iv[I_text_size],dpi,96);
#endif
 if(bold) l.lfWeight=FW_BOLD; return CreateFontIndirectW(&l); }
static int fonth(HFONT f){ HDC d=GetDC(0); HGDIOBJ o=SelectObject(d,f); TEXTMETRICW t; GetTextMetricsW(d,&t); SelectObject(d,o); ReleaseDC(0,d); return t.tmHeight; }
void copy_text(HWND h,const WCHAR *s){ int n=(wlen(s)+1)*2; if(!OpenClipboard(h)) return; EmptyClipboard(); HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,n); CopyMemory(GlobalLock(g),s,n); GlobalUnlock(g); SetClipboardData(CF_UNICODETEXT,g); CloseClipboard(); }
static Win *of(HWND h){ return (Win*)GetWindowLongPtrW(h,GWLP_USERDATA); }
static Db *wdb(Win *w){ return w->fdb?w->fdb:&db; }
/* ---- selecao ---- */
static int selcount(Win *w){ return (int)SendMessageW(w->list,LVM_GETSELECTEDCOUNT,0,0); }
static int nextsel(Win *w,int i){ return (int)SendMessageW(w->list,LVM_GETNEXTITEM,i,LVNI_SELECTED); }
static int focused(Win *w){ return (int)SendMessageW(w->list,LVM_GETNEXTITEM,(WPARAM)-1,LVNI_FOCUSED); }
static void setst(Win *w,int i,UINT st,UINT m){ LVITEMW v={0}; v.stateMask=m; v.state=st; SendMessageW(w->list,LVM_SETITEMSTATE,i,(LPARAM)&v); }
static Item *selitem(Win *w){ int i=nextsel(w,-1); return i>=0&&i<w->r.n?w->r.v[i]:0; }
/* ---- busca ---- */
#if EV_VER!=15
#define curw ((Win*)0)
#define cj_sel(w) ((void)0)
#define cj_volta(p) ((void)(p))
#endif
#if EV_VER==15
static void apply_sel(Win *w); static BOOL dpfica; static BOOL descfirst(int s); /* dpfica: a busca foi refeita sem ser por pedido da pessoa e mantem as duplicatas por coluna */
/* no original cada janela tem as suas colunas: cols[] e sempre a da janela em uso (curw); as outras guardam as delas em cl */
static Win *curw; static int cjn;
static void cj_sel(Win *w){ if(!w||w==curw) return; if(curw){ if(!curw->cl) curw->cl=mem_alloc(sizeof cols); CopyMemory(curw->cl,cols,sizeof cols); } curw=w; if(w->cl) CopyMemory(cols,w->cl,sizeof cols); }
static void cj_volta(Win *p){ Win *q=wins; while(q&&q!=p) q=q->next; if(q) cj_sel(q); }
/* a lista de duplicatas fica congelada: depois da etapa so saem os itens apagados, nada entra */
static u64 dup_h(Item *x,WBuf *b){ b->n=0; item_full(x,b); u64 h=14695981039346656037ull; for(int i=0;i<b->n;i++) h=(h^b->p[i])*1099511628211ull; return h; }
static void gv_limpa(void); static void dup_zera(Win *w){ w->ndp=0; w->dpu=0; w->dpm=0; w->ndph=0; mem_free(w->dph); w->dph=0; }
static void dup_fixa(Win *w){ Item **v=(Item**)w->r.v; int n=w->r.n; WBuf b={0}; if(w->dph){ int k=0; for(int i=0;i<n;i++){ u64 h=dup_h(v[i],&b); int l=0,q=w->ndph; while(l<q){ int m=(l+q)/2; if(w->dph[m]<h) l=m+1; else q=m; } if(l<w->ndph&&w->dph[l]==h) v[k++]=v[i]; } n=k; } if(w->dpm){ if(n) n=q_dup1(v,n,w->dpk,!descfirst(w->dpk),w->dpm); w->dpv=w->dpm; w->dpm=0; if(n&&!(q_ord==w->sort&&q_oasc==w->asc)) db_sort(w->r.v,n,w->sort,w->asc); mem_free(w->dph); w->dph=mem_alloc((n+1)*sizeof(u64)); w->ndph=n; for(int i=0;i<n;i++) w->dph[i]=dup_h(v[i],&b); for(int g=n/2;g>0;g/=2) for(int i=g;i<n;i++){ u64 x=w->dph[i]; int j=i; for(;j>=g&&w->dph[j-g]>x;j-=g) w->dph[j]=w->dph[j-g]; w->dph[j]=x; } } wb_free(&b); w->r.n=n; w->r.total=0; for(int i=0;i<n;i++) if(!v[i]->folder) w->r.total+=v[i]->size; }
#endif
static const Filter *wfilter(Win *w){ return w->filter>=0&&w->filter<nfilters?&filters[w->filter]:0; }
#if EV_VER==15
static void ff_ap(Win *w);
#endif
static void wsearch(Win *w,Db *d){
#if EV_VER==15
  ff_ap(w);
  const Filter *fm=fil_multi(w); search_run(w->search,&w->o,fm?fm:wfilter(w),w->sort,w->asc,d,&w->r,&w->q); pan_filter(w); w->dqu=q_dmd; w->nqk=q_dkn; CopyMemory(w->qk,q_dky,sizeof w->qk); if(w->ndp) dup_fixa(w); else w->dpu=0; if(w->dpu) w->qk[0]=(short)w->dpk; gv_limpa();
#else
  search_run(w->search,&w->o,wfilter(w),w->sort,w->asc,d,&w->r,&w->q);
#endif
}
/* formato original: $s?{$s - }$t  ($s = busca, $t = titulo) */
static void tfmt(WBuf *b,const WCHAR *f,const WCHAR *e,Win *w){ while(f<e&&*f){ if(f[0]=='$'&&f[1]){ const WCHAR *v=f[1]=='s'?(w?w->search:L""):f[1]=='t'?T(0):f[1]=='i'?(instance?instance:L""):L""; if(f[2]=='?'&&f[3]=='{'){ const WCHAR *q=f+4; int d=1; while(*q&&d){ if(*q=='{') d++; else if(*q=='}') d--; if(d) q++; } if(*v) tfmt(b,f+4,q,w); f=*q?q+1:q; } else { wb_str(b,v); f+=2; } } else wb_chr(b,*f++); } }
void win_title(Win *w){ WBuf b={0};
#if EV_VER==15
  WCHAR *real=w->search; { WBuf t={0},n={0}; if(real) wb_str(&t,real); pan_names(w,&n); if(n.n){ if(t.n) wb_str(&t,L" - "); wb_str(&t,n.p); } n.n=0; fil_names(w,&n); if(n.n){ if(t.n) wb_str(&t,L" - "); wb_str(&t,n.p); } wb_free(&n); w->search=t.p?t.p:wdup(L""); }
#endif
  const WCHAR *f=isv[I_window_title_format]; if(!*f) f=T(557);
#if EV_VER==15
  { WCHAR *fe=fmt_expand_str(f,w,0,1); if(fe){ wb_str(&b,fe); mem_free(fe); } else tfmt(&b,f,f+wlen(f),w); }
#else
  tfmt(&b,f,f+wlen(f),w);
#endif
#if EV_VER==15
  mem_free(w->search); w->search=real; { extern BOOL so_leitura; static int ad=-1; if(ad<0) ad=LOBYTE(LOWORD(GetVersion()))>5&&is_admin(); for(int i=0;i<2;i++) if(i?so_leitura:ad){ const WCHAR *f=Traw(3708+i); WBuf z={0}; while(*f) if(!wncmpi_ascii(f,L"{{TITLE}}",9)){ if(b.p) wb_str(&z,b.p); f+=9; } else wb_chr(&z,*f++); wb_free(&b); b=z; } }
#endif
  SetWindowTextW(w->h,b.p?b.p:L""); wb_free(&b); }
/* FUN_005129e0: com always_keep_sort=0, mudar a busca troca uma ordenacao lenta por nome crescente */
BOOL fastsort(int s){ switch(s){ case S_NAME: case S_RUNS: case S_RC: case S_DR: return TRUE; case S_PATH: return iv[I_fast_path_sort]; case S_SIZE: return iv[I_index_size]&&iv[I_fast_size_sort]; case S_EXT: return iv[I_fast_extension_sort]; case S_DM: return iv[I_index_date_modified]&&iv[I_fast_date_modified_sort]; case S_DC: return iv[I_index_date_created]&&iv[I_fast_date_created_sort]; case S_DA: return iv[I_index_date_accessed]&&iv[I_fast_date_accessed_sort]; case S_ATTR: return iv[I_index_attributes]&&iv[I_fast_attributes_sort]; } return FALSE; }
static void nav_add(Win *w); static void nav_antes(Win *w,BOOL fo); static void nav_muda(Win *w); static BOOL nav_pode(Win *w); static BOOL sorting; static int navx; static void cols_save(Win *w); static void cols_make(Win *w);
static void unlist(Win *w){ SendMessageW(w->list,LVM_SETITEMCOUNT,0,0); w->r.n=0; }
static void list_enter(Win *w);
static void cols_save(Win *w); static void cols_make(Win *w);
static int session_loading; static void session_changed(void); static void session_touch(Win *w); static void session_save(void); static void session_close_window(Win *w); static void session_clear_stack_of(Win *w);
#if EV_VER==15
#include "omissao15.h"
#endif
#if EV_VER==15
#include "novos15.h"
#endif
#if EV_VER==15
#define NVA(w) if(w->nv) nv_faz(w)
#define NVV() nv_vence()
#define FSZ() if(x15("index_folder_size")) db_fsizes(&db)
#define NVD(w) if(w->nv) nv_filtra(w)
#define NVFIM(w) do{ nv_solta(w); nv_abertas-=w->nv!=0; w->nv=0; }while(0)
static void nv_relogio(Win *w); /* requery: refaz a pesquisa inteira */
#define RQ(w,a) if(a==0x5251){ nv_relogio(w); return 0; }
#else
#define NVA(w)
#define NVV() (void)0
#define FSZ() (void)0
#define NVD(w)
#define NVFIM(w) (void)0
#define RQ(w,a)
#endif
#if EV_VER==15
/* ordem da janela sem sort:; se ela nao e rapida, a ultima rapida escolhida */
static int ord_volta(Win *w,int *a){ BOOL r=iv[I_always_keep_sort]||fastsort(w->bsort); if(a) *a=r?w->basc:w->fs1?w->fsa:1; return r?w->bsort:w->fs1?w->fs1-1:S_NAME; }
#endif
static int quieto; /* pesquisas do proprio programa: abrir janela, trocar de aba */
void win_apply_ini(Win *w){ quieto++; session_loading++; win_apply(w); session_loading--; quieto--; }
#if EV_VER==15
static void salto_para(Win *w);
#else
#define salto_para(w)
#endif
void win_apply(Win *w){
#if EV_VER==15
  if(sorting&&w->nv) nv_faz(w); else { nv_solta(w); nv_le(w); ff_ap(w); }
  if(!sorting){ if(quieto) session_changed(); else session_touch(w); }
  if(!sorting&&!dpfica){ nav_antes(w,TRUE); dup_zera(w); }
  if(w->fdb)db_fsizes_lista(w->fdb); else if(x15("index_folder_size")) db_fsizes(&db);
  /* bsort = ordem da janela (a que vai para o .ini); sort = a mostrada, que sort: troca so enquanto esta na pesquisa.
     Uma ordem que nao e rapida nao sobrevive a troca de pesquisa: volta para Name */
  { WCHAR *cha=srt_de(w); vista_ap(w); if(!w->srt||lstrcmpW(w->srt,cha)){ BOOL pri=!w->srt,t=FALSE,mud=TRUE; if(!pri){ WCHAR *x=q_resto15(w->srt,w->o.regex,w->o.mcase),*y=q_resto15(cha,w->o.regex,w->o.mcase); mud=lstrcmpW(x,y)!=0; mem_free(x); mem_free(y); } q_sel=0; int L[4]={-1,1,-1,1},a=1,k=w->o.regex?-1:q_sort15(w->search,&a,&t,L),nb=w->bsort,na=w->basc,sd=k<0&&!w->o.regex?q_sdir:-1,L0[4]; static BOOL lvq; CopyMemory(L0,L,sizeof L); const Filter *ff=w->filter>0&&w->filter<nfilters?&filters[w->filter]:0; if(k<0&&ff&&!ff->regex) k=q_sort15(ff->search,&a,&t,L); if(k<0&&ff&&ff->sort&&*ff->sort){ k=col_named(ff->sort,wlen(ff->sort)); if(k>=0) k=col_key(k); if(k>=0) a=!ff->desc,t=TRUE; } if(L[0]<0) CopyMemory(L,L0,sizeof L); /* sort-ascending:/sort-descending: viram a ordem da janela so enquanto estao na pesquisa */ if(k<0&&sd>=0) k=w->stmp&&w->sort==w->tsort&&w->asc==w->tasc?ord_volta(w,0):w->sort,a=sd,t=TRUE; mem_free(w->srt); w->srt=wdup(cha); if(k>=0){ /* depois do primeiro sort: a janela guarda a ordem dela, e dupe: tambem passa a valer so na pesquisa */ BOOL so=t; if(so) w->svd=TRUE; else { if(!w->stmp&&fastsort(w->sort)) w->fs1=w->sort+1,w->fsa=w->asc; t=w->svd; } if(!t) nb=k,na=a; w->stmp=so?1:t?2:0; w->scl=0; w->tsort=k; w->tasc=a; }
    else { /* stmp: 1 = ordem de sort:, 2 = de dupe: depois de sort:; scl: a pessoa trocou a ordem com sort: na pesquisa */
      if(w->stmp&&!(w->stmp==1?w->scl:w->sort!=w->tsort||w->asc!=w->tasc)){ k=ord_volta(w,&a); if(fastsort(w->bsort)) w->fs1=w->bsort+1,w->fsa=w->basc; }
      else if(fastsort(w->sort)) w->fs1=w->sort+1,w->fsa=w->asc,w->scl=0;
      /* ordem lenta: volta para a ultima rapida quando a pesquisa muda mesmo; a escolhida durante sort: continua sendo a da janela (.ini) */
      else if(mud&&!pri&&!sorting&&!navx&&!iv[I_always_keep_sort]){ k=w->fs1?w->fs1-1:S_NAME; a=w->fs1?w->fsa:1; if(!w->scl) nb=k,na=a,w->svd=FALSE; w->scl=0; }
      w->stmp=0; }
    /* secondary-sort: sem sort: muda so o segundo nivel */ if(k<0&&(L[0]>=0||lvq)) CopyMemory(db_lv,L,sizeof L); lvq=L[0]>=0;
    if(k>=0&&(k!=w->sort||a!=w->asc||L[0]!=db_lv[0]||L[1]!=db_lv[1])){ CopyMemory(db_lv,L,sizeof L); cols_save(w); w->sort=k; w->asc=a; cols_make(w); } w->bsort=nb; w->basc=na; } mem_free(cha); }
#endif
#if EV_VER==15
  int f0=sorting?-1:focused(w); void *fi=f0>=0&&f0<w->r.n?w->r.v[f0]:0; BOOL fl=!sorting&&(f0>=0||GetFocus()==w->list);
#endif
  if(w->net){ etp_ask(w,FALSE); win_title(w); win_status(w); return; } if(EV_VER!=15&&!sorting&&!iv[I_always_keep_sort]&&!fastsort(w->sort)){ cols_save(w); w->sort=S_NAME; w->asc=1; cols_make(w); } LARGE_INTEGER a,b,f; QueryPerformanceCounter(&a); BOOL vis=(GetWindowLongW(w->list,GWL_STYLE)&WS_VISIBLE)!=0; /* zerar tira selecao, foco e rolagem; sem nada disso, basta a contagem nova, e parar e religar o desenho so custaria tempo */ BOOL zr=!vis||w->view||selcount(w)||focused(w)>=0||(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0)>=0||SendMessageW(w->list,LVM_GETTOPINDEX,0,0)||GetScrollPos(w->list,SB_HORZ); if(vis&&!zr&&GetFocus()!=w->list) vis=FALSE; if(vis) SendMessageW(w->list,WM_SETREDRAW,FALSE,0); if(zr) SendMessageW(w->list,LVM_SETITEMCOUNT,0,0); if(dbg_on) dbg(DY,L"search '%s' filter '%s' sort %d\n",w->search,w->filter&&w->filter<nfilters?filters[w->filter].search:L"",w->sort); wsearch(w,wdb(w));
#if EV_VER==15
  if(sorting&&w->nv) nv_filtra(w);
  omit_filter(w);
#endif
  if(dbg_on){ int nf=0; for(int i=0;i<w->r.n;i++) nf+=((Item*)w->r.v[i])->folder; dbg(DY,L"found %d folders, size %d, db search time taken: %s seconds\n",nf,nf*(int)sizeof(void*),dbg_sec(a.QuadPart)); dbg(DY,L"found %d files, size %d, db search time taken: %s seconds\n",w->r.n-nf,(w->r.n-nf)*(int)sizeof(void*),dbg_sec(a.QuadPart)); dbg(DY,L"new results %d\n",w->r.n); } QueryPerformanceCounter(&b);
#if EV_VER==15
  if(sorting) stat15(5,a.QuadPart,0); else if(wdb(w)->folders.n||wdb(w)->files.n) stat15(4,a.QuadPart,(u64)w->r.n);
#endif
  QueryPerformanceFrequency(&f); (void)f; if(iv[I_clear_selection_on_search]){ setst(w,-1,0,LVIS_SELECTED|LVIS_FOCUSED); w->navl=1; } ZeroMemory(w->aw,sizeof w->aw); SendMessageW(w->list,LVM_SETITEMCOUNT,w->r.n,iv[I_reset_vscroll_on_search]?0:LVSICF_NOSCROLL); if(iv[I_reset_vscroll_on_search]) SendMessageW(w->list,LVM_ENSUREVISIBLE,0,0); 
#if EV_VER==15
  /* a 1.5 nao seleciona sozinha: o foco segue o item, ou vai para o primeiro */
  if(fl&&w->r.n){ int i=0; if(fi) for(i=w->r.n-1;i>0&&w->r.v[i]!=fi;i--); setst(w,-1,0,LVIS_FOCUSED); setst(w,i,LVIS_FOCUSED,LVIS_FOCUSED); } else if(sorting&&w->r.n&&focused(w)<0&&GetFocus()==w->list)
#else
  if(w->r.n&&focused(w)<0&&GetFocus()==w->list)
#endif
   list_enter(w);
#if EV_VER==15
  if(q_sel){ q_sel=0; setst(w,-1,LVIS_SELECTED,LVIS_SELECTED); }
#endif
  if(vis) SendMessageW(w->list,WM_SETREDRAW,TRUE,0); InvalidateRect(w->list,0,TRUE); win_title(w); win_status(w); }
static void remember(Win *w);
#if EV_VER==15
static void nv_relogio(Win *w){ if(indexing||w->net) return; int f=focused(w); nv_solta(w); wsearch(w,wdb(w)); SendMessageW(w->list,LVM_SETITEMCOUNT,w->r.n,LVSICF_NOSCROLL); if(f>=0&&f<w->r.n) setst(w,f,LVIS_FOCUSED,LVIS_FOCUSED); InvalidateRect(w->list,0,FALSE); win_status(w); }
#endif
void win_search(Win *w,BOOL now){ int n=GetWindowTextLengthW(w->edit); WCHAR *t=mem_alloc((n+1)*2); GetWindowTextW(w->edit,t,n+1); (void)now; salto_para(w); nav_antes(w,FALSE);  
#if EV_VER==15
 if(w->temp_list && x15("temp_omit_results_clear_on_search") && lstrcmpW(w->search?w->search:L"",t)) omit_clear(&w->temp_list);
 if(nv_mesma(w,t)){ mem_free(t); return; }
#endif
 mem_free(w->search); w->search=t; win_apply(w);
 }
/* historico de cada janela: busca, opcoes e filtro (004cba70, 004cbca0); so com o historico de busca ligado */
static BOOL snapeq(Snap *a,Win *w){ return a->o.mcase==w->o.mcase&&a->o.mword==w->o.mword&&a->o.mpath==w->o.mpath&&a->o.mdia==w->o.mdia&&a->o.regex==w->o.regex&&a->filter==w->filter; }

static void snap(Win *w){ if(EV_VER==15){ nav_add(w); return; } if(!iv[I_search_history_enabled]||(EV_VER!=15&&!*w->search)) return; if(w->iback>=0){ Snap *c=&w->back[w->iback]; if(!lstrcmpW(c->s,w->search)&&snapeq(c,w)) return; while(w->nback>w->iback+1) mem_free(w->back[--w->nback].s); }
  if(w->nback&&!lstrcmpW(w->back[w->nback-1].s,w->search)){ w->back[w->nback-1].o=w->o; w->back[w->nback-1].filter=w->filter; return; } w->back=mem_realloc(w->back,(w->nback+1)*sizeof *w->back); Snap *n=&w->back[w->nback]; n->s=wdup(w->search); n->o=w->o; n->filter=w->filter; w->iback=w->nback++; }
void win_set_search(Win *w,const WCHAR *s){ w->nohist++; SetWindowTextW(w->edit,s); w->nohist--; SendMessageW(w->edit,EM_SETSEL,wlen(s),wlen(s)); win_search(w,TRUE); }
void refresh_all(void){
#if EV_VER==15
  dpfica=TRUE;
#endif
  { Win *c=curw; for(Win *w=wins;w;w=w->next){ cj_sel(w); win_apply_ini(w); } cj_volta(c); }
#if EV_VER==15
  dpfica=FALSE;
#endif
}
static void remember(Win *w){ if(*w->search) hist_add(&shist,&nshist,w->search); snap(w); }
/* ---- cliente ETP: a lista mostra o total e guarda so as linhas visiveis ---- */
void etp_rows(Win *w,int *off,int *cnt){ RECT r,q; GetClientRect(w->list,&r); if(w->view){ int c,x,y; grid(w,&c,&x,&y); POINT o={0}; SendMessageW(w->list,LVM_GETORIGIN,0,(LPARAM)&o); *off=o.y>0?o.y/y*c:0; *cnt=(r.bottom-1+y)/y*c; return; } HWND hd=(HWND)SendMessageW(w->list,LVM_GETHEADER,0,0); GetWindowRect(hd,&q); int h=w->rowh>0?w->rowh:1; *off=(int)SendMessageW(w->list,LVM_GETTOPINDEX,0,0); *cnt=(r.bottom-(q.bottom-q.top)-1+h)/h; if(*cnt<0) *cnt=0; }
void etp_show(Win *w,Item **v,int n,BOOL page){ if(!page) unlist(w); mem_free(w->r.v); w->r.v=v; w->r.n=n; w->r.total=0; if(!page){ q_free(w->q); w->q=0; if(iv[I_clear_selection_on_search]) setst(w,-1,0,LVIS_SELECTED|LVIS_FOCUSED); SendMessageW(w->list,LVM_SETITEMCOUNT,n,iv[I_reset_vscroll_on_search]?0:LVSICF_NOSCROLL); if(iv[I_reset_vscroll_on_search]) SendMessageW(w->list,LVM_ENSUREVISIBLE,0,0); } else for(int i=-1;(i=nextsel(w,i))>=0;) if(i<n&&!v[i]->name) setst(w,i,0,LVIS_SELECTED); InvalidateRect(w->list,0,TRUE); win_status(w); }
BOOL etp_connect(Win *w,const WCHAR *c,int link){ if(!etp_open(w,c,link)) return FALSE; unlist(w); mem_free(w->flist); w->flist=0; w->fdb=0; win_apply(w); return TRUE; }
void etp_local(Win *w){ if(!w->net) return; Etp *e=w->net; w->net=0; unlist(w); etp_free(e); win_apply(w); }
static void etp_page(Win *w){ int o,c; w->pgask=0; if(!w->net||!w->r.n) return; etp_rows(w,&o,&c); if(!etp_have(w->net,o,c)) etp_ask(w,TRUE); }
/* ---- barra de status ---- */
void win_flash(Win *w,WCHAR *m){ mem_free(w->flash); w->flash=m; if(m) SetTimer(w->h,2,3000,0); win_status(w); }
static int textw(HDC d,const WCHAR *t,int n);
/* regravar a mesma parte repinta a barra a toa */
static BOOL st_seg; static void st_fim(HWND h){ if(st_seg){ st_seg=FALSE; SendMessageW(h,WM_SETREDRAW,TRUE,0); InvalidateRect(h,0,TRUE); } } /* varias partes, uma pintura so */
static void st_poe(HWND h,int i,const WCHAR *t){ int n=wlen(t); if(LOWORD(SendMessageW(h,SB_GETTEXTLENGTHW,i,0))==n&&n<500){ WCHAR z[512]; z[0]=0; SendMessageW(h,SB_GETTEXTW,i,(LPARAM)z); if(!lstrcmpW(z,t)) return; } if(!st_seg&&(GetWindowLongW(h,GWL_STYLE)&WS_VISIBLE)){ st_seg=TRUE; SendMessageW(h,WM_SETREDRAW,FALSE,0); } SendMessageW(h,SB_SETTEXTW,i,(LPARAM)t); }
void win_status(Win *w){ if(!w->stat) return; WBuf b={0}; WCHAR n1[40],n2[40]; WBuf x={0}; wb_commas(&x,w->r.n); wcpyn(n1,x.p,40); int s=selcount(w); x.n=0; wb_commas(&x,s); wcpyn(n2,x.p,40); wb_free(&x);
  WCHAR *es=w->net?etp_status(w->net):0;
  BOOL fmt_done=FALSE;
#if EV_VER==15
  { const WCHAR *sf=!s?x15s("statusbar_format"):s==1?x15s("statusbar_selected_item_format"):x15s("statusbar_selection_format"); Item *fi=(s==1&&iv[I_show_selected_item_in_statusbar])?selitem(w):(s>1?selitem(w):0); if(sf&&*sf&&!w->flash&&!es&&!idx_status){ WCHAR *fe=fmt_expand_str(sf,w,fi,1); if(fe){ wb_str(&b,fe); mem_free(fe); fmt_done=TRUE; } } }
#endif
  if(!fmt_done){ if(w->flash) wb_str(&b,w->flash); else if(es) wb_str(&b,es); else if(idx_status&&!w->net) wb_str(&b,idx_status); else if(iv[I_hide_empty_search_results]&&!*w->search) wb_str(&b,T(357)); }
#if EV_VER==15
  if(!fmt_done&&!b.n){ if(w->r.n==1) wb_str(&b,T(132)); else wb_fmt(&b,T(133),n1); const WCHAR *sp=Traw(3527); int soc=0,sou=0; const short *sot=col_t; int sotn=col_tn; Item *i=s==1&&iv[I_show_selected_item_in_statusbar]?selitem(w):0; if(i){ int oc[NCOL],nc=(col_t=w->tc,col_tn=w->ntc,col_ord(oc)); soc=col_tn; sou=0; (void)sou; for(int p=0;p<nc;p++) for(int c=oc[p],um=1;um;um=0) if(c!=S_NAME&&c!=S_PATH){ WBuf q={0}; if(c==S_SIZE&&(!i->folder||i->hs)) fmt_size(i->size,0,&q); else item_col(i,c,&q); if(q.n) wb_fmt(&b,L"%s%s: %s",sp,col_name(c),q.p); wb_free(&q); } if(cols[S_PATH].vis){ WBuf q={0}; item_path(i,&q); wb_fmt(&b,L"%s%s: %s",sp,col_name(S_PATH),q.p?q.p:L""); wb_free(&q); } col_t=sot; col_tn=sotn; } else if(s){ wb_str(&b,sp); if(s==1) wb_str(&b,T(130)); else wb_fmt(&b,T(131),n2); } }
#else
  if(!b.n){ if(!s){ if(w->r.n==1) wb_str(&b,T(132)); else wb_fmt(&b,T(133),n1); } else if(s==1&&iv[I_show_selected_item_in_statusbar]&&!iv[I_show_number_of_results_with_selection]){ Item *i=selitem(w); int f=0; if(i){ int oc[NCOL],nc=(col_t=w->tc,col_tn=w->ntc,col_ord(oc)); for(int p=0;p<nc;p++) for(int c=oc[p],um=1;um;um=0) if(c!=S_NAME&&c!=S_PATH){ WBuf q={0}; if(c==S_SIZE&&(!i->folder||i->hs)) fmt_size(i->size,0,&q); else item_col(i,c,&q); if(q.n){ if(f++) wb_str(&b,L", "); wb_fmt(&b,L"%s: %s",col_name(c),q.p); } wb_free(&q); } if(cols[S_PATH].vis){ WBuf q={0}; item_path(i,&q); if(f) wb_str(&b,L", "); wb_fmt(&b,L"%s: %s",col_name(S_PATH),q.p?q.p:L""); wb_free(&q); } } } else if(iv[I_show_number_of_results_with_selection]){ if(w->r.n==1&&s==1) wb_str(&b,T(445)); else wb_fmt(&b,T(444),n2,n1); } else if(s==1) wb_str(&b,T(130)); else wb_fmt(&b,T(131),n2); }
#endif
#if EV_VER==15
  if(w->jt&&w->jn&&!w->flash&&!es&&!idx_status){ WBuf z={0}; for(const WCHAR *f=Traw(3529);*f;f++) if(!wncmpi_ascii(f,L"{{STATUS}}",10)){ if(b.p) wb_str(&z,b.p); f+=9; } else if(!wncmpi_ascii(f,L"{{JUMP_TO_LABEL}}",17)){ wb_str(&z,Traw(134)); f+=16; } else if(!wncmpi_ascii(f,L"{{JUMP_TO_TEXT}}",16)){ wb_add(&z,w->jt,w->jr?1:w->jn); f+=15; } else wb_chr(&z,*f); wb_free(&b); b=z; }
#endif
  WCHAR *P[24]; int n=0; P[n++]=b.p?b.p:wdup(L"");
#if EV_VER==15
  int ipx=0; if(ip_pausa&&!w->net&&!w->flist){ WBuf z={0}; for(const WCHAR *f=Traw(3502);*f;f++) if(!wncmpi_ascii(f,L"{{ACTION}}",10)){ wb_str(&z,Traw(3504)); f+=9; } else wb_chr(&z,*f); ipx=n; w->pid[n]=P_IPR; P[n++]=z.p; }
#endif
  if(iv[I_show_size_in_statusbar]){ WBuf q={0}; BOOL kn=EV_VER!=15; for(int i=0;i<w->r.n&&!kn;i++) kn=!w->r.v[i]->folder; u64 t=w->r.total; if(s){ t=0; for(int i=-1;(i=nextsel(w,i))>=0;) if(i<w->r.n&&(!w->r.v[i]->folder||(EV_VER==15&&w->r.v[i]->hs))){ t+=w->r.v[i]->size; kn=TRUE; } } fmt_size(t,iv[I_statusbar_size_format]?iv[I_statusbar_size_format]:EV_VER==15?0:iv[I_size_format],&q); if(!kn && q.p) q.p[0]=0;
#if EV_VER==15
   w->pid[n]=P_TAM;
#endif
   P[n++]=q.p; }
#if EV_VER==15
  WCHAR *fnm=0,*pnm=0; { WBuf t={0}; pan_names(w,&t); if(t.n) pnm=wdup(t.p); t.n=0; fil_names(w,&t); if(t.n) fnm=wdup(t.p); wb_free(&t); }
#endif
#if EV_VER==15
#define PP(i,c,t) if(c){ w->pid[n]=i; P[n++]=wdup(t); }
  { BOOL s=!w->o.regex; static const short DT[]={3496,3496,3497,3497,3498,3498,3499,3499};
    PP(P_MAI,w->o.mcase,T(440)) PP(P_PAL,s&&w->o.mword,T(441)) PP(P_CAM,w->o.mpath,T(442)) PP(P_DIA,s&&w->o.mdia,T(550)) PP(P_PRE,s&&w->o.mpre,Traw(1661)) PP(P_SUF,s&&w->o.msuf,Traw(1664)) PP(P_PON,s&&w->o.npunc,Traw(1667)) PP(P_ESP,s&&w->o.nspace,Traw(1670)) PP(P_REG,!s,T(443))
    if(x15("statusbar_omit")){ PP(P_OMI,w->omit_on,Traw(3492)) PP(P_TEM,w->temp_on&&w->temp_list,Traw(3494)) }
    PP(P_DUP,w->ndp,Traw(DT[w->dpv>0&&w->dpv<9?w->dpv-1:0]))
    if(w->flist){ const WCHAR *f=w->flist; for(const WCHAR *c=f;*c;c++) if(*c=='\\'||*c=='/') f=c+1; PP(P_LIS,1,f) } PP(P_ETP,w->net,etp_host(w->net))
    PP(P_MOD,idx_mode==1||idx_mode==2,Traw(idx_mode==1?3500:3501)) if(fnm){ w->pid[n]=P_FIL; P[n++]=fnm; } if(pnm){ w->pid[n]=P_PAS; P[n++]=pnm; } }
#else
  if(w->o.mcase) P[n++]=wdup(T(440)); if(w->o.mword) P[n++]=wdup(T(441)); if(w->o.mpath) P[n++]=wdup(T(442)); if(w->o.mdia&&!w->o.regex) P[n++]=wdup(T(550)); if(w->o.regex) P[n++]=wdup(T(443)); if(w->net) P[n++]=wdup(etp_host(w->net)); if(w->flist){ const WCHAR *f=w->flist; for(const WCHAR *c=f;*c;c++) if(*c=='\\'||*c=='/') f=c+1; P[n++]=wdup(f); }
  if(w->filter>0&&w->filter<nfilters){ WCHAR *q=wdup(filter_name(w->filter)); if(!iv[I_menu_escape_amp]){ WCHAR *o=q; for(WCHAR *c=q;*c;c++) if(*c!='&') *o++=*c; *o=0; } P[n++]=q; }
#endif
  HDC d=GetDC(w->stat); HGDIOBJ o=SelectObject(d,barfont()); int W[24],tot=0; for(int i=1;i<n;i++){ SIZE z;
#if EV_VER==15
  z.cx=textw(d,P[i],wlen(P[i]));
#else
  GetTextExtentPoint32W(d,P[i],wlen(P[i]),&z);
#endif
  W[i]=z.cx+GetSystemMetrics(SM_CXEDGE)*5;
#if EV_VER==15
  if(ipx&&i==ipx) W[i]=z.cx+S(100)+GetSystemMetrics(SM_CXEDGE)*6;
#endif
  tot+=W[i]; } SelectObject(d,o); ReleaseDC(w->stat,d); RECT r; GetClientRect(w->stat,&r); int e[24],
#if EV_VER==15
  a=r.right-statgrip(w)-(staticons()?2*S(20):0)-tot;
#else
  a=r.right-GetSystemMetrics(SM_CXEDGE)*2-tot-GetSystemMetrics(SM_CXVSCROLL);
#endif
  if(n==1) e[0]=-1; else { e[0]=a; for(int i=1;i<n;i++) e[i]=e[i-1]+W[i]; if(n>1) e[n-1]=-1; } { int g[24],m=(int)SendMessageW(w->stat,SB_GETPARTS,24,(LPARAM)g); BOOL ig=m==n; for(int i=0;i<n&&ig;i++) ig=g[i]==e[i]; if(!ig) SendMessageW(w->stat,SB_SETPARTS,n,(LPARAM)e); } for(int i=0;i<n;i++){ st_poe(w->stat,i,P[i]);
#if EV_VER==15
  if(ipx&&i==ipx){ HWND p=ip_barra(w); if(!p){ p=CreateWindowExW(0,PROGRESS_CLASSW,L"",0x56000000,0,0,0,0,w->stat,(HMENU)0x2732,inst,0); SendMessageW(p,PBM_SETRANGE,0,0x640000); SendMessageW(p,PBM_SETPOS,100,0); }
   RECT q; SendMessageW(w->stat,SB_GETRECT,i,(LPARAM)&q); q.bottom--; int g=GetSystemMetrics(SM_CXEDGE),y=S(2),x=q.left+g*3+W[i]-S(100)-g*6,l=S(100); q.right-=g*2; if(q.right<x+l) l=q.right-x<0?0:q.right-x; MoveWindow(p,x,q.top+y,l,q.bottom-y*2-q.top,TRUE); }
#endif
  mem_free(P[i]); } st_fim(w->stat);
#if EV_VER==15
  if(!ipx&&ip_barra(w)) DestroyWindow(ip_barra(w));
#endif
  }
/* ---- disposicao ---- */
static int barl(Win *w){ return w->filt&&w->fesq?S(iv[I_filters_wide])+S(4):0; } /* filtro a esquerda (filters_right_align=0) */
static int split(Win *w){ RECT r; GetClientRect(w->bar,&r); if(!w->filt||w->fesq) return r.right-S(3); int x=r.right-S(3)-S(iv[I_filters_wide]); return x<S(3)?S(3):x; }
static int dropw(void){ return iv[I_search_history_enabled]?
#if EV_VER==15
 GetSystemMetrics(SM_CXVSCROLL)*zoomp()/100
#else
 GetSystemMetrics(SM_CXVSCROLL)
#endif
 :0; } /* botao do historico (004c2ba0) */
static void bar_layout(Win *w){ RECT r; GetClientRect(w->bar,&r); int sp=split(w),x=S(2)+S(3)+barl(w),rt=dropw()?sp-dropw()-(dk()?1:0)-(EV_VER==15&&w->filt&&!w->fesq?S(4):0):sp-S(2); MoveWindow(w->edit,x,S(4)+S(2)+TB,rt>x?rt-x:0,w->edh,TRUE);
#if EV_VER==15
  if(w->xb){ RECT z; GetClientRect(w->edit,&z); BOOL rt=rtlon(w); int mg=w->edh+S(2),lm=w->rtm?w->rtm-1:LOWORD(SendMessageW(w->edit,EM_GETMARGINS,0,0)); MoveWindow(w->xb,rt?0:z.right-w->edh,0,w->edh,w->edh,TRUE); SendMessageW(w->edit,EM_SETMARGINS,EC_RIGHTMARGIN|(rt||w->rtm?EC_LEFTMARGIN:0),rt?MAKELPARAM(mg,lm):MAKELPARAM(lm,mg)); w->rtm=rt?lm+1:0; }
#endif
  if(w->filt){ int fx=EV_VER==15?sp:S(4)+sp; int fr=r.right-S(3); if(w->fesq){ fx=S(3); fr=fx+S(iv[I_filters_wide]); } MoveWindow(w->filt,fx,S(2)+TB,fr>fx?fr-fx:0,S(300),TRUE); } InvalidateRect(w->bar,0,TRUE); }
void win_layout(Win *w){ RECT r; GetClientRect(w->h,&r); int th=S(14)+w->edh+TB,mh=menuh(w),y=th+mh,b=r.bottom;
#if EV_VER==15
  if(w->mbw) MoveWindow(w->mbw,0,0,r.right,mh,TRUE);
#endif
  int ah=0;
#if EV_VER==15
  ah=tabh(w); y+=ah; if(ah) MoveWindow(GetDlgItem(w->h,0x277e),0,mh,r.right,ah,TRUE);
#endif
  MoveWindow(w->bar,0,mh+ah,r.right,th,TRUE); if(w->stat){ if(EV_VER==15){ RECT q; int hh=fonth(barfont())+S(8); GetWindowRect(w->stat,&q); if(q.bottom-q.top!=hh) SendMessageW(w->stat,SB_SETMINHEIGHT,hh-2,0); } SendMessageW(w->stat,WM_SIZE,0,0); if(EV_VER==15){ RECT q,c; int hh=fonth(barfont())+S(8); GetWindowRect(w->stat,&q); GetClientRect(w->h,&c); if(q.bottom-q.top!=hh){ LONG_PTR st=GetWindowLongPtrW(w->stat,GWL_STYLE); SetWindowLongPtrW(w->stat,GWL_STYLE,st|CCS_NORESIZE); SetWindowPos(w->stat,0,0,c.bottom-hh,c.right,hh,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOSENDCHANGING); SetWindowLongPtrW(w->stat,GWL_STYLE,st); } } RECT q; GetWindowRect(w->stat,&q); b-=q.bottom-q.top; win_status(w); } int wd=r.right;
#if EV_VER==15
  wd=prev_layout(w,wd,y,b);
#else
  if(w->prev){ int px=iv[I_preview_x]; if(px>wd-S(40)) px=wd-S(40); if(px<S(40)) px=S(40); MoveWindow(w->prev,px+S(6),y,wd-px-S(6),b-y,TRUE); wd=px; }
#endif
#if EV_VER==15
  int lx=0; pan_layout(w,y,&b,&lx,&wd); MoveWindow(w->list,lx,y,wd>lx?wd-lx:0,b>y?b-y:0,TRUE); rtl_lay(w); }
#else
  MoveWindow(w->list,0,y,wd>0?wd:0,b>y?b-y:0,TRUE); }
#endif
/* ---- colunas ---- */
static WCHAR *srt_de(Win *w){ return wfmt(L"%s\1%d",w->search,w->filter); }
static int colorder_(Win *w,int *o){ col_t=w->tc; col_tn=w->ntc; return col_ord(o); }
#define colorder(o) colorder_(w,o)
/* larguras medidas na pintura; sem medida vale o padrao da coluna (0058da10, 004ed3f0) */
#if EV_VER==15
/* a largura automatica nunca corta o titulo: texto do cabecalho + 12 */
static int hdrw(Win *w,int c){ SIZE z={0}; const WCHAR *t=col_name(c); HDC d=GetDC(w->list); HGDIOBJ o=SelectObject(d,barfont()); GetTextExtentPoint32W(d,t,wlen(t),&z); SelectObject(d,o); ReleaseDC(w->list,d); return z.cx+S(12); }
#endif
static int autow(Win *w,int c){ static const int D[S_N]={256,256,96,96,96,153,153,70,96,96,153,153,153};
#if EV_VER==15
  int h=hdrw(w,c); (void)D; return w->aw[c]>h?w->aw[c]:h;
#endif
  return w->aw[c]?w->aw[c]:S(D[c]); }
static void cols_save(Win *w){ int o[NCOL],n=colorder(o); for(int i=0;i<n;i++){ int x=(int)SendMessageW(w->list,LVM_GETCOLUMNWIDTH,i,0); if(x>0&&(EV_VER!=15||x!=S(cols[o[i]].wide))) cols[o[i]].wide=x*96/
#if EV_VER==15
   zdpi
#else
   dpi
#endif
   ; } }
/* as colunas visiveis gravam a posicao em que aparecem; as ocultas guardam a antiga */
static void cols_pos(Win *w){ int o[NCOL],n=colorder(o),a[NCOL]; if(!SendMessageW(w->list,LVM_GETCOLUMNORDERARRAY,n,(LPARAM)a)) return; for(int p=0;p<n;p++) if(a[p]>=0&&a[p]<n) cols[o[a[p]]].pos=p; }
#if EV_VER==15
#include "alin15.h"
static BOOL colnum(int c){ return c>=S_N&&(ALIN[(c-S_N)>>3]>>((c-S_N)&7)&1); }
#else
#define colnum(c) FALSE
#endif
static void cols_make(Win *w){ while(SendMessageW(w->list,LVM_DELETECOLUMN,0,0)); int o[NCOL],n=colorder(o); for(int i=0;i<n;i++){ LVCOLUMNW c={0}; c.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_FMT|LVCF_SUBITEM; c.pszText=(WCHAR*)col_name(o[i]); c.cx=S(cols[o[i]].wide); c.fmt=o[i]==S_SIZE||o[i]==S_RUNS||colnum(o[i])?LVCFMT_RIGHT:LVCFMT_LEFT; c.iSubItem=i; SendMessageW(w->list,LVM_INSERTCOLUMNW,i,(LPARAM)&c); HWND hd=(HWND)SendMessageW(w->list,LVM_GETHEADER,0,0); HDITEMW h={0}; h.mask=HDI_FORMAT; h.fmt=HDF_STRING|(c.fmt==LVCFMT_RIGHT?HDF_RIGHT:HDF_LEFT); if(col_key(o[i])==w->sort) h.fmt|=w->asc?HDF_SORTUP:HDF_SORTDOWN; SendMessageW(hd,HDM_SETITEMW,i,(LPARAM)&h); }
  if(n&&!w->view){ int z=(int)SendMessageW(w->list,LVM_GETCOLUMNWIDTH,n-1,0); SendMessageW(w->list,LVM_SETCOLUMNWIDTH,n-1,z+1); SendMessageW(w->list,LVM_SETCOLUMNWIDTH,n-1,z); } } /* a lista so refaz a barra horizontal quando uma largura muda */
static void cols_all(void){
#if EV_VER==15
  if(curw){ cols_make(curw); InvalidateRect(curw->list,0,TRUE); } return;
#endif
  for(Win *w=wins;w;w=w->next){ cols_make(w); InvalidateRect(w->list,0,TRUE); } }
static int pcmp(const void *a,const void *b){ return (UINT_PTR)a<(UINT_PTR)b?-1:a!=b; }
#if EV_VER==15
#define SCL(w) do{ (w)->scl=(w)->stmp==1; if((w)->stmp!=1) (w)->svd=FALSE; }while(0) /* troca de ordem com sort: na pesquisa; fora dela, dupe: volta a mudar a ordem da janela */
#else
#define SCL(w) (void)0
#endif
static BOOL lvkeep; static void setsort(Win *w,int s,int asc){ if(!lvkeep) db_lv[0]=db_lv[2]=-1; if(s<0){ s=S_RUNS; asc=0; } cols_save(w); w->sort=s; w->asc=asc; w->bsort=s; w->basc=asc; SCL(w); if(EV_VER==15&&fastsort(s)) w->fs1=s+1,w->fsa=asc; cols_make(w); int f=focused(w),k=selcount(w),n=0,a=(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0); void **v=0,*fi=f>=0&&f<w->r.n?w->r.v[f]:0,*ai=a>=0&&a<w->r.n?w->r.v[a]:0; /* a selecao acompanha os itens */
  if(k&&!w->net){ v=mem_alloc((k+1)*sizeof *v); for(int i=-1;(i=nextsel(w,i))>=0&&n<k&&i<w->r.n;) v[n++]=w->r.v[i]; ptr_sort(v,n,pcmp); } sorting=TRUE; win_apply(w); sorting=FALSE; if(w->net||(!fi&&!n)) return; setst(w,-1,0,LVIS_SELECTED|LVIS_FOCUSED);
  for(int i=0;i<w->r.n;i++){ void *q=w->r.v[i]; int l=0,h=n; while(l<h){ int m=(l+h)/2; if((UINT_PTR)v[m]<(UINT_PTR)q) l=m+1; else h=m; } if(l<n&&v[l]==q) setst(w,i,LVIS_SELECTED,LVIS_SELECTED); if(q==fi){ setst(w,i,LVIS_FOCUSED,LVIS_FOCUSED); if(EV_VER==15&&!w->view){ int t=(int)SendMessageW(w->list,LVM_GETTOPINDEX,0,0),g=(int)SendMessageW(w->list,LVM_GETCOUNTPERPAGE,0,0); if(i<t||i>=t+g) SendMessageW(w->list,LVM_SCROLL,0,(i-g/2-t)*w->rowh); } } if(q==ai) SendMessageW(w->list,LVM_SETSELECTIONMARK,0,i); } mem_free(v); win_status(w); }
/* refaz a busca e deixa escolhidos os mesmos itens (troca de pasta na barra lateral, fim das duplicatas) */
static void apply_sel(Win *w){ int k=w->net?0:selcount(w),n=0; if(!k){ win_apply(w); return; } int f=focused(w),a=(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0); void **v=mem_alloc((k+1)*sizeof *v),*fi=f>=0&&f<w->r.n?w->r.v[f]:0,*ai=a>=0&&a<w->r.n?w->r.v[a]:0;
  for(int i=-1;(i=nextsel(w,i))>=0&&n<k&&i<w->r.n;) v[n++]=w->r.v[i]; ptr_sort(v,n,pcmp); win_apply(w);
  for(int i=0;i<w->r.n;i++){ void *q=w->r.v[i]; int l=0,h=n; while(l<h){ int m=(l+h)/2; if((UINT_PTR)v[m]<(UINT_PTR)q) l=m+1; else h=m; } if(l<n&&v[l]==q) setst(w,i,LVIS_SELECTED,LVIS_SELECTED); if(q==fi){ setst(w,i,LVIS_FOCUSED,LVIS_FOCUSED);
#if EV_VER!=15
  SendMessageW(w->list,LVM_ENSUREVISIBLE,i,0);
#endif
  } if(q==ai) SendMessageW(w->list,LVM_SETSELECTIONMARK,0,i); } mem_free(v); win_status(w); }
static BOOL descfirst(int s){ 
#if EV_VER==15
  if(s>=0x50) return px_desc(s);
#endif
  if(s==S_SIZE) return iv[I_size_descending_first]!=2; if(s==S_DM||s==S_DC||s==S_DA||s==S_RC||s==S_DR) return iv[I_date_descending_first]!=2||s==S_RC||s==S_DR; return s==S_RUNS; }
/* ---- visualizacao ---- */
static int thumbsz(int v){ return v==3?iv[I_extra_large_thumbnail_size]:v==2?iv[I_large_thumbnail_size]:v==1?iv[I_medium_thumbnail_size]:iv[I_thumbnail_size]; }
/* visao gravada: view=0/1 e thumbnail_size, limitado a min/max como no original */
static int savedview(void){ if(!iv[I_view]) return 0; int z=iv[I_thumbnail_size]; if(z<iv[I_min_thumbnail_size]) z=iv[I_min_thumbnail_size]; if(z>iv[I_max_thumbnail_size]) z=iv[I_max_thumbnail_size]; if(z<1) z=1; iv[I_thumbnail_size]=z; return z==iv[I_medium_thumbnail_size]?1:z==iv[I_large_thumbnail_size]?2:z==iv[I_extra_large_thumbnail_size]?3:4; }
static void gridset(Win *w);
static void setview(Win *w,int v){ w->view=v; if(v) iv[I_thumbnail_size]=thumbsz(v); if(w->il){ SendMessageW(w->list,LVM_SETIMAGELIST,LVSIL_NORMAL,0); ImageList_Destroy(w->il); w->il=0; } SetWindowLongPtrW(w->list,GWL_STYLE,(GetWindowLongPtrW(w->list,GWL_STYLE)&~LVS_TYPEMASK)|(v?LVS_ICON:LVS_REPORT)); if(v){ int z=S(thumbsz(v)); w->il=ImageList_Create(z,z,ILC_COLOR32|ILC_MASK,1,1); SendMessageW(w->list,LVM_SETIMAGELIST,LVSIL_NORMAL,(LPARAM)w->il); w->sp=0; gridset(w); } InvalidateRect(w->list,0,TRUE); }
#if EV_VER==15
#include "vista15.h"
#else
#define vi_alterna(w,c) FALSE
#endif
/* ---- acoes ---- */
static void ran(Item *i){ WBuf b={0}; item_full(i,&b); if(iv[I_run_history_enabled]){ hist_add(&rhist,&nrhist,b.p); int k=hist_find(rhist,nrhist,b.p); i->runs=rhist[k].count; i->dr=rhist[k].date; } wb_free(&b); }
static BOOL run_custom(const WCHAR *cmd,const WCHAR *full,const WCHAR *path,HWND h){ if(!*cmd) return FALSE; const WCHAR *p=cmd; if(!wncmpi_ascii(p,L"$exec(",6)) p+=6; WBuf b={0}; for(;*p&&!(p[0]==')'&&!p[1]&&cmd[0]=='$');p++){ if(p[0]=='%'&&(p[1]=='1'||p[1]=='s')){ wb_str(&b,full); p++; } else if(!wncmpi_ascii(p,L"$parent(%1)",11)){ wb_str(&b,path); p+=10; } else wb_chr(&b,*p); } if(!b.p) return FALSE; STARTUPINFOW s={sizeof s}; PROCESS_INFORMATION pi; BOOL ok=CreateProcessW(0,b.p,0,0,FALSE,0,0,path,&s,&pi); if(ok){ CloseHandle(pi.hThread); CloseHandle(pi.hProcess); } else MessageBoxW(h,b.p,T(0),MB_ICONERROR); wb_free(&b); return TRUE; }
void item_open(Item *i,HWND h){ WBuf f={0},p={0}; item_full(i,&f); item_path(i,&p); if(!p.p) wb_str(&p,L""); if(i->root&&f.n==2) wb_chr(&f,'\\'); if(!run_custom(isv[i->folder?I_open_folder_command2:I_open_file_command2],f.p,p.p,h)) ShellExecuteW(h,0,f.p,0,p.p,SW_SHOWNORMAL); ran(i); wb_free(&f); wb_free(&p); }
static void each_open(Win *w,int what){ int n=selcount(w); if(!n) return; int lim=iv[I_open_many_files_warning_threshold]; if(lim&&n>lim){ WCHAR *m=wfmt(T(169),n); int r=MessageBoxW(w->h,m,T(0),MB_YESNO|MB_ICONQUESTION); mem_free(m); if(r!=IDYES) return; } remember(w); for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;){ Item *x=w->r.v[i]; WBuf f={0},p={0}; item_full(x,&f); item_path(x,&p); if(!p.p) wb_str(&p,L""); if(what==0) item_open(x,w->h); else if(what==1){ if(!run_custom(isv[I_open_path_command2],f.p,p.p,w->h)){ PIDLIST_ABSOLUTE id=ILCreateFromPathW(f.p); if(id){ SHOpenFolderAndSelectItems(id,0,0,0); ILFree(id); } else ShellExecuteW(w->h,0,p.p,0,0,SW_SHOWNORMAL); } ran(x); } else if(what==2) ShellExecuteW(w->h,L"explore",x->folder?f.p:p.p,0,0,SW_SHOWNORMAL); else if(what==3) ShellExecuteW(w->h,L"explore",p.p,0,0,SW_SHOWNORMAL); wb_free(&f); wb_free(&p); } if(iv[I_close_on_execute]) PostMessageW(w->h,WM_CLOSE,0,0); }
static void copy_sel(Win *w,int what){ remember(w); WBuf b={0}; int q=iv[I_double_quote_copy_as_path]&&what!=0,c=0; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;c++){ if(c) wb_str(&b,L"\r\n"); Item *x=w->r.v[i]; if(q) wb_chr(&b,'"'); if(what==0) wb_add(&b,x->name,x->len); else if(what==1) item_path(x,&b); else { item_full(x,&b); if(x->folder&&iv[I_copy_path_folder_append_backslash]) wb_chr(&b,'\\'); } if(q) wb_chr(&b,'"'); } if(b.p) copy_text(w->h,b.p); wb_free(&b); }
static WCHAR *sel_multi(Win *w){ WBuf b={0}; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;){ item_full(w->r.v[i],&b); wb_chr(&b,0); } wb_chr(&b,0); return b.p; }
static void copy_files(Win *w,BOOL cut){ if(!selcount(w)) return; WCHAR *l=sel_multi(w); int n=0; while(l[n]||l[n+1]) n++; n+=2; HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,sizeof(DROPFILES)+n*2); DROPFILES *d=GlobalLock(g); ZeroMemory(d,sizeof *d); d->pFiles=sizeof *d; d->fWide=TRUE; CopyMemory(d+1,l,n*2); GlobalUnlock(g); mem_free(l); if(!OpenClipboard(w->h)){ GlobalFree(g); return; } EmptyClipboard(); SetClipboardData(CF_HDROP,g); HGLOBAL e=GlobalAlloc(GMEM_MOVEABLE,4); *(DWORD*)GlobalLock(e)=cut?DROPEFFECT_MOVE:DROPEFFECT_COPY|DROPEFFECT_LINK; GlobalUnlock(e); SetClipboardData(RegisterClipboardFormatW(CFSTR_PREFERREDDROPEFFECT),e); WBuf b={0}; int c=0; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;c++){ if(c) wb_str(&b,L"\r\n"); item_full(w->r.v[i],&b); } int m=(b.n+1)*2; HGLOBAL t=GlobalAlloc(GMEM_MOVEABLE,m); CopyMemory(GlobalLock(t),b.p,m); GlobalUnlock(t); SetClipboardData(CF_UNICODETEXT,t); wb_free(&b); CloseClipboard(); }
static void shop(Win *w,UINT f,FILEOP_FLAGS fl,const WCHAR *to){ if(!selcount(w)) return; SHFILEOPSTRUCTW s={0}; WCHAR *l=sel_multi(w); WCHAR *t=0; if(to){ t=mem_zalloc((wlen(to)+2)*2); lstrcpyW(t,to); } s.hwnd=w->h; s.wFunc=f; s.pFrom=l; s.pTo=t; s.fFlags=fl; SHFileOperationW(&s); mem_free(l); mem_free(t); }
static BOOL ren_multi(Win *w,int m){ int n=0,k=selcount(w); if(m==1&&k<2) return FALSE; WCHAR **f=mem_alloc((k+1)*sizeof *f); for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n&&n<k;){ WBuf b={0}; item_full(w->r.v[i],&b); f[n++]=b.p; } dlg_rename(w,m,f,n); while(n) mem_free(f[--n]); mem_free(f); return TRUE; }
static void rename_sel(Win *w){ if(!iv[I_allow_rename]||ren_multi(w,1)) return; int i=nextsel(w,-1); if(i<0) i=focused(w); if(i<0) return; SetFocus(w->list); SendMessageW(w->list,LVM_EDITLABELW,i,0); }
static BOOL do_rename(Win *w,int i,const WCHAR *nn){ if(i<0||i>=w->r.n||!nn||!*nn) return FALSE; Item *x=w->r.v[i]; if(!lstrcmpW(x->name,nn)) return FALSE; WBuf a={0},b={0}; item_full(x,&a); if(x->parent){ item_path(x,&b); if(b.p[b.n-1]!='\\') wb_chr(&b,'\\'); } wb_str(&b,nn); wb_chr(&a,0); wb_chr(&b,0); SHFILEOPSTRUCTW s={0}; s.hwnd=w->h; s.wFunc=FO_RENAME; s.pFrom=a.p; s.pTo=b.p; s.fFlags=FOF_ALLOWUNDO; BOOL ok=!SHFileOperationW(&s)&&!s.fAnyOperationsAborted; if(ok){ item_nome(x,nn,wlen(nn));
#if EV_VER==15
    oper15(1,a.p,b.p);
#endif
  } wb_free(&a); wb_free(&b); return ok; }
static void props(Win *w){ Item *i=selitem(w); if(!i) return; WBuf f={0}; item_full(i,&f); SHObjectProperties(w->h,SHOP_FILEPATH,f.p,0); wb_free(&f); }
WCHAR *pick_folder(HWND h,int title){ BROWSEINFOW b={0}; b.hwndOwner=h; b.lpszTitle=T(title); b.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE; PIDLIST_ABSOLUTE id=SHBrowseForFolderW(&b); WCHAR *r=0; if(id){ WCHAR p[MAX_PATH]; if(SHGetPathFromIDListW(id,p)) r=wdup(p); ILFree(id); } return r; }
static void do_export(Win *w){ WBuf f={0}; static const WCHAR *E[4]={L"*.csv",L"*.efu",L"*.txt",L"*.*"}; const WCHAR *N[4]={T(532),T(533),T(112),T(113)}; for(int i=0;i<4;i++){ wb_fmt(&f,L"%s (%s)",N[i],E[i]); wb_chr(&f,0); wb_str(&f,E[i]); wb_chr(&f,0); } wb_chr(&f,0); WCHAR fn[1024]=L""; OPENFILENAMEW o={0}; o.lStructSize=sizeof o; o.hwndOwner=w->h; o.lpstrFilter=f.p; o.lpstrFile=fn; o.nMaxFile=1024; o.lpstrTitle=T(424); int le=iv[I_last_export_type]; o.nFilterIndex=le==1?1:le==2?3:2; o.lpstrDefExt=le==1?L"csv":le==2?L"txt":L"efu"; o.Flags=OFN_OVERWRITEPROMPT|OFN_HIDEREADONLY|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR; if(GetSaveFileNameW(&o)){ int t=o.nFilterIndex==1?1:o.nFilterIndex==3?2:0; iv[I_last_export_type]=t; HCURSOR c=SetCursor(LoadCursorW(0,IDC_WAIT)); if(!export_file(fn,t==1?0:t==2?2:1,&w->r)){ WCHAR *m=wfmt(T(560),fn); MessageBoxW(w->h,m,T(0),MB_ICONERROR); mem_free(m); } SetCursor(c); } wb_free(&f); }
static void rlist_add(const WCHAR *f);
static void open_list(Win *w,const WCHAR *fn){ if(EV_VER==15&&fn) rlist_add(fn); Db *n=0; if(fn){ n=mem_zalloc(sizeof *n); if(efu_load(n,fn,0)<0){ WCHAR *m=wfmt(L"%s\n%s",T(828),fn); MessageBoxW(w->h,m,T(0),MB_ICONERROR); mem_free(m); mem_free(n); return; } } SendMessageW(w->list,LVM_SETITEMCOUNT,0,0); w->r.n=0; mem_free(w->flist); w->flist=fn?wdup(fn):0; w->fdb=n; if(w->net){ Etp *e=w->net; w->net=0; etp_free(e); } win_apply(w); }
static void ask_list(Win *w){ WCHAR fn[1024]=L""; WBuf f={0}; wb_fmt(&f,L"%s (*.efu)",T(909)); wb_chr(&f,0); wb_str(&f,L"*.efu"); wb_chr(&f,0); wb_fmt(&f,L"%s (*.*)",T(113)); wb_chr(&f,0); wb_str(&f,L"*.*"); wb_chr(&f,0); wb_chr(&f,0); OPENFILENAMEW o={0}; o.lStructSize=sizeof o; o.hwndOwner=w->h; o.lpstrFilter=f.p; o.lpstrFile=fn; o.nMaxFile=1024; o.lpstrTitle=T(531); o.Flags=OFN_FILEMUSTEXIST|OFN_HIDEREADONLY|OFN_NOCHANGEDIR; if(GetOpenFileNameW(&o)) open_list(w,fn); wb_free(&f); }
#if EV_VER==15
static void cols_from(Win *w,const WCHAR *l,BOOL soma){ if(!l||!*l) return; int v[NCOL],n=0; for(const WCHAR *p=l;*p;){ const WCHAR *e=p; while(*e&&*e!=';') e++; WCHAR *t=wndup(p,(int)(e-p)); for(int i=0;i<NCOL;i++) if(!lstrcmpiW(col_en(i),t)&&n<NCOL) v[n++]=i; mem_free(t); p=*e?e+1:e; } if(!n) return; cols_save(w); int k=0; if(!soma){ for(int i=0;i<NCOL;i++) cols[i].vis=0; for(int i=0;i<n;i++){ cols[v[i]].vis=1; cols[v[i]].pos=k++; } } else { for(int i=0;i<NCOL;i++) if(cols[i].vis&&cols[i].pos>=k) k=cols[i].pos+1; for(int i=0;i<n;i++) if(!cols[v[i]].vis){ cols[v[i]].vis=1; cols[v[i]].pos=k++; } } cols_make(w); }
static void sort_nm(Win *w,const WCHAR *s,BOOL desc){ int c=s&&*s?col_named(s,wlen(s)):-1; if(c>=0&&(c=col_key(c))>=0) setsort(w,c,!desc); }
static void filter_on(Win *w,int i){ if(i<0||i>=nfilters) return; w->filter=i; w->fz=!i; fil_one(w,i); if(w->filt) SendMessageW(w->filt,CB_SETCURSEL,i,0); snap(w); win_apply(w); }
#else
static void filter_on(Win *w,int i){ w->filter=i; if(w->filt) SendMessageW(w->filt,CB_SETCURSEL,i,0); win_apply(w); }
#endif
void sort_reset15(Win *w){ if(!iv[I_always_keep_sort]) setsort(w,S_NAME,1); }
void filter_new(Win *w,Filter *f){ ZeroMemory(f,sizeof *f); f->name=wdup(L""); f->search=wdup(w?w->search:L""); f->macro=wdup(L""); f->columns=wdup(L""); f->sort=wdup(L""); f->view=-1; if(w){ f->mcase=w->o.mcase; f->mword=w->o.mword; f->mpath=w->o.mpath; f->mdia=w->o.mdia; f->regex=w->o.regex; f->mpre=w->o.mpre; f->msuf=w->o.msuf; f->npunc=w->o.npunc; f->nspace=w->o.nspace; if(EV_VER==15) f->name=wdup(w->search); } }
static void bmark_open(Win *w,Bookmark *b){
#if EV_VER==15
  if(b>=marks&&b<marks+nmarks) w->bmi=(int)(b-marks)+1;
  if(b->mpre>=0) w->o.mpre=b->mpre; if(b->msuf>=0) w->o.msuf=b->msuf; if(b->npunc>=0) w->o.npunc=b->npunc; if(b->nspace>=0) w->o.nspace=b->nspace; cols_from(w,b->columns,FALSE);
#endif
   if(b->view>=0){ int v=!b->view?0:b->view>=iv[I_extra_large_thumbnail_size]?3:b->view>=iv[I_large_thumbnail_size]?2:1; if(v!=w->view) setview(w,v); } if(b->mcase>=0) w->o.mcase=b->mcase; if(b->mword>=0) w->o.mword=b->mword; if(b->mpath>=0) w->o.mpath=b->mpath; if(b->mdia>=0) w->o.mdia=b->mdia; if(b->regex>=0) w->o.regex=b->regex; if(b->filter){ w->filter=0; for(int i=0;i<nfilters;i++) if(!lstrcmpiW(filters[i].name,b->filter)) w->filter=i; if(w->filt) SendMessageW(w->filt,CB_SETCURSEL,w->filter,0); } if(b->index==1&&b->flist&&*b->flist) open_list(w,b->flist); if(b->index==2&&b->host&&*b->host) etp_connect(w,b->host,b->link); if(!b->index&&w->net) etp_local(w); if(b->sort) for(int c=0;c<S_N;c++){ static const WCHAR *N[S_N]={L"Name",L"Path",L"Size",L"Extension",L"Type",L"Date Modified",L"Date Created",L"Attributes",L"File List Filename",L"Run Count",L"Date Recently Changed",L"Date Accessed",L"Date Run"}; if(!wcmpi_ascii(N[c],b->sort)) setsort(w,c,b->desc!=1); } if(b->search) win_set_search(w,b->search); else win_apply(w); }
void bmark_new(Win *w,Bookmark *b){ ZeroMemory(b,sizeof *b); b->name=wdup(w?w->search:L""); b->search=wdup(b->name); b->flist=wdup(w&&w->flist?w->flist:L""); b->host=wdup(L""); b->macro=wdup(L""); if(!w) return; b->mcase=w->o.mcase; b->mword=w->o.mword; b->mpath=w->o.mpath; b->mdia=w->o.mdia; b->regex=w->o.regex; b->mpre=w->o.mpre; b->msuf=w->o.msuf; b->npunc=w->o.npunc; b->nspace=w->o.nspace; b->folder=wdup(L""); b->icon=wdup(L""); if(EV_VER==15&&!w->flist){ b->flist=0; } b->sort=wdup(w->sort<S_N?SORTN[w->sort]:L"Name"); b->desc=!w->asc; b->filter=wdup(w->filter<nfilters?filters[w->filter].name:L""); b->index=w->flist!=0; b->view=w->view?thumbsz(w->view):0; }
static void bmark_add(Win *w){ Bookmark b; bmark_new(w,&b); if(dlg_mark_edit(w->h,&b)){ marks=mem_realloc(marks,(nmarks+1)*sizeof *marks); marks[nmarks++]=b; marks_save(); } }
/* ---- menus ---- */
#define SEP 0
static void mi(HMENU m,int id,int t,int fl){ AppendMenuW(m,fl|(id?MF_STRING:MF_SEPARATOR),id,id?T(t):0); }
static WCHAR *keytext(int id){ if(EV_VER==15) id=id==0x9d96?0x9c4e:id==0x9d31?0x9c71:id; for(int i=0;i<nkeys;i++) if(keys[i].cmd==id&&keys[i].vk&&!(EV_VER==15&&(keys[i].mod&0x10))){ WBuf b={0}; if(keys[i].mod&1) wb_str(&b,L"Ctrl+"); if(keys[i].mod&2) wb_str(&b,L"Alt+"); if(keys[i].mod&4) wb_str(&b,L"Shift+"); int v=keys[i].vk; if(v==VK_ADD) wb_str(&b,L"+"); else if(v==VK_SUBTRACT) wb_str(&b,L"-"); else { WCHAR n[64]; UINT sc=MapVirtualKeyW(v,0); LONG lp=sc<<16; if(v==VK_LEFT||v==VK_RIGHT||v==VK_UP||v==VK_DOWN||v==VK_HOME||v==VK_END||v==VK_PRIOR||v==VK_NEXT||v==VK_INSERT||v==VK_DELETE) lp|=1<<24; if(!GetKeyNameTextW(lp,n,64)) lstrcpyW(n,L"?"); if(!n[1]) CharUpperW(n); wb_str(&b,n); } return b.p; } return 0; }
static void keys_on(HMENU m){ int n=GetMenuItemCount(m); for(int i=0;i<n;i++){ HMENU s=GetSubMenu(m,i); if(s){ keys_on(s); continue; } UINT id=GetMenuItemID(m,i); if(!id||id==(UINT)-1) continue; WCHAR *k=keytext(id); if(!k&&EV_VER==15&&(id==0x9dcd||id==0x9dcc)) k=keytext(id==0x9dcd?0xa02c:0xa02e); if(!k) continue; WCHAR t[300]; GetMenuStringW(m,i,t,300,MF_BYPOSITION); WCHAR *z=wfmt(L"%s\t%s",t,k); MENUITEMINFOW q={sizeof q}; q.fMask=MIIM_STRING; q.dwTypeData=z; SetMenuItemInfoW(m,i,TRUE,&q); mem_free(z); mem_free(k); } }
static HMENU sub(HMENU m,int t){ HMENU s=CreatePopupMenu(); AppendMenuW(m,MF_POPUP,(UINT_PTR)s,T(t)); return s; }
static const struct { int c,id,t; } SO[13]={{S_NAME,0xa154,101},{S_PATH,0xa155,102},{S_SIZE,0xa156,103},{S_EXT,0xa157,348},{S_TYPE,0xa158,349},{S_DM,0xa159,159},{S_DC,0xa15a,160},{S_DA,0xa15f,161},{S_ATTR,0xa15b,162},{S_RC,0xa15e,1165},{S_RUNS,0xa15d,1164},{S_DR,0xa160,1228},{S_FLIST,0xa15c,1126}};
static void item_menu(Win *w,HMENU m,BOOL ctx){ int all=1; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;) if(!w->r.v[i]->folder) all=0; mi(m,0xa028,168,0); if(iv[I_show_open_path]) mi(m,0xa02b,167,0); if(iv[I_show_explore]==1&&all) mi(m,0xa029,166,0); if(iv[I_show_explore_path]==1) mi(m,0xa02a,165,0); if(iv[I_show_copy_name]==1) mi(m,0xa033,1523,0); if(iv[I_show_copy_path]==1) mi(m,0xa030,163,0); if(iv[I_show_copy_full_name]) mi(m,0xa02f,164,0); mi(m,0,0,0); if(iv[I_run_history_enabled]){ mi(m,0xa06c,1184,0); mi(m,0,0,0); }
#if EV_VER==15
  if(ctx) omit_menu(w,m);
#endif
  if(!ctx) mi(m,0xa069,927,0); if(iv[I_allow_delete]) mi(m,0xa02c,624,0); if(iv[I_allow_rename]) mi(m,0xa02e,626,0); if(!ctx) mi(m,0xa031,628,0); mi(m,0,0,0); mi(m,0xa068,621,0); if(!ctx) mi(m,0,0,0); }
#define GR (MF_GRAYED|MF_DISABLED)
#define RD(x) ((x)?0x208:0x200) /* MFT_RADIOCHECK e marcado */
static UINT colbrk(HMENU m){ int k=iv[I_menu_items_per_column],n=GetMenuItemCount(m); return k&&n>0&&!(n%k)?MF_MENUBARBREAK:0; }
/* FUN_004b1c50: com menu_folders o nome vira submenus separados por menu_folder_separator */
static void mname(HMENU m,int id,const WCHAR *n,UINT fl,int key){ WCHAR *t=wdup(n),*p=t; if(iv[I_menu_folders]){ const WCHAR *sp=*isv[I_menu_folder_separator]?isv[I_menu_folder_separator]:L"\\"; int L=wlen(sp); for(WCHAR *q=t;*q&&*q!='\t';){ if(wncmpi_ascii(q,sp,L)){ q++; continue; } *q=0; HMENU s=0; int c=GetMenuItemCount(m); for(int i=0;i<c&&!s;i++){ WCHAR z[300]; HMENU y=GetSubMenu(m,i); if(y&&GetMenuStringW(m,i,z,300,MF_BYPOSITION)&&!lstrcmpiW(z,p)) s=y; } if(!s){ s=CreatePopupMenu(); AppendMenuW(m,MF_POPUP,(UINT_PTR)s,p); } m=s; q+=L; p=q; } } WCHAR *k=key?key_name(key):0,*f=k&&*k?wfmt(L"%s\t%s",p,k):wdup(p); AppendMenuW(m,MF_STRING|fl,id,f); mem_free(f); mem_free(k); mem_free(t); }
static BOOL can_paste(Win *w){ if(!IsClipboardFormatAvailable(CF_HDROP)) return FALSE; int f=focused(w); if(f>=0&&f<w->r.n) return TRUE; Item *i=selcount(w)==1?selitem(w):0; return i&&i->folder; }
static void url(const WCHAR *u); static void fonts_set(Win *w); static void goback(Win *w,int i);
#if EV_VER==15
#define hist_go(w,i) goback(w,i)
#include "cab15.h"
#include "menus15.h"
static int textw(HDC d,const WCHAR *t,int n); static BOOL drop_match(const WCHAR *t,const WCHAR *q);
#include "paineis15.h"
#include "modvis15.h"
static void home_opts(Win *w,BOOL all); static int sortid(const WCHAR *s);
#include "abas15.h"
#include "sessao15.h"
static void menu_fill(Win *w,HMENU m,int k){ while(DeleteMenu(m,0,MF_BYPOSITION)); menu_fill15(w,m,k); }
#else
static void menu_fill(Win *w,HMENU m,int k){ while(DeleteMenu(m,0,MF_BYPOSITION)); int sel=selcount(w); UINT g=sel?0:GR; HMENU s; switch(k){
 case 0: mi(m,0x9c4a,135,0); mi(m,0x9c4e,841,0); mi(m,0x9c4f,843,w->flist?0:GR); mi(m,0x9c4b,136,0); mi(m,0,0,0); mi(m,0x9c4c,356,0); mi(m,0,0,0); if(sel) item_menu(w,m,FALSE); mi(m,0x9c4d,710,0); break;
 case 1: { int cu=iv[I_allow_cut],cp=iv[I_allow_copy]; if(cu) mi(m,0x9c54,137,g); if(cp) mi(m,0x9c55,138,g); if(iv[I_allow_paste]) mi(m,0x9c56,139,can_paste(w)?0:GR); mi(m,0,0,0); if(cp) mi(m,0x9c9c,1561,g); if(cu) mi(m,0x9c9d,1563,g); if(cu||cp) mi(m,0,0,0); mi(m,0x9c57,140,0); mi(m,0x9c5d,141,0); if(cu||cp){ mi(m,0,0,0); s=sub(m,1581); if(cp) mi(s,0x9c9e,1583,g); if(cu) mi(s,0x9c9f,1585,g); } break; }
 case 2: mi(m,0x9c63,939,w->filt?MF_CHECKED:0); mi(m,0x9c77,1310,w->prev?MF_CHECKED:0); mi(m,0x9c67,1004,w->stat?MF_CHECKED:0); mi(m,0,0,0); mi(m,0x9c76,1246,RD(w->view==3)); mi(m,0x9c75,1244,RD(w->view==2)); mi(m,0x9c74,1242,RD(w->view==1)); mi(m,0x9c73,1240,RD(!w->view)); mi(m,0,0,0); s=sub(m,538); mi(s,0x9c6d,542,0); mi(s,0x9c6e,544,0); mi(s,0x9c6f,546,0); mi(s,0x9c6c,540,0); s=sub(m,142); mi(s,0x9c5e,143,0); mi(s,0x9c5f,144,0); mi(s,0,0,0); mi(s,0x9c60,145,0); mi(m,0,0,0); s=sub(m,941); for(int i=0;i<13;i++) if(iv[I_run_history_enabled]||(i!=10&&i!=11)||cols[SO[i].c].vis) mi(s,SO[i].id,SO[i].t,RD(SO[i].c==w->sort)); mi(s,0,0,0); mi(s,0x9c65,943,RD(w->asc)); mi(s,0x9c66,944,RD(!w->asc)); s=sub(m,1014); if(iv[I_search_history_enabled]){ mi(s,0x9c68,1016,w->iback>0?0:GR); mi(s,0x9c69,1018,w->iback+1<w->nback?0:GR); } mi(s,0x9c71,1224,0); if(iv[I_search_history_enabled]) mi(s,0x9c78,1357,0); mi(m,0x9c64,630,0); mi(m,0,0,0); s=sub(m,1131); mi(s,0x9c6a,1133,RD(!w->ontop)); mi(s,0x9c6b,1135,RD(w->ontop==1)); mi(s,0x9c70,1137,RD(w->ontop==2)); break;
 case 3: mi(m,0x9c7c,146,w->o.mcase?MF_CHECKED:0); mi(m,0x9c7d,147,(w->o.mword?MF_CHECKED:0)|(w->o.regex?GR:0)); mi(m,0x9c7e,148,w->o.mpath?MF_CHECKED:0); mi(m,0x9c82,548,(w->o.mdia?MF_CHECKED:0)|(w->o.regex?GR:0)); mi(m,0,0,0); mi(m,0x9c7f,149,w->o.regex?MF_CHECKED:0); mi(m,0x9c85,1397,0); mi(m,0,0,0); mi(m,0x9c83,949,0); mi(m,0x9c84,951,0); mi(m,0,0,0); for(int i=0;i<nfilters&&i<1000;i++) mname(m,45000+i,filter_name(i),RD(i==w->filter)|colbrk(m),filters[i].key); break;
 case 4: mi(m,0x9c9a,653,0); mi(m,0x9c9b,655,0); if(nmarks) mi(m,0,0,0); for(int i=0;i<nmarks;i++) mname(m,44000+i,marks[i].name,colbrk(m),marks[i].key); break;
 case 5:
  mi(m,0x9c88,152,0); mi(m,0x9c89,153,w->net?0:GR);
  mi(m,0x9c8c,725,0); mi(m,0,0,0); mi(m,0x9c8a,154,0); break;
 case 6: mi(m,0x9c90,155,0); mi(m,0x9c94,471,0); mi(m,0x9c96,929,0); mi(m,0x9c95,562,0); mi(m,0,0,0); mi(m,0x9c91,156,0); mi(m,0x9c92,157,0); mi(m,0x9c97,1519,0); mi(m,0,0,0); mi(m,0x9c93,158,0); break; } keys_on(m); }
#endif
#if EV_VER==15
static HMENU menubar(void){ static const int N[9]={121,122,469,123,-1,-2,651,124,125}; HMENU m=CreateMenu(); for(int i=0;i<9;i++) if(N[i]<0){ HMENU q=CreatePopupMenu(); AppendMenuW(m,MF_POPUP,(UINT_PTR)q,N[i]==-1?L"&Index":L"Hi&story"); } else sub(m,N[i]); return m; }
#define NMENU 9
#else
static HMENU menubar(void){ static const int N[7]={121,122,469,123,651,124,125}; HMENU m=CreateMenu(); for(int i=0;i<7;i++) sub(m,N[i]); return m; }
#define NMENU 7
#endif
/* ---- menu de contexto do shell ---- */
static const GUID I_ISF={0x000214E6,0,0,{0xC0,0,0,0,0,0,0,0x46}},I_ICM={0x000214e4,0,0,{0xC0,0,0,0,0,0,0,0x46}},I_IDO={0x0000010e,0,0,{0xC0,0,0,0,0,0,0,0x46}};
static void *uiobj(Win *w,const GUID *g){ Item *f=selitem(w); if(!f) return 0; Item *pa=f->parent; int n=selcount(w),k=0; PCUITEMID_CHILD *v=mem_zalloc((n+1)*sizeof *v); IShellFolder *sf=0; void *o=0; WBuf b={0}; PIDLIST_ABSOLUTE *own=mem_zalloc((n+1)*sizeof *own); for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n&&k<n;){ Item *x=w->r.v[i]; if(x->parent!=pa) continue; b.n=0; item_full(x,&b); if(!x->parent&&b.n==2) wb_chr(&b,'\\'); own[k]=ILCreateFromPathW(b.p); if(!own[k]) continue; v[k]=(PCUITEMID_CHILD)ILFindLastID(own[k]); k++; } if(k){ PCUITEMID_CHILD t; if(SUCCEEDED(SHBindToParent(own[0],&I_ISF,(void**)&sf,&t))){ if(FAILED(sf->lpVtbl->GetUIObjectOf(sf,w->h,k,v,g,0,&o))) o=0; sf->lpVtbl->Release(sf); } } for(int i=0;i<k;i++) ILFree(own[i]); mem_free(own); mem_free(v); wb_free(&b); return o; }
static IContextMenu2 *cm2; static const GUID I_ICM2={0x000214f4,0,0,{0xC0,0,0,0,0,0,0,0x46}};
static void ctx_menu(Win *w,int x,int y){ if(!selcount(w)||!iv[I_allow_context_menu]) return; remember(w); HMENU m=CreatePopupMenu(); IContextMenu *cm=iv[I_context_menu_shell_extensions]?uiobj(w,&I_ICM):0; HMENU own=CreatePopupMenu(); if(cm&&SUCCEEDED(cm->lpVtbl->QueryContextMenu(cm,m,0,1,0x7fff,(iv[I_allow_rename]?CMF_CANRENAME:0)|(GetKeyState(VK_SHIFT)<0?CMF_EXTENDEDVERBS:0)))){ cm->lpVtbl->QueryInterface(cm,&I_ICM2,(void**)&cm2); int at=1; InsertMenuW(m,at++,MF_BYPOSITION|MF_STRING,0xa02b,T(167)); InsertMenuW(m,at++,MF_BYPOSITION|MF_STRING,0xa02f,T(164)); InsertMenuW(m,at++,MF_BYPOSITION|MF_SEPARATOR,0,0); if(iv[I_run_history_enabled]){ InsertMenuW(m,at++,MF_BYPOSITION|MF_STRING,0xa06c,T(1184)); InsertMenuW(m,at++,MF_BYPOSITION|MF_SEPARATOR,0,0); } } else item_menu(w,m,TRUE); DestroyMenu(own); int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y,0,w->h,0); if(id>=0x9000) win_cmd(w,id); else if(id>0&&cm){ WCHAR vb[64]=L""; cm->lpVtbl->GetCommandString(cm,id-1,GCS_VERBW,0,(char*)vb,64); if(!lstrcmpiW(vb,L"rename")) rename_sel(w); else { CMINVOKECOMMANDINFO c={0}; c.cbSize=sizeof c; c.hwnd=w->h; c.lpVerb=(LPCSTR)(ULONG_PTR)(id-1); c.nShow=SW_SHOWNORMAL; cm->lpVtbl->InvokeCommand(cm,&c); if(!lstrcmpiW(vb,L"open")&&selitem(w)) ran(selitem(w)); } } if(cm2){ cm2->lpVtbl->Release(cm2); cm2=0; } if(cm) cm->lpVtbl->Release(cm); DestroyMenu(m); }
/* origem de arrastar e soltar */
typedef struct { IDropSourceVtbl *v; LONG r; } DSrc; static HRESULT STDMETHODCALLTYPE ds_qi(IDropSource *t,REFIID i,void **o){ *o=t; (void)i; return S_OK; } static ULONG STDMETHODCALLTYPE ds_ar(IDropSource *t){ (void)t; return 1; } static HRESULT STDMETHODCALLTYPE ds_q(IDropSource *t,BOOL e,DWORD k){ (void)t; return e?DRAGDROP_S_CANCEL:(k&(MK_LBUTTON|MK_RBUTTON))?S_OK:DRAGDROP_S_DROP; } static HRESULT STDMETHODCALLTYPE ds_g(IDropSource *t,DWORD e){ (void)t; (void)e; return DRAGDROP_S_USEDEFAULTCURSORS; }
static void drag_solta(void *o){ static IDropSourceVtbl v; v.QueryInterface=ds_qi; v.AddRef=ds_ar; v.Release=ds_ar; v.QueryContinueDrag=ds_q; v.GiveFeedback=ds_g; DSrc s={&v,1}; IDataObject *d=o; DWORD e; DoDragDrop(d,(IDropSource*)&s,DROPEFFECT_COPY|DROPEFFECT_MOVE|DROPEFFECT_LINK,&e); d->lpVtbl->Release(d); }
static void drag(Win *w){ if(!iv[I_allow_drag_drop]) return; void *d=uiobj(w,&I_IDO); if(d) drag_solta(d); }
/* ---- comandos ---- */
static void selall(Win *w,int inv){ if(!inv){ setst(w,-1,LVIS_SELECTED,LVIS_SELECTED); return; } for(int i=0;i<w->r.n;i++){ UINT s=(UINT)SendMessageW(w->list,LVM_GETITEMSTATE,i,LVIS_SELECTED); setst(w,i,s?0:LVIS_SELECTED,LVIS_SELECTED); } }
static void ontop(Win *w,int v){ w->ontop=v; SetWindowPos(w->h,v==1||(v==2&&*w->search)?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); }
static void full_off(Win *w){ if(!w->full) return; w->full=0;
#if EV_VER==15
  menu_make(w); if(0)
#endif
  SetMenu(w->h,w->mbar); SetWindowLongPtrW(w->h,GWL_STYLE,GetWindowLongPtrW(w->h,GWL_STYLE)|0xc40000); }
static void fullscreen(Win *w){ if(!w->full){ w->fzoom=IsZoomed(w->h); ShowWindow(w->h,SW_SHOWNORMAL); GetWindowRect(w->h,&w->frc); w->full=1; w->mbar=GetMenu(w->h); SetMenu(w->h,0);
#if EV_VER==15
  w->mbar=w->mm; menu_make(w);
#endif
  SetWindowLongPtrW(w->h,GWL_STYLE,GetWindowLongPtrW(w->h,GWL_STYLE)&~0xc40000); MONITORINFO m={sizeof m}; GetMonitorInfoW(MonitorFromWindow(w->h,MONITOR_DEFAULTTOPRIMARY),&m); SetWindowPos(w->h,0,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED); }
  else { ShowWindow(w->h,SW_SHOWNORMAL); full_off(w); SetWindowPos(w->h,0,w->frc.left,w->frc.top,w->frc.right-w->frc.left,w->frc.bottom-w->frc.top,SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED); if(w->fzoom) ShowWindow(w->h,SW_SHOWMAXIMIZED); } ShowWindow(w->h,SW_SHOW); }
static void colfit(Win *w){ int o[NCOL],n=colorder(o),x=0; RECT r; if(w->view) return; cols_save(w); GetWindowRect(w->list,&r); int d=r.right-r.left-GetSystemMetrics(SM_CXVSCROLL),q[NCOL]; if(d<0) d=0; for(int i=0;i<n;i++) if(o[i]!=S_NAME&&o[i]!=S_PATH) x+=q[i]=autow(w,o[i]); d-=x; for(int i=0;i<n;i++) if(o[i]==S_PATH){ int p=iv[I_auto_size_path_y]?iv[I_auto_size_path_x]*d/iv[I_auto_size_path_y]:d/2; if(p<96) p=96; q[i]=p; d-=p; } if(d<64) d=64; for(int i=0;i<n;i++) SendMessageW(w->list,LVM_SETCOLUMNWIDTH,i,o[i]==S_NAME?d:q[i]); cols_save(w); }
static void autosize(Win *w,int k){ int sz[3]={iv[I_auto_size_1],iv[I_auto_size_2],iv[I_auto_size_3]},ax=iv[I_auto_size_aspect_ratio_x],ay=iv[I_auto_size_aspect_ratio_y],cw,ch,pv=0; RECT c,r; if(!ax||!ay){ ax=9; ay=7; } GetClientRect(w->h,&c); if(w->prev){ RECT p; GetWindowRect(w->prev,&p); pv=p.right-p.left+S(6); }
  if(k<3){ ch=S(sz[k]<0?0:sz[k]); cw=ax*ch/ay; if(iv[I_auto_size_width_only]) ch=c.bottom; } else { int o[NCOL],n=colorder(o); cols_save(w); cw=GetSystemMetrics(SM_CXVSCROLL)+pv; for(int i=0;i<n;i++) cw+=autow(w,o[i]); ch=ay*cw/ax; }
  RECT a={0,0,cw,ch}; AdjustWindowRectEx(&a,(DWORD)GetWindowLongPtrW(w->h,GWL_STYLE)|(w->full?0xc40000:0),EV_VER!=15,(DWORD)GetWindowLongPtrW(w->h,GWL_EXSTYLE)); cw=a.right-a.left; ch=a.bottom-a.top; if(IsZoomed(w->h)||IsIconic(w->h)) ShowWindow(w->h,SW_SHOWNORMAL); GetWindowRect(w->h,&r); int x=(r.left+r.right)/2-cw/2,y=(r.top+r.bottom)/2-ch/2;
  if(iv[I_bring_into_view]){ RECT q={x,y,x+cw,y+ch}; MONITORINFO m={sizeof m}; GetMonitorInfoW(MonitorFromRect(&q,MONITOR_DEFAULTTOPRIMARY),&m); RECT v=GetWindowLongPtrW(w->h,GWL_EXSTYLE)&WS_EX_TOPMOST?m.rcMonitor:m.rcWork; if(x+cw>v.right) x=v.right-cw; if(y+ch>v.bottom) y=v.bottom-ch; if(x<v.left) x=v.left; if(y<v.top) y=v.top; }
  BOOL fu=w->full; full_off(w); SetWindowPos(w->h,0,x,y,cw,ch,SWP_NOZORDER|SWP_NOACTIVATE|(fu?SWP_FRAMECHANGED:0)); ShowWindow(w->h,SW_SHOW); if(k<3) colfit(w); else { int o[NCOL],n=colorder(o); for(int i=0;i<n;i++) SendMessageW(w->list,LVM_SETCOLUMNWIDTH,i,autow(w,o[i])); cols_save(w); } }
#if EV_VER==15
/* o zoom muda a escala da janela inteira: 22 niveis fixos, larguras gravadas sempre em 100% */
static void filter_make(Win *w);
static const short ZL[]={25,34,42,50,59,67,75,84,92,100,109,117,125,134,142,150,175,200,250,300,400,500};
static void zoomed(int d){ int z=x15("zoom"),n=100; if(d){ int i=0; while(i<21&&ZL[i]<z) i++; if(d<0) n=ZL[i>0?i-1:0]; else n=ZL[i]>z?ZL[i]:ZL[i<21?i+1:21]; } if(n==z) return; Win *cw=curw; for(Win *q=wins;q;q=q->next){ cj_sel(q); cols_save(q); } x15set("zoom",n); zdpi=dpi*n/100;
  for(Win *q=wins;q;q=q->next){ cj_sel(q); fonts_set(q); HFONT ef=fontcfg[1].size||(fontcfg[1].font&&*fontcfg[1].font)?fcfg(1,FALSE):barfont(); SendMessageW(q->edit,WM_SETFONT,(WPARAM)ef,TRUE); q->edh=fonth(ef); if(q->stat) SendMessageW(q->stat,WM_SETFONT,(WPARAM)barfont(),TRUE); if(q->filt){ DestroyWindow(q->filt); q->filt=0; filter_make(q); } cols_make(q); win_layout(q); RedrawWindow(q->h,0,0,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_ERASE); } cj_sel(cw); }
#endif
static void fonts_set(Win *w){ ZeroMemory(w->aw,sizeof w->aw); HFONT a=w->font,b=w->bold; fver++; w->font=fcfg(0,FALSE); w->bold=fcfg(0,TRUE); w->fh=fonth(w->font); { int a=w->fh+S(4),b=GetSystemMetrics(SM_CYSMICON)+S(1); w->rowh=iv[I_listview_item_high]>0?iv[I_listview_item_high]:a>b?a:b; } SendMessageW(w->list,WM_SETFONT,(WPARAM)w->font,TRUE); SendMessageW((HWND)SendMessageW(w->list,LVM_GETHEADER,0,0),WM_SETFONT,(WPARAM)barfont(),TRUE); if(a) DeleteObject(a); if(b) DeleteObject(b); }
#if EV_VER==15
static void zoom_msg(Win *w){ WBuf t={0}; const WCHAR *f=Traw(3512); WCHAR n[12]; wb_fmt(&t,L"%d",x15("zoom")); lstrcpynW(n,t.p,12); t.n=0; for(;*f;f++) if(!wncmpi_ascii(f,L"{{PERCENT}}",11)){ wb_str(&t,n); f+=10; } else wb_chr(&t,*f); win_flash(w,t.p); }
#endif
#if EV_VER==15
#define FVIS w->fvis
#define SVIS w->svis
#else
#define FVIS iv[I_filters_visible]
#define SVIS iv[I_status_bar_visible]
#endif
static void filter_make(Win *w){ if(w->filt&&!FVIS){ DestroyWindow(w->filt); w->filt=0; } else if(!w->filt&&FVIS){ w->filt=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|CBS_DROPDOWNLIST,0,0,0,0,w->bar,(HMENU)ID_FILT,inst,0);
#if EV_VER==15
  theme_ctl(w->filt,dk()?L"DarkMode_CFD":L"Explorer");
  SetWindowSubclass(w->filt,filter_dark_proc,1,0);
#endif
  
#if EV_VER==15
 SendMessageW(w->filt,WM_SETFONT,(WPARAM)barfont(),0); SendMessageW(w->filt,CB_SETITEMHEIGHT,(WPARAM)-1,S(4)+w->edh-GetSystemMetrics(SM_CYEDGE)+2);
#else
 SendMessageW(w->filt,WM_SETFONT,(WPARAM)ui_font(),0); SendMessageW(w->filt,CB_SETITEMHEIGHT,(WPARAM)-1,S(4)+w->edh-GetSystemMetrics(SM_CYEDGE));
#endif
 } if(w->filt){ SendMessageW(w->filt,CB_RESETCONTENT,0,0); for(int i=0;i<nfilters;i++) SendMessageW(w->filt,CB_ADDSTRING,0,(LPARAM)filter_name(i)); SendMessageW(w->filt,CB_SETCURSEL,w->filter,0); } bar_layout(w);
#if EV_VER==15
  lb_fill(w);
#endif
}
static void status_make(Win *w){ if(w->stat&&!SVIS){ DestroyWindow(w->stat); w->stat=0; } else if(!w->stat&&SVIS){ w->stat=CreateWindowExW(0,STATUSCLASSNAMEW,L"",0x56000100,0,0,0,0,w->h,(HMENU)ID_STAT,inst,0); SendMessageW(w->stat,WM_SETFONT,(WPARAM)barfont(),0);
#if EV_VER==15
  SetWindowLongPtrW(w->stat,GWLP_USERDATA,(LONG_PTR)w); ostat=(WNDPROC)SetWindowLongPtrW(w->stat,GWLP_WNDPROC,(LONG_PTR)statproc); theme_ctl(w->stat,dk()?L"":L"Explorer");
#endif
  } win_layout(w); }
#if EV_VER==15
static void preview_make(Win *w){ pan_reg(); Pn *p=pn(w); if(w->prev){ HWND a=p->pv,b=p->pd; w->prev=0; p->pv=p->pd=0; DestroyWindow(a); DestroyWindow(b); } else { p->pv=mkv(L"EVERYTHING_PANE",pvproc,0x56000000,w->h,0x275d); SetWindowTextW(p->pv,Traw(719)); mkx(p->pv,0x277d); p->pd=mkw(L"EVERYTHING_DIVIDER",L"",0x56000000,w->h,0x274f); w->prev=CreateWindowExW(0,L"EVERYTHING_PREVIEW",Traw(719),WS_CHILD|WS_VISIBLE|SS_BITMAP,0,0,0,0,p->pv,(HMENU)0x272a,inst,0); opvc=(WNDPROC)SetWindowLongPtrW(w->prev,GWLP_WNDPROC,(LONG_PTR)pvcproc); if(rtlon(w)){ rtl_ex(p->pv,TRUE); rtl_ex(w->prev,TRUE); } } iv[I_preview_visible]=w->prev!=0; win_layout(w); }
#else
static void preview_make(Win *w){ if(w->prev){ DestroyWindow(w->prev); w->prev=0; } else w->prev=CreateWindowExW(0,L"EVERYTHING_PREVIEW",L"",WS_CHILD|WS_VISIBLE|SS_BITMAP|SS_CENTERIMAGE,0,0,0,0,w->h,(HMENU)0x2725,inst,0); iv[I_preview_visible]=w->prev!=0; win_layout(w); }
#endif
/* miniatura/previa via shell */
typedef struct SIF SIF; typedef struct { HRESULT (STDMETHODCALLTYPE *QI)(SIF*,REFIID,void**); ULONG (STDMETHODCALLTYPE *AR)(SIF*); ULONG (STDMETHODCALLTYPE *RL)(SIF*); HRESULT (STDMETHODCALLTYPE *GetImage)(SIF*,SIZE,int,HBITMAP*); } SIFV; struct SIF { SIFV *v; }; static const GUID I_SIF={0xbcc18b79,0xba16,0x442f,{0x80,0xc4,0x8a,0x59,0xc3,0x0c,0x46,0x3b}};
static HBITMAP thumb(const WCHAR *f,int cx,int cy){ typedef HRESULT (WINAPI *CI)(PCWSTR,void*,REFIID,void**); CI c=(CI)(void*)GetProcAddress(GetModuleHandleW(L"shell32.dll"),"SHCreateItemFromParsingName"); SIF *s=0; HBITMAP b=0; if(c&&SUCCEEDED(c(f,0,&I_SIF,(void**)&s))){ SIZE z={cx,cy<0?-cy:cy}; if(FAILED(s->v->GetImage(s,z,cy<0?8:0,&b))) b=0; s->v->RL(s); } return b; }
static void preview_update(Win *w){ if(!w->prev) return; Item *i=selitem(w); HBITMAP b=0; if(i){ WBuf f={0}; RECT r; item_full(i,&f); GetClientRect(w->prev,&r); if(r.right>8&&r.bottom>8) b=thumb(f.p,r.right,EV_VER==15?-r.bottom:r.bottom); wb_free(&f); } HBITMAP o=(HBITMAP)SendMessageW(w->prev,STM_SETIMAGE,IMAGE_BITMAP,(LPARAM)b); if(o) DeleteObject(o); InvalidateRect(w->prev,0,TRUE); }
/* 004eef70: uma pagina anda as linhas inteiras visiveis menos uma */
static int pagerows(Win *w){ int n=(int)SendMessageW(w->list,LVM_GETCOUNTPERPAGE,0,0)-1; if(w->view){ int c,x,y; RECT r; GetClientRect(w->list,&r); grid(w,&c,&x,&y); n=(r.bottom/y-1)*c; return n<c?c:n; } return n<1?1:n; }
/* item inicial ao entrar na lista: o focado ou o primeiro visivel; so seleciona se nada estiver selecionado (004f8a60, 3) */
static int topitem(Win *w){ if(!w->view) return (int)SendMessageW(w->list,LVM_GETTOPINDEX,0,0); int c,x,y; POINT p={0,0}; grid(w,&c,&x,&y); SendMessageW(w->list,LVM_GETORIGIN,0,(LPARAM)&p); return p.y/y*c; }
static void anda(Win *w,int to,BOOL sel,BOOL limpa,BOOL marca,BOOL alterna){ int n=w->r.n; if(!n) return; salto_para(w); if(limpa&&sel) setst(w,-1,0,LVIS_SELECTED); if(to>=n) to=n-1; if(to<0) to=0; if(marca||SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0)<0) SendMessageW(w->list,LVM_SETSELECTIONMARK,0,to); SendMessageW(w->list,LVM_ENSUREVISIBLE,to,0); setst(w,to,LVIS_FOCUSED,LVIS_FOCUSED); if(sel) setst(w,to,alterna&&SendMessageW(w->list,LVM_GETITEMSTATE,to,LVIS_SELECTED)?0:LVIS_SELECTED,LVIS_SELECTED); }
static void list_enter(Win *w){ int f=focused(w); if(f<0){ if(!w->r.n) return; f=topitem(w); } anda(w,f,selcount(w)==0,FALSE,FALSE,FALSE); }
static void nav(Win *w,int id){ int n=w->r.n,c=1,pg=pagerows(w),g,o; if(!n) return; if(w->view){ int x,y; grid(w,&c,&x,&y); }
  if(GetWindowLongPtrW(w->h,GWL_EXSTYLE)&WS_EX_LAYOUTRTL&&(id>=0xa077||id>=0xa06e||(id>=0xa04c&&id<=0xa04f))) id=id>=0xa077?((id-0xa077)^1)+0xa077:id>=0xa06e?((id-0xa06e)^1)+0xa06e:((id-0xa04c)^1)+0xa04c;
  /* g: 0 move, 1 estende, 2 so o foco, 3 estende somando; o: baixo, cima, pagina acima, pagina abaixo, inicio, fim, esquerda, direita */
  if(id>=0xa077){ g=id>=0xa079?2:0; o=6+((id-0xa077)&1); } else if(id>=0xa06e){ g=id>=0xa070?3:1; o=6+((id-0xa06e)&1); } else if(id>=0xa062){ g=3; o=id-0xa062; } else if(id>=0xa04c){ g=id>=0xa04e?2:0; o=6+((id-0xa04c)&1); } else { g=(id-0xa03a)/6; o=(id-0xa03a)%6; }
#if EV_VER==15
  if(id>=0xa06e&&id<=0xa071&&!w->view){ if(GetFocus()!=w->list) SetFocus(w->list); return; }
#endif
  int f=focused(w),to=0,dir=o==0||o==3||o==7?1:-1; BOOL lim=FALSE,cima=o==1||o==2||o==6; if(GetFocus()!=w->list){ SetFocus(w->list); o=cima||o==5?5:4; }
  if(o==4) to=0; else if(o==5) to=n-1; else if(f<0) to=cima?n-1:0; else switch(o){
    case 0: if(f+c<n) to=f+c; else if(f/c==(n-1)/c) lim=TRUE; else to=n-1; break;
    case 1: if(f-c<0) lim=TRUE; else to=f-c; break;
    case 2: to=f-pg; if(to<0){ if(f/c==0) lim=TRUE; else to=f%c; } break;
    case 3: to=f+pg; if(to>=n){ if(f/c==(n-1)/c) lim=TRUE; else { int l=to/c; if((n-1)/c<l) l=(n-1)/c; to=f%c+l*c; if(to>n-1) to=n-1; } } break;
    case 6: if(f<1) lim=TRUE; else to=f-1; break; case 7: if(f+1<n) to=f+1; else lim=TRUE; break; }
  if(lim){ to=f; if(iv[I_wrap_focus]==2){ if(g!=3) setst(w,-1,0,LVIS_SELECTED); SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,0,-1); return; } if(iv[I_wrap_focus]) to=dir>0?0:n-1; }
  if(g==0||g==2){ anda(w,to,g==0,g==0,g==0,FALSE); return; } int a=(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0); if(a<0){ a=to; SendMessageW(w->list,LVM_SETSELECTIONMARK,0,to); } if(g==1) setst(w,-1,0,LVIS_SELECTED); for(int i=a<to?a:to;i<=(a<to?to:a);i++) setst(w,i,LVIS_SELECTED,LVIS_SELECTED); anda(w,to,TRUE,FALSE,FALSE,FALSE); }
static void move_focus(Win *w,int to,BOOL ext,BOOL fonly){ int n=w->r.n; if(!n) return; salto_para(w); if(to<0) to=iv[I_wrap_focus]?n-1:0; if(to>=n) to=iv[I_wrap_focus]?0:n-1; if(!fonly){ if(!ext){ setst(w,-1,0,LVIS_SELECTED); setst(w,to,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED); SendMessageW(w->list,LVM_SETSELECTIONMARK,0,to); } else { int a=(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0); if(a<0) a=focused(w); if(a<0) a=0; setst(w,-1,0,LVIS_SELECTED); for(int i=a<to?a:to;i<=(a<to?to:a);i++) setst(w,i,LVIS_SELECTED,LVIS_SELECTED); setst(w,to,LVIS_FOCUSED,LVIS_FOCUSED); } } else setst(w,to,LVIS_FOCUSED,LVIS_FOCUSED); SendMessageW(w->list,LVM_ENSUREVISIBLE,to,0); }
static void url(const WCHAR *u){ ShellExecuteW(0,0,u,0,0,SW_SHOWNORMAL); }
static void runcount(Win *w){ Item *i=selitem(w); if(!i) return; WCHAR *v=wfmt(L"%u",i->runs); if(dlg_input(w->h,T(1181),T(1182),&v)){ u32 n=0; for(WCHAR *p=v;*p>='0'&&*p<='9';p++) n=n*10+*p-'0'; for(int k=-1;(k=nextsel(w,k))>=0&&k<w->r.n;){ Item *x=w->r.v[k]; WBuf f={0}; item_full(x,&f); hist_add(&rhist,&nrhist,f.p); int q=hist_find(rhist,nrhist,f.p); rhist[q].count=n; x->runs=n; wb_free(&f); } InvalidateRect(w->list,0,FALSE); win_status(w); } mem_free(v); }
static void shortcut(Win *w){ WCHAR d[MAX_PATH]; if(FAILED(SHGetFolderPathW(0,CSIDL_DESKTOPDIRECTORY,0,0,d))) return; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;){ Item *x=w->r.v[i]; WBuf f={0},a={0}; item_full(x,&f); item_path(x,&a); WCHAR *l=wfmt(L"%s\\%s.lnk",a.p?a.p:d,x->name); static const GUID CL={0x00021401,0,0,{0xC0,0,0,0,0,0,0,0x46}},IL={0x000214F9,0,0,{0xC0,0,0,0,0,0,0,0x46}},IP={0x0000010b,0,0,{0xC0,0,0,0,0,0,0,0x46}}; IShellLinkW *s; if(SUCCEEDED(CoCreateInstance(&CL,0,CLSCTX_INPROC_SERVER,&IL,(void**)&s))){ s->lpVtbl->SetPath(s,f.p); IPersistFile *p; if(SUCCEEDED(s->lpVtbl->QueryInterface(s,&IP,(void**)&p))){ if(FAILED(p->lpVtbl->Save(p,l,TRUE))){ mem_free(l); l=wfmt(L"%s\\%s.lnk",d,x->name); p->lpVtbl->Save(p,l,TRUE); } p->lpVtbl->Release(p); } s->lpVtbl->Release(s); } mem_free(l); wb_free(&f); wb_free(&a); } }
static void readext(Win *w){ HCURSOR c=SetCursor(LoadCursorW(0,IDC_WAIT)); for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;){ Item *x=w->r.v[i]; WBuf f={0}; item_full(x,&f); WIN32_FILE_ATTRIBUTE_DATA a; if(GetFileAttributesExW(f.p,GetFileExInfoStandard,&a)){ x->attr=a.dwFileAttributes; if(!x->folder) db_muda(),x->size=((u64)a.nFileSizeHigh<<32)|a.nFileSizeLow; x->dm=((u64)a.ftLastWriteTime.dwHighDateTime<<32)|a.ftLastWriteTime.dwLowDateTime; x->dc=((u64)a.ftCreationTime.dwHighDateTime<<32)|a.ftCreationTime.dwLowDateTime; x->da=((u64)a.ftLastAccessTime.dwHighDateTime<<32)|a.ftLastAccessTime.dwLowDateTime; db_muda(); } wb_free(&f); } SetCursor(c); InvalidateRect(w->list,0,FALSE); }
static void csv_sel(Win *w){ Results r={0}; r.v=mem_alloc((selcount(w)+1)*sizeof *r.v); for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;) r.v[r.n++]=w->r.v[i]; WCHAR t[MAX_PATH],f[MAX_PATH]; GetTempPathW(MAX_PATH,t); GetTempFileNameW(t,L"evt",0,f); export_file(f,0,&r); WCHAR *s=file_read_text_utf8(f); DeleteFileW(f); if(s) copy_text(w->h,s); mem_free(s); mem_free(r.v); }
static void drop_open(Win *w,BOOL all);
static void showwin(void);
#if EV_VER==15
#include "nav15.h"
#include "cmd15.h"
#include "ctx15.h"
#else
static void nav_add(Win *w){ (void)w; } static void nav_antes(Win *w,BOOL fo){ (void)w; (void)fo; } static void nav_muda(Win *w){ (void)w; } static BOOL nav_pode(Win *w){ return w->iback>0; }
#endif
static void goback(Win *w,int i){
#if EV_VER==15
 if(1){ nav_ir(w,i); return; }
#endif
 Snap *b=&w->back[i]; w->iback=i; w->o=b->o; w->filter=b->filter; if(w->filt) SendMessageW(w->filt,CB_SETCURSEL,w->filter,0); win_set_search(w,b->s); if(iv[I_select_search_on_set_mode]) SendMessageW(w->edit,EM_SETSEL,0,-1); SetFocus(w->edit); }
void win_cmd(Win *w,int id){
#if EV_VER==15
  if(win_cmd15(w,id)) return;
#endif
  if(id>=45000&&id<45000+nfilters){ filter_on(w,id-45000); return; } if(id>=44000&&id<44000+nmarks){ bmark_open(w,&marks[id-44000]); return; } for(int i=0;i<13;i++) if(SO[i].id==id){ int c=SO[i].c; if(EV_VER==15) remember(w); setsort(w,c,c==w->sort?!w->asc:!descfirst(c)); return; }
  if(id>=0xa1b9&&id<=0xa1c4){ static const int C[]={S_PATH,S_SIZE,S_EXT,S_TYPE,S_DM,S_DC,S_ATTR,S_FLIST,S_RUNS,S_RC,S_DA,S_DR}; int c=C[id-0xa1b9]; if(vi_alterna(w,c)) return; cols_save(w); cols_pos(w); { int o[NCOL],n=colorder(o),q=0; for(int i=0;i<n;i++) cols[o[i]].pos=i; if(cols[c].vis){ q=cols[c].pos; cols[c].vis=0; for(int i=0;i<n;i++) if(cols[o[i]].pos>q) cols[o[i]].pos--; } else { q=cols[c].pos; if(q<0||q>n) q=n; for(int i=0;i<n;i++) if(cols[o[i]].pos>=q) cols[o[i]].pos++; cols[c].pos=q; cols[c].vis=1; } } cols_all(); return; } int f=focused(w),pg=pagerows(w); if(((id>=0xa03a&&id<=0xa04b)||(id>=0xa062&&id<=0xa067)||((w->view||id>0xa04f)&&((id>=0xa04c&&id<=0xa04f)||(id>=0xa06e&&id<=0xa071)||(id>=0xa077&&id<=0xa07a))))){ nav(w,id); return; } (void)f; (void)pg;
  switch(id){ case 0x9c4a: { if(win_new(0,0)) showwin(); break; } case 0x9c4e: ask_list(w); break; case 0x9c4f: open_list(w,0); break; case 0x9c4b: SendMessageW(w->h,WM_CLOSE,0,0); break; case 0x9c4c: do_export(w); break; case 0x9c4d: app_exit(); break;
   case 0xa028: each_open(w,0); break; case 0xa02b: each_open(w,1); break; case 0xa029: each_open(w,2); break; case 0xa02a: each_open(w,3); break; case 0xa061: each_open(w,0); PostMessageW(w->h,WM_CLOSE,0,0); break; case 0xa074: { int c=iv[I_close_on_execute]; iv[I_close_on_execute]=0; each_open(w,0); iv[I_close_on_execute]=c; break; } case 0xa033: copy_sel(w,0); break; case 0xa030: copy_sel(w,1); break; case 0xa02f: copy_sel(w,2); break; case 0xa06b: csv_sel(w); break; case 0xa06c: runcount(w); break; case 0xa069: shortcut(w); break; case 0xa02c: if(iv[I_allow_delete]) shop(w,FO_DELETE,FOF_ALLOWUNDO,0); break; case 0xa02d: if(iv[I_allow_delete]) shop(w,FO_DELETE,0,0); break; case 0xa02e: if(iv[I_allow_rename]) rename_sel(w); break; case 0xa031: props(w); break; case 0xa068: readext(w); break;
   case 0x9c54: if(GetFocus()==w->edit) SendMessageW(w->edit,WM_CUT,0,0); else if(iv[I_allow_cut]) copy_files(w,TRUE); break; case 0x9c55: if(GetFocus()==w->edit) SendMessageW(w->edit,WM_COPY,0,0); else if(iv[I_allow_copy]) copy_files(w,FALSE); break; case 0x9c56: SetFocus(w->edit); SendMessageW(w->edit,WM_PASTE,0,0); break; case 0x9c57: SetFocus(w->list); selall(w,0); break; case 0x9c5d: selall(w,1); break; case 0x9c9e: case 0x9c9f: ren_multi(w,id==0x9c9e?3:2); break; case 0x9c9c: { WCHAR *t=pick_folder(w->h,1565); if(t) shop(w,FO_COPY,FOF_ALLOWUNDO,t); mem_free(t); break; } case 0x9c9d: { WCHAR *t=pick_folder(w->h,1567); if(t) shop(w,FO_MOVE,FOF_ALLOWUNDO,t); mem_free(t); break; }
   case 0x9c63: 
#if EV_VER==15
   w->fvis=!w->filt; filter_make(w);
#else
   iv[I_filters_visible]=!iv[I_filters_visible]; for(Win *q=wins;q;q=q->next) filter_make(q);
#endif
   if(EV_VER==15&&w->filt) SetFocus(w->filt); break; case 0x9c77: preview_make(w); preview_update(w); break; case 0x9c67: 
#if EV_VER==15
   w->svis=!w->stat; status_make(w);
#else
   iv[I_status_bar_visible]=!iv[I_status_bar_visible]; for(Win *q=wins;q;q=q->next) status_make(q);
#endif
   break; case 0x9c73: setview(w,0); break; case 0x9c74: setview(w,1); break; case 0x9c75: setview(w,2); break; case 0x9c76: setview(w,3); break; case 0x9c6d: autosize(w,0); break; case 0x9c6e: autosize(w,1); break; case 0x9c6f: autosize(w,2); break; case 0x9c6c: autosize(w,3); break; 
#if EV_VER==15
   case 0x9c5e: zoomed(1); zoom_msg(w); break; case 0x9c5f: zoomed(-1); zoom_msg(w); break; case 0x9c60: zoomed(0); break;
#else
   case 0x9c5e: if(iv[I_text_size]<iv[I_max_zoom]) iv[I_text_size]++; for(Win *q=wins;q;q=q->next) fonts_set(q); break; case 0x9c5f: if(iv[I_text_size]>iv[I_min_zoom]) iv[I_text_size]--; for(Win *q=wins;q;q=q->next) fonts_set(q); break; case 0x9c60: iv[I_text_size]=0; for(Win *q=wins;q;q=q->next) fonts_set(q); break;
#endif
   case 0x9c65: setsort(w,w->sort,1); break; case 0x9c66: setsort(w,w->sort,0); break; case 0x9c68:
#if EV_VER==15
 if(1){ nav_volta(w); break; }
#endif
 if(iv[I_search_history_enabled]){ snap(w); if(w->iback>0) goback(w,w->iback-1); else if(w->iback<0&&w->nback) goback(w,w->nback-1); } break; case 0x9c69: if((EV_VER==15||iv[I_search_history_enabled])&&w->iback>=0&&w->iback+1<w->nback) goback(w,w->iback+1); break; case 0x9c71: win_home(w); break; case 0x9c78: dlg_history(w->h,FALSE); break; case 0x9c64: win_apply(w); break; case 0x9c6a: ontop(w,0); break; case 0x9c6b: ontop(w,1); break; case 0x9c70: ontop(w,2); break; case 0x9c62: fullscreen(w); break;
   case 0x9c7c: w->o.mcase=!w->o.mcase; win_apply(w); break; case 0x9c7d: if(EV_VER==14&&w->o.regex) break; w->o.mword=!w->o.mword; win_apply(w); break; case 0x9c7e: w->o.mpath=!w->o.mpath; win_apply(w); break; case 0x9c82: if(EV_VER==14&&w->o.regex) break; w->o.mdia=!w->o.mdia; win_apply(w); break; case 0x9c7f: w->o.regex=!w->o.regex; win_apply(w); break; case 0x9c85: dlg_advanced(w); break; case 0x9c83: { Filter n; filter_new(w,&n); if(dlg_filter_edit(w->h,&n)){ if(EV_VER==15) remember(w); filters=mem_realloc(filters,(nfilters+1)*sizeof *filters); filters[nfilters++]=n; filters_save(); for(Win *q=wins;q;q=q->next) filter_make(q); } break; } case 0x9c84: dlg_organize(w->h,FALSE); for(Win *q=wins;q;q=q->next){ if(q->filter>=nfilters) q->filter=0; filter_make(q); } break; case 0x9c9a: bmark_add(w); break; case 0x9c9b: dlg_organize(w->h,TRUE); break;
   case 0x9c88: dlg_connect(w->h); break; case 0x9c89: etp_local(w); break; case 0x9c8c: dlg_editor(0); break; case 0x9c8a: dlg_options(w->h); break; case 0x9c90: url(T(617)); break; case 0x9c91: url(T(611)); break; case 0x9c92: url(T(613)); break; case 0x9c97: url(L"https://www.voidtools.com/donate/"); break; case 0x9c94: dlg_text(w->h,933,934); break; case 0x9c96: dlg_text(w->h,931,932); break; case 0x9c95: dlg_text(w->h,935,936); break; case 0x9c93: dlg_about(w->h); break;
   case 0xa410: SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,0,-1); break; case 0xa032: SetFocus(w->list); list_enter(w); break; case 0xa072: case 0xa073: case 0xa075: case 0xa076: { int b=-1; BOOL d=id==0xa073||id==0xa076; for(int i=0;i<w->r.n;i++){ Item *x=w->r.v[i]; if(d?x->dr&&(b<0||x->dr>((Item*)w->r.v[b])->dr):x->runs&&(b<0||x->runs>((Item*)w->r.v[b])->runs)) b=i; } if(id<0xa075) SetFocus(w->list); if(!w->r.n) break; anda(w,b<0?topitem(w):b,TRUE,TRUE,TRUE,FALSE); if(id>=0xa075) each_open(w,0); break; } case 0xa050: anda(w,focused(w),TRUE,FALSE,TRUE,FALSE); break; case 0xa051: anda(w,focused(w),TRUE,FALSE,TRUE,TRUE); break; case 0xa056: { RECT r={0}; int i=nextsel(w,-1); r.left=LVIR_LABEL; if(i>=0) SendMessageW(w->list,LVM_GETITEMRECT,i,(LPARAM)&r); POINT p={r.left,r.bottom}; ClientToScreen(w->list,&p); ctx_menu(w,p.x,p.y); break; } case 0xa034: if(!w->view){ for(int i=0,o[NCOL],n=colorder(o);i<n;i++)
#if EV_VER==15
    { int h=hdrw(w,o[i]); SendMessageW(w->list,LVM_SETCOLUMNWIDTH,i,w->aw[o[i]]>h?w->aw[o[i]]:h); }
#else
    if(w->aw[o[i]]) SendMessageW(w->list,LVM_SETCOLUMNWIDTH,i,w->aw[o[i]]);
#endif
    cols_save(w); } break; case 0xa06a: colfit(w); break; case 0xa04c: case 0xa04d: case 0xa04e: case 0xa04f: { SCROLLINFO q={sizeof q,SIF_PAGE|SIF_POS}; GetScrollInfo(w->list,SB_HORZ,&q); int d=id<0xa04e?5:(int)q.nPage; SendMessageW(w->list,LVM_SCROLL,(WPARAM)(id&1?d:-d),0); break; } case 0xa348: case 0xa349: index_start(TRUE); break;
   case 0xa423: { DWORD a,b; SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b); if(a!=b){ SendMessageW(w->edit,EM_REPLACESEL,TRUE,(LPARAM)L""); break; } int n=GetWindowTextLengthW(w->edit); WCHAR *t=mem_alloc((n+1)*2); GetWindowTextW(w->edit,t,n+1); int k=(int)a; while(k>0&&t[k-1]==' ') k--; while(k>0&&t[k-1]!=' ') k--; SendMessageW(w->edit,EM_SETSEL,k,a); SendMessageW(w->edit,EM_REPLACESEL,TRUE,(LPARAM)L""); mem_free(t); break; } case 0xa424: { int n=wlen(w->search); for(int i=nshist-1;i>=0;i--) if(!wncmpi_ascii(shist[i].txt,w->search,n)&&wlen(shist[i].txt)>n){ SetWindowTextW(w->edit,shist[i].txt); SendMessageW(w->edit,EM_SETSEL,n,-1); break; } break; } case 0xa425: case 0xa426: drop_open(w,id==0xa426); break; } }
/* ---- desenho da lista ---- */
static int rgb_of(int v,int d){ return v==-1?d:RGB((v>>16)&255,(v>>8)&255,v&255); }
/* estilos (FUN_00408360 texto, FUN_00408550 fundo, FUN_00406ec0 negrito): os que estao vazios no ini sao calculados a partir de outros */
static COLORREF mixc(COLORREF a,COLORREF b){ return RGB((GetRValue(a)+GetRValue(b))/2,(GetGValue(a)+GetGValue(b))/2,(GetBValue(a)+GetBValue(b))/2); }
static COLORREF shade(COLORREF c,int k,COLORREF blk){ int r=GetRValue(c),g=GetGValue(c),b=GetBValue(c),mx=r>g?r:g,mn=r<g?r:g; if(b>mx) mx=b; if(b<mn) mn=b; int l=(mx+mn)/2,f; if(!l) return blk; f=(l<32?k*3/l:-(k/l))+255; if(k==0xff0&&l<32) f=0x1fe0/l+255; r=f*r/255; g=f*g/255; b=f*b/255; return RGB(r<0?0:r>255?255:r,g<0?0:g>255?255:g,b<0?0:b>255?255:b); }
#define DARK(c) shade(c,0x7f8,0x181818)
#define DARK2(c) shade(c,0xff0,0x303030)
#if EV_VER==15
/* cor de grupo: 1402c10f0 (tabelas 14049f410/420/430), XOR dos bytes do valor da coluna ordenada; alfa em group_color_alpha */
static int gti=-1; static COLORREF gblend(COLORREF a,int k){ static const u8 R[]={255,255,255,222,127,32,0,0,0,0,0,37,132,228,255,255},G[]={0,97,192,255,255,255,255,255,252,157,61,0,0,0,0,0},B[]={0,0,0,0,0,0,67,162,255,255,255,255,255,255,186,91}; int f=x15("group_color_alpha"),r=GetRValue(a),g=GetGValue(a),b=GetBValue(a); return RGB(r+(R[k]-r)*f/255,g+(G[k]-g)*f/255,b+(B[k]-b)*f/255); }
static COLORREF stfg(int i){ return ufg(i+9); } static int selfoc; /* a linha selecionada com o foco e um pouco mais clara no tema escuro */ static COLORREF stbg(int i){ COLORREF c=(i==4||i==5)&&selfoc&&dk()&&!ubs(13)?ubg(i+9)+RGB(16,16,16):ubg(i+9); return gti<0?c:gblend(c,gti); }
#else
static COLORREF stfg(int i){ if(styles[i].fg!=-1) return rgb_of(styles[i].fg,0); BOOL hl=styles[1].fg!=-1; switch(i){ case 1: case 2: case 10: case 14: case 24: return stfg(0); case 3: return stfg(hl?1:2); case 4: return GetSysColor(COLOR_HIGHLIGHTTEXT); case 5: case 8: case 20: return stfg(4); case 6: return GetSysColor(COLOR_BTNTEXT); case 7: return stfg(6); case 9: return stfg(5); case 11: return stfg(hl?1:10); case 12: return stfg(styles[10].fg!=-1?10:2); case 13: return stfg(hl?1:12); case 15: return stfg(hl?1:14); case 16: return styles[14].fg==-1?stfg(2):styles[2].fg!=-1?mixc(stfg(2),stfg(14)):stfg(14); case 17: return stfg(hl?1:16); case 18: return GetSysColor(COLOR_HOTLIGHT); case 19: return stfg(18); case 21: case 22: return stfg(20); case 23: return stfg(22); case 25: return stfg(hl?1:24); } return GetSysColor(COLOR_WINDOWTEXT); }
static COLORREF stbg(int i){ if(styles[i].bg!=-1) return rgb_of(styles[i].bg,0); BOOL hl=styles[1].bg!=-1; switch(i){ case 1: return stbg(0); case 2: case 14: return DARK(stbg(0)); case 3: return stbg(hl?1:2); case 4: return GetSysColor(COLOR_HIGHLIGHT); case 5: case 8: return stbg(4); case 6: return GetSysColor(COLOR_BTNFACE); case 7: return stbg(6); case 9: return stbg(5); case 10: return DARK2(stbg(0)); case 11: return stbg(hl?1:10); case 12: return styles[10].bg!=-1?stbg(10):DARK2(stbg(2)); case 13: return stbg(hl?1:12); case 15: return stbg(hl?1:14); case 16: return styles[14].bg==-1?DARK(stbg(2)):styles[2].bg==-1?DARK(stbg(14)):mixc(stbg(2),stbg(14)); case 17: return stbg(hl?1:16); case 19: return stbg(18); case 20: return styles[18].bg!=-1?stbg(18):GetSysColor(COLOR_HOTLIGHT); case 21: case 22: return stbg(20); case 23: return stbg(22); case 24: { COLORREF w=stbg(0),c=mixc(w,stbg(4)); c=mixc(w,c); return mixc(w,c); } case 25: return stbg(hl?1:24); } return GetSysColor(COLOR_WINDOW); }
#endif
static BOOL stbold(int i){ if(styles[i].bold!=-1) return styles[i].bold!=0; switch(i){ case 1: return TRUE; case 2: case 10: case 14: case 18: case 24: return stbold(0); case 3: return stbold(1)||stbold(2); case 5: case 7: case 9: case 19: case 21: return stbold(1); case 6: case 8: case 20: return stbold(4); case 11: return stbold(1)||stbold(10); case 12: return stbold(10)||stbold(2); case 13: return stbold(1)||stbold(12); case 15: return stbold(1)||stbold(14); case 16: return stbold(2)||stbold(14); case 17: return stbold(1)||stbold(16); case 22: return stbold(20); case 23: return stbold(21); case 25: return stbold(1)||stbold(24); } return FALSE; }
/* mesmas regras sobre uma copia dos estilos (pagina Fontes e cores) */
static struct StyleCfg stk[26]; static void stsw(const struct StyleCfg *s){ CopyMemory(stk,styles,sizeof stk); CopyMemory(styles,s,sizeof stk); }
COLORREF style_fg(const struct StyleCfg *s,int i){ stsw(s); COLORREF c=stfg(i); CopyMemory(styles,stk,sizeof stk); return c; } COLORREF style_bg(const struct StyleCfg *s,int i){ stsw(s); COLORREF c=stbg(i); CopyMemory(styles,stk,sizeof stk); return c; } BOOL style_bold(const struct StyleCfg *s,int i){ stsw(s); BOOL c=stbold(i); CopyMemory(styles,stk,sizeof stk); return c; }
/* FUN_004f0d30: estilo do fundo da celula (k) e do texto (t; o destaque e t+1) */
typedef struct { int k,t; } CSt;
#if EV_VER==15
/* linhas e cores de grupo: ligadas pela opcao, pela busca (group-lines:, group-colors:) ou por repetidos com dupe_lines/dupe_group_colors */
static BOOL gdup(Win *w){ int a=w->dpu,b=w->dqu; return a==1||a==7||b==1||b==7; }
static BOOL gcor(Win *w){ return !w->view&&(w->mgc?w->mgc>0:x15("group_colors")||(x15("dupe_group_colors")&&gdup(w))); }
static BOOL glin(Win *w){ return w->mgl?w->mgl>0:x15("group_lines")||(x15("dupe_lines")&&gdup(w)); }
#define GCOR(w) gcor(w)
/* valores ja lidos das linhas a vista: as propriedades de arquivo nao podem ser relidas a cada pintura */
typedef struct { Item *i; int k; WBuf t; } GV; static GV gvc[512]; static void gv_limpa(void){ for(int i=0;i<512;i++){ wb_free(&gvc[i].t); gvc[i].i=0; } }
static WBuf *gval(Item *i,int k){ GV *g=&gvc[(((u64)i>>4)*31+k)&511]; if(g->i!=i||g->k!=k){ g->i=i; g->k=k; g->t.n=0; q_gtext(i,k,&g->t); } return &g->t; }
static int gniv(Win *w,int *o){ int n=0; o[n++]=w->sort; if(db_lv[0]>=0) o[n++]=db_lv[0]; if(db_lv[2]>=0) o[n++]=db_lv[2]; const short *k=w->dpu?&w->qk[0]:q_dky; int m=w->dpu?1:w->nqk; if(!w->dpu) k=w->qk; if(m&&m<n){ int i=0; while(i<m&&k[i]==o[i]) i++; if(i==m) n=m; } return n; }
/* 1402c8dd0: a linha i esta no mesmo grupo da linha j? */
static BOOL gigual(Win *w,int i,int j){ int o[3],n=gniv(w,o),mc=x15("group_match_case")==1; for(int q=0;q<n;q++){ WBuf a={0},*b; { WBuf *z=gval(w->r.v[i],o[q]); wb_add(&a,z->p,z->n); } b=gval(w->r.v[j],o[q]); BOOL e=a.n==b->n||!mc; if(e) e=a.n&&b->n?(mc?!memcmp(a.p,b->p,a.n*2):!cmp_nn(a.p,a.n,b->p,b->n)):a.n==b->n; wb_free(&a); if(!e) return FALSE; } return TRUE; }
static int gindice(Win *w,int i){ if(i>=w->r.n) return -1; WBuf *t=gval(w->r.v[i],w->sort); if(!t->n) return -1; BOOL raw=x15("group_match_case")!=0; int n=t->n; WCHAR *s=mem_alloc((n+1)*2); CopyMemory(s,t->p,n*2); if(!raw) CharLowerBuffW(s,n); int L=WideCharToMultiByte(CP_UTF8,0,s,n,0,0,0,0); char *u=mem_alloc(L+1); WideCharToMultiByte(CP_UTF8,0,s,n,u,L,0,0); u8 x=0; for(int q=0;q<L;q++) x^=(u8)u[q]; mem_free(u); mem_free(s); return (x&15)^(x>>4); }
#else
#define GCOR(w) FALSE
#endif
static CSt cellst(Win *w,int i,int c){ CSt s; BOOL so=c>=0&&col_key(c)==w->sort; s.k=w->view?(i==w->hot?24:0):iv[I_show_mouseover]&&i==w->hot?(so?12:10):iv[I_alternate_row_color]&&(i&1)&&!GCOR(w)?(so?16:14):so?2:0; s.t=s.k; SO15(if(!w->view&&iv[I_full_row_select]&&iv[I_show_mouseover]&&i==w->hot) s.k=(iv[I_alternate_row_color]&&(i&1)&&!GCOR(w)?(so?16:14):so?2:0);) /* linha inteira: o icone e a sobra a direita ficam sem o realce do mouse */ if(!w->view&&c!=S_NAME&&!iv[I_full_row_select]) return s; if(i<w->r.n&&i>=0){ if(SendMessageW(w->list,LVM_GETITEMSTATE,i,LVIS_DROPHILITED)) s.t=8; else if(SendMessageW(w->list,LVM_GETITEMSTATE,i,LVIS_SELECTED)) s.t=GetFocus()==w->list?4:6; }
#if EV_VER==15
  selfoc=s.t==4&&SendMessageW(w->list,LVM_GETITEMSTATE,i,LVIS_FOCUSED);
#endif
  return s; }
static void fillc(HDC d,int x,int y,int cx,int cy,COLORREF c){ if(cx<=0||cy<=0) return; RECT r={x,y,x+cx,y+cy}; static int bp; if(!bp) bp=GetDeviceCaps(d,BITSPIXEL); if(bp>=24){ COLORREF k=SetBkColor(d,c); ExtTextOutW(d,0,0,ETO_OPAQUE,&r,0,0,0); SetBkColor(d,k); return; } /* mesmo preenchimento, sem criar pincel */ HBRUSH b=CreateSolidBrush(GetNearestColor(d,c)); FillRect(d,&r,b); DeleteObject(b); }
/* Texto latino em que nenhum par de letras vizinhas e aproximado (kerning) nem ligado: o DrawTextW faria so uma saida simples, entao larguras guardadas e
   ExtTextOutW dao os mesmos pontos, bem mais depressa. par: 0 = ainda nao visto, 1 = simples, 2 = tem ajuste. So nas fontes conferidas ponto a ponto. */
#define LGN 224
typedef struct { HFONT f; int v; BOOL ok; int w[LGN]; u8 *par; } LgF;
static LgF *lgf(HDC d,HFONT f){ static LgF c[4]; static int px; for(int k=0;k<4;k++) if(c[k].f==f&&c[k].v==fver) return &c[k]; LgF *g=&c[px++&3]; WCHAR t[LGN],nm[LF_FACESIZE]={0}; WORD x[LGN]; TEXTMETRICW m; static const WCHAR *F[]={L"Segoe UI",L"Tahoma",L"Verdana",L"Arial"}; GetTextFaceW(d,LF_FACESIZE,nm); g->ok=FALSE; for(int k=0;k<4;k++) if(!lstrcmpiW(nm,F[k])) g->ok=TRUE; for(int k=0;k<LGN;k++) t[k]=(WCHAR)(0x20+k); g->f=f; g->v=fver; g->ok=g->ok&&GetTextMetricsW(d,&m)&&!m.tmOverhang&&!m.tmItalic&&GetCharWidth32W(d,0x20,0x20+LGN-1,g->w)&&GetGlyphIndicesW(d,t,LGN,x,GGI_MARK_NONEXISTING_GLYPHS)!=GDI_ERROR; if(!g->ok) return g;
  for(int k=0;k<LGN;k++) if(x[k]==0xffff||(k>0x5e&&k<0x81)||k==0x8d) g->w[k]=-1; if(!g->par) g->par=mem_alloc(LGN*LGN); ZeroMemory(g->par,LGN*LGN); DWORD n=GetKerningPairsW(d,0,0); if(n){ KERNINGPAIR *q=mem_alloc(n*sizeof *q); n=GetKerningPairsW(d,n,q); for(DWORD k=0;k<n;k++){ UINT a=(UINT)q[k].wFirst-0x20,b=(UINT)q[k].wSecond-0x20; if(a<LGN&&b<LGN&&q[k].iKernAmount) g->par[a*LGN+b]=2; } mem_free(q); } return g; }
/* largura do texto, ou -1 se ele precisa do DrawTextW */
static int larg(HDC d,HFONT f,const WCHAR *t,int n){ LgF *g=lgf(d,f); if(!g->ok||(GetLayout(d)&LAYOUT_RTL)) return -1; int z=0; UINT a=0; for(int i=0;i<n;i++){ UINT k=(UINT)t[i]-0x20; if(k>=LGN||g->w[k]<0) return -1; if(i){ u8 *q=&g->par[a*LGN+k]; if(!*q){ RECT r={0}; DrawTextW(d,t+i-1,2,&r,DT_NOPREFIX|DT_NOCLIP|DT_CALCRECT); *q=r.right==g->w[a]+g->w[k]?1:2; } if(*q==2) return -1; } z+=g->w[k]; a=k; } return z; }
static void txsai(HDC d,HFONT f,const WCHAR *t,int n,RECT *r,UINT k){ if(k==(DT_NOPREFIX|DT_NOCLIP)&&larg(d,f,t,n)>=0) ExtTextOutW(d,r->left,r->top,0,0,t,n,0); else DrawTextW(d,t,n,r,k); }
static int textw(HDC d,const WCHAR *t,int n); static int textl(HDC d,HFONT f,const WCHAR *t,int n){ if(n<=0) return 0; int z=larg(d,f,t,n); if(z>=0) return z; static struct { u64 h; HFONT f; int v,n,w; } c[512]; u64 h=14695981039346656037ull; for(int i=0;i<n;i++) h=(h^t[i])*1099511628211ull; int k=(int)((h^(h>>32))&511); if(c[k].h!=h||c[k].f!=f||c[k].v!=fver||c[k].n!=n){ c[k].w=textw(d,t,n); c[k].h=h; c[k].f=f; c[k].v=fver; c[k].n=n; } return c[k].w; }
static int textw(HDC d,const WCHAR *t,int n){ if(n<=0) return 0; RECT r={0}; return DrawTextW(d,t,n,&r,DT_NOPREFIX|DT_NOCLIP|DT_CALCRECT)?r.right:0; }
static HFONT stfont(Win *w,int s){ return stbold(s)?w->bold:w->font; }
/* FUN_004ada30: largura do texto com os trechos destacados */
#if EV_VER==15
#define MK(v) ((v)==1)
#define MFG(s,v) ((v)>1?find_txt():stfg(s))
#define MBG(s,v) ((v)>1?find_bg(v):stbg(s))
#define MEQ(a,b) ((a)==(b))
#else
#define MK(v) ((v)!=0)
#define MFG(s,v) stfg(s)
#define MBG(s,v) stbg(s)
#define MEQ(a,b) (!(a)==!(b))
#endif
static int runsw(Win *w,HDC d,const WCHAR *t,int n,const u8 *m,int st){ int z=0; for(int i=0;i<n;){ int k=i; while(k<n&&MEQ(m[k],m[i])) k++; HFONT f=stfont(w,st+(MK(m[i])?1:0)); SelectObject(d,f); z+=textl(d,f,t+i,k-i); i=k; } return z; }
/* fora do nome, o texto continua da esquerda para a direita na lista espelhada */
static UINT rtlf;
#define RTLF rtlf
/* FUN_004b2e00/FUN_004b2980: desenha com reticencias no fim; devolve o x final */
static int drawruns(Win *w,HDC d,int x,int y,int av,int h,const WCHAR *t,int n,const u8 *m,int st,int tw){ if(n<=0) return x; BOOL mix=FALSE; for(int i=1;i<n;i++) if(!MEQ(m[i],m[0])) mix=TRUE; int ty=y+(h-w->fh)/2; SetBkMode(d,TRANSPARENT); if(!mix){ int s=st+(MK(m[0])?1:0); SelectObject(d,stfont(w,s)); SetTextColor(d,MFG(s,m[0])); UINT f=RTLF|DT_NOPREFIX|DT_NOCLIP; RECT r={x,ty,x+av,ty}; if(av<tw&&n>1){ RECT q=r; DrawTextW(d,t,n,&q,f|DT_CALCRECT|DT_END_ELLIPSIS); tw=q.right-x; f|=DT_END_ELLIPSIS; } fillc(d,x,y,tw,h,MBG(s,m[0])); txsai(d,stfont(w,s),t,n,&r,f); return x+tw; }
  BOOL big=tw>av; SelectObject(d,stfont(w,st)); int ew=textl(d,stfont(w,st),L"...",3),x0=x; for(int i=0;i<n;){ int k=i; while(k<n&&MEQ(m[k],m[i])) k++; int s=st+(MK(m[i])?1:0); SelectObject(d,stfont(w,s)); SetTextColor(d,MFG(s,m[i])); int z=textl(d,stfont(w,s),t+i,k-i),c=k-i; if(big&&ew+z+x>x0+av){ int lim=x0+av-ew-x,f=0; SIZE q; if(lim>0) GetTextExtentExPointW(d,t+i,c,lim,&f,0,&q); if(!i&&!f) f=1; z=textl(d,stfont(w,s),t+i,f); fillc(d,x,y,z,h,MBG(s,m[i])); RECT r={x,ty,x,ty}; if(f) txsai(d,stfont(w,s),t+i,f,&r,RTLF|DT_NOPREFIX|DT_NOCLIP); x+=z; SelectObject(d,stfont(w,st)); SetTextColor(d,stfg(st)); fillc(d,x,y,ew,h,stbg(st)); SetRect(&r,x,ty,x,ty); txsai(d,stfont(w,st),L"...",3,&r,RTLF|DT_NOPREFIX|DT_NOCLIP); return x+ew; } fillc(d,x,y,z,h,MBG(s,m[i])); RECT r={x,ty,x,ty}; txsai(d,stfont(w,s),t+i,c>0xfff?0xfff:c,&r,RTLF|DT_NOPREFIX|DT_NOCLIP); x+=z; i=k; } return x; }
/* FUN_004a85f0: retangulo de foco pontilhado, com a cor oposta a do fundo */
void focusrc(HDC d,int x,int y,int cx,int cy,int ox,int oy,COLORREF c){ if(!iv[I_draw_focus_rect]||cx<=0||cy<=0) return; static const WORD P[]={0xaa,0x55,0xaa,0x55,0xaa,0x55,0xaa,0x55}; HBITMAP b=CreateBitmap(8,8,1,1,P); HBRUSH h=CreatePatternBrush(b); POINT o,v={0}; GetViewportOrgEx(d,&v); SetBrushOrgEx(d,x+ox+v.x,y+oy+v.y,&o); HGDIOBJ s=SelectObject(d,h); COLORREF nc=~c&0xffffff; if(EV_VER==15){ int R=GetRValue(c),G=GetGValue(c),B=GetBValue(c),r=255-2*R,g=255-2*G,b=255-2*B; if(r*r+g*g+b*b<0x6c00) nc=R*R+G*G+B*B<0xc001?0xffffff:0; } COLORREF k=SetBkColor(d,c),t=SetTextColor(d,nc); PatBlt(d,x,y,cx,1,PATCOPY); if(cy>1) PatBlt(d,x,y+cy-1,cx,1,PATCOPY); if(cy>2){ PatBlt(d,x,y+1,1,cy-2,PATCOPY); if(cx>1) PatBlt(d,x+cx-1,y+1,1,cy-2,PATCOPY); } SetBrushOrgEx(d,o.x,o.y,0); SetBkColor(d,k); SetTextColor(d,t); SelectObject(d,s); DeleteObject(h); DeleteObject(b); }
/* FUN_004b3760: icone composto sobre o fundo, misturado com a cor da selecao (128/255) e, se oculto/recortado, meio transparente */
static BYTE *icbits(HIMAGELIST il,HDC d,int ix,int cx,int cy,COLORREF bg,HBITMAP *b){ BITMAPINFO bi={0}; bi.bmiHeader.biSize=40; bi.bmiHeader.biWidth=cx; bi.bmiHeader.biHeight=-cy; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; BYTE *p=0; *b=CreateDIBSection(d,&bi,0,(void**)&p,0,0); if(!*b) return 0; HDC m=CreateCompatibleDC(d); HGDIOBJ o=SelectObject(m,*b); fillc(m,0,0,cx,cy,bg); ImageList_DrawEx(il,ix,m,0,0,0,0,CLR_NONE,CLR_NONE,ILD_TRANSPARENT); GdiFlush(); SelectObject(m,o); DeleteDC(m); return p; }
void iconmix(HIMAGELIST il,HDC d,int ix,int x,int y,COLORREF bg,COLORREF to,int amt,int al){ int cx,cy; if(!ImageList_GetIconSize(il,&cx,&cy)) return; static struct { HIMAGELIST il; int ix,cx,cy,amt,al; COLORREF bg,to; HBITMAP b; } cc[61]; UINT hz=((UINT)ix*31+bg*7+to+(UINT)amt*3+(UINT)al)%61; if(cc[hz].b&&cc[hz].il==il&&cc[hz].ix==ix&&cc[hz].cx==cx&&cc[hz].cy==cy&&cc[hz].amt==amt&&cc[hz].al==al&&cc[hz].bg==bg&&cc[hz].to==to){ static HDC fx; BOOL rl=(GetLayout(d)&LAYOUT_RTL)!=0; if(!rl&&!fx) fx=CreateCompatibleDC(d); HDC m=rl?CreateCompatibleDC(d):fx; HGDIOBJ o=SelectObject(m,cc[hz].b); BitBlt(d,x,y,cx,cy,m,0,0,SRCCOPY); SelectObject(m,o); if(rl) DeleteDC(m); return; } /* ja composto antes com as mesmas cores */ HBITMAP a=0,b=0; BYTE *k=icbits(il,d,ix,cx,cy,0,&a),*w=icbits(il,d,ix,cx,cy,0xffffff,&b); if(k&&w){ int B[3]={GetBValue(bg),GetGValue(bg),GetRValue(bg)},T[3]={GetBValue(to),GetGValue(to),GetRValue(to)}; for(int i=0;i<cx*cy;i++){ BYTE *p=k+i*4,*q=w+i*4; int A=(p[0]+p[1]+p[2])/3-(q[0]+q[1]+q[2])/3+255; for(int c=0;c<3;c++){ int v=p[c]+(q[c]-p[c])*B[c]/255; v=(T[c]-v)*A*amt/0xfe01+v; p[c]=(BYTE)((v-B[c])*al/255+B[c]); } } HDC m=CreateCompatibleDC(d); HGDIOBJ o=SelectObject(m,a); BitBlt(d,x,y,cx,cy,m,0,0,SRCCOPY); SelectObject(m,o); DeleteDC(m); if(cc[hz].b) DeleteObject(cc[hz].b); cc[hz].il=il; cc[hz].ix=ix; cc[hz].cx=cx; cc[hz].cy=cy; cc[hz].amt=amt; cc[hz].al=al; cc[hz].bg=bg; cc[hz].to=to; cc[hz].b=a; a=0; } if(a) DeleteObject(a); if(b) DeleteObject(b); }
static int iconix(Item *x);
static BOOL colright(int c){ if(c==S_RUNS||colnum(c)) return TRUE; if(c==S_SIZE) return iv[I_size_align]>=2; if(c==S_DM||c==S_DC||c==S_DA||c==S_RC||c==S_DR) return iv[I_date_time_align]>=2; return FALSE; }
/* FUN_004f2290: uma linha da visualizacao em detalhes */
#if EV_VER==15
static BOOL lisa15(Win *w){ return !glin(w)&&!(w->mgr?w->mgr>0:x15("grid_lines")); }
#else
#define lisa15(w) TRUE
#endif
static void draw_row(Win *w,HDC d,int i,int x0,int y,int h,int right){ int o[NCOL],n=colorder(o),x=x0,foc=GetFocus()==w->list&&i==focused(w),fx=0,fe=0,ed=-1; COLORREF fc=0; if(SendMessageW(w->list,LVM_GETEDITCONTROL,0,0)) ed=focused(w); BOOL has=i<w->r.n; Item *it=has?w->r.v[i]:0;
#if EV_VER==15
  col_row=i; col_q=w->q; int gk=gcor(w)?gindice(w,i):-1;
#endif
 
  for(int c=0;c<n;c++){ int cw=(int)SendMessageW(w->list,LVM_GETCOLUMNWIDTH,c,0),e=x+cw,s=o[c]; CSt q=cellst(w,i,s); if(!has){ fillc(d,x,y,cw,h,stbg(q.k)); x=e; continue; } int sv=SaveDC(d); IntersectClipRect(d,x,y,e,y+h); if(!has||e<=0||x>=right){ fillc(d,x,y,cw,h,stbg(q.k)); RestoreDC(d,sv); x=e; continue; } WBuf b={0}; item_col(it,s,&b); u8 *m=mem_zalloc(b.n+1); if((s==S_NAME||s==S_PATH)&&iv[I_show_highlighted_search_terms]&&w->q&&*w->search) { if(EV_VER==15) q_highlight(w->q,b.p,b.n,s==S_PATH,m); else q_marca(w->q,it,s==S_PATH,m,b.n,w->r.n); }
#if EV_VER==15
    if(s==S_NAME) find_mask(w,i,b.p,b.n,m);
#endif
    int tw=runsw(w,d,b.p,b.n,m,q.t),p=x; if(tw){ int z=tw+S(6)+(s==S_NAME?S(4)+S(2)+GetSystemMetrics(SM_CXSMICON):S(5)); if(w->aw[s]<z) w->aw[s]=z; }
#if EV_VER==15
    COLORREF kn=stbg(q.k),kt=stbg(q.t); gti=gk;
#endif
    COLORREF kb=stbg(q.k),tb=stbg(q.t);
#if EV_VER!=15
    COLORREF kn=kb,kt=tb;
#endif

    rtlf=0; if(s==S_NAME){ int iw=GetSystemMetrics(SM_CXSMICON),ih=GetSystemMetrics(SM_CYSMICON),l; fillc(d,p,y,S(4)+iw,h,kn); p+=S(4); int ix=iconix(it); BOOL sel=q.t==4||q.t==6; if(sel) iconmix(sil,d,ix,p,y+(h-ih)/2,kn,kt,EV_VER==15&&q.t==6?64:128,255); else if(EV_VER!=15) iconmix(sil,d,ix,p,y+(h-ih)/2,kn,kt,0,255); /* FUN_004f2290 passa sempre por FUN_004b3760 */ else ImageList_DrawEx(sil,ix,d,p,y+(h-ih)/2,0,0,CLR_NONE,CLR_NONE,ILD_TRANSPARENT); p+=iw; l=p; if(i!=ed){ fillc(d,p,y,S(2),h,tb); p+=S(2); int le=l+S(2)+S(6)+tw; if(le>e) le=e; if(EV_VER==15) fillc(d,p,y,le-p,h,tb); p=drawruns(w,d,p,y,e-S(2)-p,h,b.p,b.n,m,q.t,tw); if(EV_VER!=15) fillc(d,p,y,le-p,h,tb); if(foc&&!iv[I_full_row_select]) focusrc(d,l,y,le-l,h,0,i*h,tb); fx=l; fc=tb; p=le; } fillc(d,p,y,e-p,h,i!=ed&&iv[I_full_row_select]?tb:kb); }
    else { BOOL rl=(GetLayout(d)&LAYOUT_RTL)!=0,dt=s==S_DM||s==S_DC||s==S_DA||s==S_DR||s==S_RC; rtlf=rl&&!dt?DT_RTLREADING:0; int off=S(6); if(rl?dt:colright(s)){ off=cw-tw-(rl?S(6):S(3)); if(off<S(6)) off=S(6); } fillc(d,p,y,off,h,tb); p+=off; if(EV_VER==15) fillc(d,p,y,e-p,h,tb); p=drawruns(w,d,p,y,e-S(2)-p,h,b.p,b.n,m,q.t,tw); if(EV_VER!=15) fillc(d,p,y,e-p,h,tb); }
    RestoreDC(d,sv); mem_free(m); wb_free(&b); x=e;
#if EV_VER==15
    gti=-1;
#endif
  } fe=x; if(foc&&has&&iv[I_full_row_select]&&fx) focusrc(d,fx,y,fe-fx,h,0,i*h,fc); fillc(d,x,y,right-x,h,stbg(cellst(w,i,-1).k));
#if EV_VER==15
  /* 1402b6e70: a linha do grupo fica em cima e embaixo de cada grupo; a da grade, embaixo de cada linha */
  { int n=w->r.n; BOOL gl=glin(w),g=has&&gl,t=(g&&(!i||!gigual(w,i,i-1)))||(gl&&n&&i==n),b=g&&(i==n-1||!gigual(w,i,i+1)); if(t) fillc(d,0,y,right,1,ucfg("dupe_line_color","dupe_line_dark_color",dk()?RGB(0x40,0x40,0x40):RGB(0xd0,0xd0,0xd0))); if(b) fillc(d,0,y+h-1,right,1,ucfg("dupe_line_color","dupe_line_dark_color",dk()?RGB(0x40,0x40,0x40):RGB(0xd0,0xd0,0xd0))); else if(w->mgr?w->mgr>0:x15("grid_lines")) fillc(d,0,y+h-1,right,1,ucfg("grid_line_color","grid_line_dark_color",dk()?RGB(0x30,0x30,0x30):RGB(0xe0,0xe0,0xe0))); }
#endif
}
/* FUN_004be4b0/FUN_004be9b0/FUN_004bfba0: miniatura por IExtractImage a 256 px, senao o icone jumbo; reducao pela media de cada bloco */
typedef struct EI EI; typedef struct { HRESULT (STDMETHODCALLTYPE *QI)(EI*,REFIID,void**); ULONG (STDMETHODCALLTYPE *AR)(EI*); ULONG (STDMETHODCALLTYPE *RL)(EI*); HRESULT (STDMETHODCALLTYPE *Loc)(EI*,LPWSTR,DWORD,DWORD*,const SIZE*,DWORD,DWORD*); HRESULT (STDMETHODCALLTYPE *Ex)(EI*,HBITMAP*); } EIV; struct EI { EIV *v; };
typedef struct { WCHAR *f; int z; u64 dm; BYTE *k,*w; } Th; static Th thc[256]; static int thn;
static HBITMAP extract(const WCHAR *f){ static const GUID ISF={0x000214E6,0,0,{0xC0,0,0,0,0,0,0,0x46}},IEI={0xBB2E617C,0x0920,0x11D1,{0x9A,0x0B,0x00,0xC0,0x4F,0xC2,0xD6,0xC1}}; IShellFolder *d,*q; HBITMAP b=0; if(SHGetDesktopFolder(&d)<0) return 0; LPITEMIDLIST l=0; if(d->lpVtbl->ParseDisplayName(d,0,0,(WCHAR*)f,0,&l,0)>=0){ LPCITEMIDLIST c; if(SHBindToParent(l,&ISF,(void**)&q,&c)>=0){ EI *e=0; if(q->lpVtbl->GetUIObjectOf(q,0,1,&c,&IEI,0,(void**)&e)>=0&&e){ int m=iv[I_thumbnail_load_size]>0?iv[I_thumbnail_load_size]:S(256); SIZE z={m,m}; WCHAR t[MAX_PATH]; DWORD pr=0,fl=0x240; HRESULT r=e->v->Loc(e,t,MAX_PATH,&pr,&z,32,&fl); if(r>=0&&z.cx&&z.cy&&e->v->Ex(e,&b)<0) b=0; e->v->RL(e); } q->lpVtbl->Release(q); } CoTaskMemFree(l); } d->lpVtbl->Release(d); return b; }
static void shrink(const BYTE *s,int sw,int sh,BYTE *o,int bw,int bh,int dw,int dh,int bot){ int x0=bw/2-dw/2,y0=bot?bh-dh:bh/2-dh/2; for(int y=0;y<dh;y++) for(int x=0;x<dw;x++){ int a=x*sw/dw,b=(x+1)*sw/dw,c=y*sh/dh,e=(y+1)*sh/dh,t[3]={0,0,0},n=(b-a)*(e-c); BYTE *p=o+((y+y0)*bw+x+x0)*4; if(n<=0){ CopyMemory(p,s+(c*sw+a)*4,3); continue; } for(int j=c;j<e;j++) for(int i=a;i<b;i++){ const BYTE *q=s+(j*sw+i)*4; t[0]+=q[0]; t[1]+=q[1]; t[2]+=q[2]; } p[0]=(BYTE)(t[0]/n); p[1]=(BYTE)(t[1]/n); p[2]=(BYTE)(t[2]/n); } }
static HIMAGELIST biglist(int k){ static HIMAGELIST L[8]; if(!L[k]){ static const GUID IL={0x46EB5926,0x582E,0x4017,{0x9F,0xDF,0xE8,0x99,0x8D,0xAA,0x09,0x50}}; HRESULT (WINAPI *g)(int,REFIID,void**)=(void*)GetProcAddress(GetModuleHandleW(L"shell32.dll"),(LPCSTR)727); if(!g||g(k,&IL,(void**)&L[k])<0) L[k]=0; } return L[k]; }
static Th *thumb_get(Item *x,int z,HDC d){ WBuf f={0}; item_full(x,&f); for(int i=0;i<256;i++) if(thc[i].f&&thc[i].z==z&&thc[i].dm==x->dm&&!lstrcmpW(thc[i].f,f.p)){ wb_free(&f); return &thc[i]; } Th *t=&thc[thn++&255]; mem_free(t->f); mem_free(t->k); mem_free(t->w); t->f=f.p; t->z=z; t->dm=x->dm; t->k=mem_zalloc(z*z*4); t->w=mem_alloc(z*z*4); FillMemory(t->w,z*z*4,255);
  HBITMAP b=x->folder?0:extract(f.p); if(b){ BITMAP m; GetObjectW(b,sizeof m,&m); int w=m.bmWidth,h=m.bmHeight; BYTE *p=mem_alloc(w*h*4),*q; BITMAPINFO bi={0}; bi.bmiHeader.biSize=40; bi.bmiHeader.biWidth=w; bi.bmiHeader.biHeight=-h; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; if(GetDIBits(d,b,0,h,p,&bi,0)){ BOOL al=FALSE; for(int i=1;i<w*h;i++) if(p[i*4+3]!=p[3]) al=TRUE; if(p[3]&&p[3]!=255) al=TRUE; q=mem_alloc(w*h*4); for(int i=0;i<w*h;i++){ int a=al?p[i*4+3]:255; for(int c=0;c<3;c++){ int v=p[i*4+c]; p[i*4+c]=(BYTE)(v*a/255); q[i*4+c]=(BYTE)((v-255)*a/255+255); } } int dw,dh; if(h<w){ dw=z; dh=h*z/w; if(dh<2) dh=1; } else { dh=z; dw=w*z/h; if(dw<2) dw=1; } if(!iv[I_thumbnail_fill]&&w<=dw&&h<=dh){ dw=w; dh=h; } shrink(p,w,h,t->k,z,z,dw,dh,0); shrink(q,w,h,t->w,z,z,dw,dh,0); mem_free(q); mem_free(p); DeleteObject(b); return t; } mem_free(p); DeleteObject(b); }
  HIMAGELIST J=biglist(4),X=biglist(2); SHFILEINFOW s={0}; if(!SHGetFileInfoW(f.p,0,&s,sizeof s,SHGFI_SYSICONINDEX)||!s.iIcon) SHGetFileInfoW(f.p,x->folder?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL,&s,sizeof s,SHGFI_SYSICONINDEX|SHGFI_USEFILEATTRIBUTES); for(int n=0;n<2;n++){ HIMAGELIST L=n?X:J; int w,h; if(!L||!ImageList_GetIconSize(L,&w,&h)) continue; HBITMAP a=0,c=0; BYTE *p=icbits(L,d,s.iIcon,w,h,0,&a),*q=icbits(L,d,s.iIcon,w,h,0xffffff,&c); BOOL ok=p&&q; if(ok&&!n&&w>64&&X){ BOOL big=FALSE; for(int y=0;y<h&&!big;y++) for(int i=0;i<w;i++) if((i>=48||y>=48)&&(*(DWORD*)(q+(y*w+i)*4)&0xffffff)!=0xffffff){ big=TRUE; break; } ok=big; } if(ok){ int dw=z,dh=z; if(!iv[I_thumbnail_fill]&&w<=z&&h<=z){ dw=w; dh=h; } shrink(p,w,h,t->k,z,z,dw,dh,1); shrink(q,w,h,t->w,z,z,dw,dh,1); } if(a) DeleteObject(a); if(c) DeleteObject(c); if(ok) break; } return t; }
static void thumb_draw(HDC d,Th *t,int x,int y,COLORREF bg){ int z=t->z,B[3]={GetBValue(bg),GetGValue(bg),GetRValue(bg)}; BYTE *o=mem_alloc(z*z*4); for(int i=0;i<z*z;i++) for(int c=0;c<3;c++) o[i*4+c]=(BYTE)((t->w[i*4+c]-t->k[i*4+c])*B[c]/255+t->k[i*4+c]); BITMAPINFO bi={0}; bi.bmiHeader.biSize=40; bi.bmiHeader.biWidth=z; bi.bmiHeader.biHeight=-z; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; SetDIBitsToDevice(d,x,y,z,z,0,0,0,z,o,&bi,0); mem_free(o); }
/* FUN_004f1410: grade das miniaturas */
#if EV_VER==15
/* 1.5: o nome da miniatura ocupa varias linhas (media 4, grande 3, extragrande 2) */
static int thlines(Win *w){ return x15(w->view==1?"thumbnail_medium_text_lines":w->view==2?"thumbnail_large_text_lines":"thumbnail_extra_large_text_lines"); }
static int thtext(Win *w){ int n=thlines(w); return w->fh*(n<1?1:n); }
#else
static int thtext(Win *w){ return w->rowh; }
#endif
static void grid(Win *w,int *cols,int *cw,int *ch){ RECT r; GetClientRect(w->list,&r); int z=S(thumbsz(w->view)),n=(r.right-S(16))/(z+S(16)+S(4)*2); if(n<1) n=1; *cols=n; *cw=(r.right-S(16))/n; *ch=z+S(4)*2+S(12)+thtext(w); }
static void gridset(Win *w){ if(!w->view) return; int c,x,y; grid(w,&c,&x,&y); LPARAM p=MAKELPARAM(x,y); if(w->sp!=p){ w->sp=p; SendMessageW(w->list,LVM_SETICONSPACING,0,p); SendMessageW(w->list,LVM_ARRANGE,LVA_DEFAULT,0); } }
static void draw_thumbs(Win *w,HDC d){ RECT r; GetClientRect(w->list,&r); int nc,cw,ch,z=S(thumbsz(w->view)),p4=S(4); grid(w,&nc,&cw,&ch); POINT og={0}; SendMessageW(w->list,LVM_GETORIGIN,0,(LPARAM)&og); fillc(d,0,0,r.right,r.bottom,stbg(0)); int foc=GetFocus()==w->list?focused(w):-1; HWND ew=(HWND)SendMessageW(w->list,LVM_GETEDITCONTROL,0,0); int ed=ew?focused(w):-1; int first=og.y>0?og.y/ch*nc:0; if(og.y>=ch) first-=nc; if(first<0) first=0;
  for(int i=first;i<w->r.n;i++){ int x=S(16)+i%nc*cw,y=S(12)+i/nc*ch-og.y,bw=z+p4*2,bh=z+p4*2+thtext(w); if(y>=r.bottom) break; if(y+bh<=0) continue; int sv=SaveDC(d); IntersectClipRect(d,x,y,x+bw,y+bh); CSt q=cellst(w,i,S_NAME); COLORREF tb=stbg(q.t); fillc(d,x,y,bw,bh,tb); if(q.k==24){ COLORREF f=excolor[2]!=-1?rgb_of(excolor[2],0):mixc(stbg(4),tb); fillc(d,x,y,bw,1,f); fillc(d,x,y+bh-1,bw,1,f); fillc(d,x,y,1,bh,f); fillc(d,x+bw-1,y,1,bh,f); } if(i==foc) focusrc(d,x,y,bw,bh,0,0,tb);
    thumb_draw(d,thumb_get(w->r.v[i],z,d),x+p4,y+p4,tb);
    if(i!=ed){ WBuf n={0}; item_col(w->r.v[i],S_NAME,&n); u8 *m=mem_zalloc(n.n+1); if(iv[I_show_highlighted_search_terms]&&w->q&&*w->search) { if(EV_VER==15) q_highlight(w->q,n.p,n.n,FALSE,m); else q_marca(w->q,w->r.v[i],FALSE,m,n.n,w->r.n); }
#if EV_VER==15
    find_mask(w,i,n.p,n.n,m);
#endif
    int tw=runsw(w,d,n.p,n.n,m,q.t),tx=x+p4; if(tw<=z) tx+=z/2-tw/2; 
#if EV_VER==15
      (void)tx; int L=thlines(w),i0=0,ty=y+p4+z; for(int l=0;l<L&&i0<n.n;l++,ty+=w->fh){ int k=n.n,c=0; if(l<L-1&&runsw(w,d,n.p+i0,k-i0,m+i0,q.t)>z){ int cut=0; for(c=i0+1;c<n.n;c++){ WCHAR a=n.p[c-1],b=n.p[c]; BOOL pa=!IsCharAlphaNumericW(a),pb=b!=' '&&!IsCharAlphaNumericW(b); int e=c; while(e>i0&&n.p[e-1]==' ') e--; if(runsw(w,d,n.p+i0,e-i0,m+i0,q.t)>z) break; if(pa||pb) cut=c; } k=cut?cut:c-1>i0?c-1:i0+1; } int e=k; while(e>i0+1&&n.p[e-1]==' '&&k<n.n) e--; int lw=runsw(w,d,n.p+i0,e-i0,m+i0,q.t),lx=x+p4,cw2=runsw(w,d,n.p+i0,k-i0,m+i0,q.t); if(cw2<=z) lx+=z/2-cw2/2; drawruns(w,d,lx,ty,z,w->fh,n.p+i0,e-i0,m+i0,q.t,lw); i0=k; if(i0==n.n && ty+w->fh+p4<y+bh) fillc(d,x,ty+w->fh+p4,bw,y+bh-ty-w->fh-p4,stbg(0)); }
#else
      drawruns(w,d,tx,y+p4+z,z,w->rowh,n.p,n.n,m,q.t,tw);
#endif
      mem_free(m); wb_free(&n); } RestoreDC(d,sv); } }
/* a linha e montada num bitmap e copiada de uma vez: menos idas a janela; espelhado, dentro de outro desenho ou com poucas cores, vai direto */
static void draw_lin(Win *w,HDC d,int i,int x0,int y,int h,int right){ static HDC m; static HBITMAP b; static HGDIOBJ v; static int bw,bh; static BOOL uso; if(uso||right<=0||h<=0||(GetLayout(d)&LAYOUT_RTL)||GetDeviceCaps(d,BITSPIXEL)<24){ draw_row(w,d,i,x0,y,h,right); return; }
  if(!m) m=CreateCompatibleDC(d); if(right>bw||h>bh||right<bw/2){ HBITMAP n=CreateCompatibleBitmap(d,right,h); if(!m||!n){ if(n) DeleteObject(n); draw_row(w,d,i,x0,y,h,right); return; } HGDIOBJ k=SelectObject(m,n); if(!v) v=k; if(b) DeleteObject(b); b=n; bw=right; bh=h; }
  uso=TRUE; int sv=SaveDC(m); SelectObject(m,GetCurrentObject(d,OBJ_FONT)); SetTextColor(m,GetTextColor(d)); SetBkColor(m,GetBkColor(d)); SetViewportOrgEx(m,0,-y,0); draw_row(w,m,i,x0,y,h,right); BitBlt(d,0,y,right,h,m,0,y,SRCCOPY); RestoreDC(m,sv); uso=FALSE; }
static LRESULT cdraw(Win *w,NMLVCUSTOMDRAW *c){ if(w->net&&!w->pgask&&c->nmcd.dwDrawStage==CDDS_PREPAINT){ int o,k; etp_rows(w,&o,&k); if(!etp_have(w->net,o,k)){ w->pgask=1; PostMessageW(w->h,0x403,0,0); } } HWND l=w->list; HDC d=c->nmcd.hdc; if(w->view){ if(c->nmcd.dwDrawStage==CDDS_PREPAINT){ int sv=SaveDC(d); draw_thumbs(w,d); RestoreDC(d,sv); return CDRF_SKIPDEFAULT; } return CDRF_DODEFAULT; } if(c->nmcd.dwDrawStage==CDDS_PREPAINT){ RECT r,q; GetClientRect(l,&r); int top=(int)SendMessageW(l,LVM_GETTOPINDEX,0,0),y=0,h=w->rowh; HWND hd=(HWND)SendMessageW(l,LVM_GETHEADER,0,0); if(hd){ GetWindowRect(hd,&q); y=q.bottom-q.top; } q.left=LVIR_BOUNDS; if(w->r.n&&SendMessageW(l,LVM_GETITEMRECT,top,(LPARAM)&q)){ h=q.bottom-q.top; w->rowh=h; } if(h<=0) h=S(17); int x=-GetScrollPos(l,SB_HORZ); int i=top+(w->r.n>top?w->r.n-top:0),yy=y+(i-top)*h; BOOL liso=!iv[I_alternate_row_color]&&w->hot<w->r.n; if(EV_VER==15) liso=liso&&lisa15(w); if(liso){ if(yy<r.bottom) draw_row(w,d,i,x,yy,r.bottom-yy,r.right); /* linhas vazias iguais: um bloco so */ } else for(;yy<r.bottom;i++,yy+=h) draw_lin(w,d,i,x,yy,h,r.right); return CDRF_NOTIFYITEMDRAW; }
  if(c->nmcd.dwDrawStage==CDDS_ITEMPREPAINT){ int i=(int)c->nmcd.dwItemSpec; RECT r,q; GetClientRect(l,&r); q.left=LVIR_BOUNDS; if(i<w->r.n&&SendMessageW(l,LVM_GETITEMRECT,i,(LPARAM)&q)){ RECT z={0,q.top,r.right,q.bottom}; if(RectVisible(d,&z)){ int sv=SaveDC(d); draw_lin(w,d,i,q.left,q.top,q.bottom-q.top,r.right); RestoreDC(d,sv); } } return CDRF_SKIPDEFAULT; } return CDRF_DODEFAULT; }
static int iconix(Item *x){ static struct { WCHAR e[24]; int i; } c[512]; static int n; WCHAR k[24]; BOOL own=FALSE; if(x->folder) lstrcpyW(k,L"\\"); else { k[0]='.'; wcpyn(k+1,item_ext(x),23); static const WCHAR *O[]={L".exe",L".ico",L".lnk",L".cur",L".scr",L".url"}; for(int i=0;i<6;i++) if(!lstrcmpiW(k,O[i])) own=!iv[I_icons_only]; } SHFILEINFOW s={0}; if(own){ static struct { Item *x; WCHAR *n; u64 dm,z; DWORD t; int i; } ci[257]; UINT hz=(UINT)((ULONG_PTR)x/8%257); DWORD tk=GetTickCount(); if(ci[hz].x==x&&ci[hz].n==x->name&&ci[hz].dm==x->dm&&ci[hz].z==x->size&&tk-ci[hz].t<10000) return ci[hz].i; /* nao reabre o arquivo a cada desenho */ WBuf f={0}; item_full(x,&f); SHGetFileInfoW(f.p,0,&s,sizeof s,SHGFI_SYSICONINDEX|SHGFI_SMALLICON); wb_free(&f); if(s.iIcon){ ci[hz].x=x; ci[hz].n=x->name; ci[hz].dm=x->dm; ci[hz].z=x->size; ci[hz].t=tk; ci[hz].i=s.iIcon; return s.iIcon; } } for(int i=0;i<n;i++) if(!lstrcmpiW(c[i].e,k)) return c[i].i; SHGetFileInfoW(x->folder?L"x":k[1]?k:L"x",x->folder?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL,&s,sizeof s,SHGFI_SYSICONINDEX|SHGFI_SMALLICON|SHGFI_USEFILEATTRIBUTES); if(n<512){ lstrcpyW(c[n].e,k); c[n++].i=s.iIcon; } return s.iIcon; }
static LRESULT notify(Win *w,NMHDR *h){
#if EV_VER==15
  if(h->hwndFrom==w->stat&&w->stat&&(h->code==NM_RCLICK||h->code==NM_DBLCLK)){ int p=(int)((NMMOUSE*)h)->dwItemSpec; if(p<0) p=(int)SendMessageW(w->stat,SB_GETPARTS,0,0)-1; if(h->code==NM_DBLCLK) return dbl_estado(w,p); ctx_estado(w,p); return 1; }
#endif
  if(h->hwndFrom==w->list) switch(h->code){
  case LVN_GETDISPINFOW: { NMLVDISPINFOW *d=(void*)h; int i=d->item.iItem,o[NCOL],n=colorder(o); if(i<0||i>=w->r.n) return 0;
#if EV_VER==15
    col_row=i; col_q=w->q;
#endif
    Item *x=w->r.v[i]; if((d->item.mask&LVIF_TEXT)&&d->item.iSubItem<n){ WBuf b={0}; item_col(x,w->view?S_NAME:o[d->item.iSubItem],&b); wcpyn(d->item.pszText,b.p?b.p:L"",d->item.cchTextMax); wb_free(&b); } if(d->item.mask&LVIF_IMAGE) d->item.iImage=w->view?0:iconix(x); return 0; }
  case NM_CUSTOMDRAW: return cdraw(w,(NMLVCUSTOMDRAW*)h);
  case LVN_COLUMNCLICK: { NMLISTVIEW *l=(void*)h; int o[NCOL],n=colorder(o); if(l->iSubItem<n){ int c=col_key(o[l->iSubItem]); if(c<0) return 0; if(EV_VER==15) remember(w); setsort(w,c,c==w->sort?!w->asc:!descfirst(c)); } return 0; }
  case NM_DBLCLK: case NM_CLICK: if((h->code==NM_DBLCLK)!=(iv[I_single_click_open]==1)){ NMITEMACTIVATE *a=(void*)h; if(a->iItem>=0){ int o[NCOL],n=colorder(o); if(iv[I_double_click_path]&&!w->view&&a->iSubItem<n&&o[a->iSubItem]==S_PATH) each_open(w,1); else each_open(w,0); } } return 0;
  case NM_RCLICK: { POINT p; GetCursorPos(&p); ctx_menu(w,p.x,p.y); return 1; } case LVN_BEGINDRAG: drag(w); return 0; case LVN_ITEMCHANGED: case LVN_ODSTATECHANGED: nav_muda(w); PostMessageW(w->h,WM_APP+20,0,0); return 0;
  case LVN_BEGINLABELEDITW: { if(!iv[I_allow_rename]) return TRUE; HWND e=(HWND)SendMessageW(w->list,LVM_GETEDITCONTROL,0,0); NMLVDISPINFOW *d=(void*)h; Item *x=d->item.iItem<w->r.n?w->r.v[d->item.iItem]:0; if(x&&e&&!x->folder&&iv[I_rename_select_filepart_only]<2){ int k=x->len; while(k>0&&x->name[k-1]!='.') k--; if(k>1) PostMessageW(e,EM_SETSEL,0,k-1); } return FALSE; } case LVN_ENDLABELEDITW: { NMLVDISPINFOW *d=(void*)h; return do_rename(w,d->item.iItem,d->item.pszText); }
  case LVN_ODFINDITEMW: { NMLVFINDITEMW *f=(void*)h; if(!(f->lvfi.flags&LVFI_STRING)) return -1; int n=wlen(f->lvfi.psz); for(int k=0;k<w->r.n;k++){ int i=(f->iStart+k)%w->r.n; if(!wncmpi_ascii(w->r.v[i]->name,f->lvfi.psz,n)) return i; } return -1; } }
  HWND hd=(HWND)SendMessageW(w->list,LVM_GETHEADER,0,0); if(h->hwndFrom==hd&&h->code==HDN_ENDDRAG){ PostMessageW(w->h,WM_APP+21,0,0); return 0; } if(EV_VER!=15&&h->hwndFrom==hd&&h->code==NM_RCLICK){ HMENU m=CreatePopupMenu(); for(int i=0;i<13;i++) AppendMenuW(m,MF_STRING|(cols[SO[i].c].vis?MF_CHECKED:0)|(i?0:MF_GRAYED),i+1,T(SO[i].t)); AppendMenuW(m,MF_SEPARATOR,0,0); AppendMenuW(m,MF_STRING,0xa034,T(753)); POINT p; GetCursorPos(&p); int r=TrackPopupMenu(m,TPM_RETURNCMD,p.x,p.y,0,w->h,0); DestroyMenu(m); if(r==0xa034) win_cmd(w,r); else if(r>1){ cols_save(w); int c=SO[r-1].c; cols[c].vis=!cols[c].vis; cols_all(); } return 1; } return 0; }
/* ---- barra (edicao de busca) ---- */
static void rebarbg(HWND h,HDC d,RECT *r){ HTHEME (WINAPI *ot)(HWND,LPCWSTR); HRESULT (WINAPI *dt)(HTHEME,HDC,int,int,const RECT*,const RECT*); HRESULT (WINAPI *ct)(HTHEME); HMODULE u=LoadLibraryW(L"uxtheme.dll"); FillRect(d,r,GetSysColorBrush(COLOR_BTNFACE)); if(!u) return; ot=(void*)GetProcAddress(u,"OpenThemeData"); dt=(void*)GetProcAddress(u,"DrawThemeBackground"); ct=(void*)GetProcAddress(u,"CloseThemeData"); HTHEME t=ot?ot(h,L"REBAR"):0; if(t){ dt(t,d,0,0,r,0); ct(t); } }
static LRESULT CALLBACK barproc(HWND h,UINT m,WPARAM a,LPARAM b){ Win *w=of(h); if(w) switch(m){ case WM_SIZE: bar_layout(w); return 0;
#if EV_VER==15
  case WM_CONTEXTMENU: return ctx_barra(w,(HWND)a,b);
#endif
  case WM_ERASEBKGND: return 1; case WM_CTLCOLOREDIT:
#if EV_VER==15
    if(dk()){ static HBRUSH eb; if(!eb) eb=CreateSolidBrush(ubg(5)); SetBkColor((HDC)a,ubg(5)); SetTextColor((HDC)a,ufg(5)); return (LRESULT)eb; }
#endif
    SetBkColor((HDC)a,GetSysColor(COLOR_WINDOW)); return (LRESULT)GetSysColorBrush(COLOR_WINDOW); case WM_MOUSELEAVE: if(w->dhot){ w->dhot=0; InvalidateRect(h,0,FALSE); } return 0; case WM_MOUSEMOVE: { int k=dropw(),x=(short)LOWORD(b),t=k&&x>=split(w)-k&&x<split(w); if(t!=w->dhot){ w->dhot=t; InvalidateRect(h,0,FALSE); if(t){ TRACKMOUSEEVENT e={sizeof e,TME_LEAVE,h,0}; TrackMouseEvent(&e); } } return 0; }
  case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { int k=dropw(),x=(short)LOWORD(b); SetFocus(w->edit); if(k&&x>=split(w)-k&&x<split(w)) drop_open(w,TRUE); return 0; }
  case WM_PAINT: { PAINTSTRUCT p; HDC d=BeginPaint(h,&p); RECT r,q; GetClientRect(h,&r); SetRect(&q,S(3)+barl(w),S(2)+TB,split(w),S(2)+TB+S(8)+w->edh);
#if EV_VER==15
    if(dk()){ if(w->filt&&!w->fesq) q.right-=S(4); EndPaint(h,&p); InvalidateRect(h,0,FALSE); Buf bf; HDC e=bufon(h,&bf); barpaint(w,e,&r,&q,dropw()); bufoff(h,&bf); return 0; }
#endif
    rebarbg(h,d,&r); FillRect(d,&q,GetSysColorBrush(COLOR_WINDOW)); static HTHEME (WINAPI *ot)(HWND,LPCWSTR); static HRESULT (WINAPI *dt)(HTHEME,HDC,int,int,const RECT*,const RECT*); static HRESULT (WINAPI *ct)(HTHEME); if(!ot){ HMODULE u=LoadLibraryW(L"uxtheme.dll"); ot=(void*)GetProcAddress(u,"OpenThemeData"); dt=(void*)GetProcAddress(u,"DrawThemeBackground"); ct=(void*)GetProcAddress(u,"CloseThemeData"); } HTHEME t=ot?ot(h,L"EDIT"):0; if(t){ dt(t,d,1,GetFocus()==w->edit?5:1,&q,0); ct(t); } else DrawEdge(d,&q,EDGE_SUNKEN,BF_RECT); if(dropw()){ RECT z={q.right-dropw(),q.top,q.right,q.bottom}; HTHEME c=ot?ot(h,L"COMBOBOX"):0; if(c){ dt(c,d,6,w->dhot?2:1,&z,0); ct(c); } else { z.top+=2; z.bottom-=2; z.right-=2; DrawFrameControl(d,&z,DFC_SCROLL,DFCS_SCROLLCOMBOBOX); } } EndPaint(h,&p); return 0; }
  case WM_COMMAND: if((HWND)b==w->edit){ if(HIWORD(a)==EN_CHANGE){
#if EV_VER==15
      if(w->xb) InvalidateRect(w->xb,0,FALSE);
      pw_mudou(w);
#endif
    } if(HIWORD(a)==EN_CHANGE&&!w->nohist&&iv[I_search_as_you_type]){
#if EV_VER==15
 if(x15("search_history_add_delay")) SetTimer(h,4,x15("search_history_add_delay"),0);
#endif
 win_search(w,FALSE); } if(HIWORD(a)==EN_SETFOCUS||HIWORD(a)==EN_KILLFOCUS) InvalidateRect(h,0,FALSE); } if(w->filt&&(HWND)b==w->filt&&HIWORD(a)==CBN_SELCHANGE)filter_on(w,(int)SendMessageW(w->filt,CB_GETCURSEL,0,0)); return 0; } return DefWindowProcW(h,m,a,b); }
BOOL search_command(Win *w);
#if EV_VER==15
static void drop_close(void);
#include "palavra15.h"
#endif
static LRESULT CALLBACK editproc(HWND h,UINT m,WPARAM a,LPARAM b){ Win *w=of(h);
#if EV_VER==15
 if(m==WM_CONTEXTMENU){ SetFocus(h); ctx_edit(w,b); return 0; }
#endif
 if(m==WM_SETFOCUS) w->focus=0;
#if EV_VER==15
 if(m==WM_KILLFOCUS) pw_fecha();
 if(m==WM_KILLFOCUS&&iv[I_search_as_you_type]&&x15("search_history_add_on_kill_focus")) remember(w);
#endif
  if(m==WM_KEYDOWN){ if(a==VK_DOWN||a==VK_UP||a==VK_NEXT||a==VK_PRIOR){ if(w->r.n){ SetFocus(w->list); move_focus(w,a==VK_UP||a==VK_PRIOR?w->r.n-1:0,FALSE,FALSE); } return 0; } if(a==VK_RETURN){ if(search_command(w)) return 0; if(!iv[I_search_as_you_type]) win_search(w,TRUE); if(!selcount(w)) remember(w); if(selcount(w)) each_open(w,0); else if(w->r.n){ SetFocus(w->list); setst(w,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED); } return 0; } if(a==VK_TAB){ SetFocus(w->filt&&GetKeyState(VK_SHIFT)>=0&&iv[I_filters_tab_stop]?w->filt:w->list); return 0; } } if(m==WM_CHAR&&(a==VK_RETURN||a==VK_TAB||a==127||a==27)) return 0; if(m==WM_MOUSEWHEEL) return SendMessageW(w->list,m,a,b); if(m==WM_LBUTTONDOWN&&GetFocus()!=h&&iv[I_select_search_on_mouse_click]){ SetFocus(h); SendMessageW(h,EM_SETSEL,0,-1); return 0; } 
#if EV_VER==15
 if(m==WM_CHAR||m==WM_KEYDOWN){ pw_dig++; LRESULT r=CallWindowProcW(oedit,h,m,a,b); pw_dig--; return r; }
#endif
 return CallWindowProcW(oedit,h,m,a,b); }
static void sethot(Win *w,int i){ if(i==w->hot) return; int o=w->hot; w->hot=i; if(!iv[I_show_mouseover]&&!w->view) return; if(o>=0) SendMessageW(w->list,LVM_REDRAWITEMS,o,o); if(i>=0) SendMessageW(w->list,LVM_REDRAWITEMS,i,i); }
#if EV_VER==15
#include "salto15.h"
#endif
static LRESULT CALLBACK listproc(HWND h,UINT m,WPARAM a,LPARAM b){
#if defined(LITE)&&!defined(TESTE_LISTA) /* a lista da Lite nao responde a outros processos */
 if(m>=LVM_FIRST&&m<LVM_FIRST+0x100&&!own&&InSendMessage()) return 0;
#endif
 Win *w=of(h); if(m==WM_SETFOCUS){ w->focus=1;
#if EV_VER==15
 if(w->edit&&iv[I_search_as_you_type]&&x15("search_history_add_on_listview_set_focus")) remember(w);
#endif
 }
#if EV_VER==15
 if(w){ if(m==WM_CHAR&&salto_letra(w,(WCHAR)a,b)) return 0; if(m==WM_TIMER&&!a&&w->jt){ salto_fim(w); return 0; } if(m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN||(m==WM_KEYDOWN&&a>=VK_PRIOR&&a<=VK_DOWN)) salto_para(w); }
#endif
 if(m==WM_MOUSEMOVE){ LVHITTESTINFO t={0}; t.pt.x=(short)LOWORD(b); t.pt.y=(short)HIWORD(b); if(!w->view&&(EV_VER!=15||!iv[I_full_row_select])) t.pt.x=0; /* a direita das colunas tambem conta */ int i=(int)SendMessageW(h,w->view?LVM_HITTEST:LVM_SUBITEMHITTEST,0,(LPARAM)&t); if(w->hot<0&&i>=0){ TRACKMOUSEEVENT e={sizeof e,TME_LEAVE,h,0}; TrackMouseEvent(&e); } sethot(w,i); } else if(m==WM_MOUSELEAVE) sethot(w,-1); if(m==WM_SIZE){ LRESULT q=CallWindowProcW(olist,h,m,a,b); if(w) gridset(w); return q; } if(m==WM_KEYDOWN&&a==VK_TAB){ SetFocus(w->edit); return 0; } if(m==WM_MOUSEWHEEL&&(LOWORD(a)&MK_CONTROL)&&iv[I_ctrl_mouse_wheel_action]){ win_cmd(w,(short)HIWORD(a)>0?0x9c5e:0x9c5f); return 0; } return CallWindowProcW(olist,h,m,a,b); }
/* ---- janela ---- */
static void savepos(Win *w){ WINDOWPLACEMENT p={sizeof p}; if(GetWindowPlacement(w->h,&p)){ if(w->full){ p.rcNormalPosition=w->frc; p.showCmd=w->fzoom?SW_SHOWMAXIMIZED:SW_SHOWNORMAL; } iv[I_window_x]=p.rcNormalPosition.left; iv[I_window_y]=p.rcNormalPosition.top; iv[I_window_wide]=p.rcNormalPosition.right-p.rcNormalPosition.left; iv[I_window_high]=p.rcNormalPosition.bottom-p.rcNormalPosition.top; iv[I_maximized]=p.showCmd==SW_SHOWMAXIMIZED; } cols_save(w); cols_pos(w); if(!iv[I_home_search]) iset(I_search,w->search); static const WCHAR *N[S_N]={L"Name",L"Path",L"Size",L"Extension",L"Type",L"Date Modified",L"Date Created",L"Attributes",L"File List Filename",L"Run Count",L"Date Recently Changed",L"Date Accessed",L"Date Run"}; if(!iv[I_home_sort]){ int so=w->sort;
#if EV_VER==15
  so=w->bsort; if(so>=0x50){ int p=px_of(so); if(p>=0){ WCHAR t[64]; int m=0; for(const char *e=px_en(p);*e&&m<63;) t[m++]=(u8)*e++; t[m]=0; iset(I_sort,t); } }
#endif
  if(so<S_N) iset(I_sort,N[so]); iv[I_sort_ascending]=EV_VER==15?w->basc:w->asc; } if(!iv[I_home_match_case]) iv[I_match_case]=w->o.mcase; if(!iv[I_home_match_whole_word]) iv[I_match_whole_word]=w->o.mword; if(!iv[I_home_match_path]) iv[I_match_path]=w->o.mpath; if(!iv[I_home_match_diacritics]) iv[I_match_diacritics]=w->o.mdia; if(!iv[I_home_regex]) iv[I_match_regex]=w->o.regex; if(!iv[I_home_view]){ int vw=w->tv?w->bv:w->view; iv[I_view]=vw?1:0; if(w->tv) iv[I_thumbnail_size]=w->bz; else if(vw) iv[I_thumbnail_size]=thumbsz(vw); } if(!iv[I_home_index]){ iv[I_index]=w->net?2:w->flist?1:0; if(w->net){ iset(I_index_etp_server,etp_conn(w->net)); iv[I_index_link_type]=etp_link(w->net); } else if(w->flist) iset(I_index_file_list,w->flist); } iv[I_ontop]=w->ontop;
#if EV_VER==15
  mv_ini(w);
#endif
  if(!iv[I_home_filter]) iset(I_filter,w->filter>0&&w->filter<nfilters?filters[w->filter].name:L""); }
#if EV_VER==15
#define SALVA_SESSAO session_save();
#else
#define SALVA_SESSAO
#endif
static void save_all(void){
#if EV_VER==15
  if(wins) cj_sel(wins);
#endif
  if(wins) savepos(wins); ini_save(ini_path); hist_save(); }
void app_exit(void){ if(quitting) return; quitting=TRUE; dbg(DY,L"shutdown\n"); save_all(); SALVA_SESSAO dbg(DY,L"destroy ui\n"); while(wins) DestroyWindow(wins->h); index_stop(); if(trayon){ NOTIFYICONDATAW n={0}; n.cbSize=NOTIFYICONDATAW_V2_SIZE; n.hWnd=appwnd; n.uID=1; Shell_NotifyIconW(NIM_DELETE,&n); }
#ifndef NONET
  net_stop();
#endif
  PostQuitMessage(0); }
static LRESULT CALLBACK winproc0(HWND h,UINT m,WPARAM a,LPARAM b){ Win *w=of(h); if(!w) return DefWindowProcW(h,m,a,b); if(cm2&&(m==WM_INITMENUPOPUP||m==WM_DRAWITEM||m==WM_MEASUREITEM)&&SUCCEEDED(cm2->lpVtbl->HandleMenuMsg(cm2,m,a,b))) return m==WM_INITMENUPOPUP?0:TRUE; switch(m){ case WM_TIMER: if(a==4){ KillTimer(h,4); if(iv[I_search_as_you_type]) remember(w); return 0; } if(a==2){ KillTimer(h,2); win_flash(w,0); return 0; } RQ(w,a); break; case WM_SIZE: if(w->net&&!w->pgask){ w->pgask=1; PostMessageW(h,0x403,0,0); } if(a==SIZE_MINIMIZED){ if(iv[I_minimize_to_tray]&&trayon) ShowWindow(h,SW_HIDE); } else win_layout(w); return 0; case WM_SETFOCUS: 
#if EV_VER==15
  if(!iv[I_focus_search_on_activate]){ foco_volta(w,0); return 0; }
#endif
  SetFocus(w->focus&&!iv[I_focus_search_on_activate]?w->list:w->edit); return 0;  case WM_COMMAND:
#if EV_VER==15
 if(LOWORD(a)==0xa35f) return w->omit_on; if(LOWORD(a)==0xa36a) return w->temp_on;
#endif
 win_cmd(w,LOWORD(a)); return 0; case WM_NOTIFY: return notify(w,(NMHDR*)b); case WM_ERASEBKGND: return 1; case 0x403: etp_page(w); return 0; case WM_APP+21: cols_save(w); cols_pos(w); cols_all(); return 0; case WM_APP+20: { MSG q; while(PeekMessageW(&q,h,WM_APP+20,WM_APP+20,PM_REMOVE)); win_status(w); preview_update(w); return 0; } case WM_CONTEXTMENU: if((HWND)a==w->list&&b==-1) win_cmd(w,0xa056);
#if EV_VER==15
   else if((HWND)a!=w->list){ RECT r; POINT p={(short)LOWORD(b),(short)HIWORD(b)}; GetClientRect(h,&r); ScreenToClient(h,&p); if(!PtInRect(&r,p)) return DefWindowProcW(h,m,a,b); ctx15(w,(short)LOWORD(b),(short)HIWORD(b),w->mbw&&(HWND)a==w->mbw?8:0); }
#endif
   return 0;
#if EV_VER==15
  case WM_NCRBUTTONUP: if(a==HTMENU){ ctx15(w,(short)LOWORD(b),(short)HIWORD(b),8); return 0; } break;
#endif

  case WM_INITMENUPOPUP: { HMENU mb=GetMenu(h); for(int i=0;i<NMENU;i++) if(GetSubMenu(mb,i)==(HMENU)a) menu_fill(w,(HMENU)a,i); return 0; } case WM_SETTINGCHANGE: case WM_THEMECHANGED:
#if EV_VER==15
    { int o=dkc; dkc=-1; if(o!=dk()){ styles15(dk()); theme_all(w); } }
#endif
    win_layout(w); break;
#if EV_VER==15
  case WM_SYSCOMMAND: if((a&0xfff0)==SC_KEYMENU&&b!=' '&&b!='-'&&!menu_vis(w)&&!w->malt){ w->malt=1; menu_make(w); win_layout(w); LRESULT q=msyskey(w,a,b)?0:DefWindowProcW(h,m,a,b); w->malt=0; menu_make(w); win_layout(w); return q; } if(msyskey(w,a,b)) return 0; break; case WM_MENUSELECT: msel(w,a,b); break;
#endif
  case WM_QUERYENDSESSION: save_all(); SALVA_SESSAO return TRUE; case WM_ENDSESSION: if(a){ save_all(); SALVA_SESSAO db_save(); } return 0; case WM_GETMINMAXINFO: ((MINMAXINFO*)b)->ptMinTrackSize.x=S(160); return 0;
  case WM_DROPFILES: { WCHAR f[1024]; if(DragQueryFileW((HDROP)a,0,f,1024)){ WCHAR *s=wfmt(L"\"%s\"",f); win_set_search(w,s); mem_free(s); } DragFinish((HDROP)a); return 0; }
  case WM_CLOSE: if(*w->search) remember(w); savepos(w); if(!w->next&&wins==w){ if(iv[I_run_in_background]){ save_all(); DestroyWindow(h); } else app_exit(); } else DestroyWindow(h); return 0;
  case WM_DESTROY: {
#if EV_VER==15
    omit_clear(&w->temp_list);
#endif
#if EV_VER==15
    if(!quitting){ session_close_window(w); } pan_kill(w); ab_kill(w); session_clear_stack_of(w); if(curw==w) curw=0; mem_free(w->cl); w->cl=0;
#endif
    for(Win **p=&wins;*p;p=&(*p)->next) if(*p==w){ *p=w->next; break; } SetWindowLongPtrW(h,GWLP_USERDATA,0); SetWindowLongPtrW(w->bar,GWLP_USERDATA,0); if(w->net){ Etp *e=w->net; w->net=0; etp_free(e); } if(EV_VER==15) NVFIM(w); mem_free(w->r.v); q_free(w->q); fver++; if(w->font) DeleteObject(w->font); if(w->bold) DeleteObject(w->bold); return 0; } case WM_NCDESTROY: break; } return DefWindowProcW(h,m,a,b); }
static int sortid(const WCHAR *s){ static const WCHAR *N[S_N]={L"Name",L"Path",L"Size",L"Extension",L"Type",L"Date Modified",L"Date Created",L"Attributes",L"File List Filename",L"Run Count",L"Date Recently Changed",L"Date Accessed",L"Date Run"}; for(int i=0;i<S_N;i++) if(!wcmpi_ascii(N[i],s)) return i;
#if EV_VER==15
  if(s) for(int p=0;p<px_n();p++){ const char *e=px_en(p); const WCHAR *q=s; while(*e&&(*e|32)==(*q|32)) e++,q++; if(!*e&&!*q){ int k=px_key(p); if(k>=0) return k; } }
#endif
  return -1; }
/* FUN_004cc830/FUN_004d02f0: home_X so marca que o valor e fixo; o valor fica em match_X, search, filter, sort, view */
static void home_opts(Win *w,BOOL all){ w->fz=0; if(all||iv[I_home_match_case]) w->o.mcase=iv[I_match_case]; if(all||iv[I_home_match_whole_word]) w->o.mword=iv[I_match_whole_word]; if(all||iv[I_home_match_path]) w->o.mpath=iv[I_match_path]; if(all||iv[I_home_match_diacritics]) w->o.mdia=iv[I_match_diacritics]; if(all||iv[I_home_regex]) w->o.regex=iv[I_match_regex]; if(all||iv[I_home_filter]){ w->filter=0; for(int i=0;i<nfilters;i++) if(*isv[I_filter]&&!lstrcmpiW(filters[i].name,isv[I_filter])) w->filter=i; } }
static void win_list(Win *w,const WCHAR *fl){ if(w->fdb||!fl) return; w->fdb=mem_zalloc(sizeof(Db)); if(efu_load(w->fdb,fl,0)<0){ mem_free(w->fdb); w->fdb=0; } else { w->flist=wdup(fl); win_apply(w); } }
void win_home(Win *w){
#if EV_VER==15
  if(x15("home_omit_results")) omit_switch(w,FALSE,x15("omit_results")); if(x15("home_temp_omit_results")) omit_switch(w,TRUE,x15("temp_omit_results"));
#endif
  home_opts(w,FALSE); if(w->filt) SendMessageW(w->filt,CB_SETCURSEL,w->filter,0); if(iv[I_home_sort]) setsort(w,sortid(isv[I_sort]),iv[I_sort_ascending]); if(iv[I_home_view]) setview(w,savedview()); if(iv[I_home_search]) win_set_search(w,isv[I_search]); if(iv[I_home_index]&&iv[I_index]==1) win_list(w,isv[I_index_file_list]); if(iv[I_home_index]&&iv[I_index]==2) etp_connect(w,isv[I_index_etp_server],iv[I_index_link_type]); else if(iv[I_home_index]) etp_local(w); win_apply(w); int k=iv[I_select_search_on_set_mode]; if(k==1) SendMessageW(w->edit,EM_SETSEL,0,-1); else if(k==2) SendMessageW(w->edit,EM_SETSEL,0x7fffffff,0x7fffffff); SetFocus(w->edit); }
Win *win_new(const WCHAR *search,const WCHAR *fl){ Win *w=mem_zalloc(sizeof *w); Win *pv=wins;
#if EV_VER==15
  if(pv){ if(cjn&&curw) pv=curw; else cj_sel(pv); cols_save(pv); cols_pos(pv); mv_ini(pv); }
#endif
  w->hot=-1; w->fesq=!iv[I_filters_right_align]; w->search=wdup(L""); w->iback=-1; w->sort=sortid(isv[I_sort]); w->asc=iv[I_sort_ascending]; if(w->sort<0){ w->sort=S_RUNS; w->asc=0; } if(pv){ w->o=pv->o; w->filter=pv->filter; if(!iv[I_home_sort]){ w->sort=pv->sort; w->asc=pv->asc; } } w->bsort=w->sort; w->basc=w->asc; if(EV_VER==15&&fastsort(w->sort)) w->fs1=w->sort+1,w->fsa=w->asc; home_opts(w,!pv);
  HMENU mb=menubar(); int cw=S(256+256+96+153)+GetSystemMetrics(SM_CXVSCROLL),ch=cw*7/9; RECT r={0,0,cw,ch}; AdjustWindowRectEx(&r,WS_OVERLAPPEDWINDOW,TRUE,0); int ww=r.right-r.left,wh=r.bottom-r.top,x=CW_USEDEFAULT,y=CW_USEDEFAULT; if(pv){ RECT q; GetWindowRect(pv->h,&q); x=q.left+0x16; y=q.top+0x16; ww=q.right-q.left; wh=q.bottom-q.top; } else if(iv[I_window_wide]>0){ RECT q={iv[I_window_x],iv[I_window_y],iv[I_window_x]+iv[I_window_wide],iv[I_window_y]+iv[I_window_high]}; ww=q.right-q.left; wh=q.bottom-q.top; if(MonitorFromRect(&q,MONITOR_DEFAULTTONULL)){ x=q.left; y=q.top; } } WCHAR *cls=instance&&*instance?wfmt(L"EVERYTHING_(%s)",instance):wdup(L"EVERYTHING");
  w->h=CreateWindowExW(WS_EX_APPWINDOW,cls,T(0),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,x,y,ww,wh,0,mb,inst,0); mem_free(cls); if(!w->h){ mem_free(w); return 0; } w->next=wins; wins=w; w->bar=CreateWindowExW(0,L"EVERYTHING_TOOLBAR",0,0x56000000,0,0,0,0,w->h,(HMENU)ID_BAR,inst,0); w->edit=CreateWindowExW(0,L"EDIT",L"",0x56010080,0,0,0,0,w->bar,(HMENU)ID_EDIT,inst,0); HFONT ef=fontcfg[1].size||(fontcfg[1].font&&*fontcfg[1].font)?fcfg(1,FALSE):barfont(); SendMessageW(w->edit,WM_SETFONT,(WPARAM)ef,0); SendMessageW(w->edit,EM_LIMITTEXT,0x7ffffffe,0); w->edh=fonth(ef);
#if EV_VER==15
  w->mm=mb; w->mopen=-1; w->mnu=x15("menu")!=0; w->fmnu=x15("fullscreen_menu")!=0; w->hdr=x15("header_show")!=0; w->fvis=iv[I_filters_visible]!=0; w->svis=iv[I_status_bar_visible]!=0; cj_sel(w); snap(w);
#endif

  w->list=CreateWindowExW(0,WC_LISTVIEWW,L"",0x56010000|LVS_REPORT|LVS_OWNERDATA|LVS_SHAREIMAGELISTS|LVS_EDITLABELS|LVS_SHOWSELALWAYS,0,0,0,0,w->h,(HMENU)ID_LIST,inst,0); SHFILEINFOW sf={0}; if(!sil) sil=(HIMAGELIST)SHGetFileInfoW(L"x",FILE_ATTRIBUTE_NORMAL,&sf,sizeof sf,SHGFI_SYSICONINDEX|SHGFI_SMALLICON|SHGFI_USEFILEATTRIBUTES); SendMessageW(w->list,LVM_SETIMAGELIST,LVSIL_SMALL,(LPARAM)sil); SendMessageW(w->list,LVM_SETEXTENDEDLISTVIEWSTYLE,0,LVS_EX_DOUBLEBUFFER|LVS_EX_INFOTIP|LVS_EX_HEADERDRAGDROP|(iv[I_full_row_select]?LVS_EX_FULLROWSELECT:0)|(iv[I_underline_icon_titles]?LVS_EX_UNDERLINEHOT|LVS_EX_ONECLICKACTIVATE:0)); fonts_set(w);
  SetWindowLongPtrW(w->h,GWLP_USERDATA,(LONG_PTR)w); SetWindowLongPtrW(w->bar,GWLP_USERDATA,(LONG_PTR)w); SetWindowLongPtrW(w->edit,GWLP_USERDATA,(LONG_PTR)w); SetWindowLongPtrW(w->list,GWLP_USERDATA,(LONG_PTR)w); oedit=(WNDPROC)SetWindowLongPtrW(w->edit,GWLP_WNDPROC,(LONG_PTR)editproc); olist=(WNDPROC)SetWindowLongPtrW(w->list,GWLP_WNDPROC,(LONG_PTR)listproc); cols_make(w);
#if EV_VER==15
  if(x15("search_close_button")){ w->xb=CreateWindowExW(0,L"EVERYTHING_CLOSE_BUTTON",L"",0x56000000,0,0,0,0,w->edit,(HMENU)0x2755,inst,0); SetWindowLongPtrW(w->xb,GWLP_USERDATA,(LONG_PTR)w); } { HWND hd=(HWND)SendMessageW(w->list,LVM_GETHEADER,0,0); SetWindowLongPtrW(hd,GWLP_USERDATA,(LONG_PTR)w); ohead=(WNDPROC)SetWindowLongPtrW(hd,GWLP_WNDPROC,(LONG_PTR)headproc); SendMessageW(hd,HDM_SETBITMAPMARGIN,GetSystemMetrics(SM_CXEDGE)*3+S(1),0); }
#endif
  filter_make(w); status_make(w);
#if EV_VER==15
  { static BOOL u; if(!u){ u=TRUE; styles15(dk()); } } theme_all(w); pan_start(w); if(x15("tabs_always_show")&&tab_ok()){ ab_get(w); ab_bar(w); }
#endif
  if(iv[I_preview_visible]) preview_make(w); if(iv[I_alpha]<255){ SetWindowLongPtrW(w->h,GWL_EXSTYLE,GetWindowLongPtrW(w->h,GWL_EXSTYLE)|WS_EX_LAYERED); SetLayeredWindowAttributes(w->h,0,(BYTE)iv[I_alpha],LWA_ALPHA); } DragAcceptFiles(w->edit,iv[I_search_edit_drag_accept_files]);
  if(fl){ w->fdb=mem_zalloc(sizeof(Db)); if(efu_load(w->fdb,fl,0)<0){ mem_free(w->fdb); w->fdb=0; } else w->flist=wdup(fl); } { int v=pv&&!iv[I_home_view]?pv->view:savedview(); if(v) setview(w,v); } quieto++; win_set_search(w,search?search:pv&&!iv[I_home_search]?pv->search:isv[I_search]); quieto--; if(!fl&&(!pv||iv[I_home_index])&&iv[I_index]==1&&*isv[I_index_file_list]) win_list(w,isv[I_index_file_list]); if(!fl&&(!pv||iv[I_home_index])&&iv[I_index]==2) etp_connect(w,isv[I_index_etp_server],iv[I_index_link_type]); if(!fl&&pv&&!iv[I_home_index]){ if(pv->net) etp_connect(w,etp_conn(pv->net),etp_link(pv->net)); else if(pv->flist) win_list(w,pv->flist); } snap(w); if(iv[I_ontop]) ontop(w,iv[I_ontop]); win_layout(w);
#if EV_VER==15
  if(cjn&&pv) cj_sel(pv);
#endif
  return w; }
#if EV_VER==15
static LRESULT CALLBACK winproc(HWND h,UINT m,WPARAM a,LPARAM b){ Win *w=of(h),*p=curw; if(!w) return winproc0(h,m,a,b); int d=cjn++; cj_sel(w); LRESULT q=winproc0(h,m,a,b); cjn--; if(d&&p!=curw) cj_volta(p); return q; }
#else
#define winproc winproc0
#endif
/* ---- janela oculta: bandeja, IPC e indice ---- */
void tray_update(void){ NOTIFYICONDATAW n={0}; n.cbSize=NOTIFYICONDATAW_V2_SIZE; n.hWnd=appwnd; n.uID=1; n.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP; n.uCallbackMessage=WM_TRAY; n.hIcon=LoadImageW(inst,MAKEINTRESOURCEW(101),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED); { WBuf b={0}; const WCHAR *f=isv[I_taskbar_notification_title_format]; if(!f||!*f) f=T(558);
#if EV_VER==15
  { WCHAR *fe=fmt_expand_str(f,wins,0,1); if(fe){ wb_str(&b,fe); mem_free(fe); } else tfmt(&b,f,f+wlen(f),0); }
#else
  tfmt(&b,f,f+wlen(f),0);
#endif
  wcpyn(n.szTip,b.p?b.p:T(0),128); wb_free(&b); } if(iv[I_show_tray_icon]) trayon=Shell_NotifyIconW(trayon?NIM_MODIFY:NIM_ADD,&n); else if(trayon){ Shell_NotifyIconW(NIM_DELETE,&n); trayon=FALSE; } }
static void showwin(void){ Win *w=wins; if(!w) w=win_new(0,0); if(!w) return; if(IsIconic(w->h)) ShowWindow(w->h,SW_RESTORE); ShowWindow(w->h,iv[I_maximized]?SW_SHOWMAXIMIZED:SW_SHOW); SetForegroundWindow(w->h); SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,0,-1); }
void show_search(const WCHAR *s,BOOL nw){ Win *w=nw||!wins?win_new(s,0):wins; if(s&&w&&!nw) win_set_search(w,s); if(w&&w!=wins) w=wins; showwin(); }
static void traymenu(void){ HMENU m=CreatePopupMenu(); mi(m,1,845,0); mi(m,2,115,0); mi(m,0,0,0);
  mi(m,3,152,0);
  mi(m,4,841,0); mi(m,5,725,0); mi(m,0,0,0); mi(m,6,119,0); mi(m,0,0,0); mi(m,7,120,0); SetMenuDefaultItem(m,1,FALSE); POINT p; GetCursorPos(&p); SetForegroundWindow(appwnd); int r=TrackPopupMenu(m,TPM_RETURNCMD,p.x,p.y,0,appwnd,0); DestroyMenu(m); PostMessageW(appwnd,WM_NULL,0,0); switch(r){ case 1: showwin(); break; case 2: win_new(0,0); showwin(); break; case 3: dlg_connect(0); break; case 4: showwin(); ask_list(wins); break; case 5: dlg_editor(0); break; case 6: dlg_options(0); break; case 7: app_exit(); break; } }
LRESULT ipc_message(HWND h,UINT m,WPARAM a,LPARAM b,BOOL *done); 
#if EV_VER==15
#define PANDB() pan_db()
#else
#define PANDB() ((void)0)
#endif
static LRESULT CALLBACK appproc(HWND h,UINT m,WPARAM a,LPARAM b){ if(m==taskmsg&&m){ trayon=FALSE; tray_update(); return 0; } switch(m){ case WM_IDX_STATUS: mem_free(idx_status); idx_status=(WCHAR*)b; for(Win *w=wins;w;w=w->next) win_status(w); return 0; case WM_IDX_DONE: mem_free(idx_status); idx_status=0; if(a){ db_clear((Db*)b); mem_free((void*)b); } else { for(Win *w=wins;w;w=w->next) if(!w->fdb){ SendMessageW(w->list,LVM_SETITEMCOUNT,0,0); w->r.n=0; } index_swap((Db*)b); PANDB(); refresh_all(); if(EV_VER!=15) db_save(); } return 0; case WM_IDX_FOLD: folder_done((void*)b); return 0; case WM_IDX_EV: index_events((void*)b); SetTimer(h,7,50,0); return 0; case WM_TIMER: if(a==8){ folder_tick(); return 0; } if(EV_VER==15&&a==0x5252){ NVV(); return 0; } if(a==7){ KillTimer(h,7); FSZ(); PANDB(); for(Win *w=wins;w;w=w->next) if(!w->fdb){ cj_sel(w); int f=focused(w); NVA(w); wsearch(w,&db); NVD(w); SendMessageW(w->list,LVM_SETITEMCOUNT,w->r.n,LVSICF_NOSCROLL); if(f>=0&&f<w->r.n) setst(w,f,LVIS_FOCUSED,LVIS_FOCUSED); InvalidateRect(w->list,0,FALSE); win_status(w); } } return 0; case WM_TRAY: if(LOWORD(b)==WM_LBUTTONDBLCLK||(LOWORD(b)==WM_LBUTTONUP&&iv[I_single_click_tray])){ if(iv[I_toggle_window_from_tray_icon]&&wins&&IsWindowVisible(wins->h)&&!IsIconic(wins->h)) SendMessageW(wins->h,WM_CLOSE,0,0); else showwin(); } else if(LOWORD(b)==WM_RBUTTONUP) traymenu(); return 0; case WM_HOTKEY: if(a==1){ win_new(0,0); showwin(); } else if(a==3&&wins&&GetForegroundWindow()==wins->h) SendMessageW(wins->h,WM_CLOSE,0,0); else showwin(); return 0; case WM_CLOSE: app_exit(); return 0; }
  BOOL d=FALSE; LRESULT r=ipc_message(h,m,a,b,&d); return d?r:DefWindowProcW(h,m,a,b); }
void ui_register(void){ INITCOMMONCONTROLSEX ic={sizeof ic,ICC_WIN95_CLASSES|ICC_DATE_CLASSES|ICC_STANDARD_CLASSES}; InitCommonControlsEx(&ic); HDC d=GetDC(0); dpi=GetDeviceCaps(d,LOGPIXELSX);
#if EV_VER==15
  zdpi=dpi*zoomp()/100;
#endif
  ReleaseDC(0,d); taskmsg=RegisterWindowMessageW(L"TaskbarCreated"); WNDCLASSEXW c={sizeof c}; c.hInstance=inst; c.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101)); c.hIconSm=LoadImageW(inst,MAKEINTRESOURCEW(101),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED); c.hCursor=LoadCursorW(0,IDC_ARROW); c.lpfnWndProc=winproc; WCHAR *n=instance&&*instance?wfmt(L"EVERYTHING_(%s)",instance):wdup(L"EVERYTHING"); c.lpszClassName=n; RegisterClassExW(&c); { WNDCLASSEXW q={sizeof q}; GetClassInfoExW(0,L"STATIC",&q); q.cbSize=sizeof q; q.hInstance=inst; q.lpszClassName=L"EVERYTHING_PREVIEW"; RegisterClassExW(&q); } c.lpfnWndProc=barproc; c.lpszClassName=L"EVERYTHING_TOOLBAR"; RegisterClassExW(&c);
#if EV_VER==15
  c.lpfnWndProc=mbproc; c.lpszClassName=L"EVERYTHING_MENUBAR"; RegisterClassExW(&c); c.lpfnWndProc=xproc; c.lpszClassName=L"EVERYTHING_CLOSE_BUTTON"; RegisterClassExW(&c);
#endif
  WCHAR *t=instance&&*instance?wfmt(L"EVERYTHING_TASKBAR_NOTIFICATION_(%s)",instance):wdup(L"EVERYTHING_TASKBAR_NOTIFICATION"); c.lpfnWndProc=appproc; c.lpszClassName=t; RegisterClassExW(&c); appwnd=CreateWindowExW(0,t,L"",0,0,0,0,0,0,0,inst,0); SetTimer(appwnd,8,1000,0); }
/* ---- atalhos ---- */
/* lista do historico de busca (0051a210, 005187f0): janela propria sob a caixa; a busca so muda ao confirmar */
static struct { Win *w; HWND b,l; Hist **v; int n,sel,top,vis,rh; WCHAR *orig; } dr; static int dcmp1(const void *a,const void *b){ const Hist *x=a,*y=b; if(x->count!=y->count) return x->count>y->count?-1:1; return x->date>y->date?-1:x->date<y->date?1:0; } static int dcmp2(const void *a,const void *b){ const Hist *x=a,*y=b; return x->date>y->date?-1:x->date<y->date?1:0; } static int dcmp0(const void *a,const void *b){ return lstrcmpiW(((const Hist*)a)->txt,((const Hist*)b)->txt); }
static BOOL dropped(Win *w){ return dr.w==w; }
static void drop_close(void){ if(!dr.w) return; HWND b=dr.b,l=dr.l; dr.w=0; dr.b=dr.l=0; DestroyWindow(l); DestroyWindow(b); mem_free(dr.v); mem_free(dr.orig); dr.v=0; dr.orig=0; }
static BOOL drop_match(const WCHAR *t,const WCHAR *q){ WCHAR a[64]; while(*q){ while(*q==' ') q++; int n=0; while(*q&&*q!=' '){ if(n<63) a[n++]=*q; q++; } a[n]=0; if(n&&!StrStrIW(t,a)) return FALSE; } return TRUE; }
static void drop_text(void){ Win *w=dr.w; const WCHAR *t=dr.sel<0?dr.orig:dr.v[dr.sel]->txt; w->nohist++; SetWindowTextW(w->edit,t); w->nohist--; SendMessageW(w->edit,EM_SETSEL,0,-1); }
static void drop_bar(void){ SCROLLINFO q={sizeof q,SIF_RANGE|SIF_PAGE|SIF_POS,0,dr.n-1,(UINT)dr.vis,dr.top,0}; SetScrollInfo(dr.l,SB_VERT,&q,TRUE); InvalidateRect(dr.l,0,FALSE); }
static void drop_see(void){ if(dr.sel>=0){ if(dr.sel<dr.top) dr.top=dr.sel; if(dr.sel>=dr.top+dr.vis) dr.top=dr.sel-dr.vis+1; } drop_bar(); }
static void drop_go(void){ Win *w=dr.w; drop_close(); win_search(w,TRUE); remember(w); SetFocus(w->edit); if(iv[I_select_search_on_set_mode]) SendMessageW(w->edit,EM_SETSEL,0,-1); }
static LRESULT CALLBACK dropproc(HWND h,UINT m,WPARAM a,LPARAM b){ if(m==WM_MOUSEACTIVATE) return MA_NOACTIVATE; if(h!=dr.l){ if(m==WM_PAINT){ PAINTSTRUCT p; RECT r; HDC d=BeginPaint(h,&p); GetClientRect(h,&r); FrameRect(d,&r,GetSysColorBrush(COLOR_BTNSHADOW)); EndPaint(h,&p); return 0; } if(m==WM_ERASEBKGND) return 1; return DefWindowProcW(h,m,a,b); }
  switch(m){ case WM_ERASEBKGND: return 1; case WM_MOUSEMOVE: { int i=dr.top+(short)HIWORD(b)/dr.rh; if(i>=0&&i<dr.n&&i!=dr.sel){ dr.sel=i; InvalidateRect(h,0,FALSE); } return 0; } case WM_LBUTTONUP: { int i=dr.top+(short)HIWORD(b)/dr.rh; if(i>=0&&i<dr.n){ dr.sel=i; drop_text(); drop_go(); } return 0; }
    case WM_MOUSEWHEEL: case WM_VSCROLL: { int t=dr.top; if(m==WM_MOUSEWHEEL) t-=(short)HIWORD(a)/40; else switch(LOWORD(a)){ case SB_LINEUP: t--; break; case SB_LINEDOWN: t++; break; case SB_PAGEUP: t-=dr.vis; break; case SB_PAGEDOWN: t+=dr.vis; break; case SB_THUMBTRACK: case SB_THUMBPOSITION: t=HIWORD(a); break; case SB_TOP: t=0; break; case SB_BOTTOM: t=dr.n; break; } if(t>dr.n-dr.vis) t=dr.n-dr.vis; if(t<0) t=0; dr.top=t; drop_bar(); return 0; }
    case WM_PAINT: { PAINTSTRUCT p; RECT r; HDC k=BeginPaint(h,&p); GetClientRect(h,&r); int W=r.right,H=r.bottom; HDC d=CreateCompatibleDC(k); HBITMAP bm=CreateCompatibleBitmap(k,W,H); HGDIOBJ obm=SelectObject(d,bm); HGDIOBJ o=SelectObject(d,(HFONT)SendMessageW(dr.w->edit,WM_GETFONT,0,0)); SetBkMode(d,TRANSPARENT); int y=0; for(int i=dr.top;i<dr.n&&y<r.bottom;i++,y+=dr.rh){ RECT q={0,y,r.right,y+dr.rh}; FillRect(d,&q,GetSysColorBrush(i==dr.sel?COLOR_HIGHLIGHT:COLOR_WINDOW)); SetTextColor(d,GetSysColor(i==dr.sel?COLOR_HIGHLIGHTTEXT:COLOR_WINDOWTEXT)); q.left=S(4); q.top+=S(2); DrawTextW(d,dr.v[i]->txt,-1,&q,DT_NOPREFIX|DT_NOCLIP|DT_SINGLELINE); } if(y<r.bottom){ r.top=y; FillRect(d,&r,GetSysColorBrush(COLOR_WINDOW)); } SelectObject(d,o); BitBlt(k,0,0,W,H,d,0,0,SRCCOPY); SelectObject(d,obm); DeleteObject(bm); DeleteDC(d); EndPaint(h,&p); return 0; } } return DefWindowProcW(h,m,a,b); }
static void drop_open(Win *w,BOOL all){ drop_close(); if(!iv[I_search_history_enabled]||!nshist) return; const WCHAR *q=all?L"":w->search; int mx=all?iv[I_search_history_show_all_max]:iv[I_search_history_suggestion_max],so=all?iv[I_search_history_show_all_sort]:iv[I_search_history_suggestion_sort]; Hist *t=mem_alloc(nshist*sizeof *t); int n=0; for(int p=0;p<2&&!n;p++) for(int i=0;i<nshist;i++) if(p||drop_match(shist[i].txt,q)) t[n++]=shist[i];
  for(int i=1;i<n;i++){ Hist x=t[i]; int j=i; while(j&&(so==0?dcmp0:so==2?dcmp2:dcmp1)(&x,&t[j-1])<0){ t[j]=t[j-1]; j--; } t[j]=x; } if(mx>0&&n>mx) n=mx; dr.v=mem_alloc((n+1)*sizeof *dr.v); for(int i=0;i<n;i++) dr.v[i]=&shist[hist_find(shist,nshist,t[i].txt)]; mem_free(t); dr.n=n; dr.sel=-1; dr.top=0; dr.w=w; { int k=GetWindowTextLengthW(w->edit); dr.orig=mem_alloc((k+1)*2); GetWindowTextW(w->edit,dr.orig,k+1); }
  static BOOL reg; if(!reg){ WNDCLASSEXW c={sizeof c}; c.hInstance=inst; c.lpfnWndProc=dropproc; c.hCursor=LoadCursorW(0,IDC_ARROW); c.lpszClassName=L"EVERYTHING_DROPDOWNLIST_BORDER"; RegisterClassExW(&c); c.lpszClassName=L"EVERYTHING_DROPDOWNLIST"; RegisterClassExW(&c); reg=TRUE; }
  dr.rh=w->edh+S(4); int mv=iv[I_search_history_visible_count_max]; dr.vis=mv&&mv<n?mv:n; RECT k; GetWindowRect(w->bar,&k); int x=k.left+S(3)+barl(w),x2=k.left+split(w),y=k.top+S(10)+w->edh,hh=dr.rh*dr.vis+2; MONITORINFO mi={sizeof mi}; GetMonitorInfoW(MonitorFromWindow(w->h,MONITOR_DEFAULTTONEAREST),&mi); if(iv[I_search_history_show_above]||y+hh>mi.rcMonitor.bottom){ y=k.top+S(2)-hh; if(y<mi.rcMonitor.top) y=k.bottom-S(4); }
  dr.b=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"EVERYTHING_DROPDOWNLIST_BORDER",L"",WS_POPUP|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,x,y,x2-x,hh,0,0,inst,0); dr.l=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"EVERYTHING_DROPDOWNLIST",L"",WS_POPUP|WS_CLIPSIBLINGS|WS_CLIPCHILDREN|(n>dr.vis?WS_VSCROLL:0),x+1,y+1,x2-x-2,hh-2,w->h,0,inst,0); if(n>dr.vis) drop_bar(); ShowWindow(dr.b,SW_SHOWNA); ShowWindow(dr.l,SW_SHOWNA); SetFocus(w->edit); }
static BOOL drop_msg(MSG *m){ if(!dr.w) return FALSE; UINT u=m->message; if((u==WM_LBUTTONDOWN||u==WM_RBUTTONDOWN||u==WM_MBUTTONDOWN||u==WM_NCLBUTTONDOWN||u==WM_NCRBUTTONDOWN)&&m->hwnd!=dr.l&&m->hwnd!=dr.b){ BOOL bt=m->hwnd==dr.w->bar; drop_close(); return bt; } if(u==WM_MOUSEWHEEL){ SendMessageW(dr.l,u,m->wParam,m->lParam); return TRUE; } if(u!=WM_KEYDOWN) return FALSE; int k=(int)m->wParam,n=dr.n,s=dr.sel;
  switch(k){ case VK_TAB: drop_close(); return FALSE; case VK_ESCAPE: dr.sel=-1; drop_text(); drop_close(); return TRUE; case VK_RETURN: { Win *w=dr.w; drop_go(); SetFocus(w->list); if(w->r.n) anda(w,0,TRUE,TRUE,TRUE,FALSE); return TRUE; } case VK_DOWN: s=s+1<n?s+1:-1; break; case VK_UP: s=s<0?n-1:s-1; break; case VK_NEXT: s=s==n-1?-1:s+dr.vis<n?s+dr.vis:n-1; break; case VK_PRIOR: s=s<0?n-1:!s?-1:s-dr.vis>0?s-dr.vis:0; break;
    case VK_DELETE: if(s>=0){ Win *w=dr.w; int i=(int)(dr.v[s]-shist); mem_free(shist[i].txt); for(nshist--;i<nshist;i++) shist[i]=shist[i+1]; WCHAR *o=dr.orig; dr.orig=0; drop_close(); drop_open(w,TRUE); if(dr.w){ mem_free(dr.orig); dr.orig=o; } else mem_free(o); return TRUE; } return FALSE; default: return FALSE; }
  dr.sel=s; drop_text(); drop_see(); return TRUE; }
static BOOL accel(MSG *m){ if(m->message!=WM_KEYDOWN&&m->message!=WM_SYSKEYDOWN) return FALSE; HWND r=GetAncestor(m->hwnd,GA_ROOT); Win *w=0; for(Win *q=wins;q;q=q->next) if(q->h==r) w=q; if(!w||GetParent(m->hwnd)==w->list) return FALSE; int md=(GetKeyState(VK_CONTROL)<0?1:0)|(GetKeyState(VK_MENU)<0?2:0)|(GetKeyState(VK_SHIFT)<0?4:0); BOOL L=m->hwnd==w->list,E=m->hwnd==w->edit; for(int i=0;i<nkeys;i++) if(keys[i].vk==(u8)m->wParam&&(keys[i].mod&7)==md){ if((keys[i].mod&0x20)&&!L) continue; if((keys[i].mod&0x10)&&!E) continue; if(E&&(keys[i].cmd==0x9c55||keys[i].cmd==0x9c54||keys[i].cmd==0x9c56||keys[i].cmd==0x9c57)) return FALSE; win_cmd(w,keys[i].cmd); return TRUE; } for(int i=0;i<nmarks;i++) if(marks[i].key&&(marks[i].key&255)==(int)(m->wParam&255)&&(marks[i].key>>8&7)==md){ bmark_open(w,&marks[i]); return TRUE; } for(int i=0;i<nfilters;i++) if(filters[i].key&&(filters[i].key&255)==(int)(m->wParam&255)&&(filters[i].key>>8&7)==md){ win_cmd(w,45000+i); return TRUE; } return FALSE; }
void ui_loop(void){ MSG m; while(GetMessageW(&m,0,0,0)>0){ 
#if EV_VER==15
  { HWND f=GetFocus(),r=f?GetAncestor(f,GA_ROOT):0; for(Win *w=wins;r&&w;w=w->next) if(w->h==r) foco_nota(w); }
#endif
#if EV_VER==15
  if(pw_msg(&m)) continue;
#endif
  if(drop_msg(&m)||accel(&m)) continue;
#if EV_VER==15
  if(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE&&x15("esc_action")&&GetKeyState(VK_CONTROL)>=0&&GetKeyState(VK_SHIFT)>=0&&GetKeyState(VK_MENU)>=0){ Win *w=wins; while(w&&w->h!=GetAncestor(m.hwnd,GA_ROOT)) w=w->next; if(w&&salto_cancela(w)) continue; }
#endif
  TranslateMessage(&m); DispatchMessageW(&m); } }

void mark_open(Win *w,Bookmark *b){ bmark_open(w,b); } void win_view(Win *w,int v){ setview(w,v); } void win_ontop(Win *w,int k){ ontop(w,k); }
void win_select(Win *w,const WCHAR *f){ WBuf b={0}; for(int i=0;i<w->r.n;i++){ b.n=0; item_full(w->r.v[i],&b); if(b.p&&!lstrcmpiW(b.p,f)){ setst(w,-1,0,LVIS_SELECTED); setst(w,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED); SendMessageW(w->list,LVM_ENSUREVISIBLE,i,0); SetFocus(w->list); break; } } wb_free(&b); }
