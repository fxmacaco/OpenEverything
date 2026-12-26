#!/usr/bin/env python3
"""Instalador: confere o pacote, percorre as telas e CANCELA antes de instalar. Com --zip confere so o ZIP, sem abrir janela.
Instalar, desinstalar, servico, atalhos e registro NAO sao executados aqui: sao conferidos no Windows Sandbox (mexeriam no Everything do usuario)."""
import os,sys,json,struct,bz2,subprocess,time,ctypes as C,tempfile,shutil,hashlib,re
from ctypes import wintypes as W
import pefile
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T); import package; cfg=package.cfg; B=package.BUILD; res=[]; fotos=package.RESULTS
PK={x.rsplit('.',1)[1]:os.path.join(package.PACKAGES,x) for x in {'1.4-x86':['OpenEverything-1.4.1.1032.x86-Setup.exe','OpenEverything-1.4.1.1032.x86.zip'],'1.4-x86-lite':['OpenEverything-1.4.1.1032.x86.Lite-Setup.exe'],'1.5-x64':['OpenEverything-1.5.0.1424b.x64-Setup.exe','OpenEverything-1.5.0.1424b.x64.zip']}[package.EDITION]}
def lng(i):
    '''texto i do Everything.lng original no idioma de interface do Windows'''
    b=rd(package.LNG); z,_=struct.unpack_from('<2I',b); x=bz2.decompress(b[8:8+z]); n,=struct.unpack_from('<I',x); p=4; L=[]
    for _ in range(n): a,o,t,l=struct.unpack_from('<HIIB',x,p); L.append((a,o,t)); p+=11+l
    ui=C.windll.kernel32.GetUserDefaultUILanguage(); a,o,t=([q for q in L if q[0]==ui] or [q for q in L if q[0]&1023==ui&1023])[0]; r=bz2.decompress(b[8+z+o:8+z+o+t]); q=8
    for _ in range(i): q+=4+struct.unpack_from('<I',r,q)[0]
    k,=struct.unpack_from('<I',r,q); return r[q+4:q+3+k].decode()
def ok(n,c,d=''): res.append((n,bool(c),str(d)[:300])); print('ok   ' if c else 'FALHA',n,'' if c else str(d)[:300])
rd=lambda p:open(p,'rb').read()
if '--zip' in sys.argv:
    import zipfile
    if 'zip' not in PK: sys.exit('this edition has no ZIP package')
    z=zipfile.ZipFile(PK['zip']); ok('ZIP: mesmos nomes e ordem do original',z.namelist()==['Everything.exe','Everything.lng'],z.namelist()); ok('ZIP: integridade',z.testzip() is None); ok('ZIP: lng',z.read('Everything.lng')==rd(package.LNG)); ok('ZIP: exe e o reconstruido',z.read('Everything.exe')==rd(os.path.join(B,'Everything.exe')))
