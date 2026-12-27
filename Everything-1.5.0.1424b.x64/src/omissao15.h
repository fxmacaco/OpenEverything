/* Result omissions, shared permanent list and per-window temporary entries. */
typedef struct OmitEntry {
    struct OmitEntry *next;
    Regex *regex;
    WCHAR *pattern;
    int type,disabled;
    u64 date;
} OmitEntry;
static OmitEntry *omit_saved;
static BOOL omit_loaded;
static const WCHAR omit_header[]=L"Filename,Type,Date Added,Disabled\r\n";

static void omit_clear(OmitEntry **list){
    while(*list){
        OmitEntry *old=*list;
        *list=old->next; rx_free(old->regex); mem_free(old->pattern); mem_free(old);
    }
}
static void omit_compile(OmitEntry *entry){
    rx_free(entry->regex);
    entry->regex=NULL;
    if(entry->type>=3&&!wncmpi_ascii(entry->pattern,L"regex:",6)){
        const WCHAR *expr=entry->pattern+6;
        entry->regex=rx_new(expr,wlen(expr),FALSE);
    }
}
static void omit_add(OmitEntry **list,const WCHAR *pattern,int type,u64 date,int disabled){
    if(!pattern || !*pattern || type<1 || type>5) return;
    while(*list){
        if((*list)->type==type&&!lstrcmpiW((*list)->pattern,pattern)) return;
        if((*list)->type>type || ((*list)->type==type && CompareStringOrdinal((*list)->pattern,-1,pattern,-1,TRUE)==CSTR_GREATER_THAN)) break;
        list=&(*list)->next;
    }
    OmitEntry *entry=mem_zalloc(sizeof(*entry));
    entry->pattern=wdup(pattern); entry->type=type; entry->date=date;
    omit_compile(entry); entry->disabled=disabled; entry->next=*list; *list=entry;
}
static BOOL omit_write(const WCHAR *path,OmitEntry *list){
    WBuf b={0}; wb_str(&b,omit_header);
    for(;list;list=list->next){
        csv_put(&b,list->pattern);
        wb_fmt(&b,L",%d,%I64u,%d\r\n",list->type,list->date,list->disabled);
    }
    BOOL ok=file_write_utf8(path,b.p,b.n,FALSE);
    wb_free(&b); return ok;
}
static u64 omit_integer(const WCHAR *p){
    u64 v=0;
    while(*p>='0'&&*p<='9') v=v*10+*p++-'0';
    return v;
}
static void omit_read(const WCHAR *path,OmitEntry **list){
    WCHAR *text=file_read_text_utf8(path);
    if(!text) return;
    const WCHAR *p=text;
    int n; WCHAR **row=csv_row(&p,&n);
    if(row) csv_free(row,n);
    while((row=csv_row(&p,&n))){
        if(n>=2) omit_add(list,row[0],(int)omit_integer(row[1]),n>2?omit_integer(row[2]):0,n>3?(int)omit_integer(row[3]):0);
        csv_free(row,n);
    }
    mem_free(text);
}
static void omit_save(void){
    WCHAR *path=datafile(L"Omit Results");
    omit_write(path,omit_saved); mem_free(path);
}
static void omit_init(Win *w){
    if(w->omit_init) return;
    w->omit_init=TRUE;
    w->omit_on=x15("omit_results");
    w->temp_on=x15("temp_omit_results");
    if(!omit_loaded){
        WCHAR *path=datafile(L"Omit Results");
        omit_read(path,&omit_saved); mem_free(path); omit_loaded=TRUE;
    }
}
static BOOL omit_matches(OmitEntry *list,Item *i);
/* results of a search that has no window */
void omit_results(Results *r){
    static Win w; int kept=0;
    omit_init(&w);
    if(!omit_saved) return;
    for(int i=0;i<r->n;i++){
        Item *item=r->v[i];
        if(!omit_matches(omit_saved,item)) r->v[kept++]=item;
        else if(!item->folder) r->total-=item->size;
    }
    r->n=kept;
}
/* Wildcard matching uses a row per pattern token, so consecutive stars do
   not create an exponential number of recursive alternatives. */
