/* 1.5: menus do botao direito fora da lista: barra de pesquisa, barra de menus, barra de estado e barras laterais
   (FUN_140228180, FUN_140227f60, FUN_14022c020, FUN_14022c520, FUN_14022c3e0, FUN_14028c1b0, FUN_1402968e0) */
static void x_sep(HMENU m){ int n=GetMenuItemCount(m); if(n>0&&!(GetMenuState(m,n-1,MF_BYPOSITION)&MF_SEPARATOR&&!GetSubMenu(m,n-1))) AppendMenuW(m,MF_SEPARATOR,0,0); }
static void x_fim(HMENU m){ int n=GetMenuItemCount(m); if(n>0&&!GetSubMenu(m,n-1)&&(GetMenuState(m,n-1,MF_BYPOSITION)&MF_SEPARATOR)) DeleteMenu(m,n-1,MF_BYPOSITION); }
static void x_abre(Win *w,HMENU m,int x,int y){ x_fim(m); int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y,0,w->h,0); DestroyMenu(m); if(id){ PostMessageW(w->h,WM_COMMAND,id,0); if(id>=0xe678&&id<0xe678+1000) SetFocus(w->edit); } }
/* o que aparece na janela; sem a barra de menus entram os nove menus dela */
static void x_barras(Win *w,HMENU m,BOOL sempre){
  BOOL mv=menu_vis(w); Pn *p=w->pn; if(!mv||sempre) mj(m,0x9ccd,1976,CK(mv));
  mj(m,0x9c63,2229,CK(w->filt)); mj(m,0x9c67,1004,CK(w->stat)); x_sep(m); mj(m,0x9d00,2187,CK(p&&p->p[0])); mj(m,0x9d6f,2404,CK(p&&p->p[2])); mj(m,0x9d03,2230,CK(p&&p->p[1])); mj(m,0x9c77,1310,CK(w->prev));
  if(!mv){ x_sep(m); HMENU b=menubar(); int n=GetMenuItemCount(b); for(int i=0;i<n;i++){ WCHAR t[80]; GetMenuStringW(b,i,t,80,MF_BYPOSITION); WCHAR *o=t; for(WCHAR *c=t;*c;c++) if(*c!='&') *o++=*c; *o=0; HMENU s=CreatePopupMenu(); menu_fill15(w,s,i); AppendMenuW(m,MF_POPUP,(UINT_PTR)s,t); } DestroyMenu(b); }
}
static void x_filtro(Win *w,HMENU m){ if(nfilters) mname(m,0x9cb4,filter_name(0),w->filter?0:RD(1),filters[0].key); }
static void x_filtros(HMENU m){ mj(m,0x9c83,949,0); mj(m,0x9cd3,1990,0); mj(m,0x9c84,951,0); }
static BOOL x_area(void){ return IsClipboardFormatAvailable(CF_HDROP)||IsClipboardFormatAvailable(CF_UNICODETEXT); }
/* lugar: 0 janela, 1/5 fundo da barra de pesquisa, 2 vao, 3 filtro, 4 botao do historico, 6 em volta do filtro, 7 previa, 8 barra de menus, 9 pastas, 10 filtros, 12 marcadores */
static void ctx15(Win *w,int x,int y,int k){
  HMENU m=CreatePopupMenu(); if(x==-1&&y==-1){ RECT r; GetWindowRect(k==3&&w->filt?w->filt:w->h,&r); x=r.left; y=r.top; if(k==3&&w->filt){ x=(r.left+r.right)/2; y=(r.top+r.bottom)/2; } }
  switch(k){
    case 1: case 5: case 8: if(tab_ok()){ mj(m,0x9c51,2393,0); x_sep(m); mj(m,0x9dd6,2567,0); x_sep(m); mj(m,0xa3dc,2547,G(session_closed_tabs(w))); } break;
    case 3: case 6: { BOOL d=!w->fesq; mj(m,0x9d83,2495,0); x_sep(m); x_filtros(m); x_sep(m); x_filtro(w,m); x_sep(m); if(rtlon(w)) d=!d; mj(m,d?0x9cff:0x9cfe,d?2127:2128,0); break; }
    case 4: if(x15("nav_history")){ mj(m,0x9c68,1016,G(nav_pode(w))); mj(m,0x9c69,1018,G(w->iback>=0&&w->iback+1<w->nback)); } mj(m,0x9d31,1224,0); x_sep(m); mj(m,0x9d06,2131,0); mj(m,0x9c78,1357,0); break;
    case 9: mj(m,0x9d29,2897,CK(x15("folders_sidebar_subfolders"))); mj(m,0x9d8d,2898,G(x_area())); x_sep(m); mj(m,0x9d60,154,0); break;
    case 10: x_filtros(m); x_sep(m); x_filtro(w,m); break;
    case 12: mj(m,0x9c9a,653,0); mj(m,0x9d07,2133,0); mj(m,0x9c9b,655,0); break;
  }
  x_sep(m); x_barras(w,m,k==8); if(k==4){ w->dhot=1; InvalidateRect(w->bar,0,FALSE); } x_abre(w,m,x,y); if(k==4){ w->dhot=0; InvalidateRect(w->bar,0,FALSE); }
}
/* em que parte da barra de pesquisa caiu o ponto (FUN_1403453a0) */
static int ctx_onde(Win *w,int x,int y){
  RECT c; GetClientRect(w->bar,&c); int S3=S(3),sp=split(w),t=S(2)+TB,h=S(8)+w->edh,k=dropw(),dir=c.right-S3; BOOL den=y>=t&&y<t+h&&x>=S3&&x<dir; int r=den?1:5;
  if(k&&x>=sp-k&&x<sp&&y>=t&&y<t+h) return 4;
  if(!w->filt) return r; int e=barl(w);
  if(w->fesq){ if(x<S3+e) return x<S3+e-S(4)?3:2; return r; }
  if(x<sp) return r; if(x<sp+S(4)) return 2; return den?3:6;
}
static LRESULT ctx_barra(Win *w,HWND de,LPARAM b){
  int x=(short)LOWORD(b),y=(short)HIWORD(b); if(w->filt&&de==w->filt){ ctx15(w,x,y,3); return 0; } DWORD mp=GetMessagePos(); POINT p={(short)LOWORD(mp),(short)HIWORD(mp)}; /* a parte sob o mouse, como em FUN_140345600 */ ScreenToClient(w->bar,&p); int k=ctx_onde(w,p.x,p.y);
  if(k==1) return SendMessageW(w->edit,WM_CONTEXTMENU,(WPARAM)w->edit,b); ctx15(w,x,y,k); return 0;
}
/* ---- caixa de pesquisa (FUN_14023be40) ---- */
static void ctx_edit(Win *w,LPARAM b){
  int x=(short)LOWORD(b),y=(short)HIWORD(b); DWORD a=0,z=0; HMENU m=CreatePopupMenu(),s; SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&z); int g=a!=z?0:GR,c=IsClipboardFormatAvailable(CF_UNICODETEXT)||IsClipboardFormatAvailable(CF_HDROP)?0:GR;
  if(b==-1){ RECT r; GetWindowRect(w->edit,&r); LRESULT q=SendMessageW(w->edit,EM_POSFROMCHAR,z,0); x=r.left+(q==-1?0:(short)LOWORD(q)); y=(r.top+r.bottom)/2; }
  mj(m,0xa0cb,3395,G(SendMessageW(w->edit,EM_CANUNDO,0,0))); x_sep(m); mj(m,0xa0cc,3396,g); mj(m,0xa0cd,3397,g); mj(m,0xa0ce,3398,c); mj(m,0xa42b,1675,c); if(!iv[I_search_as_you_type]) mj(m,0xa0cf,3399,c); mj(m,0xa0d0,3400,g); x_sep(m); mj(m,0xa0d1,3401,G(GetWindowTextLengthW(w->edit)));
  if(rtlon(w)){ x_sep(m); mj(m,0x9c72,3402,CK(1)); }
  if(!w->o.regex){
    x_sep(m); s=sj(m,3403,0); for(int i=0;i<5;i++) mj(s,0xa0eb+i,3404+i,0);
    const int O[8]={w->o.mcase,w->o.mdia,w->o.mword,w->o.mpath,w->o.mpre,w->o.msuf,w->o.npunc,w->o.nspace}; s=sj(m,3409,0); for(int i=0;i<8;i++){ if(i==4) x_sep(s); mj(s,O[i]?0xa0f7+i:i<4?0xa0d9+i:0xa0e6+i-4,3410+i,CK(O[i])); } x_sep(s); mj(s,0xa0ea,3418,0);
    s=sj(m,3419,0); for(int i=0;i<6;i++) mj(s,0xa0d2+i,3420+i,0); x_sep(s); mj(s,0xa0d8,3426,0); AppendMenuW(m,MF_STRING,0x9c85,T(1397));
    { WCHAR t[80],*o=t; wcpyn(t,Traw(1397),80); for(WCHAR *q=t;*q;q++) if(*q!='&') *o++=*q; *o=0; ModifyMenuW(m,0x9c85,MF_BYCOMMAND|MF_STRING,0x9c85,t); }
  }
  int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y,0,w->h,0); DestroyMenu(m); if(id) win_cmd(w,id);
}
/* ---- barra de estado ---- */
static void x_opcoes(Win *w,HMENU m){ int g=w->o.regex?GR:0; BOOL s=!g; mj(m,0x9c7c,146,CK(w->o.mcase)); mj(m,0x9c82,548,g|CK(s&&w->o.mdia)); mj(m,0x9c7d,147,g|CK(s&&w->o.mword)); mj(m,0x9c7e,148,CK(w->o.mpath)); x_sep(m); mj(m,0x9cdc,1659,g|CK(s&&w->o.mpre)); mj(m,0x9cdd,1662,g|CK(s&&w->o.msuf)); mj(m,0x9cde,1665,g|CK(s&&w->o.npunc)); mj(m,0x9cdf,1668,g|CK(s&&w->o.nspace)); x_sep(m); mj(m,0x9c7f,149,CK(w->o.regex)); }
static void x_indice(HMENU m){ mj(m,0xa34b,2049,RD(idx_mode==0)); mj(m,0xa34c,2051,RD(idx_mode==1)); mj(m,0xa34d,2053,RD(idx_mode==2)); }
static void x_todos(Win *w,HMENU m){ x_sep(m); for(int i=0;i<nfilters&&i<1000;i++) mname(m,0xe678+i,filter_name(i),RD(i==w->filter)|colbrk(m),filters[i].key); }
static void ctx_estado(Win *w,int parte){
  POINT p; GetCursorPos(&p); HMENU m=CreatePopupMenu(); int id=parte>0&&parte<24?w->pid[parte]:0,d=0;
  switch(id){

    case P_MAI: case P_PAL: case P_CAM: case P_DIA: case P_PRE: case P_SUF: case P_PON: case P_ESP: case P_REG: { static const u16 D[]={0x9c7c,0x9c7d,0x9c7e,0x9c82,0x9cdc,0x9cdd,0x9cde,0x9cdf,0x9c7f}; x_opcoes(w,m); d=D[id-P_MAI]; break; }
    case P_OMI: mj(m,0xa35c,2043,CK(w->omit_on)); mj(m,0xa362,2089,G(w->omit_on)); d=0xa35c; break;
    case P_TEM: mj(m,0xa367,2505,CK(w->temp_on)); mj(m,0xa35b,2438,G(w->temp_list)); d=0xa35b; break;
    case P_DUP: mj(m,d=0x9d6e,2391,0); break; case P_LIS: mj(m,d=0x9c4f,843,0); break; case P_ETP: mj(m,d=0x9c89,153,0); break; case P_MOD: x_indice(m); d=0xa34b; break;
    case P_FIL: mj(m,0x9d83,2495,0); x_sep(m); x_filtros(m); x_todos(w,m); break; case P_PAS: mj(m,d=0x9d7c,2437,0); break;
    default: mj(m,0x9d96,841,0); mj(m,0x9c4f,843,G(w->flist)); x_sep(m); mj(m,0x9c88,152,0); mj(m,0x9c89,153,G(w->net)); x_sep(m); x_indice(m); x_sep(m);
      mj(m,0xa35c,2043,CK(w->omit_on)); if(w->omit_on) mj(m,0xa362,2089,0); mj(m,0xa367,2505,CK(w->temp_on)); if(w->ndp){ x_sep(m); mj(m,0x9d6e,2391,0); } x_sep(m); x_opcoes(w,m); x_todos(w,m);
  }
  if(d) SetMenuDefaultItem(m,d,FALSE); x_abre(w,m,p.x,p.y);
}
/* duplo clique numa parte desliga o que ela mostra (FUN_140339690) */
static BOOL dbl_estado(Win *w,int parte){
  int id=parte>0&&parte<24?w->pid[parte]:0,c=0; BOOL ct=GetKeyState(VK_CONTROL)<0; static const u16 D[]={0x9c7c,0x9c7d,0x9c7e,0x9c82,0x9cdc,0x9cdd,0x9cde,0x9cdf,0x9c7f};
  if(id>=P_MAI&&id<=P_REG) c=D[id-P_MAI]; else switch(id){ case P_OMI: c=ct?0xa362:0xa35e; break; case P_TEM: c=0xa35b; break; case P_DUP: c=0x9d6e; break; case P_LIS: c=0x9c4f; break; case P_ETP: c=0x9c89; break; case P_MOD: c=0xa34b; break; case P_FIL: if(ct) c=0x9c84; else filter_on(w,0); break; case P_PAS: c=0x9d7c; break; default: return FALSE; }
  if(c) win_cmd(w,c); return TRUE;
}
/* ---- lista de filtros ---- */
static void ctx_filtros(Win *w,int x,int y){
  Pn *p=w->pn; HMENU m=CreatePopupMenu(); if(x==-1&&y==-1){ POINT q={S(30),(p->fcur-GetScrollPos(p->lb,SB_VERT)+1)*(fhb()+S(2))}; ClientToScreen(p->lb,&q); x=q.x; y=q.y; }
  if(fsn(w)==1){ mj(m,0x9d1e,2872,0); x_sep(m); mj(m,0x9d75,2873,0); x_sep(m); mj(m,0x9d76,2874,0); x_sep(m); } x_filtros(m); x_sep(m); x_filtro(w,m); x_abre(w,m,x,y);
}
/* ---- pastas ---- */
static void ctx_pasta(Win *w,int x,int y){
  Pn *p=w->pn; if(p->cur<0||p->cur>=p->n) return; Node *n=&p->r[p->cur]; HMENU m=CreatePopupMenu(); int g=n->kids?0:GR; BOOL raiz=!p->cur,drv=!raiz&&wlen(n->path)<=3;
  mj(m,0x9d20,n->open?2245:2244,g); SetMenuDefaultItem(m,0x9d20,FALSE); if(GetKeyState(VK_SHIFT)<0){ mj(m,0x9d2e,2893,g); mj(m,0x9d2f,2892,g); } x_sep(m);
  if(!raiz) mj(m,0x9d7d,168,0); mj(m,0x9d99,2220,0); mj(m,0x9dc5,2269,0); x_sep(m);
  if(!raiz){ int f=drv?GR:0; mj(m,0x9dc8,164,0); x_sep(m); mj(m,0x9d23,137,f); mj(m,0x9d24,138,0); mj(m,0x9d25,139,0); x_sep(m); mj(m,0x9d26,624,f); mj(m,0x9dcb,626,f); x_sep(m); mj(m,0x9d28,2373,0); x_sep(m); }
  mj(m,0x9d2d,628,0); x_abre(w,m,x,y);
}
/* renomeia no proprio lugar (FUN_140298d30) */
static LRESULT CALLBACK renproc(HWND h,UINT m,WPARAM a,LPARAM b){ WNDPROC o=(WNDPROC)GetPropW(h,L"p"); if(m==WM_GETDLGCODE) return DLGC_WANTALLKEYS; if(m==WM_KEYDOWN&&(a==VK_RETURN||a==VK_ESCAPE)){ SetPropW(h,L"f",(HANDLE)(a==VK_RETURN?1:2)); return 0; } if(m==WM_CHAR&&(a==13||a==27)) return 0; return CallWindowProcW(o,h,m,a,b); }
static void pasta_ren(Win *w,int i){
  Pn *p=w->pn; if(i<1||i>=p->n) return; WCHAR *de=wdup(p->r[i].path); int c=wlen(de); while(c&&de[c-1]!='\\') c--; if(!c||!de[c]){ mem_free(de); return; }
  RECT r; GetClientRect(p->tree,&r); int rh=treh(),y=(i-GetScrollPos(p->tree,SB_VERT))*rh,x=S(5)+S(19)*(p->r[i].dep-1)+S(16)*2+S(2)-GetScrollPos(p->tree,SB_HORZ); HWND e=CreateWindowExW(0,L"EDIT",de+c,0x56800080,x,y,r.right-x,rh,p->tree,0,inst,0);
  SendMessageW(e,WM_SETFONT,(WPARAM)barfont(),0); SetPropW(e,L"p",(HANDLE)SetWindowLongPtrW(e,GWLP_WNDPROC,(LONG_PTR)renproc)); SendMessageW(e,EM_SETSEL,0,-1); SetFocus(e); MSG q; int f=0;
  while(!f&&GetMessageW(&q,0,0,0)>0){ TranslateMessage(&q); DispatchMessageW(&q); if(!IsWindow(e)) break; f=(int)(INT_PTR)GetPropW(e,L"f"); if(!f&&GetFocus()!=e) f=1; }
  if(IsWindow(e)){ WCHAR t[300]; GetWindowTextW(e,t,300); BOOL foco=GetFocus()==e; RemovePropW(e,L"p"); RemovePropW(e,L"f"); DestroyWindow(e); if(foco) SetFocus(p->tree); if(f==1&&*t&&lstrcmpW(t,de+c)){ WCHAR *pa=wndup(de,c),*n=wfmt(L"%s%s",pa,t); if(!MoveFileW(de,n)){ WCHAR *er=0; FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,0,GetLastError(),0,(LPWSTR)&er,0,0); MessageBoxW(w->h,er,T(0),MB_ICONERROR); LocalFree(er); } else tree_ren(p,i,de,n); mem_free(n); mem_free(pa); } } mem_free(de);
}
static WCHAR *x_num(const WCHAR *s,const WCHAR *z){ WBuf b={0}; while(*s) if(!wncmpi_ascii(s,L"{{NUMBER}}",10)){ wb_str(&b,z); s+=10; } else wb_chr(&b,*s++); return b.p?b.p:wdup(L""); }
static void pasta_nova(Win *w,int i){ Pn *p=w->pn; if(i<1||i>=p->n) return; for(int k=0;k<65536;k++){ WCHAR *no; if(k){ WCHAR z[12]; wsprintfW(z,L"%d",k); no=x_num(Traw(2895),z); } else no=wdup(Traw(2896)); WCHAR *c=wfmt(L"%s\\%s",p->r[i].path,no); BOOL ok=CreateDirectoryW(c,0); DWORD er=ok?0:GetLastError(); mem_free(c); mem_free(no); if(ok||er!=ERROR_ALREADY_EXISTS) return; } }
/* abre ou fecha a pasta e tudo o que ha dentro dela (FUN_140292b00, FUN_140292ba0) */
static void pasta_tudo(Win *w,int i,BOOL abre){
  Pn *p=w->pn; if(i<0||i>=p->n) return; Db *d=wdb(w); WCHAR *s=wdup(p->r[i].path); int n=wlen(s); if(!i&&abre) p->rshut=0;
  if(abre){ for(int k=0;k<d->folders.n;k++){ Item *f=d->folders.v[k]; if(f->dead) continue; WBuf b={0}; item_full(f,&b); if(b.p&&(!i||(!wncmpi_ascii(b.p,s,n)&&(!b.p[n]||b.p[n]=='\\'||(n&&s[n-1]=='\\'))))) ladd(&p->ex,&p->nex,b.p); wb_free(&b); } }
  else { for(int k=p->nex-1;k>=0;k--) if(!i||(!wncmpi_ascii(p->ex[k],s,n)&&(!p->ex[k][n]||p->ex[k][n]=='\\'))){ mem_free(p->ex[k]); p->ex[k]=p->ex[--p->nex]; } if(!i) p->rshut=1; p->cur=i; }
  mem_free(s); pan_build(w);
}
/* pastas da area de transferencia (FUN_14029c680) */
static void pasta_area(Win *w,int alvo){
  CCam *v=0; int n=0; if(OpenClipboard(w->h)){ HANDLE g=GetClipboardData(CF_HDROP); if(g){ int k=DragQueryFileW(g,0xffffffff,0,0); for(int i=0;i<k;i++){ int z=DragQueryFileW(g,i,0,0); WCHAR *t=mem_alloc((z+1)*2); DragQueryFileW(g,i,t,z+1); c_junta(&v,&n,t,TRUE); mem_free(t); } }
    else if((g=GetClipboardData(CF_UNICODETEXT))!=0){ const WCHAR *t=GlobalLock(g); if(t){ WBuf b={0}; for(;*t&&*t!='\r'&&*t!='\n';t++) if(*t!='"') wb_chr(&b,*t); while(b.n>3&&b.p[b.n-1]=='\\') b.p[--b.n]=0; if(b.n) c_junta(&v,&n,b.p,TRUE); wb_free(&b); GlobalUnlock(g); } } CloseClipboard(); }
  int k=0; for(int i=0;i<n;i++){ Item *x=db_find(wdb(w),v[i].p); if(x&&!x->folder) x=x->parent; WBuf b={0}; if(x) item_full(x,&b); mem_free(v[i].p); if(b.p) v[k].p=wdup(b.p),v[k++].dir=TRUE; wb_free(&b); }
  if(k) c_explora(w,v,k,alvo); else { int z; Win *d=c_alvo(w,alvo,&z); pan_show(d,0,TRUE,FALSE); lclr(d->pn->sl,&d->pn->nsl); pan_go(d); } c_solta(v,k);
}
/* comandos da barra de pastas (FUN_140297a00) */
static BOOL pasta_cmd(Win *w,int id){
  Pn *p=w->pn; if(!p||!p->tree) return FALSE; int i=p->cur; const WCHAR *s=i>0&&i<p->n?p->r[i].path:0; CCam *v=0; int n=0; if(p->nsl) for(int k=0;k<p->nsl;k++) c_junta(&v,&n,p->sl[k],TRUE); else c_junta(&v,&n,s,TRUE); BOOL r=TRUE;
  switch(id){
    case 0x9d20: tree_open(w,i,-1); break; case 0x9ddf: case 0x9d21: tree_open(w,id==0x9ddf?0:i,1); break; case 0x9de0: case 0x9d22: tree_open(w,id==0x9de0?0:i,0); break;
    case 0x9d2e: case 0x9ddd: pasta_tudo(w,id==0x9ddd?0:i,TRUE); break; case 0x9d2f: case 0x9dde: pasta_tudo(w,id==0x9dde?0:i,FALSE); break;
    case 0x9d23: for(int k=0;k<n;k++) c_verbo(w,v[k].p,L"cut"); break; case 0x9d24: for(int k=0;k<n;k++) c_verbo(w,v[k].p,L"copy"); break; case 0x9d25: if(s) c_verbo(w,s,L"paste"); break;
    case 0x9d26: case 0x9dc9: case 0x9dca: if(n){ WBuf b={0}; for(int k=0;k<n;k++){ wb_str(&b,v[k].p); wb_chr(&b,0); } wb_chr(&b,0); SHFILEOPSTRUCTW o={0}; o.hwnd=w->h; o.wFunc=FO_DELETE; o.pFrom=b.p; o.fFlags=id==0x9dc9||(id==0x9d26&&GetKeyState(VK_SHIFT)>=0)?FOF_ALLOWUNDO:0; SHFileOperationW(&o); wb_free(&b); } break;
    case 0x9d27: case 0x9dcb: pasta_ren(w,i); break; case 0x9d28: pasta_nova(w,i); break; case 0x9d2d: for(int k=0;k<n;k++) c_verbo(w,v[k].p,L"properties"); break; case 0x9d7d: for(int k=0;k<n;k++) ShellExecuteW(w->h,0,v[k].p,0,0,SW_SHOWNORMAL); break;
    case 0x9dc8: { WBuf b={0}; for(int k=0;k<n;k++){ if(k) wb_str(&b,L"\r\n"); wb_str(&b,v[k].p); } if(b.p) copy_text(w->h,b.p); wb_free(&b); break; }
    case 0x9d98: case 0x9d99: case 0x9dc2: case 0x9dc3: c_busca(w,v,n,id==0x9dc2?3:id==0x9dc3?2:id==0x9d99?0:1); break; case 0x9dc4: case 0x9dc5: case 0x9dc6: case 0x9dc7: c_explora(w,v,n,id==0x9dc6?3:id==0x9dc7?2:id==0x9dc5?0:1); break; default: r=FALSE;
  }
  c_solta(v,n); return r;
}
/* filtro escolhido na barra: editar, copiar a pesquisa dele, apagar (FUN_140287870, FUN_14028ae90, FUN_14028ad90) */
static void filtro_cmd(Win *w,int i,int id){
  if(i<0||i>=nfilters) return; if(id==0x9d75){ copy_text(w->h,filters[i].search?filters[i].search:L""); return; }
  if(id==0x9d1e){ if(!dlg_filter_edit(w->h,&filters[i])) return; }
  else { WCHAR *m=wfmt(T(0xb34),filter_name(i)); int r=MessageBoxW(w->h,m,T(0xb33),MB_YESNO|MB_ICONQUESTION); mem_free(m); if(r!=IDYES) return; for(int k=i;k<nfilters-1;k++) filters[k]=filters[k+1]; nfilters--; for(Win *q=wins;q;q=q->next) if(q->filter==i) q->filter=0; else if(q->filter>i) q->filter--; }
  filters_save(); for(Win *q=wins;q;q=q->next){ filter_make(q); lb_fill(q); win_apply(q); }
}
