/* 1.5: "Find and Select" (FUN_14028c6e0), escolha de pasta para a pesquisa (0xa0d3) e de propriedade (0xa0d8).
   Os textos deste dialogo ficam fixos em ingles no original. */
#define FS(k) "find_and_select_" k
typedef struct { Win *w; WCHAR *t; int cs,di,ww,pa,re,cl,fo,fi; } FSel;
static void fs_poe(Dlg *d){ HWND h=d->h; RECT c; GetClientRect(h,&c); int W=c.right*96/dpi-24,b=dl_mx(h,51,4,172,0)+24;
  MoveWindow(GetDlgItem(h,1000),S(12),S(12),S(W),S(15),TRUE); MoveWindow(GetDlgItem(h,0x3f0),S(12),S(30),S(W),S(21),TRUE);
  MoveWindow(GetDlgItem(h,1),S(W+(3-b)*2),S(252),S(b),S(23),TRUE); MoveWindow(GetDlgItem(h,2),S(W+12-b),S(252),S(b),S(23),TRUE);
  HWND g=GetDlgItem(h,0x3f1); int k=GetSystemMetrics(SM_CXVSCROLL),l=GetSystemMetrics(SM_CYHSCROLL); MoveWindow(g,c.right-k,c.bottom-l,k,l,TRUE); }
static void fs_ativa(HWND h){ BOOL r=dl_get(h,0x3eb); dl_en(h,0x3ea,!r); dl_en(h,0x3f2,!r); }
static void fs_tam(HWND h){ RECT c; GetClientRect(h,&c); x15set(FS("wide"),c.right); x15set(FS("high"),c.bottom); }
static WCHAR fs_c(const FSel *f,WCHAR c){ if(!f->di) c=fold_mark[(u16)c]; return f->cs?c:fold_case[(u16)c]; }
/* '*' nao passa de barra, '**' passa, '?' vale um caractere que nao seja barra; o nome inteiro tem de casar */
static BOOL fs_cur(const FSel *f,const WCHAR *p,const WCHAR *s){ for(;*p;p++){ if(*p=='*'){ BOOL dd=FALSE; while(*p=='*'){ if(p[1]=='*') dd=TRUE; p++; } for(;;s++){ if(fs_cur(f,p,s)) return TRUE; if(!*s||(!dd&&(*s=='\\'||*s=='/'))) return FALSE; } } if(!*s) return FALSE; if(*p=='?'){ if(*s=='\\'||*s=='/') return FALSE; } else if(fs_c(f,*p)!=fs_c(f,*s)) return FALSE; s++; } return !*s; }
static void fs_vai(FSel *f){
  Win *w=f->w; const WCHAR *t=f->t; int rx=f->re,pa=f->pa,cur=0; for(const WCHAR *p=t;*p&&!rx;p++) if(!wncmpi_ascii(p,L"regex:",6)){ rx=1; t=p+6; }
  if(((*t>='a'&&*t<='z')||(*t>='A'&&*t<='Z'))&&t[1]==':') pa=1; for(const WCHAR *p=t;*p;p++){ if(*p=='/'||(*p=='\\'&&(!rx||p[1]=='\\'))) pa=1; if(!rx&&(*p=='*'||*p=='?')) cur=1; }
  Query *q=0; if(!cur){ QOpt o={0}; o.mcase=f->cs; o.mdia=f->di; o.mword=f->ww&&!rx; o.mpath=pa; o.regex=rx; WBuf b={0}; if(!rx) wb_chr(&b,'"'); wb_str(&b,t); if(!rx) wb_chr(&b,'"'); q=q_parse(b.p?b.p:L"",&o,0,0); q_prepare(q,w->fdb?w->fdb:&db); wb_free(&b); }
  if(f->cl) setst(w,-1,0,LVIS_SELECTED);
  WBuf b={0}; for(int i=0;i<w->r.n;i++){ Item *x=w->r.v[i]; if(x->folder?!f->fo:!f->fi) continue; BOOL ok; if(cur){ b.n=0; if(pa) item_full(x,&b); ok=fs_cur(f,t,pa?b.p:x->name); } else ok=q_match(q,x,w->fdb?w->fdb:&db); if(ok) setst(w,i,LVIS_SELECTED,LVIS_SELECTED); } wb_free(&b); if(q) q_free(q);
  if(selcount(w)>0){ int c=focused(w),a=nextsel(w,-1),k=c<0?a:nextsel(w,c-1); if(k<0) k=a; if(k>=0){ list_mid(w,a); setst(w,k,LVIS_FOCUSED,LVIS_FOCUSED); SendMessageW(w->list,LVM_SETSELECTIONMARK,0,k); list_mid(w,k); } }
  win_status(w); NotifyWinEvent(EVENT_OBJECT_SELECTIONWITHIN,w->list,OBJID_CLIENT,0); }
