/* Formatos $nome: / $x?{...} da 1.5 (FUN_14023d270 + FUN_140228c20). */
static int fmt_tabn(Win *w){ return abn(w); }
static int fmt_tabcur(Win *w){ return w&&w->ab?*(int*)((char*)w->ab+sizeof(HWND)+sizeof(void*)+sizeof(void*)+sizeof(int)):0; }
extern int idx_mode;
static int fmt_fold(int c){ return c>='A'&&c<='Z'?c+32:c; }
static const WCHAR *fmt_match(const WCHAR *p,const WCHAR *pat){
    const WCHAR *s=p;
    while(*pat){
        if(*s=='-'||*s=='_'||*s=='.'){ s++; continue; }
        if(fmt_fold(*s)!=fmt_fold(*pat)) return 0;
        s++; pat++;
    }
    return s;
}
static void fmt_num(WBuf *b,long long v){
    char tmp[32]; int n=0; unsigned long long u;
    if(v<0){ wb_chr(b,'-'); u=(unsigned long long)(-(v+1))+1; } else u=(unsigned long long)v;
    if(!u) tmp[n++]='0'; else { char rev[32]; int m=0; while(u){ rev[m++]='0'+(int)(u%10); u/=10; } while(m) tmp[n++]=rev[--m]; }
    tmp[n]=0; for(int i=0;i<n;i++) wb_chr(b,(WCHAR)tmp[i]);
}
static void fmt_unum(WBuf *b,unsigned long long v){
    char tmp[32]; int n=0;
    if(!v) tmp[n++]='0'; else { char rev[32]; int m=0; while(v){ rev[m++]='0'+(int)(v%10); v/=10; } while(m) tmp[n++]=rev[--m]; }
    tmp[n]=0; for(int i=0;i<n;i++) wb_chr(b,(WCHAR)tmp[i]);
}
static int fmt_is_sel_title(Win *w){ (void)w; return 0; }
static void fmt_colval(Win *w,Item *i,int c,WBuf *b){
    if(c==S_NAME){ wb_add(b,i->name,i->len); return; }
    if(c==S_PATH){ item_path(i,b); return; }
    if(c==S_SIZE){ if(!i->folder||i->hs) fmt_size(i->size,0,b); return; }
    item_col(i,c,b);
}
static void fmt_sums(Win *w,u64 *ts0,u64 *ts1){ u64 a=0,b=0; for(int i=0;i<w->r.n;i++) if(!w->r.v[i]->folder){ a+=w->r.v[i]->size; b+=w->r.v[i]->len; } *ts0=a; *ts1=b; }
static int fmt_expand(WBuf *out,const WCHAR *f,const WCHAR *end,Win *w,Item *item,int mode){
    const WCHAR *p=f;
    int used_input=0;
    while(p<end&&*p){
        if(*p!='$'&&*p!='#'){ wb_chr(out,*p++); continue; }
        WCHAR sig=*p;
        if(mode==0||(mode==1&&p+2<end&&p[2]=='?'&&p[3]=='{')){
            if(p+1<end&&p[1]==sig){ wb_chr(out,sig); p+=2; used_input=1; continue; }
            /* titulo legado/ab* (FUN_14035e3b0 fallback): so os longos
               search:/version:/instance:/filelistfilename:/filter:/directory:
               expandem; senao $x de 1 char com $s=search,$t=titulo,$i=instancia,
               $f=fullpath,$d/$a/$l(itens da aba nao atual ficam vazios aqui). */
            static const struct { const WCHAR *n; int id; } LG[]={
                {L"search:",1},{L"version:",2},{L"instance:",3},{L"filelistfilename:",4},{L"filter:",5},{L"currentfilter:",5},{L"directory:",6},
                {L"isfolder:",7},{L"resultcount:",8},{L"selectioncount:",9},
            };
            int lg=0; const WCHAR *ladv=0;
            /* $x?{...}: o condicional de 1 char nao pode ser roubado pelos longos */
            if(!(p+2<end&&p[2]=='?'&&p[3]=='{')) for(unsigned k=0;k<sizeof LG/sizeof LG[0];k++){ const WCHAR *e=fmt_match(p+1,LG[k].n); if(e&&e<=end){ lg=LG[k].id; ladv=e; break; } }
            if(lg){
                if(lg==1) wb_str(out,w?w->search:L"");
                else if(lg==2) wb_str(out,L"1.5.0.1424b (x64)");
                else if(lg==3) wb_str(out,instance?instance:L"");
                else if(lg==4){ if(w&&w->flist) wb_str(out,w->flist); }
                else if(lg==5){ if(w&&w->filter>0&&w->filter<nfilters) wb_str(out,filter_name(w->filter)); }
                else if(lg==8){ fmt_unum(out,(unsigned long long)(w?w->r.n:0)); }
                else if(lg==9){ fmt_unum(out,(unsigned long long)(w?selcount(w):0)); }
                /* 6 directory, 7 isfolder: vazio sem item */
                p=ladv; used_input=1; continue;
            }
            if(p+1>=end||!p[1]){ wb_chr(out,*p++); continue; }
            const WCHAR *v=p[1]=='s'?(w?w->search:L""):p[1]=='t'?T(0):p[1]=='i'?(instance?instance:L""):L"";
            if(!w&&p[1]=='s') v=L"";
            if(p+2<end&&p[2]=='?'&&p+3<end&&p[3]=='{'){
                const WCHAR *q=p+4; int d=1;
                while(q<end&&*q&&d){ if(*q=='{') d++; else if(*q=='}') d--; if(d) q++; }
                const WCHAR *close=q;
                if(*v) fmt_expand(out,p+4,close,w,item,mode);
                p=(q<end&&*q=='}')?q+1:q;
            } else {
                wb_str(out,v); p+=2;
            }
            used_input=1; continue;
        }
        if(p+1<end&&p[1]==sig){ wb_chr(out,sig); p+=2; used_input=1; continue; }
        /* status/dialogos: $nome: e $letra */
        const WCHAR *s=p+1;
        /* nome longo: tenta $nome: */
        static const struct { const WCHAR *n; int id; } LN[]={
            {L"search:",1},{L"resultcount:",2},{L"selectioncount:",3},{L"selectedcount:",3},
            {L"folderresultcount:",4},{L"fileresultcount:",5},{L"folderselectioncount:",6},{L"fileselectioncount:",7},
            {L"totalresultsize:",8},{L"totalsize:",9},{L"totalselectionsize:",10},{L"totalfileselectionsize:",11},
            {L"totalresultlength:",12},{L"totalselectionlength:",13},{L"searchlength:",14},{L"searchcaretposition:",15},
            {L"version:",16},{L"instance:",17},{L"filelistfilename:",18},{L"filter:",19},{L"currentfilter:",19},
            {L"directory:",20},{L"view:",21},{L"thumbnailsize:",22},{L"tabcount:",23},{L"tabcursel:",24},
            {L"sort:",25},{L"sortascending:",26},{L"dupe:",27},{L"dupecommand:",28},
            {L"matchcase:",29},{L"matchwholewords:",29},{L"matchpath:",30},{L"matchdiacritics:",31},
            {L"matchprefix:",32},{L"matchsuffix:",33},{L"ignorepunctuation:",34},{L"ignorewhitespace:",35},
            {L"matchregex:",36},{L"isomit:",37},{L"istempomit:",38},{L"omitresults",39},{L"tempomitresults",40},
            {L"querytype",41},{L"sortmix",42},{L"sortmatchcase",43},{L"foldersidebarsubfolders",44},
            {L"ispaused:",45},{L"isstopped:",46},{L"isadmin:",47},{L"isreadonly:",48},{L"issafemode:",49},
            {L"isdupe:",50},{L"isunique:",51},{L"isdistinct:",52},{L"isnotdistinct:",53},
            {L"hwnd:",54},{L"exepath:",55},{L"exepathname:",56},{L"exefilename:",56},
            {L"windowx:",57},{L"windowy:",58},{L"windowwide:",59},{L"windowhigh:",60},
            {L"clientwide:",61},{L"clienthigh:",62},
            {L"focusindex:",63},{L"resultlistfocusindex:",63},
            {L"isfullscreen:",64},{L"ismaximized:",65},{L"isminimized:",66},{L"isontop:",67},
            {L"isfolderssidebar:",68},{L"isbookmarkssidebar:",69},{L"isfilterssidebar:",70},{L"ispreview:",71},
            {L"isfilterbar:",72},{L"ismenu:",73},{L"isstatusbar:",74},
            {L"selected:",75},{L"selection:",75},{L"resultlistselection:",75},{L"resultlistfocus:",76},
            {L"foldersidebarselection:",77},{L"foldersidebarselected:",77},{L"foldersidebarfocus:",78},{L"isfolder:",79},
        };
        int matched=0; const WCHAR *adv=0; int id=0;
        for(unsigned k=0;k<sizeof LN/sizeof LN[0];k++){
            const WCHAR *e=fmt_match(s,LN[k].n);
            if(e&&e<=end){ matched=1; adv=e; id=LN[k].id; break; }
        }
        u64 tfile=0,tlen=0;
        if(matched&&id>=8&&id<=13) fmt_sums(w,&tfile,&tlen);
        if(matched){
            used_input=1;
            if(id==79){ /* $isfolder: no item */
                if(item) fmt_num(out,item->folder?1:0);
            } else if(id==1){ wb_str(out,w?w->search:L""); }
            else if(id==2){ fmt_unum(out,(unsigned long long)w->r.n); }
            else if(id==3){ fmt_unum(out,(unsigned long long)selcount(w)); }
            else if(id==4||id==5){ int fc=0; for(int i=0;i<w->r.n;i++) if(w->r.v[i]->folder==(id==4)) fc++; fmt_unum(out,(unsigned long long)fc); }
            else if(id==6||id==7){ int fc=0; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;) if(w->r.v[i]->folder==(id==6)) fc++; fmt_unum(out,(unsigned long long)fc); }
            else if(id==8){ fmt_unum(out,tfile); }
            else if(id==9){ fmt_unum(out,w->r.total); }
            else if(id==10||id==11){ /* soma selecao de arquivos (tamanho); vazio sem selecao medido; sel2 medido: 2=2,3=3 */ int sc=selcount(w); if(sc){ u64 t=0; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;) if(!w->r.v[i]->folder) t+=w->r.v[i]->size; fmt_unum(out,t); } }
            else if(id==12||id==13){ /* vazio medido sem selecao; com selecao nao medido: soma len */ int sc=selcount(w); if(sc){ u64 t=0; for(int i=-1;(i=nextsel(w,i))>=0&&i<w->r.n;) if(!w->r.v[i]->folder) t+=w->r.v[i]->len; fmt_unum(out,t); } }
            else if(id==14){ fmt_unum(out,(unsigned long long)(w?w->search?wlen(w->search):0:0)); }
            else if(id==15){ DWORD a=0,b=0; if(w&&w->edit) SendMessageW(w->edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b); fmt_unum(out,(unsigned long long)a); }
            else if(id==16){ wb_str(out,L"1.5.0.1424b (x64)"); }
            else if(id==17){ wb_str(out,instance?instance:L""); }
            else if(id==18){ if(w&&w->flist) wb_str(out,w->flist); }
            else if(id==19){ if(w&&w->filter>0&&w->filter<nfilters) wb_str(out,filter_name(w->filter)); }
            else if(id==20){ /* directory: vazio medido */ }
            else if(id==21){ fmt_num(out,w?w->view:0); }
            else if(id==22){ fmt_num(out,(w&&w->tv)?w->bz:iv[I_thumbnail_size]); }
            else if(id==23){ int tn=fmt_tabn(w); fmt_unum(out,(unsigned long long)(tn>0?tn:1)); }
            else if(id==24){ fmt_unum(out,(unsigned long long)fmt_tabcur(w)); }
            else if(id==25){ wb_str(out,w?col_en(w->sort):L""); }
            else if(id==26){ fmt_num(out,w&&w->asc?1:0); }
            else if(id==27){ /* dupe: vazio sem dupecommand */ }
            else if(id==28){ fmt_num(out,0); }
            else if(id>=29&&id<=36){
                int v=id==29?w->o.mcase:id==30?w->o.mpath:id==31?w->o.mdia:id==32?w->o.mpre:id==33?w->o.msuf:id==34?w->o.npunc:id==35?w->o.nspace:w->o.regex;
                fmt_num(out,v?1:0);
            }
            else if(id==37){ fmt_num(out,w&&w->omit_on?1:0); }
            else if(id==38){ fmt_num(out,w&&w->temp_on?1:0); }
            else if(id==39){ fmt_num(out,w&&w->omit_on?1:0); }
            else if(id==40){ fmt_num(out,w&&w->temp_on?1:0); }
            else if(id==41){ fmt_num(out,w&&w->net?3:w&&w->flist?2:1); }
            else if(id==42){ fmt_num(out,db_mix==1); }
            else if(id==43){ fmt_num(out,0); }
            else if(id==44){ /* literal medido: nao expande */ wb_chr(out,sig); wb_str(out,s); if(adv&&adv<end&&*adv){} p=adv?adv:p+1; continue; }
            else if(id==45){ fmt_num(out,idx_mode==1?1:0); }
            else if(id==46){ fmt_num(out,idx_mode==2?1:0); }
            else if(id==47){ fmt_num(out,is_admin()?1:0); }
            else if(id==48){ fmt_num(out,0); }
            else if(id==49){ fmt_num(out,0); }
            else if(id==50||id==51||id==52||id==53){ fmt_num(out,0); }
            else if(id==54){ fmt_unum(out,(unsigned long long)(uintptr_t)(w?w->h:0)); }
            else if(id==55){ WCHAR exe[MAX_PATH]; if(GetModuleFileNameW(0,exe,MAX_PATH)){ int k=0; for(;exe[k];k++) if(exe[k]=='\\'){} int slash=-1; for(int j=0;exe[j];j++) if(exe[j]=='\\') slash=j; if(slash>=0) wb_add(out,exe,slash); } }
            else if(id==56){ WCHAR exe[MAX_PATH]; if(GetModuleFileNameW(0,exe,MAX_PATH)) wb_str(out,exe); }
            else if(id>=57&&id<=62){
                RECT r; GetWindowRect(w->h,&r); RECT cr; GetClientRect(w->h,&cr);
                int v=id==57?r.left:id==58?r.top:id==59?r.right-r.left:id==60?r.bottom-r.top:id==61?cr.right-cr.left:cr.bottom-cr.top;
                fmt_num(out,v);
            }
            else if(id==63){ int fi=w?focused(w):-1; if(fi<0) wb_str(out,L"-1"); else fmt_num(out,fi); }
            else if(id==64){ fmt_num(out,w&&w->full?1:0); }
            else if(id==65){ fmt_num(out,w&&IsZoomed(w->h)?1:0); }
            else if(id==66){ fmt_num(out,w&&IsIconic(w->h)?1:0); }
            else if(id==67){ fmt_num(out,w?w->ontop:0); }
            else if(id==68||id==69||id==70||id==71||id==72||id==73||id==74){
                int v=0;
                if(id==73) v=1;
                else if(id==74) v=w&&w->stat?1:0;
                else if(id==72) v=w&&w->filt?1:0;
                else if(id==71) v=w&&w->prev?1:0;
                else if(id==68||id==69||id==70) v=0;
                fmt_num(out,v);
            }
            else if(id==75||id==76){
                int ix=id==75?(w?nextsel(w,-1):-1):(w?focused(w):-1);
                if(ix>=0&&ix<w->r.n){ Item *it=w->r.v[ix]; WBuf q={0}; item_full(it,&q); if(q.p) wb_str(out,q.p); wb_free(&q); }
            }
            else if(id==77){ /* foldersidebarselection: vazio medido */ }
            else if(id==78){ wb_chr(out,sig); wb_str(out,s); p=adv?adv:p+1; continue; }
            p=adv; continue;
        }
        /* legado sem item (titulo/status puro): $s=busca,$t=titulo,$i=instancia */
        if(s<end&&*s&&!item&&(*s=='s'||*s=='t'||*s=='i')){ wb_str(out,*s=='s'?(w?w->search:L""):*s=='t'?T(0):(instance?instance:L"")); p=s+1; used_input=1; continue; }
        /* $letra unica (item) */
        if(s<end&&*s){
            WCHAR c=*s;
            int col=-1; BOOL special=FALSE;
            if(c=='n') col=S_NAME;
            else if(c=='p') col=S_PATH;
            else if(c=='s') col=S_SIZE;
            else if(c=='e') col=S_EXT;
            else if(c=='t') col=S_TYPE;
            else if(c=='m') col=S_DM;
            else if(c=='c') col=S_DC;
            else if(c=='a') col=S_DA;
            else if(c=='b') col=S_ATTR;
            else if(c=='d') col=S_RC;
            else if(c=='r') col=S_RUNS;
            else if(c=='u') col=S_DR;
            else if(c=='l') col=S_FLIST;
            else if(c=='f') special=TRUE;
            else if(c=='o'){ fmt_unum(out,(unsigned long long)w->r.n); p=s+1; used_input=1; continue; }
            else if(c=='x'){ fmt_unum(out,(unsigned long long)selcount(w)); p=s+1; used_input=1; continue; }
            else if(c=='y'||c=='z'){ p=s+1; used_input=1; continue; }
            if(col>=0||special){
                used_input=1;
                if(item){
                    if(special){ WBuf q={0}; item_full(item,&q); if(q.p) wb_str(out,q.p); wb_free(&q); }
                    else fmt_colval(w,item,col,out);
                }
                p=s+1; continue;
            }
        }
        /* desconhecido: literal */
        wb_chr(out,*p++);
    }
    return used_input;
}
WCHAR *fmt_expand_str(const WCHAR *f,Win *w,Item *item,int mode){
    WBuf b={0}; if(!f) return wdup(L"");
    fmt_expand(&b,f,f+wlen(f),w,item,mode);
    return b.p?b.p:wdup(L"");
}
static int fmt_status_use_format(Win *w){
    const WCHAR *f=x15s("statusbar_format");
    if(!f||!*f) return 0;
    if(selcount(w)>0) return 0;
    return 1;
}
