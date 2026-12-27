/* Dark filter combo uses the native dropdown for navigation and selection. */
static LRESULT CALLBACK filter_dark_proc(HWND h,UINT m,WPARAM a,LPARAM b,UINT_PTR id,DWORD_PTR ref){
    if(m==WM_NCDESTROY){ RemoveWindowSubclass(h,filter_dark_proc,id);return DefSubclassProc(h,m,a,b); }
    if(!dk()) return DefSubclassProc(h,m,a,b);
    if(m==WM_SETFOCUS || m==WM_KILLFOCUS || m==CB_SETCURSEL){
        LRESULT result=DefSubclassProc(h,m,a,b);InvalidateRect(h,NULL,FALSE);return result;
    }
    if(m!=WM_PAINT && m!=WM_PRINTCLIENT && m!=WM_PRINT) return DefSubclassProc(h,m,a,b);
    PAINTSTRUCT ps; HDC dc=m==WM_PAINT?BeginPaint(h,&ps):(HDC)a;
    RECT r;GetClientRect(h,&r);
    BOOL focused=GetFocus()==h, pressed=(BOOL)SendMessageW(h,CB_GETDROPPEDSTATE,0,0);
    COLORREF bg=focused||pressed?RGB(77,77,77):RGB(51,51,51);
    COLORREF fg=RGB(255,255,255);
    ubox(dc,0,0,r.right,r.bottom,bg);
    int arrow=GetSystemMetrics(SM_CXVSCROLL);
    RECT text={S(5),0,r.right-arrow-S(3),r.bottom};
    int n=GetWindowTextLengthW(h);
    WCHAR *label=mem_zalloc((n+1)*sizeof(WCHAR));GetWindowTextW(h,label,n+1);
    int saved=SaveDC(dc);
    SelectObject(dc,(HFONT)SendMessageW(h,WM_GETFONT,0,0));
    SetTextColor(dc,fg);SetBkColor(dc,bg);SetBkMode(dc,OPAQUE);
    DrawTextW(dc,label,-1,&text,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);
    mem_free(label);
    int steps=(arrow/3+1)/2+1;
    int x=r.right-(arrow+2)/2-1,y=(r.bottom+steps)/2;
    for(int i=0;i<steps;i++) ubox(dc,x-i,y-i,2*i+1,1,fg);
    if(focused){ RECT focus={S(3),S(3),r.right-arrow-S(2),r.bottom-S(3)};COLORREF mark=bg^RGB(255,255,255);
        for(int x=focus.left;x<focus.right;x+=2){SetPixelV(dc,x,focus.top,mark);SetPixelV(dc,x,focus.bottom-1,mark);}
        for(int y=focus.top+1;y<focus.bottom-1;y++){SetPixelV(dc,(y-focus.top)%2?focus.right-1:focus.left,y,mark);} }
    RestoreDC(dc,saved);
    if(m==WM_PAINT) EndPaint(h,&ps);
    return 0;
}
