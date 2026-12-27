#!/usr/bin/env python3
"""Plug-ins of 1.5: the same DLLs in the original program and in this one, answers compared byte by byte.
python test_plugins.py --exe <Everything.exe> --original <Everything.exe> --plugins <folder with the DLLs> [http] [etp] [server]
Isolated instances, synthetic files, servers bound to 127.0.0.1 on free ports."""
import os,sys,time,socket,tempfile,ftplib,re,base64
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T); import dataset as dados,package
a=sys.argv[1:]; opt=lambda k,d=None:a[a.index(k)+1] if k in a else d
import side_by_side as L
DLL=os.path.abspath(opt('--plugins')); DLL2=os.path.abspath(opt('--plugins2',DLL)); exe=os.path.abspath(opt('--exe') or package.binary('Everything.exe')); orig=package.original()
which=[x for x in('http','etp','server') if x in a] or ['http','etp','server']
def port():
    s=socket.socket(); s.bind(('127.0.0.1',0)); p=s.getsockname()[1]; s.close(); return p
tmp=tempfile.mkdtemp(prefix='evplug_'); raiz=os.path.join(tmp,'dados'); dados.cria(raiz,'A'); lng=package.LNG
HTTP='enabled=1\nport=%d\nbindings=127.0.0.1\nlogging_enabled=1\nlog_file_name=http.log\nallow_file_download=1\nshow_drive_label=1\nitems_per_page=32\n'
ETP='enabled=1\nport=%d\nbindings=127.0.0.1\nlogging_enabled=1\nlog_file_name=etp.log\nusername=u\npassword=p\nwelcome_message=Welcome!\nallow_file_download=1\n'
SRV='enabled=1\nport=%d\nbindings=127.0.0.1\nusers="u","r","m"\npassword="p","senha \\"x\\"",""\ninclude_only_path="","%s","%s;%s"\ninclude_only_mount="","Z:\\\\Compartilhado",""\n'
bad=[]; done=0
def ck(n,x,y):
    global done; done+=1
    if x!=y:
        bad.append(n); i=next((i for i,(p,q) in enumerate(zip(x,y)) if p!=q),min(len(x),len(y))); print('DIFF',n,len(x),len(y),'\n   original',repr(x[max(0,i-60):i+100]),'\n   this    ',repr(y[max(0,i-60):i+100]))
class Side(L.Ev):
    def __init__(s,x,nome,dll):
        import shutil; d=os.path.join(tmp,nome); os.makedirs(os.path.join(d,'Plugins')); s.ph,s.pe,s.ps=port(),port(),port()
        for f in os.listdir(dll):
            if f.lower().endswith('.dll') and (('http' in f and 'http' in which) or ('etp' in f and 'etp' in which) or ('everything_server' in f and 'server' in which)): shutil.copy(os.path.join(dll,f),os.path.join(d,'Plugins'))
        t='; Please make sure Everything is not running before modifying this file.\n[etp_server64.dll]\n'+ETP%s.pe+'[http_server64.dll]\n'+HTTP%s.ph
        c=lambda x:'\\"'+x.replace('\\','\\\\\\\\')+'\\"'; t+='[everything_server64.dll]\n'+SRV%(s.ps,c(raiz+'\\Fotos'),c(raiz+'\\Documentos'),c(raiz+'\\projeto x'))
        s.pini=os.path.join(d,'Plugins-REA_%s_%d.ini'%(nome,os.getpid())); open(s.pini,'w',encoding='utf8',newline='\r\n').write(t)
        super().__init__(x,tmp,raiz,nome,'app_data=0\nindex_folder_size=1\nindex_date_created=1\nindex_date_accessed=0\nindex_attributes=1\n',lng=lng)
    def norm(s,b): return b.replace(b'REA_'+os.path.basename(s.dir).encode(),b'REA_X').replace(str(s.ph).encode(),b'<PORT>').replace(str(s.pe).encode(),b'<PORT>').replace(str(s.ps).encode(),b'<PORT>')
    def http(s,path,hd=b'',met=b'GET'):
        c=socket.create_connection(('127.0.0.1',s.ph),5); c.settimeout(8); c.sendall(met+b' '+path+b' HTTP/1.1\r\nHost: x\r\nConnection: close\r\n'+hd+b'\r\n'); r=b''
        try:
            while True:
                k=c.recv(65536)
                if not k: break
                r+=k
                m=re.search(rb'Content-Length: (\d+)\r\n',r,re.I); e=r.find(b'\r\n\r\n')
                if m and e>=0 and len(r)>=e+4+int(m[1]): break
        except socket.timeout: r+=b'<TIMEOUT>'
        c.close(); return re.sub(rb'(?i)(Date: )[^\r]*',rb'\1X',s.norm(r))
