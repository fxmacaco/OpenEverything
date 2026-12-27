"""Controla uma instancia isolada do Everything (original ou reconstruido): menus, controles, lista e fotos.
So fala com as janelas do processo que ele mesmo abriu; nao usa teclado nem mouse globais."""
import ctypes as C,ctypes.wintypes as W,os,subprocess,time,shutil,struct,sys,tempfile
tempfile._RandomNameSequence.characters='kqvj' # letras que nenhuma pesquisa de teste usa: um nome sorteado com 'um' ja apareceu na lista de um lado so
u=C.windll.user32; k=C.windll.kernel32; g=C.windll.gdi32; P=C.c_void_p
for f,r,a in ((u.FindWindowW,W.HWND,None),(u.FindWindowExW,W.HWND,[W.HWND,W.HWND,W.LPCWSTR,W.LPCWSTR]),(u.GetMenu,P,[W.HWND]),(u.GetSubMenu,P,[P,C.c_int]),(u.GetMenuItemCount,C.c_int,[P]),(u.GetMenuItemID,C.c_uint,[P,C.c_int]),(u.GetMenuState,C.c_uint,[P,C.c_uint,C.c_uint]),(u.GetMenuStringW,C.c_int,[P,C.c_uint,P,C.c_int,C.c_uint]),(u.SendMessageTimeoutW,C.c_ssize_t,[W.HWND,W.UINT,C.c_size_t,C.c_ssize_t,W.UINT,W.UINT,C.POINTER(C.c_size_t)]),(u.PostMessageW,W.BOOL,[W.HWND,W.UINT,C.c_size_t,C.c_ssize_t]),(k.OpenProcess,P,[W.DWORD,W.BOOL,W.DWORD]),(k.VirtualAllocEx,P,[P,P,C.c_size_t,W.DWORD,W.DWORD]),(k.WriteProcessMemory,W.BOOL,[P,P,P,C.c_size_t,P]),(k.ReadProcessMemory,W.BOOL,[P,P,P,C.c_size_t,P]),(u.GetWindowLongW,W.LONG,[W.HWND,C.c_int]),(u.GetDlgCtrlID,C.c_int,[W.HWND]),(u.GetParent,W.HWND,[W.HWND]),(u.GetDC,P,[W.HWND]),(g.CreateCompatibleDC,P,[P]),(g.CreateCompatibleBitmap,P,[P,C.c_int,C.c_int]),(g.SelectObject,P,[P,P]),(g.GetDIBits,C.c_int,[P,P,C.c_uint,C.c_uint,P,P,C.c_uint]),(g.DeleteDC,W.BOOL,[P]),(g.DeleteObject,W.BOOL,[P]),(u.PrintWindow,W.BOOL,[W.HWND,P,C.c_uint]),(u.ReleaseDC,C.c_int,[W.HWND,P]),(u.GetWindow,W.HWND,[W.HWND,C.c_uint])):
    f.restype=r
    if a: f.argtypes=a
def sm(h,m,w=0,l=0,t=8000):
    r=C.c_size_t(); return r.value if u.SendMessageTimeoutW(h,m,w,l,2,t,C.byref(r)) else None
def cls(h): b=C.create_unicode_buffer(256); u.GetClassNameW(h,b,256); return b.value
def txt(h):
    n=(sm(h,14) or 0)+2; b=C.create_unicode_buffer(n); sm(h,13,n,C.addressof(b)); return b.value
def rect(h): r=W.RECT(); u.GetWindowRect(h,C.byref(r)); return r.left,r.top,r.right,r.bottom
def filhos(h):
    o=[]
    @C.WINFUNCTYPE(C.c_int,W.HWND,C.c_ssize_t)
    def f(x,_): o.append(x); return 1
    u.EnumChildWindows(h,f,0); return o
def foto(h):
    from PIL import Image
    a,b,c,d=rect(h); w,t=c-a,d-b; s=u.GetDC(None); m=g.CreateCompatibleDC(s); q=g.CreateCompatibleBitmap(s,w,t); g.SelectObject(m,q); u.PrintWindow(h,m,2); bi=(C.c_uint32*10)(40,w,C.c_uint32(-t).value,1|32<<16); buf=C.create_string_buffer(w*t*4); g.GetDIBits(m,q,0,t,buf,bi,0); g.DeleteDC(m); g.DeleteObject(q); u.ReleaseDC(None,s); return Image.frombuffer('RGB',(w,t),buf,'raw','BGRX',0,1)
def foto_firme(h,n=5,passo=.06,lim=4):
    # so aceita a captura depois de n copias seguidas identicas (evita pegar a janela no meio da pintura)
    z=time.time()+lim; a=foto(h); k=1
    while k<n and time.time()<z:
        time.sleep(passo); b=foto(h); k=k+1 if b.tobytes()==a.tobytes() else 1; a=b
    return a