static BOOL omit_glob(const WCHAR *pattern,const WCHAR *name){
    int n=wlen(name);
    BYTE *row=mem_zalloc(n+1);
    row[0]=1;
    for(const WCHAR *p=pattern;*p;p++){
        if(*p=='*'){
            BOOL cross=p[1]=='*';
            if(cross) p++;
            for(int j=1;j<=n;j++) row[j]=row[j] || (row[j-1] && (cross||name[j-1]!='\\'));
        } else {
            for(int j=n;j>0;j--) row[j]=row[j-1] && (*p=='?' || CompareStringOrdinal(p,1,name+j-1,1,TRUE)==CSTR_EQUAL);
            row[0]=0;
        }
    }
    BOOL yes=row[n]; mem_free(row); return yes;
}
static BOOL omit_matches(OmitEntry *list,Item *i){
    for(Item *node=i;node;node=node->parent){
        WBuf path={0};
        for(OmitEntry *entry=list;entry;entry=entry->next){
            if(entry->disabled || ((entry->type==1||entry->type==4)&&!node->folder) ||
               ((entry->type==2||entry->type==5)&&node->folder)) continue;
            const WCHAR *pattern=entry->pattern;
            BOOL full=entry->type<=2 || StrChrW(pattern,'\\')!=NULL;
            if(full&&!path.p) item_full(node,&path);
            const WCHAR *value=full?path.p:node->name;
            if(entry->type>=3&&!wncmpi_ascii(pattern,L"regex:",6)){
                int captures[20];
                if(value && entry->regex && rx_exec(entry->regex,value,wlen(value),FALSE,captures)){ wb_free(&path);return TRUE; }
                continue;
            }
            if(value&&(entry->type<=2?!lstrcmpiW(pattern,value):omit_glob(pattern,value))){
                wb_free(&path); return TRUE;
            }
        }
        wb_free(&path);
    }
    return FALSE;
}
static BOOL omitido(Win *w,Item *i){
    return (w->omit_on && omit_matches(omit_saved,i)) || (w->temp_on && omit_matches(w->temp_list,i));
}
static void omit_filter(Win *w){
    omit_init(w);
    if(!(w->omit_on && omit_saved) && !(w->temp_on && w->temp_list)) return;
    int kept=0;
    for(int i=0;i<w->r.n;i++){
        Item *item=w->r.v[i];
        if(!omitido(w,item)) w->r.v[kept++]=item;
        else if(!item->folder) w->r.total-=item->size;
    }
    w->r.n=kept;
}
static void omit_switch(Win *w,BOOL temp,BOOL on){
    if(temp) w->temp_on=on; else w->omit_on=on;
    x15set(temp?"temp_omit_results":"omit_results",on);
}
static u64 omit_now(void){
    FILETIME time; GetSystemTimeAsFileTime(&time);
    return ((u64)time.dwHighDateTime<<32)|time.dwLowDateTime;
}
static void omit_selection(Win *w,int cmd){
    BOOL temp=cmd==0xa0a8||cmd==0xa0ab, ext=cmd==0xa08e||cmd==0xa0ab;
    OmitEntry **list=temp?&w->temp_list:&omit_saved;
    u64 date=omit_now();
    for(int i=-1;(i=nextsel(w,i))>=0 && i<w->r.n;){
        Item *item=w->r.v[i]; WBuf path={0};
        if(ext){ if(item->folder) continue; wb_fmt(&path,L"*.%s",item_ext(item)); }
        else item_full(item,&path);
        if(cmd==0xa08f){
            for(OmitEntry **p=list;*p;p=&(*p)->next){
                if(!lstrcmpiW((*p)->pattern,path.p)){
                    OmitEntry *old=*p; *p=old->next; old->next=NULL; omit_clear(&old); break;
                }
            }
        } else omit_add(list,path.p,ext?5:item->folder?1:2,date,0);
        wb_free(&path);
    }
    if(cmd!=0xa08f) omit_switch(w,temp,TRUE);
    if(!temp) omit_save();
    refresh_all();
}
static void omit_organize(Win *w);
static BOOL omit_command(Win *w,int id){
    switch(id){
    case 0xa08d: case 0xa08e: case 0xa08f: case 0xa0a8: case 0xa0ab: omit_selection(w,id); return TRUE;
    case 0xa35c: case 0xa35d: case 0xa35e: omit_switch(w,FALSE,id==0xa35c?!w->omit_on:id==0xa35d); break;
    case 0xa367: case 0xa368: case 0xa369: omit_switch(w,TRUE,id==0xa367?!w->temp_on:id==0xa368); break;
    case 0xa35b: omit_clear(&w->temp_list); break;
    case 0xa360: if(MessageBoxW(w->h,Traw(3018),Traw(2972),MB_YESNO|MB_ICONQUESTION)!=IDYES) return TRUE; /* segue */
    case 0xa361: omit_clear(&omit_saved); if(w->omit_on) break; return TRUE;
    case 0xa362: omit_organize(w); return TRUE;
    default: return FALSE;
    }
    win_apply(w); return TRUE;
}
static void omit_menu(Win *w,HMENU m){
    Item *item=selitem(w); if(!item) return;
    BOOL ext=selcount(w)==1&&!item->folder;
    int mode=x15("context_menu_omit_results"), temp=x15("context_menu_temp_omit_results");
    if(mode==1 || (mode==2&&w->omit_on)){
        WBuf path={0}; item_full(item,&path); BOOL found=FALSE;
        for(OmitEntry *e=omit_saved;e;e=e->next) if(e->type<=2&&!lstrcmpiW(e->pattern,path.p)) found=TRUE;
        wb_free(&path);
        AppendMenuW(m,MF_STRING,found?0xa08f:0xa08d,Traw(found?2082:2078));
        if(ext&&!found) AppendMenuW(m,MF_STRING,0xa08e,Traw(2080));
    }
    if(temp==1 || (temp==2&&w->temp_on)){
        AppendMenuW(m,MF_STRING,0xa0a8,Traw(2297));
        if(ext) AppendMenuW(m,MF_STRING,0xa0ab,Traw(2302));
    }
}
typedef struct {
    Dlg dlg;
    Win *owner;
    OmitEntry *draft;
    OmitEntry **visible;
    int count;
    HWND list;
} OmitEditor;
static OmitEditor *omit_editor;

