#!/usr/bin/env python3
"""Teste do programa completo com dados sinteticos: python test_app.py [A|B] [--exe CAMINHO] [--fotos DIR]
Usa instancia, configuracao e pasta proprias; nao indexa volumes e nao toca em outra instancia do Everything.
Lite: a lista nao responde a outros processos (como no original); use a compilacao de teste:
python build.py --visible-list --exe-only --out build-visible
python tests/test_app.py A --exe build-visible/Everything.exe"""
import ctypes as C,ctypes.wintypes as W,os,sys,subprocess,time,json,tempfile,shutil,socket,ftplib,urllib.request,urllib.error,re,csv
T=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(T); sys.path.insert(0,T); import dataset as dados,package
cfg=package.cfg; a=sys.argv[1:]; Q='B' if 'B' in a else 'A'
opt=lambda k,d:a[a.index(k)+1] if k in a else d
exe0=os.path.abspath(opt('--exe',package.binary('Everything.exe'))); fotos=opt('--fotos',None)
if fotos: fotos=os.path.abspath(fotos); os.makedirs(fotos,exist_ok=True)
tmp=tempfile.mkdtemp(prefix='evapp_'); raiz=os.path.join(tmp,'dados'); prog=os.path.join(tmp,'programa'); os.makedirs(prog); dados.cria(raiz,Q)
exe=os.path.join(prog,'Everything.exe'); shutil.copy(exe0,exe); lng=package.LNG
if os.path.exists(lng): shutil.copy(lng,prog)
u=C.windll.user32; INST='REA_%d'%os.getpid(); ini=os.path.join(tmp,'cfg','Everything.ini'); os.makedirs(os.path.dirname(ini)); lite=cfg['lite']; net=not lite and cfg['ver']==14
def porta():
    s=socket.socket(); s.bind(('127.0.0.1',0)); p=s.getsockname()[1]; s.close(); return p
PH,PF=porta(),porta()
open(ini,'w',encoding='utf-8',newline='\r\n').write('[Everything]\nrun_as_admin=0\nauto_include_fixed_volumes=0\nauto_include_removable_volumes=0\nauto_include_fixed_refs_volumes=0\nauto_include_removable_refs_volumes=0\ncheck_for_updates_on_startup=0\nlanguage=1033\nshow_tray_icon=0\nwindow_x=60\nwindow_y=60\nwindow_wide=900\nwindow_high=600\nfolders="%s"\nfolder_monitor_changes=1\n'%raiz.replace('\\','\\\\')+('http_server_enabled=1\nhttp_server_bindings=127.0.0.1\nhttp_server_port=%d\netp_server_enabled=1\netp_server_bindings=127.0.0.1\netp_server_port=%d\netp_server_username=teste\netp_server_password=segredo\n'%(PH,PF) if net else ''))
res=[]
def ok(n,c,d=''): res.append((n,bool(c),str(d)[:300])); print(('ok   ' if c else 'FALHA'),n,'' if c else str(d)[:300])
u.FindWindowW.restype=W.HWND; u.SendMessageTimeoutW.argtypes=[W.HWND,W.UINT,C.c_size_t,C.c_ssize_t,W.UINT,W.UINT,C.POINTER(C.c_size_t)]
def sm(h,m,w=0,l=0,t=5000):
    r=C.c_size_t(); k=u.SendMessageTimeoutW(h,m,w,l,2,t,C.byref(r)); return r.value if k else None
def filhos(h):
    o=[]
    @C.WINFUNCTYPE(C.c_int,W.HWND,C.c_ssize_t)
    def f(x,_): o.append(x); return 1
    u.EnumChildWindows(h,f,0); return o
def cls(h): b=C.create_unicode_buffer(256); u.GetClassNameW(h,b,256); return b.value
def txt(h):
    n=sm(h,14) or 0; b=C.create_unicode_buffer(n+2); sm(h,13,n+1,C.cast(b,C.c_void_p).value); return b.value
def jan(c='EVERYTHING_(%s)'%INST,t=10):
    f=time.time()+t
    while time.time()<f:
        h=u.FindWindowW(c,None)
        if h and (not c.startswith('EVERYTHING_(') or u.IsWindowVisible(h)): return h
        time.sleep(.05)