else:
    s=PK['exe']; p=pefile.PE(s); pk=[p.get_data(l.data.struct.OffsetToData,l.data.struct.Size) for t in p.DIRECTORY_ENTRY_RESOURCE.entries if t.id==10 for e in t.directory.entries if e.id==107 for l in e.directory.entries][0]; o=8; it={}
    for _ in range(struct.unpack_from('<I',pk,4)[0]): a,b,c=struct.unpack_from('<3I',pk,o); o+=12; n=pk[o:o+a].decode(); o+=a; it[n]=bz2.decompress(pk[o:o+c]); o+=c; assert len(it[n])==b
    ok('pacote: exe reconstruido e lng',it['Everything.exe']==rd(os.path.join(B,'Everything.exe')) and it['Everything.lng']==rd(package.LNG),list(it))
    ok('pacote: arquivos',list(it)==(['Everything.exe','Everything.lng','Changes.txt','Uninstall.exe'] if cfg['ver']==14 else ['Everything.exe','Everything.lng']),list(it))
    u=C.windll.user32; tmp=lambda:{x for x in os.listdir(tempfile.gettempdir()) if re.fullmatch(r'(?i)(evr|ns|es)\w+\.tmp',x)}; antes=tmp()
    def txt(w): b=C.create_unicode_buffer(4000); u.SendMessageW(w,13,4000,b); return b.value
    def jans():
        o=[]
        @C.WINFUNCTYPE(C.c_int,W.HWND,C.c_ssize_t)
        def f(w,_):
            b=C.create_unicode_buffer(64); u.GetClassNameW(w,b,64)
            if b.value=='#32770' and u.IsWindowVisible(w) and 'Everything' in txt(w): o.append(w)
            return 1
        u.EnumWindows(f,0); return o
    def foto(h,n):
        from PIL import Image
        g=C.windll.gdi32; r=W.RECT(); u.GetWindowRect(h,C.byref(r)); w,t=r.right-r.left,r.bottom-r.top; V=C.c_void_p
        u.GetDC.restype=g.CreateCompatibleDC.restype=g.CreateCompatibleBitmap.restype=V; g.CreateCompatibleDC.argtypes=[V]; g.CreateCompatibleBitmap.argtypes=[V,C.c_int,C.c_int]; g.SelectObject.argtypes=[V,V]; g.GetDIBits.argtypes=[V,V,C.c_uint,C.c_uint,V,V,C.c_uint]; u.PrintWindow.argtypes=[W.HWND,V,C.c_uint]
        s=u.GetDC(None); d=g.CreateCompatibleDC(s); b=g.CreateCompatibleBitmap(s,w,t); g.SelectObject(d,b); u.PrintWindow(h,d,2); bi=(C.c_uint32*10)(40,w,C.c_uint32(-t).value,1|32<<16,0,0,0,0,0,0); buf=C.create_string_buffer(w*t*4); g.GetDIBits(d,b,0,t,buf,bi,0); Image.frombuffer('RGB',(w,t),buf,'raw','BGRX',0,1).save(os.path.join(fotos,'instalador_%d.png'%n))
    # percorre as telas e cancela na ultima antes de instalar: nada e gravado no sistema
    velhas=set(jans()); pr=subprocess.Popen([s]); tx=[]; TI=1037 if cfg['ver']==14 else 1001
    def nova(ant,lim=10):
        z=time.time()+lim
        while time.time()<z:
            L=[w for w in jans() if w not in velhas]
            if L:
                t=txt(u.GetDlgItem(L[0],TI)) if u.GetDlgItem(L[0],TI) else txt(L[0])
                if t and t!=ant: time.sleep(.3); return L[0],t
                if ant and tx.count(ant)==1 and u.GetDlgItem(L[0],TI) and (L[0],filho(L[0]))!=ult[0]: time.sleep(.3); return L[0],t
            time.sleep(.1)
        return None,None
    def filho(w): return tuple(k for k in (1015,1024,1200,1016,1034,1000) if u.GetDlgItem(w,k)),u.FindWindowExW(w,None,'#32770',None)
    ult=[None]; h,t=nova(None); ok('assistente abre',h); n=0
    while h and n<5:
        tx.append(t); foto(h,n); n+=1; ult[0]=(h,filho(h))
        if n==5: u.PostMessageW(h,0x111,2,0); break
        u.PostMessageW(h,0x111,1,0); h,t=nova(t)
    ok('cinco telas antes de instalar',n==5 and len(set(tx))>=4,tx)
    if cfg['ver']!=14: ok('titulos das telas',tx==['Select Language']+tx[1:] or tx[0]==lng(3571),tx)
    try: pr.wait(15); ok('cancelar encerra com codigo 1',pr.returncode==1,pr.returncode)
    except Exception: ok('cancelar encerra',0); [u.PostMessageW(w,0x10,0,0) for w in jans() if w not in velhas]
    time.sleep(1); ok('temporarios removidos',tmp()<=antes,tmp()-antes)
    # a instalacao em si (-install, servico, registro, desinstalacao) e conferida no Windows Sandbox (veja docs/verification.md)
b=sum(not x[1] for x in res); print('%s pacote: %d casos, %d divergencias'%(cfg['nome'],len(res),b)); package.save('package_%s.json'%('zip' if '--zip' in sys.argv else 'setup'),res); sys.exit(b>0)