static int omit_name_cmp(const void *a,const void *b){
    return lstrcmpiW(((const OmitEntry*)a)->pattern,((const OmitEntry*)b)->pattern);
}
static void omit_rows(OmitEditor *ed){
    WCHAR *search=dl_text(ed->dlg.h,1001);
    ed->count=0;
    for(OmitEntry *e=ed->draft;e;e=e->next){
        if(*search && !StrStrIW(e->pattern,search)) continue;
        ed->visible=mem_realloc(ed->visible,(ed->count+1)*sizeof(*ed->visible));
        ed->visible[ed->count++]=e;
    }
    ptr_sort((void**)ed->visible,ed->count,omit_name_cmp);
    mem_free(search);
    SendMessageW(ed->list,LVM_SETITEMCOUNT,ed->count,0);
    InvalidateRect(ed->list,NULL,TRUE);
    dl_en(ed->dlg.h,1013,ed->draft!=NULL);
    dl_en(ed->dlg.h,1004,SendMessageW(ed->list,LVM_GETSELECTEDCOUNT,0,0)==1);
    dl_en(ed->dlg.h,1012,SendMessageW(ed->list,LVM_GETSELECTEDCOUNT,0,0)>0);
}
static int omit_notice(Dlg *dlg,NMHDR *notice){
    OmitEditor *ed=dlg->u;
    if(notice->hwndFrom!=ed->list) return 0;
    if(notice->code==LVN_GETDISPINFOW){
        LVITEMW *v=&((NMLVDISPINFOW*)notice)->item;
        if(v->iItem<0||v->iItem>=ed->count) return 0;
        OmitEntry *e=ed->visible[v->iItem];
        if(v->mask&LVIF_STATE){v->stateMask|=LVIS_STATEIMAGEMASK;v->state|=INDEXTOSTATEIMAGEMASK(e->disabled?1:2);}
        if(!(v->mask&LVIF_TEXT)) return 0;
        static const int labels[]={0,3012,3014,3016,3013,3015};
        WBuf b={0};
        if(v->iSubItem==2) fmt_date(e->date,&b);
        wcpyn(v->pszText,v->iSubItem==0?e->pattern:v->iSubItem==1?Traw(labels[e->type]):b.p?b.p:L"",v->cchTextMax);
        wb_free(&b);
    } else if(notice->code==LVN_ITEMCHANGED){
        int count=(int)SendMessageW(ed->list,LVM_GETSELECTEDCOUNT,0,0);
        dl_en(dlg->h,1004,count==1); dl_en(dlg->h,1012,count>0);
    } else if(notice->code==NM_DBLCLK) PostMessageW(dlg->h,WM_COMMAND,1004,0);
    return 0;
}
typedef struct { WCHAR *pattern; int type; } OmitFilter;
static int omit_filter_cmd(Dlg *dlg,int id,int code){
    OmitFilter *f=dlg->u;
    if(id==1021&&code==EN_CHANGE) dl_en(dlg->h,1,GetWindowTextLengthW(GetDlgItem(dlg->h,1021))!=0);
    if(id!=IDOK) return 0;
    f->pattern=dl_text(dlg->h,1021);
    for(int i=0;i<3;i++) if(dl_get(dlg->h,1017+i)) f->type=i+3;
    x15set("omit_results_filter_type",f->type-3); dlg->done=1; return 1;
}
static void omit_edit_filter(OmitEditor *ed,OmitEntry *entry){
    OmitFilter f={0}; f.type=entry?entry->type:3+x15("omit_results_filter_type");
    if(f.type<3) {
        WCHAR *name=wdup(entry->pattern);
        if(dlg_input(ed->dlg.h,Traw(3002),Traw(3004),&name)){
            mem_free(entry->pattern);entry->pattern=name;
        } else mem_free(name);
        return;
    }
    Dlg dlg={0};dlg.cmd=omit_filter_cmd;dlg.u=&f;
    HWND h=dl_open(&dlg,ed->dlg.h,Traw(entry?3002:3003),480,-161);
    dl_raw(h,0,L"Static",Traw(3004),0x5602000c,1020,12,12,456,15);
    dl_ed(h,1021,entry?entry->pattern:L"",WS_GROUP,12,30,456);
    for(int i=0;i<3;i++) dl_raw(h,0,L"Button",Traw(3006+2*i),0x56004009 | (i==0?WS_GROUP:0) | (i==f.type-3?WS_TABSTOP:0),1017+i,12,57+21*i,456,15);
    CheckRadioButton(h,1017,1019,1017+f.type-3);
    dl_btn(h,1,4,312,126,75,1);dl_btn(h,2,172,393,126,75,0);
    dl_en(h,1,entry!=NULL);
    dl_raw(h,0,L"ScrollBar",L"",0x56020010,1025,463,144,17,17);
    if(!dl_run(&dlg,ed->dlg.h)) return;
    if(entry){ mem_free(entry->pattern);entry->pattern=f.pattern;entry->type=f.type;entry->date=omit_now();omit_compile(entry); }
    else { omit_add(&ed->draft,f.pattern,f.type,omit_now(),0);mem_free(f.pattern); }
}
static void omit_picker(OmitEditor *ed,int id){
    BOOL files=id==1006,save=id==1015;
    WCHAR *path=mem_zalloc(32768*sizeof(WCHAR));
    if(save) wcpyn(path,L"Omit Results.csv",32768);
    OPENFILENAMEW of={sizeof of};of.hwndOwner=ed->dlg.h;of.lpstrFile=path;of.nMaxFile=32768;
    of.lpstrFilter=files?L"All files (*.*)\0*.*\0":L"CSV (*.csv)\0*.csv\0All files (*.*)\0*.*\0";
    of.lpstrTitle=Traw(files?2978:save?2999:3000);
    of.lpstrDefExt=files?NULL:L"csv";
    of.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_HIDEREADONLY|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST)|(files?OFN_ALLOWMULTISELECT:0);
    if(save?GetSaveFileNameW(&of):GetOpenFileNameW(&of)){
        if(save) omit_write(path,ed->draft);
        else if(!files){
            OmitEntry *imported=NULL;
            omit_read(path,&imported);
            for(OmitEntry *e=imported;e;e=e->next) omit_add(&ed->draft,e->pattern,e->type,omit_now(),e->disabled);
            omit_clear(&imported);
        }
        else {
            const WCHAR *p=path+wlen(path)+1; u64 date=omit_now();
            if(!*p) omit_add(&ed->draft,path,2,date,0);
            while(*p){ WCHAR *full=wfmt(L"%s\\%s",path,p); omit_add(&ed->draft,full,2,date,0);mem_free(full);p+=wlen(p)+1; }
        }
        k15set(files?"omit_results_last_add_file_filename":save?"omit_results_last_export_filename":"omit_results_last_import_filename",path);
    }
    mem_free(path);
}
static void omit_layout(OmitEditor *ed){
    HWND h=ed->dlg.h;
    RECT r;GetClientRect(h,&r);
    int dx=r.right-S(603),dy=r.bottom-S(480);
    static const int btn[]={1005,1006,1007,1004,1012,1014,1015,1013};
    static const int top[]={39,68,97,138,167,208,237,266};
    for(int i=0;i<8;i++) MoveWindow(GetDlgItem(h,btn[i]),S(503)+dx,S(top[i]),S(88),S(23),TRUE);
    MoveWindow(ed->list,S(12),S(39),S(485)+dx,S(394)+dy,TRUE);
    MoveWindow(GetDlgItem(h,1001),S(61),S(12),S(530)+dx,S(21),TRUE);
    MoveWindow(GetDlgItem(h,1002),S(573)+dx,S(14),S(16),S(17),TRUE);
    MoveWindow(GetDlgItem(h,1),S(409)+dx,S(445)+dy,S(88),S(23),TRUE);
    MoveWindow(GetDlgItem(h,2),S(503)+dx,S(445)+dy,S(88),S(23),TRUE);
    MoveWindow(GetDlgItem(h,1016),r.right-S(17),r.bottom-S(17),S(17),S(17),TRUE);
}
static int omit_editor_cmd(Dlg *dlg,int id,int code){
    OmitEditor *ed=dlg->u;
    if(!ed->list) return 0;
    if(!id){ if(code==WM_SIZE) omit_layout(ed);return 1; }
    int selected=(int)SendMessageW(ed->list,LVM_GETNEXTITEM,-1,LVNI_SELECTED);
    switch(id){
    case IDOK: case IDCANCEL:
        if(id==IDOK){ omit_clear(&omit_saved);omit_saved=ed->draft;ed->draft=NULL;omit_save();refresh_all(); }
        { RECT r;GetWindowRect(dlg->h,&r);x15set("omit_results_x",r.left);x15set("omit_results_y",r.top);x15set("omit_results_wide",r.right-r.left);x15set("omit_results_high",r.bottom-r.top); }
        omit_clear(&ed->draft);mem_free(ed->visible);
        SetWindowLongPtrW(dlg->h,DWLP_USER,0); DestroyWindow(dlg->h);
        mem_free(ed); omit_editor=NULL;return 1;
    case 1001: if(code!=EN_CHANGE) return 0;break;
    case 1002: SetDlgItemTextW(dlg->h,1001,L"");return 1;
    case 1004: if(selected>=0&&selected<ed->count) omit_edit_filter(ed,ed->visible[selected]);break;
    case 1005: { WCHAR *dir=pick_folder(dlg->h,2976);if(dir){ omit_add(&ed->draft,dir,1,omit_now(),0);k15set("omit_results_last_add_folder_filename",dir);mem_free(dir); } break; }
    case 1006: case 1014: case 1015: omit_picker(ed,id);break;
    case 1007: omit_edit_filter(ed,NULL);break;
    case 1012:
        for(int i=selected;i>=0&&i<ed->count;i=(int)SendMessageW(ed->list,LVM_GETNEXTITEM,i,LVNI_SELECTED)){
            for(OmitEntry **p=&ed->draft;*p;p=&(*p)->next) if(*p==ed->visible[i]){ OmitEntry *old=*p;*p=old->next;old->next=NULL;omit_clear(&old);break; }
        } break;
    case 1013: if(MessageBoxW(dlg->h,Traw(3018),Traw(3017),MB_YESNO|MB_ICONQUESTION)==IDYES) omit_clear(&ed->draft);break;
    default:return 0;
    }
    omit_rows(ed);return 1;
}
static LRESULT CALLBACK omit_close_proc(HWND h,UINT m,WPARAM a,LPARAM b){
    if(m==WM_LBUTTONUP){SendMessageW(GetParent(h),WM_COMMAND,1002,0);return 0;}
    if(m==WM_PAINT){PAINTSTRUCT ps;HDC d=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);FillRect(d,&r,GetSysColorBrush(COLOR_WINDOW));if(GetWindowTextLengthW(GetDlgItem(GetParent(h),1001))) DrawTextW(d,L"\xd7",1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);EndPaint(h,&ps);return 0;}
    return DefWindowProcW(h,m,a,b);
}
static void omit_organize(Win *w){
    if(omit_editor){SetForegroundWindow(omit_editor->dlg.h);return;}
    OmitEditor *ed=mem_zalloc(sizeof(*ed));omit_editor=ed;ed->owner=w;
    for(OmitEntry *e=omit_saved;e;e=e->next) omit_add(&ed->draft,e->pattern,e->type,e->date,e->disabled);
    Dlg *dlg=&ed->dlg;dlg->u=ed;dlg->cmd=omit_editor_cmd;dlg->ntf=omit_notice;
    WCHAR *title=instance&&*instance?wfmt(L"%s - Everything (%s)",Traw(2972),instance):wfmt(L"%s - Everything",Traw(2972));
    HWND h=dl_open(dlg,NULL,title,603,-480);mem_free(title);
    RECT r,o;GetWindowRect(h,&r);GetWindowRect(w->h,&o);
    int width=r.right-r.left,height=r.bottom-r.top;
    int px=(o.left+o.right-width)/2,py=(o.top+o.bottom-height)/2;
    if(x15("omit_results_wide")>0&&x15("omit_results_high")>0){
        px=x15("omit_results_x");py=x15("omit_results_y");width=x15("omit_results_wide");height=x15("omit_results_high");
    }
    SetWindowPos(h,NULL,px,py,width,height,SWP_NOZORDER);
    dl_raw(h,0,L"Static",Traw(2992),0x5602000c,1000,12,15,43,21);
    dl_ed(h,1001,L"",WS_GROUP,61,12,530);
    HWND clear=dl_raw(h,0,L"EVERYTHING_CLOSE_BUTTON",L"",0x56000000,1002,573,14,16,17);
    SetWindowLongPtrW(clear,GWLP_WNDPROC,(LONG_PTR)omit_close_proc);
    ed->list=dl_raw(h,WS_EX_CLIENTEDGE,WC_LISTVIEWW,L"",0x56011209,1003,12,39,485,394);
    SendMessageW(ed->list,LVM_SETEXTENDEDLISTVIEWSTYLE,0,0x10434);
    SendMessageW(ed->list,LVM_SETCALLBACKMASK,LVIS_STATEIMAGEMASK,0);
    static const int widths[]={256,96,112};
    for(int i=0;i<3;i++){LVCOLUMNW col={0};col.mask=LVCF_TEXT|LVCF_WIDTH;col.pszText=(WCHAR*)Traw(2973+i);col.cx=S(widths[i]);SendMessageW(ed->list,LVM_INSERTCOLUMNW,i,(LPARAM)&col);}
    HWND header=(HWND)SendMessageW(ed->list,LVM_GETHEADER,0,0);
    HDITEMW sort={0};sort.mask=HDI_FORMAT;SendMessageW(header,HDM_GETITEMW,0,(LPARAM)&sort);
    sort.fmt|=HDF_SORTUP;SendMessageW(header,HDM_SETITEMW,0,(LPARAM)&sort);
    SendMessageW(h,WM_SETICON,ICON_SMALL,(LPARAM)LoadImageW(inst,MAKEINTRESOURCEW(101),IMAGE_ICON,S(16),S(16),LR_SHARED));
    static const int ids[]={1005,1006,1007,1004,1012,1014,1015,1013,1,2};
    static const int texts[]={2976,2978,2980,2982,2984,2986,2988,2990,4,172};
    for(int i=0;i<10;i++) dl_raw(h,4,L"Button",i<8?Traw(texts[i]):T(texts[i]),0x56010000|(i==0||i==8?WS_GROUP:0)|(i==3?1:0),ids[i],0,0,88,23);
    dl_raw(h,0,L"ScrollBar",L"",0x56020010,1016,586,463,17,17);
    omit_rows(ed);omit_layout(ed);
    if(ed->count){ LVITEMW v={0};v.state=v.stateMask=LVIS_SELECTED|LVIS_FOCUSED;SendMessageW(ed->list,LVM_SETITEMSTATE,0,(LPARAM)&v); }
    ShowWindow(h,SW_SHOW);SetFocus(GetDlgItem(h,1001));
}
