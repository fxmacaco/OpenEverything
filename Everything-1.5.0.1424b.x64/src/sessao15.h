/* JSON da sessao: ordem de campos e quebras de linha observadas no original. */
static WCHAR *session_path(const WCHAR *suffix){
    return instance&&*instance?wfmt(L"%s\\Session-%s%s",data_dir,instance,suffix):wfmt(L"%s\\Session%s",data_dir,suffix);
}
static void session_changed(void); static void session_save(void); static BOOL sess_sujo;
typedef struct { WCHAR *frag; int pos,velha; } FechTab;
typedef struct { WCHAR *frag; int velha; } SessEnt; /* velha: veio do arquivo */
static SessEnt *sess_wins; static int sess_nwins;
static void sess_store_push(SessEnt **v,int *n,WCHAR *frag,const char *limkey){
    int lim=x15(limkey);
    *v=mem_realloc(*v,(*n+1)*sizeof **v);
    for(int i=*n;i>0;i--) (*v)[i]=(*v)[i-1];
    (*v)[0].frag=frag; (*v)[0].velha=0; (*n)++;
    if(lim>0) while(*n>lim){ int last=*n-1; mem_free((*v)[last].frag); (*n)=last; }
}
static WCHAR *sess_frag(WBuf *b){ const WCHAR *p=b->p; while(p&&*p&&*p!='{') p++; return wdup(p?p:L""); }
static BOOL sess_win_is_closed(HWND h){ (void)h; return FALSE; }
static void session_quote(WBuf *b,const WCHAR *s){
    wb_chr(b,'"');
    for(;s&&*s;s++){
        if(*s=='"'||*s=='\\'){wb_chr(b,'\\');wb_chr(b,*s);}
        else if(*s=='\r') wb_str(b,L"\\r");
        else if(*s=='\n') wb_str(b,L"\\n");
        else if(*s=='\t') wb_str(b,L"\\t");
        else if(*s<32) wb_fmt(b,L"\\u%04x",(unsigned)*s);
        else wb_chr(b,*s);
    }
    wb_chr(b,'"');
}
static void session_key(WBuf *b,int depth,const WCHAR *key){
    if(b->n && b->p[b->n-1]!='{') wb_chr(b,',');
    wb_str(b,L"\r\n");
    for(int i=0;i<depth;i++) wb_chr(b,'\t');
    session_quote(b,key);wb_chr(b,':');
}
static void session_tab(WBuf *b,Win *w,Aba *a,int is_closed){
    QOpt *opt=a?&a->o:&w->o;
    int filter=a?a->filter:w->filter;
    int sort=a?a->sort:w->sort;
    const WCHAR *file=a?a->fl:w->flist;
    wb_str(b,L"\r\n\t\t\t{");
    session_key(b,4,L"is_closed"); wb_fmt(b,L"%d",is_closed);
    session_key(b,4,L"search"); session_quote(b,a?a->s:w->search);
    session_key(b,4,L"match_case"); wb_fmt(b,L"%d",opt->mcase);
    session_key(b,4,L"match_path"); wb_fmt(b,L"%d",opt->mpath);
    session_key(b,4,L"match_whole_word"); wb_fmt(b,L"%d",opt->mword);
    session_key(b,4,L"match_diacritics"); wb_fmt(b,L"%d",opt->mdia);
    session_key(b,4,L"match_prefix"); wb_fmt(b,L"%d",opt->mpre);
    session_key(b,4,L"match_suffix"); wb_fmt(b,L"%d",opt->msuf);
    session_key(b,4,L"ignore_punctuation"); wb_fmt(b,L"%d",opt->npunc);
    session_key(b,4,L"ignore_whitespace"); wb_fmt(b,L"%d",opt->nspace);
    session_key(b,4,L"match_regex"); wb_fmt(b,L"%d",opt->regex);
    session_key(b,4,L"filter"); session_quote(b,(filter>0||(a?a->fz:w->fz))&&filter<nfilters?sw_fnm&&!lstrcmpiW(sw_fnm,filter_name(filter))?sw_fnm:filter_name(filter):L"");
    session_key(b,4,L"sort"); session_quote(b,sort>=0 && sort<NCOL?col_en(sort):L"");
    session_key(b,4,L"sort_ascending"); wb_fmt(b,L"%d",a?a->asc:w->asc);
    session_key(b,4,L"secondary_sort"); session_quote(b,L"");
    session_key(b,4,L"secondary_sort_ascending"); wb_fmt(b,L"%d",1);
    session_key(b,4,L"tertiary_sort"); session_quote(b,L"");
    session_key(b,4,L"tertiary_sort_ascending"); wb_fmt(b,L"%d",1);
    session_key(b,4,L"view"); wb_fmt(b,L"%d",(a?a->view:w->view)!=0);
    session_key(b,4,L"thumbnail_size"); wb_fmt(b,L"%d",iv[I_thumbnail_size]);
    session_key(b,4,L"index"); wb_fmt(b,L"%d",file&&*file);
    session_key(b,4,L"index_file_list"); session_quote(b,file);
    session_key(b,4,L"index_etp_server"); session_quote(b,L"");
    session_key(b,4,L"index_link_type"); wb_fmt(b,L"%d",1);
    session_key(b,4,L"sort_mix"); wb_fmt(b,L"%d",0);
    session_key(b,4,L"is_secondary_sort_folders_first"); wb_fmt(b,L"%d",0);
    session_key(b,4,L"omit_results"); wb_fmt(b,L"%d",w->omit_on);
    session_key(b,4,L"temp_omit_results"); wb_fmt(b,L"%d",w->temp_on);
    session_key(b,4,L"listview_item_focus"); session_quote(b,L"");
    session_key(b,4,L"listview_selection"); wb_str(b,L"[]");
    session_key(b,4,L"folders_sidebar_expanded"); wb_str(b,L"[]");
    session_key(b,4,L"folders_sidebar_item_focus"); session_quote(b,L"");
    session_key(b,4,L"folders_sidebar_selection"); wb_str(b,L"[]");
    session_key(b,4,L"folders_sidebar_subfolders"); wb_fmt(b,L"%d",x15("folders_sidebar_subfolders"));
    session_key(b,4,L"filelist_slot0"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot1"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot2"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot3"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot4"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot5"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot6"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot7"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot8"); wb_str(b,L"[]");
    session_key(b,4,L"filelist_slot9"); wb_str(b,L"[]");
    session_key(b,4,L"columns");wb_chr(b,'[');
    Win *antes=curw; cj_sel(w); int order[NCOL],n=colorder(order);
    for(int i=0;i<n;i++){
        if(i) wb_chr(b,',');
        int c=order[i];
        wb_str(b,L"{\"name\":"); session_quote(b,col_en(c));
        wb_fmt(b,L",\"width\":%d}",cols[c].wide);
    }
    cj_volta(antes); wb_str(b,L"]\r\n\t\t\t}");
}
static void session_window(WBuf *b,Win *w,int is_closed,int order){
    RECT r;GetWindowRect(w->h,&r);
    wb_str(b,L"\r\n\t{");
    session_key(b,2,L"is_closed"); wb_fmt(b,L"%d",is_closed);
    session_key(b,2,L"window_x"); wb_fmt(b,L"%d",(int)r.left);
    session_key(b,2,L"window_y"); wb_fmt(b,L"%d",(int)r.top);
    session_key(b,2,L"window_wide"); wb_fmt(b,L"%d",(int)(r.right-r.left));
    session_key(b,2,L"window_high"); wb_fmt(b,L"%d",(int)(r.bottom-r.top));
    session_key(b,2,L"maximized"); wb_fmt(b,L"%d",!!IsZoomed(w->h));
    session_key(b,2,L"ontop"); wb_fmt(b,L"%d",w->ontop);
    if(!is_closed){ session_key(b,2,L"order"); wb_fmt(b,L"%d",order); }
    session_key(b,2,L"filters_visible"); wb_fmt(b,L"%d",k15int("filters_visible"));
    session_key(b,2,L"filters_wide"); wb_fmt(b,L"%d",k15int("filters_wide"));
    session_key(b,2,L"filters_right_align"); wb_fmt(b,L"%d",k15int("filters_right_align"));
    session_key(b,2,L"left_sidebar_wide"); wb_fmt(b,L"%d",k15int("left_sidebar_wide"));
    session_key(b,2,L"right_sidebar_wide"); wb_fmt(b,L"%d",k15int("right_sidebar_wide"));
    session_key(b,2,L"folders_sidebar_visible"); wb_fmt(b,L"%d",k15int("folders_sidebar_visible"));
    session_key(b,2,L"folders_sidebar_side"); wb_fmt(b,L"%d",k15int("folders_sidebar_side"));
    session_key(b,2,L"folders_sidebar_order"); wb_fmt(b,L"%d",k15int("folders_sidebar_order"));
    session_key(b,2,L"folders_sidebar_high"); wb_fmt(b,L"%d",k15int("folders_sidebar_high"));
    session_key(b,2,L"preview_visible"); wb_fmt(b,L"%d",k15int("preview_visible"));
    session_key(b,2,L"preview_side"); wb_fmt(b,L"%d",k15int("preview_side"));
    session_key(b,2,L"preview_order"); wb_fmt(b,L"%d",k15int("preview_order"));
    session_key(b,2,L"preview_high"); wb_fmt(b,L"%d",k15int("preview_high"));
    session_key(b,2,L"filters_sidebar_visible"); wb_fmt(b,L"%d",k15int("filters_sidebar_visible"));
    session_key(b,2,L"filters_sidebar_side"); wb_fmt(b,L"%d",k15int("filters_sidebar_side"));
    session_key(b,2,L"filters_sidebar_order"); wb_fmt(b,L"%d",k15int("filters_sidebar_order"));
    session_key(b,2,L"filters_sidebar_high"); wb_fmt(b,L"%d",k15int("filters_sidebar_high"));
    session_key(b,2,L"bookmarks_sidebar_visible"); wb_fmt(b,L"%d",k15int("bookmarks_sidebar_visible"));
    session_key(b,2,L"bookmarks_sidebar_side"); wb_fmt(b,L"%d",k15int("bookmarks_sidebar_side"));
    session_key(b,2,L"bookmarks_sidebar_order"); wb_fmt(b,L"%d",k15int("bookmarks_sidebar_order"));
    session_key(b,2,L"bookmarks_sidebar_high"); wb_fmt(b,L"%d",k15int("bookmarks_sidebar_high"));
    session_key(b,2,L"bookmarks_sidebar_expanded"); wb_str(b,L"[]");
    session_key(b,2,L"findbar_highlight_all"); wb_fmt(b,L"%d",k15int("findbar_highlight_all"));
    session_key(b,2,L"menu"); wb_fmt(b,L"%d",k15int("menu"));
    session_key(b,2,L"fullscreen_menu"); wb_fmt(b,L"%d",k15int("fullscreen_menu"));
    session_key(b,2,L"theme"); wb_fmt(b,L"%d",k15int("theme"));
    session_key(b,2,L"status_bar_visible"); wb_fmt(b,L"%d",k15int("status_bar_visible"));
    session_key(b,2,L"statusbar_view_thumbnail_size"); wb_fmt(b,L"%d",k15int("statusbar_view_thumbnail_size"));
    session_key(b,2,L"zoom"); wb_fmt(b,L"%d",k15int("zoom"));
    session_key(b,2,L"invert_layout"); wb_fmt(b,L"%d",k15int("invert_layout"));
    session_key(b,2,L"tab_cursel"); wb_fmt(b,L"%d",w->ab?w->ab->cur:0);
    session_key(b,2,L"tabs");wb_str(b,L"\r\n\t\t[");
    int n=w->ab?w->ab->n:1;
    for(int i=0;i<n;i++){
        if(i) wb_chr(b,',');
        session_tab(b,w,w->ab&&i!=w->ab->cur?&w->ab->v[i]:NULL,0);
    }
    if(w->stack){ FechTab *st=(FechTab*)w->stack; for(int i=0;i<w->nstack;i++){ if(st[i].velha&&!is_closed) continue; if(n++) wb_chr(b,','); wb_str(b,L"\r\n\t\t\t"); wb_str(b,st[i].frag); } }
    wb_str(b,L"\r\n\t\t]\r\n\t}");
}
static void session_close_tab(Win *w,Aba *a,int pos){
    if(!x15("session_store")) return; WBuf b={0}; session_tab(&b,w,a,1); WCHAR *f=sess_frag(&b); wb_free(&b);
    if(!w->stack) w->stack=mem_zalloc(sizeof(FechTab));
    w->stack=mem_realloc(w->stack,(w->nstack+1)*sizeof(FechTab));
    FechTab *st=(FechTab*)w->stack;
    for(int i=w->nstack;i>0;i--) st[i]=st[i-1];
    st[0].frag=f; st[0].pos=pos; st[0].velha=0; w->nstack++;
    int lim=x15("session_store_max_tabs_undo"); if(lim>0) while(w->nstack>lim){ mem_free(st[w->nstack-1].frag); w->nstack--; }
}
static void session_close_window(Win *w){
    if(!x15("session_store")||!w->tocado) return; WBuf b={0}; session_window(&b,w,1,0); WCHAR *f=sess_frag(&b); wb_free(&b);
    sess_store_push(&sess_wins,&sess_nwins,f,"session_store_max_windows_undo");
    if(w->stack){ FechTab *st=(FechTab*)w->stack; for(int i=0;i<w->nstack;i++) mem_free(st[i].frag); mem_free(st); w->stack=0; w->nstack=0; }
}
static void session_clear_stack_of(Win *w){
    if(w->stack){ FechTab *st=(FechTab*)w->stack; for(int i=0;i<w->nstack;i++) mem_free(st[i].frag); mem_free(st); w->stack=0; w->nstack=0; }
}
int session_closed_tabs(Win *w){ return w?w->nstack:0; }
int session_closed_windows(void){ return sess_nwins; }
static void session_save(void){
    if(!sess_sujo||!x15("session_store")) return;
    WBuf b={0};wb_chr(&b,'[');int order=0,wrote=0;
    for(int i=0;i<sess_nwins;i++){ if(wrote++) wb_chr(&b,','); wb_str(&b,L"\r\n\t"); wb_str(&b,sess_wins[i].frag); }
    int nw=0; for(Win *g=wins;g;g=g->next) nw++;
    for(int q=nw-1;q>=0;q--){ Win *g=wins; for(int e=0;e<q;e++) g=g->next; if(!IsWindowVisible(g->h)) continue; if(wrote++) wb_chr(&b,','); session_window(&b,g,0,order++); }
    if(!wrote){ wb_free(&b); return; }
    wb_str(&b,L"\r\n]\r\n");
    WCHAR *file=session_path(L".json"),*tmp=session_path(L".json.tmp"),*bak=session_path(L".backup.json"); (void)bak;
    dir_of_file(file); WCHAR *old=file_read_text_utf8(file); DWORD fa=GetFileAttributesW(file);
    if(!(fa!=INVALID_FILE_ATTRIBUTES&&fa&FILE_ATTRIBUTE_READONLY)&&(!old||lstrcmpW(old,b.p)) && file_write_utf8(tmp,b.p,b.n,FALSE)){
        MoveFileExW(tmp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
    mem_free(old);mem_free(file);mem_free(tmp);mem_free(bak);wb_free(&b);
}
/* Leitor tolerante do original (FUN_14019e6c0 / FUN_14019e740): aceita chave sem aspas, ':' ou '=', separador ',' ou ';' e item solto, que vai para o campo padrao. */
typedef struct { const WCHAR *p; BOOL arr; } SJ;
typedef struct { int n; const WCHAR *ini,*fim; struct { WCHAR *k,*v; } f[64]; } SObj;
static const WCHAR *sj_sp(const WCHAR *p){ while(*p==' '||(*p>=9&&*p<=13)) p++; return p; }
static void sj_ini(SJ *j,const WCHAR *t){ t=sj_sp(t); if((j->arr=*t=='[')) t++; j->p=t; }
static void so_livre(SObj *o){ for(int i=0;i<o->n;i++){ mem_free(o->f[i].k); mem_free(o->f[i].v); } o->n=0; }
static void so_poe(SObj *o,WCHAR *k,WCHAR *v){ for(int i=0;i<o->n;i++) if(!lstrcmpiW(o->f[i].k,k)){ mem_free(o->f[i].v); mem_free(k); o->f[i].v=v; return; } if(o->n>=64){ mem_free(k); mem_free(v); return; } o->f[o->n].k=k; o->f[o->n++].v=v; }
static const WCHAR *so_txt(SObj *o,const WCHAR *k){ for(int i=0;i<o->n;i++) if(!lstrcmpiW(o->f[i].k,k)) return *o->f[i].v?o->f[i].v:0; return 0; }
static int so_int(SObj *o,const WCHAR *k,int d){ const WCHAR *v=so_txt(o,k); if(!v) return d; if((v[0]|32)=='t'&&(v[1]|32)=='r'&&(v[2]|32)=='u'&&(v[3]|32)=='e') return 1; { BOOL neg=*v==45; int r=0; if(neg||*v==43) v++; while(*v>=48&&*v<=57) r=r*10+*v++-48; return neg?-r:r; } }
static const WCHAR *sj_esc(const WCHAR *p,WBuf *b){ /* p aponta para depois da barra */
    if(!*p) return p;
    if(*p=='u'){ int v=0,i=1; for(;i<5;i++){ int c=p[i],h=c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1; if(h<0) break; v=v*16+h; } if(i==5){ if(b&&v) wb_chr(b,(WCHAR)v); return p+5; } }
    WCHAR c=*p=='n'?'\n':*p=='r'?'\r':*p=='t'?'\t':*p=='b'?8:*p=='f'?12:*p; if(b) wb_chr(b,c); return p+1;
}
static BOOL sj_prox(SJ *j,SObj *o,const WCHAR *padrao){
    const WCHAR *p=sj_sp(j->p); o->n=0; if(!*p||(j->arr&&*p==']')) return FALSE; o->ini=p;
    if(*p=='{'){
        p++;
        while(*p){
            p=sj_sp(p); if(*p=='}'){ p++; break; } if(!*p) break;
            const WCHAR *k=p,*e; if(*p=='"'){ k=++p; while(*p&&*p!='"') p++; e=p; if(*p) p++; } else { while(*p&&*p!=':'&&*p!='=') p++; e=p; }
            WCHAR *nome=wndup(k,(int)(e-k)); p=sj_sp(p); if(*p==':'||*p=='=') p++; p=sj_sp(p); WBuf b={0};
            if(*p=='['){ const WCHAR *a=p; int nv=1; BOOL asp=FALSE; p++; while(*p){ if(asp&&*p=='\\'){ p=sj_esc(p+1,0); continue; } if(*p=='"') asp=!asp; else if(!asp){ if(*p=='[') nv++; if(*p==']'&&!--nv){ p++; break; } } p++; } for(;a<p;a++) wb_chr(&b,*a); }
            else { BOOL asp=FALSE; while(*p){ if(asp&&*p=='\\'){ p=sj_esc(p+1,&b); continue; } if(*p=='"'){ asp=!asp; p++; continue; } if(!asp){ if(*p==' '||(*p>=9&&*p<=11)||*p==13){ p++; continue; } if(*p==';'||*p==','||*p=='}'||*p==']') break; } wb_chr(&b,*p++); } }
            so_poe(o,nome,b.p?b.p:wdup(L"")); if(*p==';'||*p==',') p++; else if(*p==']') p++;
        }
        o->fim=p; if(*p==';'||*p==',') p++;
    } else {
        WBuf b={0}; BOOL asp=FALSE;
        while(*p){ if(asp&&*p=='\\'){ p=sj_esc(p+1,&b); continue; } if(*p=='"'){ asp=!asp; p++; continue; } if(!asp&&(*p==';'||*p==','||(j->arr&&*p==']'))) break; wb_chr(&b,*p++); }
        o->fim=p; if(*p==';'||*p==',') p++; so_poe(o,wdup(padrao),b.p?b.p:wdup(L""));
    }
    j->p=p; return TRUE;
}
static void win_list(Win *w,const WCHAR *fl);
static void win_list_force(Win *w,const WCHAR *fl){ if(w->fdb){ db_clear(w->fdb); mem_free(w->fdb); w->fdb=0; } mem_free(w->flist); w->flist=0; win_list(w,fl); }
static BOOL sess_restaurada;
static void cols_make(Win *w);
static void sess_colunas(Win *w,int *c,int *l,int n){ Win *p=curw; cj_sel(w); for(int i=0;i<NCOL;i++) cols[i].vis=0; for(int i=0;i<n;i++){ cols[c[i]].vis=1; cols[c[i]].pos=i; cols[c[i]].wide=l[i]; } cols_make(w); cj_volta(p); }
/* pos: -2 = aproveita a aba atual; -1 = depois da atual ou no fim; >=0 = posicao guardada. */
static void session_load_tab(Win *w,SObj *t,int pos){
    const WCHAR *s=so_txt(t,L"search"),*fl=so_txt(t,L"index_file_list"),*x;
    ab_get(w); if(pos!=-2) ab_new(w,pos,-1,L"");
    if(fl) win_list_force(w,fl);
    if((x=so_txt(t,L"filter"))) for(int i=0;i<nfilters;i++) if(!lstrcmpiW(x,filter_name(i))){ w->filter=i; w->fz=!i; }
    if((x=so_txt(t,L"sort"))){ int sc=sortid(x); if(sc>=0) w->sort=sc; }
    w->asc=so_int(t,L"sort_ascending",w->asc);
#define SO_OPT(key,member) w->o.member=so_int(t,L##key,w->o.member)
    SO_OPT("match_case",mcase);SO_OPT("match_whole_word",mword);SO_OPT("match_path",mpath);
    SO_OPT("match_regex",regex);SO_OPT("ignore_whitespace",nspace);SO_OPT("ignore_punctuation",npunc);
    SO_OPT("match_prefix",mpre);SO_OPT("match_suffix",msuf);SO_OPT("match_diacritics",mdia);
#undef SO_OPT
    if(so_txt(t,L"view")){ int vs=so_int(t,L"thumbnail_size",128); setview(w,so_int(t,L"view",0)?(vs>=256?3:vs>=128?2:1):0); }
    if((x=so_txt(t,L"columns"))&&*x=='['){ SJ j; SObj c; int cs[NCOL],cw[NCOL],n=0; sj_ini(&j,x); while(sj_prox(&j,&c,L"name")){ const WCHAR *nm=so_txt(&c,L"name"); if(nm&&n<NCOL) for(int i=0;i<NCOL;i++) if(!lstrcmpiW(col_en(i),nm)){ cs[n]=i; cw[n++]=so_int(&c,L"width",cols[i].wide); break; } so_livre(&c); } if(n) sess_colunas(w,cs,cw,n); }
    w->nohist++; win_set_search(w,s?s:L""); w->nohist--; win_apply(w); w->tocado=1;
}
static void session_pilha_fim(Win *w,WCHAR *frag){ w->stack=mem_realloc(w->stack,(w->nstack+1)*sizeof(FechTab)); FechTab *st=(FechTab*)w->stack; st[w->nstack].frag=frag; st[w->nstack].velha=1; st[w->nstack++].pos=-1; }
/* Carrega as abas de um objeto de janela; novo = janela recem-criada ou intocada, cuja aba e' aproveitada. */
static void session_load_window(Win *q,SObj *o,BOOL novo){
    if(so_txt(o,L"window_x")&&so_txt(o,L"window_y")&&so_txt(o,L"window_wide")&&so_txt(o,L"window_high")) SetWindowPos(q->h,0,so_int(o,L"window_x",0),so_int(o,L"window_y",0),so_int(o,L"window_wide",0),so_int(o,L"window_high",0),SWP_NOZORDER|SWP_NOACTIVATE);
    if(so_int(o,L"maximized",0)) ShowWindow(q->h,SW_SHOWMAXIMIZED); else if(!IsWindowVisible(q->h)) ShowWindow(q->h,SW_SHOW);
    const WCHAR *tb=so_txt(o,L"tabs"); if(tb){ SJ j; SObj t; sj_ini(&j,tb); while(sj_prox(&j,&t,L"search")){ if(so_int(&t,L"is_closed",0)) session_pilha_fim(q,wndup(t.ini,(int)(t.fim-t.ini))); else { session_load_tab(q,&t,novo?-2:abn(q)); novo=FALSE; } so_livre(&t); } }
    if(so_txt(o,L"tab_cursel")) ab_go(q,so_int(o,L"tab_cursel",0)); q->tocado=1;
}
BOOL session_restore_closed_window(Win *w,int i);
BOOL session_restore_from(Win *owner,const WCHAR *path){
    WCHAR *text=file_read_text_utf8(path); if(!text) return FALSE;
    struct { Win *w; int o; } v[64]; int nv=0,n=0; BOOL algo=FALSE; Win *alvo=owner?owner:wins; SJ j; SObj o; session_loading++;
    sj_ini(&j,text); while(sj_prox(&j,&o,L"tabs")){ algo=TRUE;
        if(so_int(&o,L"is_closed",0)){ sess_wins=mem_realloc(sess_wins,(sess_nwins+1)*sizeof *sess_wins); sess_wins[sess_nwins].velha=1; sess_wins[sess_nwins++].frag=wndup(o.ini,(int)(o.fim-o.ini)); }
        else { BOOL nova=!alvo; Win *q=alvo?alvo:win_new(L"",NULL); alvo=0; if(q){ session_load_window(q,&o,nova||!sess_sujo); n++; if(nova&&nv<64){ v[nv].w=q; v[nv++].o=so_int(&o,L"order",0); } } }
        so_livre(&o); }
    mem_free(text); session_loading--;
    for(int a=1;a<nv;a++) for(int b=a;b>0&&v[b].o<v[b-1].o;b--){ Win *x=v[b].w; int y=v[b].o; v[b]=v[b-1]; v[b-1].w=x; v[b-1].o=y; }
    for(int a=0;a<nv;a++) SetWindowPos(v[a].w->h,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
    if(!n&&algo&&owner&&sess_nwins&&x15("session_store_restore_last_closed_window")) session_restore_closed_window(owner,0);
    return TRUE;
}
BOOL session_restore_file(Win *owner,const WCHAR *path){ return session_restore_from(owner,path); }
/* FUN_1402411a0: Session.backup.json, ou o proprio Session.json quando ele e' so de leitura (nesse caso tambem nao e' regravado). */
static WCHAR *session_fonte(void){ WCHAR *f=session_path(L".json"); DWORD a=GetFileAttributesW(f); if(a!=INVALID_FILE_ATTRIBUTES&&a&FILE_ATTRIBUTE_READONLY) return f; mem_free(f); return session_path(L".backup.json"); }
BOOL session_can_restore(void){ if(sess_restaurada||!x15("session_store")) return FALSE; WCHAR *f=session_fonte(); BOOL r=GetFileAttributesW(f)!=INVALID_FILE_ATTRIBUTES; mem_free(f); return r; }
BOOL session_restore_cmd(Win *w){
    if(sess_restaurada||!x15("session_store")) return FALSE;
    WCHAR *f=session_fonte(); BOOL ok=session_restore_from(w,f); mem_free(f); if(ok) sess_restaurada=sess_sujo=TRUE; return ok;
}
void session_rotate_backup(void){
    WCHAR *file=session_path(L".json"),*bak=session_path(L".backup.json");
    if(GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES) MoveFileExW(file,bak,MOVEFILE_REPLACE_EXISTING);
    mem_free(file); mem_free(bak);
}
void session_startup(Win *w){ if(!w) return; if(x15("session_store_restore_on_first_new_window")) session_restore_cmd(w); }
BOOL session_restore_closed_window(Win *w,int i){
    if(i<0||i>=sess_nwins) return FALSE;
    WCHAR *frag=sess_wins[i].frag; int velha=sess_wins[i].velha; for(int k=i;k<sess_nwins-1;k++) sess_wins[k]=sess_wins[k+1]; sess_nwins--;
    Win *q=win_new(L"",NULL); if(!q){ mem_free(frag); return FALSE; }
    SJ j; SObj o; session_loading++; sj_ini(&j,frag); if(sj_prox(&j,&o,L"tabs")){ session_load_window(q,&o,TRUE); so_livre(&o); } session_loading--; mem_free(frag); if(!velha) for(int k=0;k<q->nstack;k++) ((FechTab*)q->stack)[k].velha=0; if(!q->nback) snap(q); session_changed();
    if(w&&!w->tocado&&w!=q) SendMessageW(w->h,WM_CLOSE,0,0);
    return TRUE;
}
BOOL session_restore_closed_tab(Win *w,int i){
    if(!w||i<0||i>=w->nstack) return FALSE;
    FechTab *st=(FechTab*)w->stack; WCHAR *frag=st[i].frag; int pos=st[i].pos; for(int k=i;k<w->nstack-1;k++) st[k]=st[k+1]; w->nstack--;
    SJ j; SObj t; session_loading++; sj_ini(&j,frag); if(sj_prox(&j,&t,L"search")){ session_load_tab(w,&t,pos<0?-1:pos<abn(w)?pos:abn(w)); so_livre(&t); while(w->nback){ --w->nback; mem_free(w->back[w->nback].s); mem_free(w->back[w->nback].pa); } w->iback=-1; snap(w); } session_loading--; mem_free(frag); session_changed(); return TRUE;
}
void session_reopen_all_tabs(Win *w){ while(w&&w->nstack) session_restore_closed_tab(w,0); }
void session_reopen_all_windows(Win *w){ BOOL f=w&&!w->tocado&&sess_nwins; while(sess_nwins) session_restore_closed_window(0,0); if(f) SendMessageW(w->h,WM_CLOSE,0,0); }
/* FUN_1402454b0: titulo da primeira aba e quantas outras a janela tinha */
static WCHAR *session_1a_aba(const WCHAR *tb){ WCHAR *r=0; int n=0; SJ j; SObj t; sj_ini(&j,tb); while(sj_prox(&j,&t,L"search")){ if(!so_int(&t,L"is_closed",0)&&!n++){ const WCHAR *s=so_txt(&t,L"search"); r=wdup(s?s:L""); } so_livre(&t); }
    if(!r) return wdup(L""); if(n<2) return r; WBuf b={0}; const WCHAR *f=Traw(n==2?3684:3685); if(!*r){ mem_free(r); r=wdup(Traw(2568)); } while(*f){ if(!wncmpi_ascii(f,L"{{TITLE}}",9)){ wb_str(&b,r); f+=9; } else if(!wncmpi_ascii(f,L"{{NUMBER}}",10)){ wb_fmt(&b,L"%d",n-1); f+=10; } else wb_chr(&b,*f++); } mem_free(r); return b.p; }
static WCHAR *session_1a_aba_f(const WCHAR *f){ WCHAR *r=0; SJ j; SObj t; sj_ini(&j,f); if(sj_prox(&j,&t,L"search")){ const WCHAR *s=so_txt(&t,L"search"); r=wdup(s?s:L""); so_livre(&t); } return r?r:wdup(L""); }
WCHAR *session_tab_label(Win *w,int i){ if(!w||i<0||i>=w->nstack) return wdup(L""); return session_1a_aba_f(((FechTab*)w->stack)[i].frag); }
WCHAR *session_win_label(int i){ WCHAR *r=0; if(i<0||i>=sess_nwins) return wdup(L""); SJ j; SObj o; sj_ini(&j,sess_wins[i].frag); if(sj_prox(&j,&o,L"tabs")){ const WCHAR *tb=so_txt(&o,L"tabs"); if(tb) r=session_1a_aba(tb); so_livre(&o); } return r?r:wdup(L""); }
static BOOL sess_timer_on;
static void CALLBACK session_timer(HWND h,UINT msg,UINT_PTR id,DWORD tick){ (void)msg;(void)tick; KillTimer(h,id); if(sess_timer_on){ sess_timer_on=FALSE; session_save(); } }
/* FUN_1402468c0: chamada a cada pesquisa; grava na hora e de novo quando o prazo acaba. */
static void session_changed(void){
    if(session_loading||!sess_sujo||sess_timer_on||!appwnd||!x15("session_store")) return;
    int d=x15("session_store_save_delay"); sess_timer_on=TRUE; SetTimer(appwnd,0x5e55,d>0?d:1,session_timer); session_save();
}
/* FUN_14030a610: a pesquisa mudou por acao do usuario. */
static void session_touch(Win *w){ if(session_loading) return; sess_sujo=TRUE; w->tocado=1; session_changed(); }