static int fs_cmd(Dlg *d,int id,int c){
  HWND h=d->h; FSel *f=d->u; if(!id){ fs_poe(d); return 1; }
  if(id==0x3eb||(id==0x3f0&&(c==CBN_EDITCHANGE||c==CBN_SELCHANGE))){ fs_ativa(h); return 1; }
  if(id==0x3f0&&c==CBN_DROPDOWN){ WCHAR **v; int n=k15list(FS("history"),&v); WCHAR *t=dl_text(h,id); SendDlgItemMessageW(h,id,CB_RESETCONTENT,0,0); for(int i=0;i<n;i++) dl_addw(h,id,v[i]); SetDlgItemTextW(h,id,t); mem_free(t); return 1; }
  if(id==IDCANCEL){ fs_tam(h); d->done=2; return 1; }
  if(id==IDOK){ fs_tam(h); f->cs=dl_get(h,0x3e9); f->di=dl_get(h,0x3ea); f->ww=dl_get(h,0x3f2); f->pa=dl_get(h,0x3f3); f->re=dl_get(h,0x3eb); f->cl=dl_get(h,0x3ec); f->fo=dl_get(h,0x3ed)||dl_get(h,0x3ee); f->fi=dl_get(h,0x3ed)||dl_get(h,0x3ef); f->t=dl_text(h,0x3f0);
    if(iv[I_search_history_enabled]){ WCHAR **v; int n=k15list(FS("history"),&v),k=0; WCHAR **o=mem_alloc((n+1)*sizeof *o); if(*f->t) o[k++]=f->t; for(int i=0;i<n;i++) if(lstrcmpW(v[i],f->t)) o[k++]=v[i]; k15setl(FS("history"),o,k,TRUE); k15set(FS("last_filter"),f->t); mem_free(o); }
    x15set(FS("match_case"),f->cs); x15set(FS("match_diacritics"),f->di); x15set(FS("match_wholewords"),f->ww); x15set(FS("match_path"),f->pa); x15set(FS("regex"),f->re); x15set(FS("clear_selection"),f->cl); x15set(FS("select_folders"),f->fo); x15set(FS("select_files"),f->fi); d->done=1; return 1; }
  return 1; }
static void fs_abre(Win *w){
  FSel f={0}; f.w=w; Dlg d={0}; int W=x15(FS("wide")),H=x15(FS("high")); HWND h=dl_open(&d,w->h,L"Find and Select",W>0?-W:512,H>0?H:-287); d.u=&f; d.cmd=fs_cmd;
  dl_raw(h,0,L"Static",L"&Find:",0x5602000c,1000,12,12,488,15); HWND c=dl_raw(h,0,L"ComboBox",L"",0x56230242,0x3f0,12,30,488,121); SendMessageW(c,EM_SETCUEBANNER,0,0);
  Item *x=selcount(w)==1?selitem(w):0; WCHAR *l=k15get(FS("last_filter")); if(x) SetWindowTextW(c,x->name); else if(iv[I_search_history_enabled]) SetWindowTextW(c,l); mem_free(l);
  static const struct { u16 id; const WCHAR *t; const char *k; } C[]={{0x3e9,L"Match &case",FS("match_case")},{0x3ea,L"Match &diacritics",FS("match_diacritics")},{0x3f2,L"Match &whole words",FS("match_wholewords")},{0x3f3,L"Match &path",FS("match_path")},{0x3eb,L"Regular e&xpressions",FS("regex")},{0x3ec,L"Clea&r selection",FS("clear_selection")}};
  static const struct { u16 id; const WCHAR *t; } R3[]={{0x3ed,L"Select files &and folders"},{0x3ee,L"Select folders &only"},{0x3ef,L"Select fil&es only"}};
  int m=0,r=0,z=GetSystemMetrics(SM_CXMENUCHECK)*96/dpi; for(int i=0;i<6;i++) if(i!=2&&i!=3){ int k=dl_tw(h,C[i].t); if(k>m) m=k; } for(int i=0;i<3;i++){ int k=dl_tw(h,R3[i].t); if(k>r) r=k; } m+=8+z; r+=8+z; SetWindowLongPtrW(h,GWL_STYLE,GetWindowLongPtrW(h,GWL_STYLE)&~WS_MAXIMIZEBOX);
  for(int i=0;i<6;i++){ dl_raw(h,0,L"Button",C[i].t,i?0x56010003:0x56030003,C[i].id,12,57+21*i,m,15); CheckDlgButton(h,C[i].id,x15(C[i].k)!=0); }
  for(int i=0;i<3;i++) dl_raw(h,0,L"Button",R3[i].t,i?0x56004009:0x56034009,R3[i].id,12,183+21*i,r,15);
  int fo=x15(FS("select_folders")),fi=x15(FS("select_files")); CheckDlgButton(h,fo?fi?0x3ed:0x3ee:fi?0x3ef:0x3ed,1);
  dl_raw(h,4,L"Button",T(4),0x56030001,1,344,252,75,23); dl_raw(h,4,L"Button",T(172),0x56010000,2,425,252,75,23); dl_raw(h,0,L"ScrollBar",L"",0x56020010,0x3f1,495,270,17,17);
  fs_poe(&d); fs_ativa(h); d.foc=c; if(dl_run(&d,w->h)) fs_vai(&f); mem_free(f.t); }
