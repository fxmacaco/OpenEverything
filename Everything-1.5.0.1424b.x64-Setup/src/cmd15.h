/* 1.5: comandos do teclado e do menu tratados pela janela principal (FUN_14020fc38) que nao aparecem nos menus */
#define FOCOSEL (LVIS_SELECTED|LVIS_FOCUSED)
static BOOL c_esp(WCHAR c){ return c==' '||(c>=9&&c<=13&&c!=12); }
static BOOL c_brs(WCHAR c){ WORD t=0; GetStringTypeW(CT_CTYPE1,&c,1,&t); return (t&C1_SPACE)!=0; }
static BOOL c_tem(const WCHAR *s,WCHAR c){ for(;*s;s++) if(*s==c) return TRUE; return FALSE; }
static BOOL c_pal(WCHAR c){ return c<0x80?(c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_':IsCharAlphaNumericW(c)!=0; }
static BOOL c_pont(WCHAR c){ if(c<0x80) return c&&!c_esp(c)&&!(c>='0'&&c<='9')&&!(c>='a'&&c<='z')&&!(c>='A'&&c<='Z'); WORD t=0; GetStringTypeW(CT_CTYPE1,&c,1,&t); return (t&C1_PUNCT)!=0; }
static WCHAR *c_txt(Win *w,int *n){ int k=GetWindowTextLengthW(w->edit); WCHAR *t=mem_alloc((k+1)*2); GetWindowTextW(w->edit,t,k+1); if(n) *n=wlen(t); return t; }
static void c_troca(Win *w,const WCHAR *s){ SendMessageW(w->edit,EM_REPLACESEL,TRUE,(LPARAM)s); }

/* FUN_14022fde0: o texto termina em modificador ("case:", "no-path:")? entao o proximo termo entra colado */
static BOOL c_mod(const WCHAR *s,int n){
  static const WCHAR *const M[9]={L"case",L"diacritics",L"ww",L"path",L"prefix",L"suffix",L"punc",L"ws",L"regex"};
  if(!n||s[n-1]!=':') return FALSE;
  int a=n-1; while(a&&s[a-1]!=':'&&s[a-1]!=' '&&s[a-1]!='<'&&s[a-1]!='>'&&s[a-1]!='|') a--;
  for(int no=0;no<2;no++) for(int i=0;i<9;i++){
    int p=a,k=wlen(M[i]);
    if(no){ if(n-1-p<2||(s[p]|32)!='n'||(s[p+1]|32)!='o') continue; p+=2; if(s[p]=='-') p++; }
    if(n-1-p==k&&!wncmpi_ascii(s+p,M[i],k)) return TRUE;
  }
  return FALSE;
}
/* FUN_14022fd40: a pesquisa ja termina com este termo? */
static BOOL c_ja(const WCHAR *s,int n,const WCHAR *t,int k){
  if(n<k||wncmpi_ascii(s+n-k,t,k)) return FALSE;
  WCHAR c=n>k?s[n-k-1]:0; return !(c_pal(c)||c=='-');
}
/* FUN_14022feb0: no fim da caixa junta o termo a pesquisa; no meio dela entra na posicao do cursor */
static void c_termo(Win *w,const WCHAR *t,BOOL dois,BOOL aspas,BOOL semrep,BOOL cursor){
  DWORD a=0,b=0; int n; WCHAR *s=c_txt(w,&n); BOOL q=aspas&&x15("auto_double_quote_completion"),meio=FALSE; WBuf f={0},r={0};
  wb_str(&f,t); if(dois) wb_chr(&f,':');
  SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
  if(cursor) meio=a!=b||(int)b!=n;
  if(!meio){
    if(semrep&&c_ja(s,n,f.p,f.n)) goto fim;
    wb_str(&r,s); if(n&&!c_mod(s,n)&&s[n-1]!=' ') wb_chr(&r,' ');
  }
  wb_str(&r,f.p); if(q) wb_str(&r,L"\"\"");
  if(meio) c_troca(w,r.p); else { win_set_search(w,r.p); SendMessageW(w->edit,EM_SETSEL,r.n,r.n); }
  if(q){ SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b); if(b) SendMessageW(w->edit,EM_SETSEL,b-1,b-1); }
fim: SetFocus(w->edit); mem_free(s); wb_free(&f); wb_free(&r);
}
/* FUN_1402300d0: o trecho selecionado precisa de < >? */
static BOOL c_grupo(const WCHAR *s){
  while((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||*s==':'||*s=='!') s++;
  BOOL g=*s=='<',q=FALSE,r=FALSE; if(g) s++;
  for(;*s;s++){ if(*s=='"'){ q=!q; continue; } if(q) continue; if(*s=='<') g=FALSE; if(*s=='>'&&!s[1]&&g) return FALSE; if(c_esp(*s)||*s=='|'||(*s>=0x80&&c_brs(*s))) r=TRUE; }
  return r;
}
/* FUN_1402302b0: poe algo antes (e depois) do trecho selecionado */
static void c_envolve(Win *w,const WCHAR *pre,const WCHAR *pos){
  DWORD a=0,b=0; int n; WCHAR *s=c_txt(w,&n); SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
  if((int)a==n&&pre&&!pos){ mem_free(s); c_termo(w,pre,FALSE,FALSE,TRUE,TRUE); return; }
  if(a>b||(int)b>n){ mem_free(s); return; }
  WCHAR *m=wndup(s+a,(int)(b-a)); BOOL g=pre&&!pos&&c_grupo(m); WBuf r={0};
  if(pre&&pos&&*pre=='"'&&*pos=='"'){ WCHAR *o=m; for(WCHAR *p=m;*p;p++) if(*p!='"') *o++=*p; *o=0; }
  wb_str(&r,pre?pre:L""); if(g) wb_chr(&r,'<'); wb_str(&r,m); if(g) wb_chr(&r,'>'); wb_str(&r,pos?pos:L"");
  c_troca(w,r.p); if(pre&&pos){ SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b); b-=wlen(pos); SendMessageW(w->edit,EM_SETSEL,b,b); }
  SetFocus(w->edit); mem_free(m); mem_free(s); wb_free(&r);
}
/* FUN_1401caee0: apaga a proxima palavra */
static void c_apaga(Win *w){
  DWORD a=0,b=0; int n; WCHAR *s=c_txt(w,&n); SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
  if(a<b) c_troca(w,L"");
  else if((int)a<=n){
    int i=a;
    if(i<n&&c_pal(s[i])) while(i<n&&c_pal(s[i])) i++; while(i<n&&c_pont(s[i])&&s[i]!='_') i++;
    while(i<n&&c_esp(s[i])) i++;
    if(i!=(int)a){ SendMessageW(w->edit,EM_SETSEL,a,i); c_troca(w,L""); }
  }
  mem_free(s);
}
/* FUN_14020d290: texto colado com varias linhas vira uma pesquisa so. op: 0 espaco, 1 ou; tipo: 1 inteiro, 2 nome, 3 nome sem extensao, 4 filelist:, 5 cru */
static void cola_limpa(const WCHAR *s,int n,BOOL pont,WBuf *b){
  BOOL g=FALSE; int c0=b->n;
  for(int i=0;i<n;i++){ WCHAR c=s[i]; if(pont&&(c_pont(c)||c_esp(c))){ g=b->n>c0; continue; } if(g){ wb_chr(b,' '); g=FALSE; } wb_chr(b,c); }
}
static WCHAR *cola_monta(const WCHAR *s,BOOL pont,BOOL ou,int tipo,BOOL grupo,BOOL re){
  WBuf b={0}; BOOL prim=TRUE,varias=FALSE,cita=tipo>0&&tipo<5; wb_str(&b,L"");
  if(re) wb_chr(&b,'('); else if(tipo==4) wb_str(&b,L"filelist:"); else if(tipo!=5&&grupo) wb_chr(&b,'<');
  for(const WCHAR *p=s;*p;){
    const WCHAR *e=p; while(*e&&*e!='\n'&&*e!='\r') e++; int n=(int)(e-p); const WCHAR *l=p; p=*e=='\r'&&e[1]=='\n'?e+2:*e?e+1:e;
    if(!re&&tipo==4){ if(!n) continue; if(!prim){ wb_chr(&b,';'); varias=TRUE; } prim=FALSE; wb_chr(&b,'"'); for(int i=0;i<n;i++) if(l[i]!='"') wb_chr(&b,l[i]); wb_chr(&b,'"'); continue; }
    while(n&&(c_esp(*l)||(pont&&c_pont(*l)))){ l++; n--; } while(n&&(c_esp(l[n-1])||(pont&&c_pont(l[n-1])))) n--;
    if(!n) continue;
    if(!prim){ wb_chr(&b,ou?'|':' '); varias=TRUE; } prim=FALSE;
    BOOL q=FALSE,sp=FALSE; for(int i=0;i<n&&!sp;i++){ if(!pont){ if(l[i]=='"'){ q=!q; continue; } if(q) continue; } if(c_esp(l[i])||(pont&&c_pont(l[i]))) sp=TRUE; }
    BOOL g=!re&&tipo!=5&&sp&&ou; if(g) wb_chr(&b,'<');
    if(tipo==2||tipo==3){ int k=0; for(int i=0;i<n;i++) if(l[i]=='\\'||l[i]=='/') k=i+1; l+=k; n-=k; if(tipo==3){ int z=n; for(int i=0;i<n;i++) if(l[i]=='.') z=i; n=z; } }
    if(n&&*l=='!'&&cita&&!re){ wb_str(&b,L"&excl:"); l++; n--; }
    BOOL v=FALSE;
    for(int i=0;i<n;i++){ WCHAR c=l[i]; if(pont&&(c_esp(c)||c_pont(c))){ v=TRUE; continue; } if(v){ wb_chr(&b,' '); v=FALSE; }
      if(!cita) wb_chr(&b,c); else if(!re){ if(c=='"') wb_str(&b,L"&quot:"); else if(c=='<') wb_str(&b,L"&lt:"); else if(c=='>') wb_str(&b,L"&gt:"); else if(c=='|') wb_str(&b,L"&vert:"); else wb_chr(&b,c); }
      else { if(c&&c_tem(L"$()*+-.?[\\]^{|}",c)) wb_chr(&b,'\\'); wb_chr(&b,c); } }
    if(g) wb_chr(&b,'>');
  }
  if(re) wb_chr(&b,')'); else if(tipo!=5&&tipo!=4&&grupo) wb_chr(&b,'>');
  if(!varias){ b.n=0; if(b.p) *b.p=0; const WCHAR *p=s; if(pont) cola_limpa(s,wlen(s),TRUE,&b); else for(;*p;p++) if(*p!='\n'&&*p!='\r') wb_chr(&b,*p); if(!b.p) wb_str(&b,L""); }
  return b.p;
}
static BOOL cola15(Win *w,BOOL pont,BOOL ou){
  BOOL ok=FALSE; WCHAR *t=0; if(!OpenClipboard(w->edit)) return FALSE;
  HANDLE g=GetClipboardData(CF_UNICODETEXT); if(g){ const WCHAR *p=GlobalLock(g); if(p){ t=wdup(p); GlobalUnlock(g); } } CloseClipboard();
  if(t){ WCHAR *r=cola_monta(t,pont,ou,x15("paste_multiline_type"),x15("paste_multiline_group")!=0,w->o.regex); c_troca(w,r); mem_free(r); mem_free(t); ok=TRUE; }
  return ok;
}

/* ---- janela de destino: 1 a atual, 2 aba nova, 3 janela nova (FUN_140223190, FUN_1402231f0) ---- */
static HWND c_foco; /* aba aberta em segundo plano: o foco volta para onde estava */
static Win *c_alvo(Win *w,int k,int *volta){
  c_foco=GetFocus(); *volta=-1; if(!k){ k=x15(GetKeyState(VK_CONTROL)<0?"ctrl_open_search_action":GetKeyState(VK_SHIFT)<0?"shift_open_search_action":"open_search_action"); if(!k) k=GetKeyState(VK_CONTROL)<0?2:GetKeyState(VK_SHIFT)<0?3:1; }
  if(k==2){ Ab *t=ab_get(w); int c=t->cur; ab_new(w,-1,-1,0); if(x15("tabs_load_in_background")) *volta=c; return w; }
  if(k==3){ Win *n=win_new(0,0); if(n) showwin(); return n?n:w; }
  return w;
}
static void c_volta(Win *w,int i){ if(i>=0){ ab_go(w,i); if(c_foco&&IsWindow(c_foco)&&IsChild(w->h,c_foco)&&IsWindowVisible(c_foco)) SetFocus(c_foco); } }
/* cita um caminho para a caixa de pesquisa, conforme hdrop_* (FUN_14022b250, FUN_14022ad90) */
static BOOL c_cita(const WCHAR *s){ if(*s=='!') return TRUE; for(;*s;s++) if(c_esp(*s)||*s=='|'||*s=='<'||*s=='>'||(*s>=0x80&&c_brs(*s))) return TRUE; return FALSE; }
static void c_poe(WBuf *b,const WCHAR *p,BOOL pasta,BOOL re,BOOL lista){
  int n=wlen(p),f=x15(pasta?"hdrop_folder_format":"hdrop_file_format"); const WCHAR *nm=p+n; while(nm>p&&nm[-1]!='\\'&&nm[-1]!='/') nm--; if(!*nm) nm=p;
  if(b->n>(lista&&!re?9:0)) wb_str(b,re?L"|":lista?L";":L" | ");
  if(lista){ if(re){ wb_chr(b,'^'); for(;*p;p++){ if(c_tem(L"$()*+-.?[\\]^{|}",*p)) wb_chr(b,'\\'); wb_chr(b,*p); } wb_chr(b,'$'); } else { wb_chr(b,'"'); for(;*p;p++) if(*p=='"') wb_str(b,L"\"<\\\":>\""); else wb_chr(b,*p); wb_chr(b,'"'); } return; }
  WCHAR *q=0; if(f==6){ q=wndup(p,(int)(nm-p)); p=q; } else if(f==1||f==3) p=nm; else if(f==4||f==5){ int z=wlen(nm); if(!pasta) for(int i=0;nm[i];i++) if(nm[i]=='.') z=i; q=wndup(nm,z); p=q; }
  BOOL barra=!f&&pasta&&x15("hdrop_folder_append_path_separator")&&n&&p[n-1]!='\\';
  if(!re){
    if(f==5) wb_str(b,pasta?L"exact:":L"exact:stem:"); else if(f==2||f==3) wb_str(b,L"exact:");
    BOOL a=c_cita(p)||(!(pasta&&x15("hdrop_folder_append_path_separator"))&&*p&&x15("match_whole_words_when_using_quotes")); if(a) wb_chr(b,'"');
    for(;*p;p++) if(*p=='"') wb_str(b,L"&quot:"); else wb_chr(b,*p);
    if(barra) wb_chr(b,'\\'); if(a) wb_chr(b,'"');
  } else {
    if(f==2||f==3||f==5) wb_chr(b,'^'); for(;*p;p++){ if(c_tem(L"$()*+-.?[\\]^{|}",*p)) wb_chr(b,'\\'); wb_chr(b,*p); }
    if(barra) wb_str(b,L"\\\\"); if(f==2||f==3||(f==5&&pasta)) wb_chr(b,'$'); else if(f==5) wb_str(b,L"(\\.[^\\.]*$|$)");
  }
  mem_free(q);
}
/* caminhos da selecao: que 0 o proprio item, 1 a pasta dele, 2 o item se for pasta senao a pasta dele */
typedef struct { WCHAR *p; BOOL dir; } CCam;
static void c_junta(CCam **v,int *n,const WCHAR *p,BOOL dir){ if(!p||!*p) return; for(int i=0;i<*n;i++) if(!lstrcmpiW((*v)[i].p,p)) return; *v=mem_realloc(*v,(*n+1)*sizeof **v); (*v)[*n].p=wdup(p); (*v)[(*n)++].dir=dir; }
static void c_item(CCam **v,int *n,Item *x,int que){ WBuf b={0}; BOOL dir=x->folder; wb_str(&b,L""); if(!que||(que==2&&x->folder)) item_full(x,&b); else { item_path(x,&b); dir=TRUE; } c_junta(v,n,b.p,dir); wb_free(&b); }
static void c_solta(CCam *v,int n){ for(int i=0;i<n;i++) mem_free(v[i].p); mem_free(v); }
static void c_sel(Win *w,CCam **v,int *n,int que){ for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;) c_item(v,n,w->r.v[i],que); }
/* pasta k niveis acima do item escolhido (FUN_14030e070) */
static void c_pai(CCam **v,int *n,Item *x,int k){ WBuf b={0}; if(!x) return; for(;k>=0&&x;k--) x=x->parent; if(x){ item_full(x,&b); c_junta(v,n,b.p,TRUE); wb_free(&b); } }
/* pesquisa os caminhos na caixa (FUN_1402393c0) */
static void c_busca(Win *w,CCam *v,int n,int alvo){
  if(!n) return; WBuf b={0}; BOOL re=w->o.regex,li=x15("hdrop_filelist")!=0; int z; if(li&&!re) wb_str(&b,L"filelist:");
  for(int i=0;i<n;i++) c_poe(&b,v[i].p,v[i].dir,re,li); if(!re) wb_chr(&b,' ');
  Win *d=c_alvo(w,alvo,&z); win_set_search(d,b.p); SetFocus(d->edit); SendMessageW(d->edit,EM_SETSEL,b.n,b.n); c_volta(d,z); wb_free(&b);
}
/* mostra as pastas na barra lateral e escolhe os caminhos nela (FUN_140239160, FUN_140296430) */
static void c_explora(Win *w,CCam *v,int n,int alvo){
  if(!n) return; int z; Win *d=c_alvo(w,alvo,&z); pan_show(d,0,TRUE,FALSE); Pn *p=pn(d); lclr(p->sl,&p->nsl); p->rshut=0; p->rsel=0;
  for(int i=0;i<n;i++){ ladd(&p->sl,&p->nsl,v[i].p); for(int k=wlen(v[i].p)-1;k>0;k--) if(v[i].p[k]=='\\'){ WCHAR *t=wndup(v[i].p,k); ladd(&p->ex,&p->nex,t); mem_free(t); } }
  p->cur=0; pan_build(d); for(int i=0;i<p->n;i++) if(!lstrcmpiW(p->r[i].path,v[0].p)){ p->cur=p->anc=i; tree_see(d,i); break; }
  pan_go(d); c_volta(d,z);
}
/* verbo do shell sobre um caminho (FUN_1402c7ae0) */
static void c_verbo(Win *w,const WCHAR *p,const WCHAR *verbo){ SHELLEXECUTEINFOW s={sizeof s}; s.fMask=0x40c; s.hwnd=w->h; s.lpVerb=verbo; s.lpFile=p; s.nShow=SW_SHOWNORMAL; ShellExecuteExW(&s); }