def foto(h,n):
    if not fotos: return
    from PIL import Image
    r=W.RECT(); u.GetWindowRect(h,C.byref(r)); w,t=r.right-r.left,r.bottom-r.top; g=C.windll.gdi32; g.CreateCompatibleDC.restype=g.CreateCompatibleBitmap.restype=g.SelectObject.restype=C.c_void_p; u.GetDC.restype=C.c_void_p
    for f,q in ((g.CreateCompatibleDC,[C.c_void_p]),(g.CreateCompatibleBitmap,[C.c_void_p,C.c_int,C.c_int]),(g.SelectObject,[C.c_void_p]*2),(g.GetDIBits,[C.c_void_p,C.c_void_p,C.c_uint,C.c_uint,C.c_void_p,C.c_void_p,C.c_uint]),(g.DeleteDC,[C.c_void_p]),(g.DeleteObject,[C.c_void_p]),(u.PrintWindow,[W.HWND,C.c_void_p,C.c_uint]),(u.ReleaseDC,[W.HWND,C.c_void_p])): f.argtypes=q
    s=u.GetDC(None); d=g.CreateCompatibleDC(s); b=g.CreateCompatibleBitmap(s,w,t); g.SelectObject(d,b); u.PrintWindow(h,d,2); bi=(C.c_uint32*10)(40,w,C.c_uint32(-t).value,1|32<<16,0,0,0,0,0,0); buf=C.create_string_buffer(w*t*4); g.GetDIBits(d,b,0,t,buf,bi,0); Image.frombuffer('RGB',(w,t),buf,'raw','BGRX',0,1).save(os.path.join(fotos,n+'.png')); g.DeleteDC(d); g.DeleteObject(b); u.ReleaseDC(None,s)
def liga(*x):
    s=subprocess.STARTUPINFO(); return subprocess.Popen([exe,'-instance',INST,'-config',ini,*x],cwd=prog)
class CDS(C.Structure): _fields_=[('d',C.c_size_t),('n',W.DWORD),('p',C.c_void_p)]
got=[]; PROC=C.WINFUNCTYPE(C.c_ssize_t,W.HWND,W.UINT,C.c_size_t,C.c_ssize_t); u.DefWindowProcW.argtypes=[W.HWND,W.UINT,C.c_size_t,C.c_ssize_t]; u.DefWindowProcW.restype=C.c_ssize_t
@PROC
def pr(h,m,w,l):
    if m==0x4a: c=C.cast(l,C.POINTER(CDS))[0]; got.append(C.string_at(c.p,c.n)); return 1
    return u.DefWindowProcW(h,m,w,l)
class WC(C.Structure): _fields_=[('s',W.UINT),('p',PROC),('a',C.c_int),('b',C.c_int),('i',C.c_void_p),('ic',C.c_void_p),('cu',C.c_void_p),('br',C.c_void_p),('mn',W.LPCWSTR),('cn',W.LPCWSTR)]
wc=WC(); wc.p=pr; wc.cn='evrea_teste'; u.RegisterClassW(C.byref(wc)); u.CreateWindowExW.restype=W.HWND; u.CreateWindowExW.argtypes=[W.DWORD,W.LPCWSTR,W.LPCWSTR,W.DWORD]+[C.c_int]*4+[W.HWND]+[C.c_void_p]*3
me=u.CreateWindowExW(0,'evrea_teste','',0,0,0,0,0,W.HWND(-3),None,None,None)
def ipc(app,s,fl=0,mx=0xffffffff,off=0,v2=0x7,sort=1,two=False,ansi=False):
    b=s.encode('mbcs')+b'\0' if ansi else s.encode('utf-16le')+b'\0\0'; hd=[me&0xffffffff,77,fl,off,mx]+([v2,sort] if two else []); d=b''.join(x.to_bytes(4,'little') for x in hd)+b; c=CDS({(0,1):1,(0,0):2,(1,1):17,(1,0):18}[(int(two),int(ansi))],len(d),C.cast(C.c_char_p(d),C.c_void_p)); got.clear(); r=sm(app,0x4a,me,C.addressof(c)); return (r,got[0] if got else None)
def arv():
    o=[(raiz,True)]
    for d,ds,fs in os.walk(raiz): o+=[(os.path.join(d,x),True) for x in ds]+[(os.path.join(d,x),False) for x in fs]
    return o