BASE='[Everything]\nrun_as_admin=0\nauto_include_fixed_volumes=0\nauto_include_removable_volumes=0\nauto_include_fixed_refs_volumes=0\nauto_include_removable_refs_volumes=0\ncheck_for_updates_on_startup=0\nlanguage=%d\nshow_tray_icon=0\nwindow_x=60\nwindow_y=60\nwindow_wide=900\nwindow_high=600\nfolders="%s"\nfolder_monitor_changes=1\n%s'
class Ev:
    def __init__(s,exe,pasta,dados,nome,extra='',lang=1033,lng=None,args=()):
        s.dir=os.path.join(pasta,nome); os.makedirs(s.dir,exist_ok=True); s.exe=os.path.join(s.dir,'Everything.exe'); shutil.copy(exe,s.exe)
        if lng: shutil.copy(lng,s.dir)
        s.inst='REA_%s_%d'%(nome,os.getpid()); s.ini=os.path.join(s.dir,'cfg.ini'); open(s.ini,'w',encoding='utf8',newline='\r\n').write(BASE%(lang,dados.replace('\\','\\\\'),extra)); s.abre(*args)
    def abre(s,*args):
        s.p=subprocess.Popen([s.exe,'-instance',s.inst,'-config',s.ini,'-db',os.path.join(s.dir,'x.db'),*args],cwd=s.dir); z=time.time()+20; s.h=None
        while time.time()<z and not s.h:
            s.h=next((x for x in s.tops() if cls(x).startswith('EVERYTHING') and not 'TASKBAR' in cls(x) and s.lv(x)),None); time.sleep(.05)
            if not s.h and any('HELP' in cls(x) or '_RENAME' in cls(x) for x in s.tops()): break  # ajuda ou renomear: nao vem lista
        if not s.h: t=repr([(cls(x),txt(x)) for x in s.tops()]); s.p.kill(); raise RuntimeError('sem janela: '+t)
        s.pega(); s.hp=k.OpenProcess(0x38,False,s.p.pid); w=W.BOOL(); C.windll.kernel32.IsWow64Process(P(s.hp),C.byref(w)); s.w32=bool(w.value); s.mem=k.VirtualAllocEx(s.hp,None,65536,0x3000,4)
    def lv(s,h): return next((x for x in filhos(h) if cls(x)=='SysListView32'),None)
    def pega(s):
        s.lista=s.lv(s.h); s.st=next((x for x in filhos(s.h) if cls(x)=='msctls_statusbar32'),None); e=[x for x in filhos(s.h) if cls(x) in('Edit','EVERYTHING_EDIT')]; s.ed=e[0] if e else None
    def tops(s,vis=True):
        o=[]
        @C.WINFUNCTYPE(C.c_int,W.HWND,C.c_ssize_t)
        def f(x,_):
            p=W.DWORD(); u.GetWindowThreadProcessId(x,C.byref(p))
            if p.value==s.p.pid and (not vis or u.IsWindowVisible(x)): o.append(x)
            return 1
        u.EnumWindows(f,0); return o
    def n(s): return sm(s.lista,0x1004)
    def busca(s,q,est=.25,t=8):
        b=C.create_unicode_buffer(q); sm(s.ed,12,0,C.addressof(b)); z=time.time()+t; a=None; c=time.time(); time.sleep(.12)
        while time.time()<z:
            v=(s.n(),txt(s.st) if s.st else '')
            if v[1].startswith("Querying"): c=time.time() # ainda lendo arquivos
            if v!=a: a=v; c=time.time()
            elif time.time()-c>est: break
            time.sleep(.03)
        return s.n()
    def cel(s,i,c):
        m=s.mem; tx=m+512; it=struct.pack('<IiiIIIiii',1,i,c,0,0,tx,4000,0,0)+b'\0'*28 if s.w32 else struct.pack('<IiiII4xQiiq',1,i,c,0,0,tx,4000,0,0)+b'\0'*48
        k.WriteProcessMemory(s.hp,m,it,len(it),None); n=sm(s.lista,0x1073,i,m); b=C.create_string_buffer(min(8000,2*(n or 0)+2)); k.ReadProcessMemory(s.hp,tx,b,len(b),None); return b.raw.decode('utf-16le','replace').split('\0')[0]
    def linhas(s,nc=2,mx=10**9): return [tuple(s.cel(i,c) for c in range(nc)) for i in range(min(s.n() or 0,mx))]
    def cmd(s,id,w=.4): u.PostMessageW(s.h,0x111,id,0); time.sleep(w)
    def menu(s,m=None,pre=''):
        m=m or u.GetMenu(s.h); o=[]
        if not m: return o
        for i in range(u.GetMenuItemCount(m)):
            b=C.create_unicode_buffer(300); u.GetMenuStringW(m,i,b,300,0x400); sub=u.GetSubMenu(m,i); st=u.GetMenuState(m,i,0x400); o.append((pre,b.value,None if sub else u.GetMenuItemID(m,i),st&0xff if sub else st))
            if sub: o+=s.menu(sub,pre+b.value+' > ')
        return o
    def controles(s,h): 
        a=rect(h); o=[]
        for x in filhos(h):
            r=rect(x); o.append(dict(id=u.GetDlgCtrlID(x),cls=cls(x),txt=txt(x) if cls(x)!='SysListView32' else '',x=r[0]-a[0],y=r[1]-a[1],w=r[2]-r[0],h=r[3]-r[1],vis=bool(u.IsWindowVisible(x)),on=bool(u.IsWindowEnabled(x)),st=u.GetWindowLongW(x,-16)&0xffffffff,ex=u.GetWindowLongW(x,-20)&0xffffffff))
        return o
    def fecha(s):
        try:
            if s.p.poll() is None: subprocess.Popen([s.exe,'-instance',s.inst,'-config',s.ini,'-quit'],cwd=s.dir).wait(8); s.p.wait(8)
        except Exception: pass
        if s.p.poll() is None: s.p.kill(); s.p.wait()
