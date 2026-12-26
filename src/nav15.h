/* historico de navegacao da 1.5 (1402cbd00 grava, 1402cc570 atualiza, 1402cbed0 restaura): cada entrada guarda
   texto, opcoes, filtro, ordem, vista, foco e selecao; vale a entrada atual enquanto texto e filtro forem os mesmos */
static int navx;
static BOOL nav_ig(const WCHAR *a,const WCHAR *b){ if(!a||!b) return FALSE; while(*a&&*a==*b) a++,b++; return *a==*b; }
static Snap *nav_at(Win *w){ return w->iback>=0&&w->iback<w->nback?&w->back[w->iback]:0; }
/* pastas escolhidas no momento da entrada: caminhos em sequencia, cada um com o zero no fim */
static BOOL nav_pas(Win *w,Snap *c){ Pn *p=w->pn; int n=p?p->nsl:0; if(c->np!=n||c->rz!=(p?!!p->rsel:0)) return FALSE; const WCHAR *q=c->pa; for(int i=0;i<n;i++,q+=wlen(q)+1) if(!nav_ig(q,p->sl[i])) return FALSE; return TRUE; }
static BOOL nav_eq(Win *w,Snap *c){ return c&&c->filter==w->filter&&nav_ig(c->s,w->search)&&nav_pas(w,c); }
static void nav_foc(Win *w,Snap *c,BOOL fo){ Pn *p=w->pn; if(!nav_pas(w,c)){ WBuf b={0}; mem_free(c->pa); for(int i=0;i<p->nsl;i++) wb_add(&b,p->sl[i],wlen(p->sl[i])+1); c->pa=b.p; c->np=p->nsl; c->rz=!!p->rsel; } c->psub=x15("folders_sidebar_subfolders"); c->o=w->o; c->filter=w->filter; c->sort=w->bsort; c->asc=w->basc; c->view=w->tv?w->bv:w->view;
  if(!fo) return; HWND h=GetFocus(); c->foc=h==w->edit?1:h&&h==w->filt?2:h&&p&&h==p->tree?3:0; if(c->foc==1) SendMessageW(h,EM_GETSEL,(WPARAM)&c->c0,(LPARAM)&c->c1); }
static void nav_upd(Win *w,Snap *c,BOOL fo){
  if(selcount(w)) w->navl=0; else if(w->navl&&c->nsel&&c->own==c->s){ nav_foc(w,c,fo); return; } /* a selecao que a propria pesquisa limpou continua guardada */
  WBuf b={0}; int f=focused(w); wb_add(&b,w->search,wlen(w->search)+1); int q=b.n; c->nsel=0;
  if(!w->net){ WBuf t={0}; if(f>=0&&f<w->r.n&&w->r.v[f]) item_full(w->r.v[f],&t); wb_add(&b,t.p?t.p:L"",t.p?wlen(t.p)+1:1);
    for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;){ t.n=0; item_full(w->r.v[i],&t); wb_add(&b,t.p,wlen(t.p)+1); c->nsel++; } wb_free(&t); } else wb_chr(&b,0);
  mem_free(c->s); c->s=c->own=b.p; c->sel=q; nav_foc(w,c,fo); }
/* antes de trocar o texto (o foco fica o da ultima mudanca de selecao) ou uma opcao */
static void nav_antes(Win *w,BOOL fo){ if(navx) return; Snap *c=nav_at(w); if(nav_eq(w,c)) nav_upd(w,c,fo); }
static void nav_muda(Win *w){ if(navx) return; Snap *c=nav_at(w); if(nav_eq(w,c)) nav_foc(w,c,TRUE); }
static void nav_add(Win *w){
  if(navx||!x15("nav_history")) return; Snap *c=nav_at(w); if(nav_eq(w,c)){ nav_upd(w,c,TRUE); return; }
  if(w->iback>=0) while(w->nback>w->iback+1){ --w->nback; mem_free(w->back[w->nback].s); mem_free(w->back[w->nback].pa); }
  w->back=mem_realloc(w->back,(w->nback+1)*sizeof *w->back); c=&w->back[w->nback]; ZeroMemory(c,sizeof *c); nav_upd(w,c,TRUE); if(!w->nback) c->foc=1,c->c0=c->c1=0; w->iback=w->nback++; }