O=N=None
try:
    O=Side(orig,'orig',DLL); N=Side(exe,'novo',DLL2)
    for s in(O,N):
        z=time.time()+20
        while time.time()<z and not s.n(): time.sleep(.1)
    print('items',O.n(),N.n()); time.sleep(.5)
    if 'http' in which:
        from urllib.parse import quote
        q=['/','/?s=alfa','/?s=casa%20sort:size&j=1','/?s=casa%20sort:path&sort=size&ascending=0&j=1','/?s=sizedupe:&sort=name&j=1','/?search=ext:pdf','/?s=beta&sort=size&ascending=0','/?s=&sort=date_modified&ascending=1','/?s=gama&o=5&c=7','/?s=alfa&j=1','/?s=alfa&json=1&path_column=1&size_column=1&date_modified_column=1&date_created_column=1&attributes_column=1',
           '/?s=folder:&j=1&path_column=1&size_column=1','/?s=%C3%A7%C3%A3o','/?s=ALFA&case=1&j=1','/?s=nota&wholeword=1','/?s=Fotos&path=1&j=1','/?s=%5Ealfa.*pdf$&regex=1&j=1','/?s=relatorio&diacritics=1&j=1','/?s=zzzzqqq','/?s=zzzzqqq&j=1','/?s=%3Cb%3E%22%26','/?s=alfa&sort=path&j=1','/?s=alfa&sort=extension&j=1&ascending=0','/?s=alfa&sort=name&ascending=0&o=3&count=4&j=1',
           '/nada','/main.css','/Everything.gif','/folder.gif','/file.gif','/updir.gif','/up.gif','/down.gif','/favicon.ico']
        u=raiz.replace('\\','/'); e=lambda p:('/'+quote(p,safe='/:')); q+=[e(u),e(u+'/'),e(u+'/Fotos'),e(u+'/Fotos?sort=size&ascending=1').replace('%3F','?').replace('%3D','=').replace('%26','&'),e(u+'/Documentos/Antigos'),e(u+'/conteudo utf8.txt'),e(u+'/Fotos/paisagem.png'),e(u+'/inexistente.txt'),e(u+'/projeto x/vazia'),e(u[:2]),e(u[:3])]
        for x in q: ck('http '+x[-70:],O.http(x.encode()),N.http(x.encode()))
        f=e(u+'/conteudo ansi.txt').encode(); ck('http range',O.http(f,b'Range: bytes=3-9\r\n'),N.http(f,b'Range: bytes=3-9\r\n')); ck('http HEAD',O.http(f,b'','HEAD'.encode()),N.http(f,b'',b'HEAD')); ck('http POST',O.http(b'/',b'',b'POST'),N.http(b'/',b'',b'POST'))
    if 'etp' in which:
        def talk(s):
            c=socket.create_connection(('127.0.0.1',s.pe),5); c.settimeout(5); f=c.makefile('rb'); out=[]
            def rd():
                r=b''
                while True:
                    l=f.readline(); r+=l
                    if not l or re.match(rb'\d\d\d ',l): return s.norm(r)
            def cmd(x): c.sendall(x.encode()+b'\r\n'); r=rd(); out.append((x,r)); return r
            def data(x):
                r=cmd('PASV'); m=re.search(rb'\((\d+),(\d+),(\d+),(\d+),(\d+),(\d+)\)',r)
                if not m: out.append((x,r)); return
                out.pop(); out.append(('PASV',b'ok')); d=socket.create_connection(('127.0.0.1',int(m[5])*256+int(m[6])),5); d.settimeout(5); c.sendall(x.encode()+b'\r\n'); r=rd(); b=b''
                try:
                    while True:
                        k=d.recv(65536)
                        if not k: break
                        b+=k
                except socket.timeout: b+=b'<TIMEOUT>'
                d.close(); out.append((x,r+b)); r[:1]==b'1' and out.append((x+' end',rd()))
            out.append(('hello',rd()))
            for x in('SYST','USER u','PASS wrong','USER u','PASS p','FEAT','PWD','TYPE I','SYST','NOOP','OPTS UTF8 ON','XYZZY','CWD /nada'): cmd(x)
            r='/'+raiz.replace('\\','/'); data('LIST'); cmd('CWD '+r); cmd('PWD'); data('LIST'); data('NLST'); data('MLSD'); cmd('CWD Fotos'); data('LIST'); cmd('CDUP'); cmd('PWD'); cmd('SIZE conteudo ansi.txt'); cmd('MDTM conteudo ansi.txt'); data('RETR conteudo ansi.txt'); cmd('REST 5'); data('RETR conteudo ansi.txt'); cmd('MLST conteudo ansi.txt')
            cmd('EVERYTHING HELP')
            for k in('CASE 0','WHOLE_WORD 0','PATH 0','DIACRITICS 0','REGEX 0','SEARCH alfa','OFFSET 0','COUNT 20','SORT size','ASCENDING 1','SIZE_COLUMN 1','DATE_MODIFIED_COLUMN 1','DATE_CREATED_COLUMN 1','ATTRIBUTES_COLUMN 1','PATH_COLUMN 1','FILE_LIST_FILENAME_COLUMN 1'): cmd('EVERYTHING '+k)
            cmd('EVERYTHING QUERY'); cmd('EVERYTHING SORT name'); cmd('EVERYTHING ASCENDING 0'); cmd('EVERYTHING QUERY'); cmd('EVERYTHING SEARCH ext:pdf'); cmd('EVERYTHING FILTER_SEARCH nota'); cmd('EVERYTHING QUERY'); cmd('EVERYTHING REGEX 1'); cmd('EVERYTHING FILTER_SEARCH '); cmd('EVERYTHING SEARCH ^beta.*1'); cmd('EVERYTHING OFFSET 2'); cmd('EVERYTHING COUNT 3'); cmd('EVERYTHING QUERY'); cmd('QUIT'); return out
        x,y=talk(O),talk(N)
        for (n,p),(m,r) in zip(x,y): ck('etp '+n,p,r)
        if '-v' in a:
            for n,p in x: print(n,p[:300])
    if 'server' in which:
        import server_client as K
        def base(s):
            o={}
            for n,(us,pw) in enumerate(((b'u',b'errada'),(b'x',b'p'),(b'u',b'p'),(b'R',b'senha "x"'),(b'm',b''))):
                try: c=K.Client(s.ps,us,pw); o['login %d'%n]=c.msg()
                except K.Closed: o['login %d'%n]='closed'; continue
                c.ask(4); o['state %d'%n]=c.msg(); c.ask(9); o['other %d'%n]=c.msg(); b=c.snapshot(); x=K.snapshot(b); c.close(); o['snapshot %d'%n]=(x[0],x[3],x[4],len(b)); s.snap=getattr(s,'snap',{}); s.snap[n]=x
            c=K.Client(s.ps,b'u',b'p'); c.msg(); c.journal(1,s.snap[2][1],s.snap[2][2]); o['journal wrong hash']=c.msg(); c.journal(0,s.snap[2][1]+1,0); o['journal wrong id']=c.msg(); c.close(); return o
        x,y=base(O),base(N)
        for k in x:
            p,r=x[k],y.get(k)
            if k.startswith('snapshot') and r: ck('server '+k+' hash',[p[0]],[r[0]]); ck('server '+k+' folders',p[1],r[1]); ck('server '+k+' files',p[2],r[2]); ck('server '+k+' bytes',[p[3]],[r[3]])
            else: ck('server '+k,[p],[r])
        J={}
        for s in(O,N):
            for n,us,pw in((2,b'u',b'p'),(3,b'r',b'senha "x"'),(4,b'm',b'')): c=K.Client(s.ps,us,pw); c.msg(); c.journal(s.snap[n][0],s.snap[n][1],s.snap[n][2]); J[s,n]=c
        w=lambda f,t='x':open(os.path.join(raiz,f),'w').write(t); m=lambda p,q:os.rename(os.path.join(raiz,p),os.path.join(raiz,q)); z=lambda:time.sleep(1.3)
        w('Fotos/nova.txt'); z(); w('Fotos/nova.txt','mais texto'); z(); m('Fotos/nova.txt','Fotos/outra.txt'); z(); os.mkdir(os.path.join(raiz,'Fotos','pasta nova')); z(); m('Fotos/pasta nova','Fotos/pasta 2'); z(); m('Fotos/outra.txt','Documentos/outra.txt'); z(); m('Fotos/pasta 2','projeto x/pasta 2'); z(); os.remove(os.path.join(raiz,'Documentos','outra.txt')); z(); os.rmdir(os.path.join(raiz,'projeto x','pasta 2')); time.sleep(1.5)
        for n in(2,3,4):
            q=[]
            for s in(O,N):
                c=J[s,n]; c.c.settimeout(1.5); b=b''; t=[]
                try:
                    while True: k,d=c.msg(); t.append(k); b+=d
                except (socket.timeout,K.Closed) as e: t=[*sorted(set(t)),type(e).__name__]
                R,rest=K.records(b); q.append((t,rest,R)); c.close()
            if '-v' in a:
                for v in q: print(n,v[0]); [print('   ',i) for i in v[2]]
            ck('server journal %d stream'%n,q[0][:2],q[1][:2])
            # the original groups the changes of a folder index once per second, so the records differ in number: what must be equal is the index that a client gets from them
            P=[K.replay(s.snap[n],v[2]) for s,v in zip((O,N),q)]; ck('server journal %d result'%n,*P); ck('server journal %d not empty'%n,[any(r[0] for r in q[0][2])],[True])
    for s in(O,N): L.u.PostMessageW(s.h,0x10,0,0) if False else None
finally:
    for s in(O,N):
        if s:
            try: s.fecha() if hasattr(s,'fecha') else s.p.kill()
            except Exception as x: print('close',x)
    time.sleep(.5)
    P=[]
    for s in(O,N):
        if s and os.path.exists(s.pini): P.append((s,open(s.pini,'rb').read()))
    if len(P)==2: ck('Plugins.ini',P[0][0].norm(P[0][1]),P[1][0].norm(P[1][1]))
    for f in('http.log','etp.log'):
        k=[os.path.join(s.dir,f) for s in(O,N) if s]
        if any(map(os.path.exists,k)): r=[re.sub(rb'\d+[-/]\d+[-/]\d+ \d+:\d+:\d+( [AP]M)?',b'<T>',s.norm(open(p,'rb').read())) if os.path.exists(p) else b'<missing>' for s,p in zip((O,N),k)]; ck(f,*[re.sub(rb'127\.0\.0\.1:\d+',b'<C>',re.sub(rb'[0-9a-f]{16}',b'<H>',x)) for x in r])
    if '--keep' in a: print(tmp)
    else: dados.limpa(tmp)
print('%d checks, %d different'%(done,len(bad)))
sys.exit(bool(bad))
