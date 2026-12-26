/* Datas da janela Edit > Advanced > Set File Time. */
static const char *const time_text_keys[] = {
    "set_file_time_date_created", "set_file_time_date_modified", "set_file_time_date_accessed"
};
static const char *const time_mode_keys[] = {
    "set_file_time_date_created_type", "set_file_time_date_modified_type", "set_file_time_date_accessed_type"
};
typedef struct {
    WCHAR **paths;
    int count;
    int mode[3];
    WCHAR *text[3];
} TimeOptions;

static BOOL time_number(const WCHAR **cursor, int digits, WORD *out){
    const WCHAR *p = *cursor;
    int value = 0;
    for(int i=0;i<digits;i++){
        if(*p<L'0' || *p>L'9') return FALSE;
        value = value*10 + *p++ - L'0';
    }
    *cursor = p;
    *out = value;
    return TRUE;
}

static BOOL time_custom(const WCHAR *path,const WCHAR *p, FILETIME *out, const FILETIME original[3]){
    static const WCHAR *const properties[] = {L"$date-created:",L"$date-modified:",L"$date-accessed:"};
    for(int i=0;i<3;i++){
        if(!lstrcmpiW(p,properties[i])){ *out=original[i]; return TRUE; }
    }
    if(!lstrcmpiW(p,L"$date-taken:")){
        static const PROPERTYKEY taken={{0x14b81da1,0x0135,0x4d31,{0x96,0xd9,0x6c,0xbf,0xc9,0x67,0x1a,0x99}},36867};
        IShellItem2 *item=NULL;
        if(FAILED(SHCreateItemFromParsingName(path,NULL,&IID_IShellItem2,(void**)&item))) return FALSE;
        HRESULT status=item->lpVtbl->GetFileTime(item,&taken,out);
        item->lpVtbl->Release(item);
        return status==S_OK && (out->dwHighDateTime || out->dwLowDateTime);
    }
    SYSTEMTIME local={0}, utc;
    int digits=0;
    while(p[digits]>=L'0' && p[digits]<=L'9') digits++;
    WCHAR compact[11];
    if(digits==8 && !p[8]){
        wsprintfW(compact,L"%.4s-%.2s-%.2s",p,p+4,p+6);
        p=compact;
    } else if(digits>0 && digits<=4 && !p[digits]){
        SYSTEMTIME epoch={1899,12,0,30};
        ULARGE_INTEGER value;
        FILETIME date;
        SystemTimeToFileTime(&epoch,&date);
        value.HighPart=date.dwHighDateTime; value.LowPart=date.dwLowDateTime;
        WORD serial; time_number(&p,digits,&serial); value.QuadPart+=(u64)serial*864000000000ULL;
        date.dwHighDateTime=value.HighPart; date.dwLowDateTime=value.LowPart;
        return FileTimeToSystemTime(&date,&local) &&
               TzSpecificLocalTimeToSystemTime(NULL,&local,&utc) && SystemTimeToFileTime(&utc,out);
    }
    local.wMonth=local.wDay=1;
    if(!time_number(&p,4,&local.wYear)) return FALSE;
    if(*p==L'-'){ p++; if(!time_number(&p,2,&local.wMonth)) return FALSE; }
    if(*p==L'-'){ p++; if(!time_number(&p,2,&local.wDay)) return FALSE; }
    if(*p==L'T' || *p==L' '){
        p++;
        if(!time_number(&p,2,&local.wHour)) return FALSE;
        if(*p==L':'){ p++; if(!time_number(&p,2,&local.wMinute)) return FALSE; }
        if(*p==L':'){ p++; if(!time_number(&p,2,&local.wSecond)) return FALSE; }
    }
    DWORD fraction=0, place=1000000;
    if(*p==L'.'){
        p++;
        if(*p<L'0'||*p>L'9') return FALSE;
        while(*p>=L'0'&&*p<=L'9'){ fraction+=(*p++-L'0')*place; place/=10; }
    }
    BOOL leap=(local.wYear%4==0 && (local.wYear%100!=0 || local.wYear%400==0));
    static const WORD days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    BOOL end=local.wMonth>12;
    if(!local.wMonth) local.wMonth=1;
    if(end) local.wMonth=12;
    WORD last=days[local.wMonth-1]+(local.wMonth==2 && leap);
    end=end || local.wDay>last;
    if(!local.wDay) local.wDay=1;
    if(end) local.wDay=last;
    if(end || local.wHour>23){ end=TRUE; local.wHour=23; }
    if(end || local.wMinute>59){ end=TRUE; local.wMinute=59; }
    if(end || local.wSecond>59){ local.wSecond=59; fraction=9999999; }
    int offset=0;
    if(*p==L'+' || *p==L'-'){
        int sign=*p++==L'+'?1:-1;
        WORD hour,minute=0;
        if(!time_number(&p,2,&hour)) return FALSE;
        if(*p==L':') p++;
        if(*p && !time_number(&p,2,&minute)) return FALSE;
        if(*p || hour>23 || minute>59) return FALSE;
        offset=sign*(hour*60+minute);
        utc=local;
    } else if(*p==L'Z' && !p[1]) utc=local;
    else if(*p || !TzSpecificLocalTimeToSystemTime(NULL,&local,&utc)) return FALSE;
    if(!SystemTimeToFileTime(&utc,out)) return FALSE;
    ULARGE_INTEGER value;
    value.LowPart=out->dwLowDateTime; value.HighPart=out->dwHighDateTime;
    value.QuadPart+=fraction-(LONGLONG)offset*600000000;
    out->dwLowDateTime=value.LowPart; out->dwHighDateTime=value.HighPart;
    return TRUE;
}