static BOOL nav_pode(Win *w){ Snap *c=nav_at(w); return c&&(w->iback>0||!nav_ig(c->s,w->search)); }
static int nav_pc(const void *a,const void *b){ return a<b?-1:a>b; }
static void nav_sel(Win *w,Snap *b){
  setst(w,-1,0,LVIS_SELECTED|LVIS_FOCUSED); if(b->own!=b->s||w->net) return; Db *d=wdb(w); const WCHAR *p=b->s+b->sel; Item *f=*p?db_find(d,p):0; p+=wlen(p)+1;
  Item **v=mem_alloc((b->nsel+1)*sizeof *v); int n=0,fi=-1; for(int i=0;i<b->nsel;i++,p+=wlen(p)+1){ Item *x=db_find(d,p); if(x) v[n++]=x; } ptr_sort((void**)v,n,nav_pc);
  for(int i=0;i<w->r.n;i++){ Item *x=w->r.v[i]; if(f&&x==f) fi=i; int a=0,z=n-1; while(a<=z){ int m=(a+z)/2; if(v[m]==x){ setst(w,i,LVIS_SELECTED,LVIS_SELECTED); break; } if((void*)v[m]<(void*)x) a=m+1; else z=m-1; } }
  mem_free(v); if(fi>=0){ setst(w,fi,LVIS_FOCUSED,LVIS_FOCUSED); SendMessageW(w->list,LVM_SETSELECTIONMARK,0,fi); SendMessageW(w->list,LVM_ENSUREVISIBLE,fi,0); } }
static void nav_ir(Win *w,int i){
  if(i<0||i>=w->nback||!x15("nav_history")) return; nav_antes(w,TRUE); Snap *b=&w->back[i]; navx++; w->iback=i; w->o=b->o; w->filter=b->filter; if(w->filt) SendMessageW(w->filt,CB_SETCURSEL,w->filter,0); fil_one(w,w->filter); { WCHAR **v=0; const WCHAR *q=b->pa; for(int k=0;k<b->np;k++,q+=wlen(q)+1){ v=mem_realloc(v,(k+1)*sizeof *v); v[k]=wdup(q); } pan_aba(w,v,b->np,b->rz,b->psub+1); }
  if(b->view!=(w->tv?w->bv:w->view)){ if(w->tv) w->bv=b->view; else setview(w,b->view); } cols_save(w); w->sort=w->bsort=b->sort; w->asc=w->basc=b->asc; cols_make(w); BOOL tem=b->own==b->s&&!w->net&&b->s[b->sel]; win_set_search(w,b->s); nav_sel(w,b);
  if(b->foc==1){ SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,b->c0,b->c1); } else if(b->foc==2&&w->filt) SetFocus(w->filt); else if(b->foc==3&&w->pn&&w->pn->tree) SetFocus(w->pn->tree); else { SetFocus(w->list); if(tem&&!selcount(w)) list_enter(w); } navx--; win_status(w); }
static void nav_volta(Win *w){ if(!nav_pode(w)) return; int l=w->iback; if(!nav_ig(w->back[l].s,w->search)){ remember(w); nav_ir(w,l); } else nav_ir(w,l-1); }
/* nome no menu History (FUN_1402cc810): texto - filtro - pastas */
static WCHAR *nav_nome(Win *w,int i){
  Snap *c=&w->back[i]; WBuf b={0}; wb_str(&b,c->s?c->s:L""); if(c->filter>0&&c->filter<nfilters){ if(b.n) wb_str(&b,Traw(2970)); wb_str(&b,filter_name(c->filter)); }
  if(c->np||(c->rz&&!c->psub)){ if(b.n) wb_str(&b,Traw(2970)); WCHAR **v=mem_alloc((c->np+1)*sizeof *v); WCHAR *q=c->pa; for(int k=0;k<c->np;k++,q+=wlen(q)+1) v[k]=q; pas_nomes(v,c->np,&b); mem_free(v); }
  if(!b.n) wb_str(&b,Traw(2971)); WCHAR *r=amp2(b.p); wb_free(&b); if(wlen(r)>252){ r[252]=0; WCHAR *z=wfmt(L"%s%s",r,Traw(3705)); mem_free(r); r=z; } return r; }