def dlgs(tit=None):
    L=[]
    @C.WINFUNCTYPE(C.c_int,W.HWND,C.c_ssize_t)
    def e(x,_):
        pid=W.DWORD(); u.GetWindowThreadProcessId(x,C.byref(pid))
        if pid.value==p.pid and cls(x) in('#32770','EVERYTHING_HELP'):
            b=C.create_unicode_buffer(200); u.GetWindowTextW(x,b,200)
            if not tit or b.value==tit: L.append(x)
        return 1
    u.EnumWindows(e,0); return L
p=liga(); fim=[]
try:
    h=jan(); ok('janela principal',h); app=jan('EVERYTHING_TASKBAR_NOTIFICATION_(%s)'%INST)
    f={cls(x):x for x in filhos(h)}; lista,ed,st=f['SysListView32'],f['Edit'],f['msctls_statusbar32']; tot=len(arv())
    def cont(q,e=None,t=6):
        b=C.create_unicode_buffer(q); sm(ed,12,0,C.cast(b,C.c_void_p).value); z=time.time()+t; n=None
        while time.time()<z:
            n=sm(lista,0x1004)
            if n==e: break
            time.sleep(.05)
        return n
    ok('total de itens',cont('',tot)==tot,(sm(lista,0x1004),tot)); time.sleep(.3)
    adm=' [Administrator]' if cfg['ver']==15 and C.windll.shell32.IsUserAnAdmin() else ''; ok('titulo vazio',txt(h) in('Everything ('+INST+')'+adm,'Everything'+adm),txt(h)); foto(h,'principal'); print('     titulo:',txt(h),'| status:',repr(txt(st)))
    N=lambda f:sum(1 for x,d in arv() if f(os.path.basename(x) if x!=raiz else x,d))
    import unicodedata
    fo=lambda s:''.join(c for c in unicodedata.normalize('NFD',s.lower()) if not unicodedata.combining(c))
    for q,fn in {'"relatório final"':lambda n,d:'relatorio final' in fo(n),'*.txt':lambda n,d:n.lower().endswith('.txt'),'ext:pdf':lambda n,d:not d and n.lower().endswith('.pdf'),'folder:':lambda n,d:d,'file: casa !final':lambda n,d:not d and 'casa' in fo(n) and 'final' not in fo(n),'case:README':lambda n,d:'README' in n,'alfa|beta .exe':lambda n,d:('alfa' in fo(n) or 'beta' in fo(n)) and '.exe' in fo(n),'zz_nada_zz':lambda n,d:False}.items():
        e=N(fn); g=cont(q,e); ok('busca na janela: '+q,g==e,(g,e))
    cont('"relatório final"'); time.sleep(.2); foto(h,'busca'); ok('titulo com busca',txt(h).startswith('"relatório final" - '),txt(h))
    cont('')
    novo=os.path.join(raiz,'criado agora.tmp'); open(novo,'w').write('x'); ok('monitor: criacao',cont('criado agora',1)==1); os.rename(novo,novo[:-3]+'ren'); ok('monitor: renomear',cont('agora.ren',1)==1 and cont('agora.tmp',0)==0); os.remove(novo[:-3]+'ren'); ok('monitor: exclusao',cont('criado agora',0)==0)
    v=[sm(app,0x400,k) for k in range(4)]; r,b=ipc(app,'*.txt')
    if lite: ok('Lite: so a versao responde, como no original; busca por IPC nao',b is None and not r and v==[1,4,1,1032],(r,v))
    else:
        ok('IPC versao',v==([1,4,1,1032] if cfg['ver']==14 else [1,5,0,1424]),v); e=N(lambda n,d:n.lower().endswith('.txt')); i=lambda b,o:int.from_bytes(b[o:o+4],'little')
        ok('IPC QUERYW',b and i(b,8)==e and i(b,20)==e,b and i(b,8)); s=lambda b,o:b[o:].decode('utf-16le','replace').split('\0')[0]; nomes=sorted(s(b,i(b,28+12*k+4)) for k in range(e)); ok('IPC nomes',nomes==sorted(os.path.basename(x) for x,d in arv() if x.lower().endswith('.txt')))
        # pedacos do nome (inicio, meio e fim): a busca por IPC nao pode exigir palavra inteira
        import unicodedata; lisa=lambda n:''.join(c for c in unicodedata.normalize('NFD',n.lower()) if not unicodedata.combining(c)) # a busca padrao ignora acentos
        ped=sorted({p for x,d in arv() if not d for t in [os.path.splitext(os.path.basename(x))[0].lower()] if t.isascii() and t.isalnum() and len(t)>4 for p in (t[:-1],t[1:],t[1:-1])})[:24]; er=[(t,i(b,8),N(lambda n,d:t in lisa(n))) for t in ped for r,b in [ipc(app,t)] if not b or i(b,8)!=N(lambda n,d:t in lisa(n))]; ok('IPC pedacos do nome',len(ped)>5 and not er,(len(ped),er[:4]))
        r,b=ipc(app,'*.txt',ansi=True); ok('IPC QUERYA',b and i(b,8)==e); r,b=ipc(app,'ext:pdf',two=True,v2=0x57,sort=6,mx=5); ok('IPC QUERY2W',b and i(b,4)==min(5,i(b,0)) and i(b,12)==0x57); tm=[]
        for k in range(min(5,i(b,0))):
            o=i(b,20+8*k+4)
            for _ in range(3): o+=4+2*i(b,o)+2
            tm.append(int.from_bytes(b[o:o+8],'little'))
        ok('IPC ordem por tamanho desc',tm==sorted(tm,reverse=True) and tm and tm[0]==max(os.path.getsize(x) for x,d in arv() if x.lower().endswith('.pdf')),tm)
    q=liga('-s','kiwi casa'); q.wait(10); time.sleep(.5); hs=[]
    @C.WINFUNCTYPE(C.c_int,W.HWND,C.c_ssize_t)
    def en(x,_):
        if cls(x)=='EVERYTHING_(%s)'%INST and u.IsWindowVisible(x): hs.append(txt(x))
        return 1
    u.EnumWindows(en,0); ok('segunda execucao repassa -s',any(x.startswith('kiwi casa') for x in hs),hs)
    if net:
        g=lambda x,**k:urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:%d/%s'%(PH,x),**k),timeout=5)
        x=g('?search=ext:pdf'); t=x.read().decode(); e=N(lambda n,d:not d and n.lower().endswith('.pdf')); ok('HTTP busca',x.headers['Server']=='Everything HTTP Server' and t.count('class="trdata')==min(32,e) and '%d results'%e in t.replace(',',''),t[:200])
        if fotos: open(os.path.join(fotos,'http_busca.html'),'w',encoding='utf8').write(t)
        j=json.loads(g('?search=*.txt&json=1&path_column=1&size_column=1&date_modified_column=1').read()); e=N(lambda n,d:n.lower().endswith('.txt')); ok('HTTP JSON',j['totalResults']==e==len(j['results']) and all(os.path.getsize(os.path.join(z['path'],z['name']))==int(z['size']) for z in j['results']))
        from urllib.parse import quote
        er=[(t,k) for t in ped for k in [json.loads(g('?search=%s&json=1'%t).read())['totalResults']] if k!=N(lambda n,d:t in lisa(n))]; ok('HTTP pedacos do nome',not er,er[:4])
        big=[x for x,d in arv() if not d and 2000<os.path.getsize(x)<200000 and x.endswith('.txt')][0]; ur=quote(big.replace('\\','/')); d=open(big,'rb').read(); ok('HTTP download',g(ur).read()==d); y=g(ur,headers={'Range':'bytes=100-299'}); ok('HTTP range',y.status==206 and y.read()==d[100:300] and y.headers['Content-Range']=='bytes 100-299/%d'%len(d))
        for n,(c,z) in {'main.css':('text/css',103),'favicon.ico':('image/x-icon',110),'folder.gif':('image/gif',106)}.items(): y=g(n); ok('HTTP '+n,y.headers['Content-Type']==c and y.read()==open(os.path.join(package.FILES,'res','rcdata%d.bin'%z),'rb').read())
        def cod(x):
            try: return g(x).status
            except urllib.error.HTTPError as er: return er.code
        ok('HTTP 404 fora do indice',cod('C:/Windows/win.ini')==404 and cod('../../x')==404); ok('HTTP indice de pasta',b'Index of' in g(quote(raiz.replace('\\','/'))).read())
        F=ftplib.FTP(); F.encoding='utf8'; F.connect('127.0.0.1',PF,5)
        try: F.login('teste','errada'); ok('FTP senha errada',0)
        except ftplib.error_perm as er: ok('FTP senha errada',str(er)=='530 Login or password incorrect!',er)
        ok('FTP login',F.login('teste','segredo')=='230 Logged on.'); F.cwd('/'+raiz.replace('\\','/')); ok('FTP lista',sorted(F.nlst())==sorted(os.listdir(raiz))); o=[]; F.retrbinary('RETR /'+big.replace('\\','/'),o.append); ok('FTP RETR',b''.join(o)==d); F.sendcmd('EVERYTHING SEARCH ext:pdf'); F.sendcmd('EVERYTHING PATH_COLUMN 1'); F.sendcmd('EVERYTHING SORT NAME_ASCENDING'); F.putcmd('EVERYTHING QUERY'); l=[]
        while not l or not l[-1].startswith('200 End'): l.append(F.getline())
        e=N(lambda n,d:not d and n.lower().endswith('.pdf')); ok('ETP QUERY',l[0]=='200-Query results' and l[1]==' RESULT_COUNT %d'%e and sum(x.startswith(' FILE ') for x in l)==e and sum(x.startswith(' PATH ') for x in l)==e,l[:4]); F.quit()
    sm(h,0x111,0x9c8a) if 0 else u.PostMessageW(h,0x111,0x9c8a,0); d=None; z=time.time()+5
    while time.time()<z and not d: d=(dlgs(('Everything Options' if cfg['ver']==14 else 'Options - Everything (%s)'%INST))+[None])[0]; time.sleep(.05)
    ok('dialogo Opcoes',d)
    if d:
        tv=next(x for x in filhos(d) if cls(x)=='SysTreeView32'); n=sm(tv,0x1105); ok('paginas de Opcoes',n==(22 if cfg['ver']==15 else 18 if net else 16),n); it=sm(tv,0x110a,0,0); vis=[]
        for k in range(n):
            if not it: break
            sm(tv,0x110b,9,it); time.sleep(.3); vis.append(sum(1 for x in filhos(d) if u.IsWindowVisible(x))); foto(d,'opcoes_%02d'%k); it=sm(tv,0x110a,6,it)
        ok('paginas com controles',len(vis)==n and min(vis)>6,vis); u.PostMessageW(d,0x111,2,0); time.sleep(.3)
    for c,nm in ((0x9c93,'sobre'),(0x9c94,'ajuda_busca')):
        u.PostMessageW(h,0x111,c,0); time.sleep(.6); L=dlgs(); ok('dialogo '+nm,L)
        for x in L: foto(x,nm); u.PostMessageW(x,0x10,0,0)
        time.sleep(.3)
    # comandos da caixa de busca (FUN_004d38e0) e Home (FUN_004cc830)
    def cmdo(q,e=None,t=4):
        b=C.create_unicode_buffer(q); sm(ed,12,0,C.cast(b,C.c_void_p).value); u.PostMessageW(ed,0x100,13,0); z=time.time()+t; v=''
        while time.time()<z:
            v=txt(st)
            if v==e: break
            time.sleep(.05)
        return v
    cs=os.path.join(os.path.dirname(ini),'copia.ini')
    for q,e in (('/monitor_pause','monitors paused.'),('/size_format','size_format=2'),('/size_format=1','size_format=1'),('/size_format 2','size_format=2'),('/config_save '+cs,'Config saved'),('/config_load '+cs,'Config loaded'),('/config_load '+cs+'x','Error 2: Failed to load config '+cs+'x')): v=cmdo(q,e); ok('comando '+q.split(' ')[0]+(q[12:] if q.startswith('/size') else ''),v==e,(v,e))
    novo=os.path.join(raiz,'pausado.tmp'); open(novo,'w').write('x'); time.sleep(.6); ok('monitor pausado ignora arquivo novo',cont('pausado.tmp',0,1)==0); v=cmdo('/monitor_resume','monitors resumed.'); ok('comando /monitor_resume',v=='monitors resumed.',v); os.remove(novo)
    v=cmdo('/ZZZ',None,.5); ok('comando inexistente vira busca',sm(lista,0x1004)==0 and '=' not in v,v)
    cmdo('/match_case=1','match_case=1'); cmdo('/home_match_case=1','home_match_case=1'); cmdo('about:home',None,.4); e=N(lambda n,d:'Casa' in n); e2=N(lambda n,d:'casa' in fo(n)); g=cont('case:Casa',e); ok('Home aplica match_case fixo',cont('Casa',g)==g and txt(ed)=='Casa',(g,e2)); cmdo('/match_case=0','match_case=0'); cmdo('about:home',None,.4); g=cont('casa',e2); ok('Home desfaz match_case',g==e2,(g,e2)); cmdo('/home_match_case=0','home_match_case=0')
    cmdo('/command 40083',None,.6); L=dlgs(); ok('comando /command 40083 abre Sobre',len(L)==1,len(L))
    for x in L: u.PostMessageW(x,0x10,0,0)
    time.sleep(.3); cont('')
    ta=time.time(); liga('-quit').wait(10); p.wait(15); ok('sair com -quit',p.returncode==0,p.returncode); s=open(ini,encoding='utf-8-sig').read(); ok('ini gravado',('folders="%s"'%raiz.replace('\\','\\\\') if cfg['ver']==14 else 'folders=%s\n'%raiz) in s and 'auto_include_fixed_volumes=0' in s and s.startswith('; Please make sure Everything is not running before modifying this file.\n[Everything]'),s[:200])
    ok('banco gravado',any(x.endswith('.db') for x in os.listdir(os.path.dirname(ini))),os.listdir(os.path.dirname(ini)))
    p=liga('-s','casa'); h=jan(); f={cls(x):x for x in filhos(h)}; lista,ed=f['SysListView32'],f['Edit']; e=N(lambda n,d:'casa' in fo(n)); z=time.time()+5
    while time.time()<z and sm(lista,0x1004)!=e: time.sleep(.05)
    ok('reabre pelo banco com -s',sm(lista,0x1004)==e,(sm(lista,0x1004),e)); liga('-quit').wait(10); p.wait(15); s2=open(ini,encoding='utf-8-sig').read(); ok('ini estavel na segunda gravacao',[l for l in s.splitlines() if not l.startswith('window_')]==[l for l in s2.splitlines() if not l.startswith('window_')],[x for x in zip(s.splitlines(),s2.splitlines()) if x[0]!=x[1]][:3])
    p=liga(); h=jan(); f={cls(x):x for x in filhos(h)}; ed=f['Edit']; time.sleep(.3); b=C.create_unicode_buffer('/restart'); sm(ed,12,0,C.cast(b,C.c_void_p).value); u.PostMessageW(ed,0x100,13,0); p.wait(15); time.sleep(.5); h2=jan(); pid=W.DWORD(); u.GetWindowThreadProcessId(h2,C.byref(pid)); ok('comando /restart',h2 and pid.value!=p.pid,(p.pid,pid.value)); f={cls(x):x for x in filhos(h2)}; b=C.create_unicode_buffer('/quit'); sm(f['Edit'],12,0,C.cast(b,C.c_void_p).value); u.PostMessageW(f['Edit'],0x100,13,0); z=time.time()+10
    while time.time()<z and u.IsWindow(h2): time.sleep(.05)
    ok('comando /quit',not u.IsWindow(h2)); time.sleep(.3)
    ef=os.path.join(tmp,'lista.efu'); q=liga('-create-file-list',ef,raiz); q.wait(15); L=list(csv.reader(open(ef,encoding='utf-8-sig',newline=''))); ok('create-file-list',L[0]==['Filename','Size','Date Modified','Date Created','Attributes'] and sorted(x[0] for x in L[1:]) in ((sorted(x+'\\'*d for x,d in arv()),) if package.cfg['ver']==15 else (sorted(x for x,d in arv()),sorted(x for x,d in arv() if x!=raiz))) and all(int(x[1])==os.path.getsize(x[0]) for x in L[1:] if not int(x[4])&16),L[:3])
except Exception as er: import traceback; ok('execucao',0,traceback.format_exc()[-300:]); 
finally:
    if p.poll() is None: p.kill()
    p.wait(); time.sleep(.2); dados.limpa(tmp)
b=sum(not x[1] for x in res); print('%s aplicativo %s: %d casos, %d divergencias'%(cfg['nome'],Q,len(res),b)); package.save('app_%s.json'%Q,res); sys.exit(b>0)
