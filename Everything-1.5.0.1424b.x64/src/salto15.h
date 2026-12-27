/* 1.5: letras digitadas na lista. "Jump to" (FUN_1402ba650) procura pelo comeco do nome; "Quick find" (FUN_14028fd40, modo 2)
   abre a barra de busca vazia sem tirar o foco da lista e a fecha sozinha */
static int saltando; static void rapida_tempo(Win *w);
static BOOL jig(const WCHAR *a,const WCHAR *b,int n){ for(int i=0;i<n;i++) if(fold_all[(u16)a[i]]!=fold_all[(u16)b[i]]) return FALSE; return TRUE; }
static void salto_fim(Win *w){ if(!w->jt) return; mem_free(w->jt); w->jt=0; w->jn=0; KillTimer(w->list,0); win_status(w); }
static void rapida(Win *w){
  Pn *p=pn(w); saltando++; if(p->fb&&!p->fq) find_show(w,FALSE); if(!p->fb){ mem_free(p->ft); p->ft=0; find_show(w,TRUE); } else SetWindowTextW(p->fed,L""); p->fq=1; p->fst=focused(w);
  SendMessageW(p->fed,EM_SETCUEBANNER,FALSE,(LPARAM)Traw(2887)); SetFocus(w->list); saltando--; rapida_tempo(w); }
static void rapida_tempo(Win *w){ Pn *p=w->pn; if(!p||!p->fb) return; KillTimer(p->fb,2); int t=x15("quick_find_hide_delay"); if(p->fq&&t) SetTimer(p->fb,2,t,0); }
/* o usuario mudou de item, ou a pesquisa mudou: os dois modos terminam */
static void salto_para(Win *w){ if(saltando) return; salto_fim(w); if(w->pn&&w->pn->fb&&w->pn->fq) find_show(w,FALSE); }
static BOOL salto_cancela(Win *w){ if(w->jt){ salto_fim(w); return TRUE; } if(w->pn&&w->pn->fb&&w->pn->fq){ find_show(w,FALSE); return TRUE; } return FALSE; }
static void salto_vai(Win *w,int i){ saltando++; anda(w,i,TRUE,TRUE,TRUE,FALSE); saltando--; }
static BOOL salto_letra(Win *w,WCHAR c,LPARAM b){
  Pn *p=w->pn; if(p&&p->fb&&p->fq){ saltando++; SendMessageW(p->fed,WM_CHAR,c,b); saltando--; return TRUE; }
  if(c==13||c==27||(c<32&&c!=8)||(c==32&&!w->jt)) return FALSE;
  if(c==8||c==0x7f){ if(!w->jt){ if(c==8&&!(b&0x40000000)){ SetFocus(w->edit); return TRUE; } return FALSE; } if(w->jn) w->jt[--w->jn]=0; if(!w->jn){ salto_fim(w); return TRUE; } }
  else {
    if((c=='\\'||c=='/')&&!w->jn){ int k=x15(c=='/'?"jump_to_forward_slash_action":"jump_to_backslash_action"); if(!k){ int f=focused(w),q=-1; BOOL pasta=!(f>=0&&f<w->r.n&&w->r.v[f]->folder); for(int i=0;i<w->r.n&&q<0;i++) if(!w->r.v[i]->folder==!pasta) q=i; if(q<0) MessageBeep(0); else salto_vai(w,q); return TRUE; } if(k==1){ rapida(w); return TRUE; } if(k==3) return TRUE; }
    if(x15("search_for_text_when_you_start_typing")){ rapida(w); saltando++; SendMessageW(w->pn->fed,WM_CHAR,c,b); saltando--; return TRUE; }
    int f=focused(w); if(!w->jt){ w->jt=mem_zalloc(2); w->jn=0; w->jb=0; w->ja=f+1; }
    if(!x15("jump_to_allow_same_first_char")){ if(!w->jn) w->jr=1; else if(w->jr){ if(w->jt[0]==c) w->ja=f+1; else w->jr=0; } }
    w->jt=mem_realloc(w->jt,(w->jn+2)*2); w->jt[w->jn++]=c; w->jt[w->jn]=0; }
  int n=w->jr?1:w->jn,q=-1; for(int k=0;k<w->r.n&&q<0;k++){ int i=(w->ja+k)%w->r.n; Item *x=w->r.v[i]; if(x->len>=n&&jig(x->name,w->jt,n)) q=i; }
  if(q<0){ if(!w->jb){ MessageBeep(0); w->jb=1; } } else { w->jb=0; salto_vai(w,q); }
  SetTimer(w->list,0,x15("jump_to_timeout"),0); win_status(w); return TRUE; }
static void saltando_(int d){ saltando+=d; }