/* pasta(s) para a pesquisa: parent:"..." ou o caminho com barra no fim quando a caixa de subpastas esta marcada */
static const GUID PS_CL={0xdc1c5a9c,0xe88a,0x4dde,{0xa5,0xa1,0x60,0xf8,0x2a,0x20,0xae,0xf7}},PS_ID={0xd57c7288,0xd4ad,0x4768,{0xbe,0x02,0x9d,0x96,0x95,0x32,0xd9,0x60}},PS_CU={0xe6fdd21a,0x163f,0x4975,{0x9c,0x8c,0xa6,0x9f,0x1b,0xa3,0x70,0x34}},PS_SI={0x43826d1e,0xe718,0x42ee,{0xbc,0x55,0xa1,0xe2,0x61,0xc3,0x7b,0xfe}};
static BOOL ps_sub; static BOOL ps_lista(HWND own,const WCHAR *ini,WCHAR ***v,int *n){
  IFileOpenDialog *f=0; *v=0; *n=0; if(CoCreateInstance(&PS_CL,0,CLSCTX_INPROC_SERVER,&PS_ID,(void**)&f)<0){ WCHAR *p=pick_folder(own,1591); if(!p) return FALSE; *v=mem_alloc(sizeof **v); (*v)[(*n)++]=p; return TRUE; }
  IFileDialogCustomize *c=0; f->lpVtbl->SetOptions(f,0x100002a8); if(f->lpVtbl->QueryInterface(f,&PS_CU,(void**)&c)>=0) c->lpVtbl->AddCheckButton(c,1,Traw(3698),ps_sub);
  IShellItem *s=0; if(ini&&*ini&&SHCreateItemFromParsingName(ini,0,&PS_SI,(void**)&s)>=0){ f->lpVtbl->SetFolder(f,s); s->lpVtbl->Release(s); }
  IShellItemArray *a=0; if(f->lpVtbl->Show(f,own)>=0&&f->lpVtbl->GetResults(f,&a)>=0){ DWORD k=0; a->lpVtbl->GetCount(a,&k); for(DWORD i=0;i<k;i++){ IShellItem *x; WCHAR *p; if(a->lpVtbl->GetItemAt(a,i,&x)<0) continue; if(x->lpVtbl->GetDisplayName(x,SIGDN_DESKTOPABSOLUTEPARSING,&p)>=0){ *v=mem_realloc(*v,(*n+1)*sizeof **v); (*v)[(*n)++]=wdup(p); CoTaskMemFree(p); } x->lpVtbl->Release(x); } a->lpVtbl->Release(a); BOOL on; if(c&&c->lpVtbl->GetCheckButtonState(c,1,&on)>=0) ps_sub=on!=0; }
  if(c) c->lpVtbl->Release(c); f->lpVtbl->Release(f); return *n>0; }
static void busca_pasta(Win *w){
  WCHAR **v,*l=k15get("search_edit_last_located_in"); int n; BOOL ok=ps_lista(w->h,l,&v,&n); mem_free(l); if(!ok) return; WBuf b={0}; if(!ps_sub) wb_str(&b,L"parent:");
  for(int i=0;i<n;i++){ if(i) wb_chr(&b,';'); BOOL q=FALSE; for(const WCHAR *p=v[i];*p;p++) if(*p==' '||*p=='|'||*p=='<'||*p=='>'||(*p==':'&&p>v[i]+1)||(*p=='!'&&p==v[i])) q=TRUE; if(q) wb_chr(&b,'"'); wb_str(&b,v[i]); int k=wlen(v[i]); if(ps_sub&&k&&v[i][k-1]!='\\') wb_chr(&b,'\\'); if(q) wb_chr(&b,'"'); if(i==n-1) k15set("search_edit_last_located_in",v[i]); }
  c_termo(w,b.p,FALSE,FALSE,!ps_sub,TRUE); for(int i=0;i<n;i++) mem_free(v[i]); mem_free(v); wb_free(&b); }
static int bp_igual(const WCHAR *a,const char *b){ for(;;){ while(*a==' '||*a=='-'||*a=='/') a++; while(*b==' '||*b=='-'||*b=='/') b++; int x=*a>='A'&&*a<='Z'?*a+32:*a,y=*b>='A'&&*b<='Z'?*b+32:(u8)*b; if(x!=y) return 0; if(!x) return 1; a++; b++; } }
static void busca_prop(Win *w){ WCHAR *v=dlg_property(w->h,0); if(v&&*v){ int ty=0; for(int p=0;p<px_n();p++) if(bp_igual(v,px_en(p))){ ty=px_ty(p); break; } WBuf b={0}; for(const WCHAR *s=v;*s;s++) wb_chr(&b,*s==' '||*s=='/'?'-':*s>='A'&&*s<='Z'?*s+32:*s); if(!lstrcmpW(b.p,L"path")){ b.n=0; wb_str(&b,L"location"); } c_termo(w,b.p,TRUE,(ty>7&&ty<11)||ty==14||ty==15,TRUE,TRUE); wb_free(&b); } mem_free(v); }