static DWORD time_apply_file(const WCHAR *path, const TimeOptions *options, FILETIME now){
    HANDLE file=CreateFileW(path,FILE_READ_ATTRIBUTES|FILE_WRITE_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,NULL);
    if(file==INVALID_HANDLE_VALUE) return GetLastError();
    FILETIME original[3], custom[3];
    const FILETIME *set[3]={0};
    BOOL ok=GetFileTime(file,&original[0],&original[2],&original[1]);
    static const int source[3][2]={{1,2},{0,2},{0,1}};
    if(ok){
        for(int i=0;i<3;i++){
            int mode=options->mode[i];
            if(mode==1||mode==2) set[i]=&original[source[i][mode-1]];
            if(mode==3) set[i]=&now;
            if(mode==4&&time_custom(path,options->text[i],&custom[i],original)) set[i]=&custom[i];
        }
        if(set[0]||set[1]||set[2]) ok=SetFileTime(file,set[0],set[2],set[1]);
    }
    DWORD error=ok?0:GetLastError();
    CloseHandle(file);
    return error;
}

static int time_command(Dlg *dlg,int id,int code){
    TimeOptions *options=dlg->u;
    if(id>=1000 && id<1018 && (id-1000)%6<5 && code==BN_CLICKED){
        int group=(id-1000)/6, base=1000+group*6;
        options->mode[group]=id-base;
        CheckRadioButton(dlg->h,base,base+4,id);
        dl_en(dlg->h,base+5,id==base+4);
        return 1;
    }
    if(id!=IDOK) return 0;
    for(int i=0;i<3;i++){
        options->text[i]=dl_text(dlg->h,1005+6*i);
        k15set(time_text_keys[i],options->text[i]);
        k15seti(time_mode_keys[i],options->mode[i]);
    }
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    for(int i=0;i<options->count && (options->mode[0]||options->mode[1]||options->mode[2]);i++){
        DWORD error=time_apply_file(options->paths[i],options,now);
        if(!error) continue;
        WBuf message={0};
        const WCHAR *format=Traw(3460);
        while(*format){
            if(!StrCmpNW(format,L"{{FILENAME}}",12)){
                wb_str(&message,options->paths[i]); format+=12;
            } else if(!StrCmpNW(format,L"{{ERROR}}",9)){
                wb_fmt(&message,L"%u",error); format+=9;
            } else wb_chr(&message,*format++);
        }
        int choice=MessageBoxW(dlg->h,message.p,Traw(3440),MB_OKCANCEL|MB_ICONERROR);
        wb_free(&message);
        if(choice==IDCANCEL) break;
    }
    dlg->done=1;
    return 1;
}

static void time_dialog(Win *w){
    if(!selcount(w)) return;
    Dlg dlg={0};
    TimeOptions options={0};
    dlg.u=&options; dlg.cmd=time_command;
    HWND h=dl_open(&dlg,w->h,Traw(3440),320,485);
    for(int i=0;i<3;i++){
        int base=1000+6*i, top=12+144*i, label=3441+6*i;
        int custom_width=dl_tw(h,Traw(label+1))+30;
        int mode=k15int(time_mode_keys[i]);
        if(mode<0||mode>4) mode=0;
        options.mode[i]=mode;
        for(int j=0;j<5;j++){
            DWORD style=0x56000009 | (j==0?WS_GROUP:0) | (j==mode?WS_TABSTOP:0);
            dl_raw(h,0,L"Button",Traw(label+(j==4?1:2+j)),style,
                   base+j,24,top+24+j*21,j==4?custom_width:272,15);
        }
        WCHAR *value=k15get(time_text_keys[i]);
        dl_raw(h,0x214,L"Edit",value,0x56010080|(mode==4?0:WS_DISABLED),
               base+5,24+custom_width,top+105,272-custom_width,21);
        mem_free(value);
        dl_raw(h,WS_EX_TRANSPARENT,L"Button",Traw(label),0x56020007,1018+i,12,top,296,138);
        CheckRadioButton(h,base,base+4,base+mode);
    }
    dl_btn(h,IDOK,4,152,450,75,1);
    dl_btn(h,IDCANCEL,172,233,450,75,0);
    static const short tips[]={1005,3459,1011,3459,1017,3459,0};
    dl_tips(h,tips);
    int selected=selcount(w), count=0;
    WCHAR **paths=mem_zalloc(selected*sizeof(*paths));
    for(int i=-1;count<selected && (i=nextsel(w,i))>=0 && i<w->r.n;){
        WBuf path={0};
        item_full(w->r.v[i],&path);
        paths[count++]=path.p;
    }
    options.paths=paths;
    options.count=count;
    dl_run(&dlg,w->h);
    for(int i=0;i<3;i++) mem_free(options.text[i]);
    for(int i=0;i<count;i++) mem_free(paths[i]);
    mem_free(paths);
}