/* ---- lista ---- */
static void c_vai(Win *w,int i){ if(i<0||i>=w->r.n) return; setst(w,-1,0,LVIS_FOCUSED); setst(w,i,LVIS_FOCUSED,LVIS_FOCUSED); SendMessageW(w->list,LVM_ENSUREVISIBLE,i,0); }
/* anterior/proximo item escolhido, com volta e aviso na barra de estado */
static void c_escolhido(Win *w,BOOL ant){
  int n=w->r.n,f=focused(w),r=-1,pri=-1,ult=-1;
  for(int i=-1;(i=nextsel(w,i))>=0&&i<n;){ if(pri<0) pri=i; ult=i; if(ant?i<f:i>f&&r<0) r=i; }
  if(pri<0){ win_flash(w,wdup(L"No selected item found.")); return; }
  SetFocus(w->list); if(f<0) r=ant?ult:pri;
  if(r<0){ r=ant?ult:pri; win_flash(w,wdup(ant?L"Reached top of results, continued from the bottom.":L"Reached end of results, continued from the top.")); }
  c_vai(w,r);
}
/* um item para cima ou para baixo, em qualquer modo de exibicao: 0 move, 1 so o foco, 2 estende, 3 estende somando */
static void c_passo(Win *w,int id){
  BOOL cima=!(id&1); int g=(id-0xa092)/2,n=w->r.n,f=focused(w),to; if(!n) return; /* o foco do teclado fica onde esta */
  if(f<0) to=cima?n-1:0; else { to=cima?f-1:f+1; if(to<0||to>=n){ to=f; if(iv[I_wrap_focus]==2){ if(g!=3) setst(w,-1,0,LVIS_SELECTED); SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,0,-1); return; } if(iv[I_wrap_focus]) to=cima?n-1:0; } }
  if(g<2){ anda(w,to,!g,!g,!g,FALSE); return; }
  int a=(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0); if(a<0){ a=to; SendMessageW(w->list,LVM_SETSELECTIONMARK,0,to); }
  if(g==2) setst(w,-1,0,LVIS_SELECTED); for(int i=a<to?a:to;i<=(a<to?to:a);i++) setst(w,i,LVIS_SELECTED,LVIS_SELECTED); anda(w,to,TRUE,FALSE,FALSE,FALSE);
}
/* da ancora ate o foco: a0f4 deixa so esse trecho escolhido; a0f5 repete nele o estado da ancora (FUN_1402bf420) */
static void c_estende(Win *w,BOOL alterna){
  int f=focused(w),a=(int)SendMessageW(w->list,LVM_GETSELECTIONMARK,0,0); if(f<0) return; if(a<0) a=0;
  BOOL on=!alterna||SendMessageW(w->list,LVM_GETITEMSTATE,a,LVIS_SELECTED)!=0; if(!alterna) setst(w,-1,0,LVIS_SELECTED);
  for(int i=a<f?a:f;i<=(a<f?f:a);i++) setst(w,i,on?LVIS_SELECTED:0,LVIS_SELECTED); SendMessageW(w->list,LVM_ENSUREVISIBLE,f,0);
}
static void c_rola(Win *w,int id){
  if(id==0xa0f1||id==0xa0f2){ SendMessageW(w->list,WM_VSCROLL,id==0xa0f1?SB_TOP:SB_BOTTOM,0); if(id==0xa0f1&&w->r.n) SendMessageW(w->list,LVM_ENSUREVISIBLE,0,0); else if(w->r.n) SendMessageW(w->list,LVM_ENSUREVISIBLE,w->r.n-1,0); return; }
  SendMessageW(w->list,WM_VSCROLL,id==0xa09f?SB_LINEUP:id==0xa0a0?SB_LINEDOWN:id==0xa0a1?SB_PAGEUP:SB_PAGEDOWN,0);
}
static void c_rolah(Win *w,int id){ if(w->view==1||w->view==2||w->view==3) return; SCROLLINFO s={sizeof s,SIF_ALL}; GetScrollInfo(w->list,SB_HORZ,&s); int d=id<0xa07d?S(6):(int)s.nPage; if((id&1)) d=-d; SendMessageW(w->list,LVM_SCROLL,d,0); }
/* contagem de execucoes da selecao: 0 zera, 1 soma, 2 subtrai (FUN_14030d1f0) */
static void c_conta(Win *w,int k){
  for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;){ Item *x=w->r.v[i]; WBuf f={0}; item_full(x,&f); int q=hist_find(rhist,nrhist,f.p); u32 v=q>=0?rhist[q].count:x->runs,n=!k?0:k==1?v+1:v?v-1:0;
    if(q<0&&n){ hist_add(&rhist,&nrhist,f.p); q=hist_find(rhist,nrhist,f.p); } if(q>=0) rhist[q].count=n; x->runs=n; wb_free(&f); }
  InvalidateRect(w->list,0,FALSE); win_status(w);
}
/* coluna em foco, usada por "copiar valor da coluna" (FUN_140233570) */
static void c_coluna(Win *w,BOOL ant){ int o[NCOL],n=colorder(o),k=-1; for(int i=0;i<n;i++) if(o[i]==w->fcol-1) k=i; if(k<0) for(int i=0;i<n;i++) if(o[i]==S_NAME) k=i; if(k<0) return; int j=ant?k-1:k+1; if(j<0||j>=n) j=k; w->fcol=o[j]+1; InvalidateRect(w->list,0,FALSE); }

/* ---- quadros: caixa de pesquisa, barras laterais e lista (FUN_1402374a0, FUN_140237830) ---- */
static void c_quadro(Win *w,BOOL ant){
  HWND c[6],f=GetFocus(); int k[6],n=0,at=-1,o[4]; Pn *p=w->pn; c[n]=w->bar; k[n++]=-1; for(int l=0;l<2;l++){ if(p){ int m=pan_ord(p,o,l); for(int i=0;i<m;i++) if(o[i]!=3){ c[n]=p->p[o[i]]; k[n++]=o[i]; } } if(!l){ c[n]=w->list; k[n++]=3; } }
  for(int i=0;i<n;i++) if(f==c[i]||IsChild(c[i],f)) at=i;
  int j=at<0?0:ant?(at+n-1)%n:(at+1)%n;
  if(k[j]<0) SetFocus(w->edit); else if(k[j]==3){ SetFocus(w->list); list_enter(w); } else SetFocus(k[j]==0?p->tree:k[j]==1?p->lb:p->bed);
}
/* fecha a barra que esta com o foco */
static void c_fecha(Win *w){ Pn *p=w->pn; HWND f=GetFocus(); if(!p) return; if(p->pv&&(f==p->pv||IsChild(p->pv,f))){ preview_make(w); return; } for(int i=0;i<3;i++) if(p->p[i]&&IsChild(p->p[i],f)){ pan_show(w,i,FALSE,FALSE); return; } if(p->fb&&IsChild(p->fb,f)) find_show(w,FALSE); }
/* outra janela, na ordem da posicao na tela (FUN_14023e930) */
static int c_pos(RECT *a,RECT *b){ return a->left<b->left?-1:a->left==b->left&&a->top==b->top?0:1; }
static void c_janela(Win *w,BOOL ant){
  RECT m,r,a,z; Win *x=0,*y=0; GetWindowRect(w->h,&m);
  for(Win *q=w->next?w->next:wins;q&&q!=w;q=q->next?q->next:wins){ if(!IsWindowVisible(q->h)) continue; GetWindowRect(q->h,&r); int c=c_pos(&r,&m); if(ant) c=-c;
    if(c>=0){ int d=x?c_pos(&r,&a):-1; if(ant) d=-d; if(!x||d<0){ x=q; a=r; } } else { int d=y?c_pos(&r,&z):-1; if(ant) d=-d; if(!y||d<0){ y=q; z=r; } } }
  if(!x) x=y; if(x){ if(IsIconic(x->h)) ShowWindow(x->h,SW_RESTORE); SetForegroundWindow(x->h); }
}
/* marcador seguinte ou anterior, pulando pastas e separadores (FUN_140234a80) */
static void c_marca(Win *w,BOOL ant){
  int i=w->bmi-1,r=-1; if(w->pn&&w->pn->bt){ Pn *p=w->pn; int j=p->bcur+(ant?-1:1); while(j>=0&&j<p->nb&&(p->b[j].bm<0||marks[p->b[j].bm].type)) j+=ant?-1:1; if(j>=0&&j<p->nb) bm_go(w,j,TRUE); return; }
  if(!nmarks) return;
  if(!ant){ for(int j=i+1;j<nmarks;j++) if(!marks[j].type){ r=j; break; } if(r<0) for(int j=nmarks-1;j>=0;j--) if(!marks[j].type){ r=j; break; } }
  else { if(i>0) for(int j=i-1;j>=0;j--) if(!marks[j].type){ r=j; break; } if(r<0) for(int j=0;j<nmarks;j++) if(!marks[j].type){ r=j; break; } }
  if(r>=0&&r!=i) bmark_open(w,&marks[r]);
}
/* filtros de fabrica pelo nome de origem */
/* troca: repetir o filtro atual volta para Everything (FUN_140224170) */
static void c_macro(Win *w,const WCHAR *m,BOOL troca){ for(int i=0;i<nfilters;i++) if(filters[i].name&&!lstrcmpiW(filters[i].name,m)){ filter_on(w,troca&&w->filter==i&&fsn(w)<2?0:i); return; } filter_on(w,0); }
/* copia caminhos: aspas sempre ou conforme a opcao; barras invertidas viram barras normais */
static void c_copia(Win *w,int que,BOOL aspas,BOOL barra){
  WBuf b={0}; int c=0; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;c++){ Item *x=w->r.v[i]; int a; if(c) wb_str(&b,L"\r\n"); if(aspas) wb_chr(&b,'"'); a=b.n; if(que) item_full(x,&b); else item_path(x,&b); if(b.n>a&&x15("copy_folder_append_path_separator")&&(!que||x->folder)&&b.p[b.n-1]!='\\') wb_chr(&b,'\\'); if(aspas) wb_chr(&b,'"'); }
  if(barra) for(int i=0;i<b.n;i++) if(b.p[i]=='\\') b.p[i]='/'; if(b.p) copy_text(w->h,b.p); wb_free(&b);
}
static BOOL item_is(Item *x,const WCHAR *s){ WBuf b={0}; item_full(x,&b); BOOL q=b.p&&!lstrcmpiW(b.p,s); wb_free(&b); return q; }
static void c_so(Win *w,int i){ if(i<0||i>=w->r.n) return; setst(w,-1,0,LVIS_SELECTED); setst(w,i,FOCOSEL,FOCOSEL); SendMessageW(w->list,LVM_SETSELECTIONMARK,0,i); }

static void omit_caminho(Win *w,const WCHAR *p,BOOL temp){ omit_add(temp?&w->temp_list:&omit_saved,p,1,omit_now(),0); omit_switch(w,temp,TRUE); if(!temp) omit_save(); refresh_all(); }
static void each_verbo(Win *w,const WCHAR *vb){ CCam *v=0; int n=0; c_sel(w,&v,&n,0); for(int i=0;i<n;i++) c_verbo(w,v[i].p,vb); c_solta(v,n); }
static void cols_padrao(Win *w){ static const int C[4]={S_NAME,S_PATH,S_SIZE,S_DM}; cab_poe(w,C,4); }
static void completa_abre(Win *w); static void pw_mudou(Win *w);
#include "selec15.h"
static void rapida(Win *w); static BOOL salto_cancela(Win *w); static void pasta_area(Win *w,int alvo); static BOOL pasta_cmd(Win *w,int id); static void filtro_cmd(Win *w,int i,int id);
static BOOL cmd15b(Win *w,int id){
  static const WCHAR *const PRE[]={L"case:",L"diacritics:",L"ww:",L"path:"},*const PR2[]={L"prefix:",L"suffix:",L"nopunc:",L"nows:",L"regex:"},*const PR3[]={L"nocase:",L"nodiacritics:",L"noww:",L"nopath:",L"noprefix:",L"nosuffix:",L"punc:",L"ws:",L"noregex:"};
  CCam *v=0; int n=0;
  if(id>=0xa092&&id<=0xa099){ c_passo(w,id); return TRUE; }
  if(id>=0xa0d9&&id<=0xa0dc){ c_envolve(w,PRE[id-0xa0d9],0); return TRUE; }
  if(id>=0xa0e6&&id<=0xa0ea){ c_envolve(w,PR2[id-0xa0e6],0); return TRUE; }
  if(id>=0xa0f7&&id<=0xa0ff){ c_envolve(w,PR3[id-0xa0f7],0); return TRUE; }
  if((id>=0x9cb4&&id<=0x9cc2)||id==0x9da4||id==0x9da5){ static const WCHAR *const M[]={L"AUDIO",L"COMPRESSED",L"DOCUMENT",L"EXECUTABLE",L"FOLDER",L"PICTURE",L"VIDEO"}; if(id>0x9da3) c_macro(w,L"IMAGE",id==0x9da4); else if(id==0x9cb4) filter_on(w,0); else c_macro(w,M[(id-0x9cb5)%7],id<0x9cbc); return TRUE; }
  if((id>=0x9caa&&id<=0x9cb3)||(id>=0x9ce0&&id<=0x9ce7)){
    int k=id<0x9cb4?(id-0x9caa)%5:5+(id-0x9ce0)%4; BOOL on=id<0x9cb4?id<0x9caf:id<0x9ce4;
    int *q=k==0?&w->o.mcase:k==1?&w->o.mword:k==2?&w->o.mpath:k==3?&w->o.regex:k==4?&w->o.mdia:k==5?&w->o.mpre:k==6?&w->o.msuf:k==7?&w->o.npunc:&w->o.nspace; if(!!*q!=on){ *q=on; win_apply(w); } return TRUE; }
  if(id>=0x9d32&&id<=0x9d51){ static const u8 K[8]={S_NAME,S_PATH,S_SIZE,S_EXT,S_TYPE,S_DM,S_DC,S_ATTR}; int g=(id-0x9d32)/8,c=K[(id-0x9d32)%8]; if(g==3){ cab_busca_c(w,c); return TRUE; } cab_dupl_c(w,c,g==0?2:g==1?6:4); return TRUE; }
  if(id>=0xa0ae&&id<=0xa0b7) return TRUE; /* lista de arquivos por posicao: so vale com lista no indice */
  if(id>=0xa0b8&&id<=0xa0c5) return FALSE;
  if(id>=0xa228&&id<=0xa233){ char k[24]; const char *a="custom_verb"; int i=0; while(a[i]){ k[i]=a[i]; i++; } int z=id-0xa228+1; k[i++]=(char)('0'+z/10); k[i++]=(char)('0'+z%10); k[i]=0; const WCHAR *c=x15s(k); Item *x=selitem(w); if(c&&*c&&x) for(int j=-1;(j=nextsel(w,j))>=0&&j<w->r.n;){ WBuf f={0},p={0}; item_full(w->r.v[j],&f); item_path(w->r.v[j],&p); wb_str(&p,L""); run_custom(c,f.p,p.p,w->h); wb_free(&f); wb_free(&p); } return TRUE; }
  /* linha sob o mouse */
  if(id>=0xa4d7&&id<=0xa4f7){
    int h=w->hot; if(h<0||h>=w->r.n) return TRUE; Item *x=w->r.v[h]; int dir=x->folder;
    switch(id){
      case 0xa4d8: { BOOL s=SendMessageW(w->list,LVM_GETITEMSTATE,h,LVIS_SELECTED)!=0; setst(w,h,s?0:LVIS_SELECTED,LVIS_SELECTED); return TRUE; }
      case 0xa4d9: setst(w,h,LVIS_SELECTED,LVIS_SELECTED); return TRUE; case 0xa4da: setst(w,h,0,LVIS_SELECTED); return TRUE;
      case 0xa4db: { if(w->fcol) { WBuf b={0}; wb_str(&b,L""); item_col(x,w->fcol-1,&b); copy_text(w->h,b.p); wb_free(&b); } return TRUE; }
      case 0xa4ed: c_item(&v,&n,x,2); c_explora(w,v,n,1); c_solta(v,n); return TRUE; case 0xa4ee: c_item(&v,&n,x,1); c_explora(w,v,n,1); c_solta(v,n); return TRUE;
      case 0xa4f0: case 0xa4f6: case 0xa4f7: c_item(&v,&n,x,0); c_busca(w,v,n,id==0xa4f0?1:id==0xa4f6?2:3); c_solta(v,n); return TRUE; }
    static const struct { u16 a,b; } H[]={{0xa4dc,0xa028},{0xa4dd,0xa02b},{0xa4de,0xa029},{0xa4df,0xa02a},{0xa4e0,0xa033},{0xa4e1,0xa030},{0xa4e2,0xa02f},{0xa4e3,0xa08d},{0xa4e4,0xa08e},{0xa4e5,0x9c54},{0xa4e6,0x9c55},{0xa4e7,0x9c56},{0xa4e8,0xa02c},{0xa4e9,0xa02e},{0xa4ea,0xa031},{0xa4eb,0xa09a},{0xa4ec,0xa09b},{0xa4ef,0xa0a8},{0xa4f1,0xa0ab}};
    (void)dir; for(int i=0;i<(int)(sizeof H/sizeof *H);i++) if(H[i].a==id){ c_so(w,h); SetFocus(w->list); win_cmd(w,H[i].b); return TRUE; }
    return TRUE;
  }
  /* pasta k niveis acima do item escolhido ou do item sob o mouse */
  if(id>=0xa4f8&&id<0xa6b8){
    int g=(id-0xa4f8)/16,k=(id-0xa4f8)%16; static const WCHAR *const V[]={L"open",0,L"cut",L"copy",L"paste",L"delete",L"rename",L"properties"};
    BOOL hot=g<8||g==16||g==20||g==21; Item *x=hot?(w->hot>=0&&w->hot<w->r.n?w->r.v[w->hot]:0):selitem(w); c_pai(&v,&n,x,k); if(!n) return TRUE;
    if(g<16){ int a=g&7; if(a==1) omit_caminho(w,v[0].p,FALSE); else c_verbo(w,v[0].p,V[a]); }
    else if(g==16||g==17) c_explora(w,v,n,1); else if(g==18||g==21) c_busca(w,v,n,1); else if(g==19||g==20) omit_caminho(w,v[0].p,TRUE); else if(g==25) copy_text(w->h,v[0].p); else if(g==26) c_busca(w,v,n,2); else if(g==27) c_busca(w,v,n,3);
    c_solta(v,n); return TRUE;
  }
  if((id>=0x9d20&&id<=0x9d28)||(id>=0x9d2d&&id<=0x9d2f)||(id>=0x9dc2&&id<=0x9dcb)||id==0x9d7d||id==0x9d98||id==0x9d99||(id>=0x9ddd&&id<=0x9de0)){ if(!(w->pn&&w->pn->tree)) pan_show(w,0,TRUE,FALSE); return pasta_cmd(w,id); }
  switch(id){
    case 0x9c50: return TRUE;
    case 0x9cda: case 0x9cdb: { int i=w->filter,j=id==0x9cda?(i<nfilters-1?i+1:i):i?i-1:0; if(nfilters) filter_on(w,j); return TRUE; }
    case 0x9ca0: case 0x9ca1: case 0x9da6: case 0x9da7: { BOOL on=id==0x9ca0||id==0x9da7||(id==0x9da6&&!w->filt),foi=w->filt&&GetFocus()==w->filt; if(on!=(w->filt!=0)){ w->fvis=on; filter_make(w); if(foi) SetFocus(w->bar); } if(id==0x9ca0&&w->filt) SetFocus(w->filt); return TRUE; }
    case 0x9cfe: case 0x9cff: { BOOL d=id==0x9cfe; if(rtlon(w)) d=!d; k15seti("filters_right_align",d); w->fesq=!d; win_layout(w); bar_layout(w); InvalidateRect(w->bar,0,FALSE); return TRUE; }
    case 0x9ca2: case 0x9ca3: if((id==0x9ca2)!=(w->prev!=0)){ preview_make(w); preview_update(w); } return TRUE;
    case 0x9ca4: case 0x9ca5: if((id==0x9ca4)!=(w->stat!=0)){ w->svis=id==0x9ca4; status_make(w); } return TRUE;
    case 0x9ca6: if(w->view) InvalidateRect(w->list,0,FALSE); return TRUE;
    case 0x9ca7: case 0x9ca8: case 0x9ca9: setview(w,id-0x9ca7+1); return TRUE;
    case 0x9d01: case 0x9d02: pan_show(w,0,id==0x9d01,TRUE); return TRUE; case 0x9daa: pan_show(w,0,-1,FALSE); return TRUE; case 0x9dab: pan_show(w,0,TRUE,FALSE); return TRUE;
    case 0x9d04: case 0x9d05: pan_show(w,1,id==0x9d04,TRUE); return TRUE; case 0x9da8: pan_show(w,1,-1,FALSE); return TRUE; case 0x9da9: pan_show(w,1,TRUE,FALSE); return TRUE;
    case 0x9d70: case 0x9d71: pan_show(w,2,id==0x9d70,TRUE); return TRUE; case 0x9dac: pan_show(w,2,-1,FALSE); return TRUE; case 0x9dad: pan_show(w,2,TRUE,FALSE); return TRUE;
    case 0x9d52: c_fecha(w); return TRUE; case 0x9d81: find_show(w,!(w->pn&&w->pn->fb)); return TRUE; case 0x9d82: find_show(w,FALSE); return TRUE;
    case 0x9d09: case 0x9d0a: c_marca(w,id==0x9d0a); return TRUE; case 0x9d19: case 0x9d1a: c_quadro(w,id==0x9d1a); return TRUE; case 0x9d8a: case 0x9d8b: c_janela(w,id==0x9d8b); return TRUE;
    case 0x9d14: SendMessageW(GetFocus(),WM_COPY,0,0); return TRUE; case 0x9d16: SendMessageW(GetFocus(),WM_PASTE,0,0); return TRUE; case 0x9d17: SendMessageW(GetFocus(),WM_CLEAR,0,0); return TRUE;
    case 0x9d73: setsort(w,w->sort,!w->asc); return TRUE; case 0x9d97: setst(w,-1,0,LVIS_SELECTED); return TRUE;
    case 0x9d6c: SetFocus(w->list); if(!(w->pn&&w->pn->fb&&w->pn->fq)) rapida(w); return TRUE; case 0x9d6d: fs_abre(w); return TRUE;
    case 0x9d29: case 0x9d2a: case 0x9d2b: { BOOL s=id==0x9d29?!x15("folders_sidebar_subfolders"):id==0x9d2a; pan_show(w,0,TRUE,FALSE); x15set("folders_sidebar_subfolders",s); if(w->pn->sub) SendMessageW(w->pn->sub,BM_SETCHECK,s,0); pan_go(w); return TRUE; }
    case 0x9d30: { pan_show(w,0,TRUE,FALSE); Pn *p=w->pn; if(p->cur>0){ WCHAR *z=wdup(p->r[p->cur].path); tree_sel(w,tree_up(p,p->cur),0); if(x15("folders_sidebar_select_current_folder_on_navigate_up")) for(int i=0;i<w->r.n;i++) if(w->r.v[i]->folder&&item_is(w->r.v[i],z)){ c_so(w,i); list_mid(w,i); break; } mem_free(z); } return TRUE; }
    case 0x9d2c: case 0x9d8d: case 0x9d8e: case 0x9d8f: pasta_area(w,id==0x9d2c?1:id==0x9d8d?0:id==0x9d8e?2:3); return TRUE;
    case 0x9d1e: case 0x9d75: case 0x9d76: { Pn *p=w->pn; if(p&&p->lb&&fsn(w)==1) filtro_cmd(w,p->fcur,id); return TRUE; }
    case 0x9d7c: { Pn *p=pn(w); if(p->nsl){ lclr(p->sl,&p->nsl); p->rsel=0; pan_go(w); } return TRUE; }
    case 0x9d18: x15set("sort_descending_first",0); return TRUE;
    case 0x9dba: case 0x9dbb: case 0xa09c: case 0xa0a9: c_sel(w,&v,&n,0); c_busca(w,v,n,id==0x9dba?3:id==0x9dbb?2:id==0xa0a9?0:1); c_solta(v,n); return TRUE;
    case 0x9dbe: case 0x9dbf: case 0xa09d: c_sel(w,&v,&n,1); c_busca(w,v,n,id==0x9dbe?3:id==0x9dbf?2:1); c_solta(v,n); return TRUE;
    case 0x9dbc: case 0x9dbd: case 0xa0a6: case 0xa0ac: c_sel(w,&v,&n,2); c_explora(w,v,n,id==0x9dbc?3:id==0x9dbd?2:id==0xa0ac?0:1); c_solta(v,n); return TRUE;
    case 0x9dc0: case 0x9dc1: case 0xa0a7: case 0xa0ad: c_sel(w,&v,&n,1); c_explora(w,v,n,id==0x9dc0?3:id==0x9dc1?2:id==0xa0ad?0:1); c_solta(v,n); return TRUE;
    case 0xa07b: case 0xa07c: case 0xa07d: case 0xa07e: c_rolah(w,rtlon(w)?((id-0xa07b)^1)+0xa07b:id); return TRUE;
    case 0xa089: case 0xa08a: c_coluna(w,id==0xa08a); return TRUE;
    case 0xa090: case 0xa0c9: copy_cols(w,id==0xa0c9&&w->fcol?w->fcol-1:S_NAME); return TRUE;
    case 0xa09a: c_copia(w,0,TRUE,FALSE); return TRUE; case 0xa09b: c_copia(w,1,TRUE,FALSE); return TRUE; case 0xa09e: c_copia(w,1,iv[I_double_quote_copy_as_path]!=0,TRUE); return TRUE;
    case 0xa09f: case 0xa0a0: case 0xa0a1: case 0xa0a2: case 0xa0f1: case 0xa0f2: c_rola(w,id); return TRUE;
    case 0xa0a3: c_conta(w,1); return TRUE; case 0xa0a4: c_conta(w,2); return TRUE; case 0xa0a5: c_conta(w,0); return TRUE;
    case 0xa0aa: each_verbo(w,L"open"); return TRUE;
    case 0xa0c6: case 0xa356: return TRUE;
    case 0xa352: case 0xa353: case 0xa354: case 0xa355: if(!w->net&&!w->flist){ ip_pausa=id==0xa355||(id!=0xa354&&!ip_pausa); if(!ip_pausa) idx_mode=0; for(Win *q=wins;q;q=q->next) win_status(q); } return TRUE;
    case 0xa0c7: case 0xa0c8: c_escolhido(w,id==0xa0c7); return TRUE;
    case 0xa0cb: SendMessageW(w->edit,EM_UNDO,0,0); return TRUE; case 0xa0cc: SendMessageW(w->edit,WM_CUT,0,0); return TRUE; case 0xa0cd: SendMessageW(w->edit,WM_COPY,0,0); return TRUE; case 0xa0ce: SendMessageW(w->edit,WM_PASTE,0,0); return TRUE;
    case 0xa0cf: SendMessageW(w->edit,EM_SETSEL,0,-1); SendMessageW(w->edit,WM_PASTE,0,0); return TRUE; case 0xa0d0: SendMessageW(w->edit,WM_CLEAR,0,0); return TRUE; case 0xa0d1: SendMessageW(w->edit,EM_SETSEL,0,-1); return TRUE;
    case 0xa0d2: c_termo(w,L"content",TRUE,TRUE,TRUE,TRUE); return TRUE; case 0xa0d4: c_termo(w,L"dm:<",FALSE,FALSE,TRUE,TRUE); return TRUE; case 0xa0d5: c_termo(w,L"dm:>",FALSE,FALSE,TRUE,TRUE); return TRUE; case 0xa0d6: c_termo(w,L"size:<",FALSE,FALSE,TRUE,TRUE); return TRUE; case 0xa0d7: c_termo(w,L"size:>",FALSE,FALSE,TRUE,TRUE); return TRUE;
    case 0xa0eb: c_envolve(w,0,L" "); return TRUE; case 0xa0ec: c_envolve(w,0,L" | "); return TRUE; case 0xa0ed: c_envolve(w,L"!",0); return TRUE; case 0xa0ee: c_envolve(w,L"<",L">"); return TRUE; case 0xa0ef: c_envolve(w,L"\"",L"\""); return TRUE;
    case 0xa0e4: cols_padrao(w); return TRUE;
    case 0xa0e5: if(MessageBoxW(w->h,L"Clear recent file lists?",L"Everything",MB_OKCANCEL|MB_ICONWARNING)==IDOK){ rlist_le(); while(nrl) mem_free(rlists[--nrl]); rlist_grava(); } return TRUE;
    case 0xa0d3: busca_pasta(w); return TRUE; case 0xa0d8: busca_prop(w); return TRUE;
    case 0xa0f0: completa_abre(w); return TRUE;
    case 0xa0f3: win_set_search(w,L""); return TRUE; case 0xa42f: win_set_search(w,L""); SetFocus(w->edit); return TRUE;
    case 0xa0f4: case 0xa0f5: c_estende(w,id==0xa0f5); return TRUE;
    case 0xa0f6: if(w->r.n){ int i=(int)(GetTickCount()*2654435761u%(u32)w->r.n); c_so(w,i); SendMessageW(w->list,LVM_ENSUREVISIBLE,i,0); } SetFocus(w->list); return TRUE;
    case 0xa104: SetFocus(w->edit); return TRUE; case 0xa105: SetFocus(w->edit); SendMessageW(w->edit,EM_SETSEL,0,-1); return TRUE; case 0xa106: case 0xa107: { int k=GetWindowTextLengthW(w->edit); SendMessageW(w->edit,EM_SETSEL,k,k); if(id==0xa106) SetFocus(w->edit); return TRUE; }
    case 0xa42b: cola15(w,TRUE,x15("paste_new_line_op")==1); return TRUE; case 0xa42c: cola15(w,FALSE,TRUE); return TRUE; case 0xa42d: c_troca(w,L"&sp:"); return TRUE; case 0xa430: c_apaga(w); return TRUE;
  }
  return FALSE;
}
