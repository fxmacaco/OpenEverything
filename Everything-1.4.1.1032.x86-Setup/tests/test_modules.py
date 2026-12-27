#!/usr/bin/env python3
"""Idiomas (.lng contra decodificador Python), leitor NTFS (imagem sintetica) e banco proprio. python test_modules.py"""
import os,sys,subprocess,struct,json,bz2,tempfile,shutil,random
T=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(T); sys.path.insert(0,T); import dataset as dados,package
cfg=package.cfg; E=package.binary('modules.exe'); res=[]
run=lambda *a:subprocess.run([E,*a],capture_output=True,timeout=50).stdout.decode('utf8','surrogatepass')
def ok(n,c,d=''): res.append((n,bool(c),str(d)[:300])); print('ok   ' if c else 'FALHA',n,'' if c else str(d)[:300])
# --- idiomas
ref=json.load(open(os.path.join(T,'lng_hash_%d.json'%cfg['ver']),encoding='utf8')); L=[l.split('|') for l in run('lang').splitlines()[1:]]
ok('quantidade de idiomas',len(L)==len(ref),(len(L),len(ref)))
for i,n,o,h,c in L: ok('idioma %s %s'%(i,n),o=='1' and ref.get(i)==h,(o,h,ref.get(i),c))
# --- NTFS sintetico (setor 512, cluster 4096, registro 1024), segundo a documentacao publica do formato
def attr(t,body,res_=True,name='',extra=b''):
    nm=name.encode('utf-16le'); off=24+(len(nm)+7&~7); ln=off+len(body)+7&~7; return (struct.pack('<IIBBHHHIHBB',t,ln,0,len(name),24,0,0,len(body),off,0,0)+nm.ljust(off-24,b'\0')+body).ljust(ln,b'\0')
def nonres(t,runs,size): 
    b=b''; prev=0
    for l,c in runs: b+=bytes([0x42])+struct.pack('<H',l)+struct.pack('<i',c-prev); prev=c
    b+=b'\0'; ln=64+len(b)+7&~7; n=sum(l for l,_ in runs); return (struct.pack('<IIBBHHHQQHHIQQQ',t,ln,1,0,64,0,0,0,n-1,64,0,0,n*4096,size,size)+b).ljust(ln,b'\0')
def fname(par,n,sz,dt,dc,fl,ns=1): return attr(0x30,struct.pack('<QQQQQQQII',par|(5<<48 if par==5 else 1<<48),dc,dt,dt,dt,(sz+4095)&~4095,sz,fl,0)+bytes([len(n.encode('utf-16le'))//2,ns])+n.encode('utf-16le'))
def rec(i,attrs,use=1,d=0,base=0):
    b=bytearray(1024); a=b''.join(attrs)+b'\xff\xff\xff\xff\0\0\0\0'; b[:48]=struct.pack('<4sHHQHHHHIIQHHI',b'FILE',48,3,0,5 if i==5 else 1,1,56,use|d*2,56+len(a),1024,base,9,0,i); b[56:56+len(a)]=a; usn=7; b[48:50]=struct.pack('<H',usn)
    for k in (1,2): b[48+2*k:50+2*k]=b[512*k-2:512*k]; b[512*k-2:512*k]=struct.pack('<H',usn)
    return bytes(b)
r=random.Random(5); D=133500000000000000; std=lambda dt,dc,at:attr(0x10,struct.pack('<QQQQIIIIIIQQ',dc,dt,dt,dt,at,0,0,0,0,0,0,0)); recs={}; esp={}
nm={5:''}; 
def cam(i):
    p=[]; 
    while i!=5: p.append(nome[i]); i=pai[i]
    return 'Z:'+''.join('\\'+x for x in reversed(p))
nome={};pai={}; ds=[5]
for i in range(24,900):
    if i%37==0: recs[i]=rec(i,[std(D,D,32),fname(5,'apagado %d.txt'%i,1,D,D,32)],use=0); continue
    d=r.random()<.2; p=r.choice(ds); n=r.choice(['relatório','CASA','日本','a b','x'])+' %d'%i+('' if d else r.choice(['.txt','.pdf',''])); dt,dc=D+r.randrange(10**15),D+r.randrange(10**15); sz=0 if d else r.choice([0,5,700,4096,123456,5*10**9]); at=0x10 if d else r.choice([0x20,0x21,0x22,0x26]); A=[std(dt,dc,at&0x27)]
    if i%5==0: A.append(fname(p,'RELAT~%d'%(i%9),0,D,D,at,2))
    A.append(fname(p,n,0,D,D,at|(0x10000000 if d else 0)))
    if not d: A.append(attr(0x80,b'z'*sz) if sz<600 else nonres(0x80,[(1,0)],sz)); 
    if not d and i%7==0: A.append(attr(0x80,b'fluxo',name='alt'))
    recs[i]=rec(i,A,d=d); nome[i]=n; pai[i]=p; ds+=[i]*d; esp[i]=(d,sz,dt,dc,at)
recs[5]=rec(5,[std(D,D,6),fname(5,'.',0,D,D,0x10000006,3)],d=1); M=1024; MF=[(150,4),(106,400)]
recs[0]=rec(0,[std(D,D,6),fname(5,'$MFT',M*1024,D,D,6,3),nonres(0x80,MF,M*1024)]); mft=b''.join(recs.get(i) or rec(i,[],use=0) for i in range(M))
img=bytearray(4096*520); img[:90]=b'\xebR\x90NTFS    '+struct.pack('<HBHBHHBHHHII',512,8,0,0,0,0,0xf8,0,63,255,0,0)+struct.pack('<IQQQbxxxbxxxQI',0x800080,520*8,4,2,-10,1,0x1234,0); o=0
for l,c in MF: img[c*4096:(c+l)*4096]=mft[o:o+l*4096]; o+=l*4096
tmp=tempfile.mkdtemp(); f=os.path.join(tmp,'v.img'); open(f,'wb').write(img); got={}
S=run('ntfs',f).splitlines()
for l in S[1:]: k,p,s,dm,dc,at=l.split('|'); got[p]=(k=='0',int(s),int(dm),int(dc),int(at))
want={cam(i):v for i,v in esp.items()}; g={p:v for p,v in got.items() if p!='Z:' and '$MFT' not in p}
ok('NTFS: nomes e pastas (%d)'%len(want),set(g)==set(want),(S[:1],len(g),list(set(want)-set(g))[:3],list(set(g)-set(want))[:3])); ok('NTFS: tamanhos',all(g.get(p,(0,-1))[1]==v[1] for p,v in want.items()),[(p,g.get(p),v) for p,v in want.items() if g.get(p,(0,-1))[1]!=v[1]][:2]); ok('NTFS: datas',all(g.get(p,(0,)*5)[2:4]==v[2:4] for p,v in want.items()),[(p,g.get(p),v) for p,v in want.items() if g.get(p,(0,)*5)[2:4]!=v[2:4]][:2]); ok('NTFS: excluidos ausentes',not any('apagado' in p for p in got))
# --- servico: protocolo por um pipe de teste, com a mesma imagem NTFS
import time
pn=r'\\.\pipe\REA_teste_%d'%os.getpid(); sv=subprocess.Popen([E,'svc',pn],env=dict(os.environ,EV_IMAGEM=f)); z=time.time()+10; q=None
while q is None and time.time()<z:
    try: q=open(pn,'r+b',buffering=0)
    except OSError: time.sleep(.05)
def pede(c,d=b''):
    q.write(struct.pack('<II',len(d)+8,c)+d); n,t=struct.unpack('<II',q.read(8)); b=b''
    while len(b)<n-8: b+=q.read(n-8-len(b))
    return t,b
ok('servico: versao 8',pede(0)==(0,struct.pack('<I',8))); ok('servico: recusa caminho que nao e volume',pede(1,b'C:\\Windows\\a.txt\0')==(5,struct.pack('<I',5))); ok('servico: abre volume',pede(1,b'\\\\.\\Z:\0')==(0,b'')); i=pede(0x13); ok('servico: dados do volume',i[0]==0 and struct.unpack('<QQIII',i[1][:28])==(4,0x1234,4096,1024,512),i); ok('servico: percorre',pede(0x14,struct.pack('<I',31))==(0,b'')); R_=[]
while True:
    t,b=pede(0x15)
    if t: break
    p=0
    while p<len(b): R_.append(struct.unpack('<QQQQQQI',b[p:p+52])+(b[p+53:p+53+b[p+52]*2].decode('utf-16le'),)); p+=53+b[p+52]*2
w={(i,nome[i]):(pai[i],v[1],v[2],v[3]) for i,v in esp.items()}; g2={(x[0]&0xffffffff,x[7]):(x[1]&0xffffffff,x[2],x[3],x[4]) for x in R_ if (x[0]&0xffffffff)>=24}
ok('servico: registros (%d)'%len(w),g2==w,(len(g2),[(k,g2.get(k),w[k]) for k in w if g2.get(k)!=w[k]][:2])); ok('servico: fim da lista e erro 259',(t,b)==(5,struct.pack('<I',259)),(t,b)); ok('servico: fecha volume',pede(2)==(0,b''))
q.write(struct.pack('<II',8,2)); 
try: x=q.read(8)
except OSError: x=b''
ok('servico: pedido invalido desconecta',x==b'',x); q.close(); S2=run('svccli',pn).splitlines(); ok('servico: cliente monta a mesma arvore',sorted(S2[1:])==sorted(S[1:]) and len(S2)>800,(S2[:2],len(S),len(S2)))
try: sv.wait(8)
except subprocess.TimeoutExpired: pass
ok('servico: comando de parada',sv.poll()==0,sv.poll()); sv.poll() is None and sv.kill()
# --- diario USN: muda uma pasta real de teste e aplica os registros correspondentes
z=os.path.join(tmp,'u'); os.makedirs(z+'/a/b'); os.makedirs(z+'/c'); [open(z+'/'+n,'wb').write(b'x'*k) for k,n in enumerate(['a/1.txt','a/b/2.txt','c/3.txt','c/4.txt','5.txt','a/b/6.txt'])]
frn=lambda p:os.stat(os.path.join(z,p)).st_ino; J=[]
def usn(f_,p_,m,n): n=n.encode('utf-16le'); L=60+len(n)+7&~7; J.append((struct.pack('<IHHQQQQIIIIHH',L,2,0,f_,p_,0,0,m,0,0,0,len(n),60)+n).ljust(L,b'\0'))
rf=os.path.join(tmp,'usn.bin'); pr=subprocess.Popen([E,'usn',z,rf],stdout=subprocess.PIPE); pr.stdout.readline(); j=os.path.join
f1=frn('a/1.txt'); usn(f1,frn('a'),0x1000,'1.txt'); os.rename(z+'/a/1.txt',z+'/c/um.txt'); usn(f1,frn('c'),0x2000,'um.txt'); usn(f1,frn('c'),0x80002000,'um.txt')
f3=frn('c/3.txt'); os.remove(z+'/c/3.txt'); usn(f3,frn('c'),0x80000200,'3.txt'); os.mkdir(z+'/novo'); usn(frn('novo'),frn('.'),0x100,'novo'); open(z+'/novo/ação.txt','wb').write(b'abc'); usn(frn('novo/ação.txt'),frn('novo'),0x80000102,'ação.txt')
fb=frn('a/b'); usn(fb,frn('a'),0x1000,'b'); os.rename(z+'/a/b',z+'/B2'); usn(fb,frn('.'),0x2000,'B2'); open(z+'/5.txt','ab').write(b'yy'); usn(frn('5.txt'),frn('.'),0x80000002,'5.txt'); os.link(z+'/5.txt',z+'/c/elo.txt'); usn(frn('5.txt'),frn('c'),0x80010000,'elo.txt'); f4=frn('c/4.txt'); fc=frn('c'); usn(f4,fc,0x1000,'4.txt'); os.rename(z+'/c/4.txt',tmp+'/4.txt'); usn(f4,frn('..'),0x2000,'4.txt')
open(rf+'x','wb').write(struct.pack('<Q',1)+b''.join(J)); os.rename(rf+'x',rf); G={l.split('|')[1]:int(l.split('|')[2]) for l in pr.communicate(timeout=20)[0].decode('utf8').splitlines()}; Q={z:0}
for d,ds,fs in os.walk(z): Q.update({j(d,x):0 for x in ds}); Q.update({j(d,x):os.path.getsize(j(d,x)) for x in fs})
ok('USN: criar, mover, renomear, excluir e elo (%d)'%len(Q),G==Q,(set(G.items())^set(Q.items())))
# --- banco: grava e recarrega
z=os.path.join(tmp,'d'); dados.cria(z,'B'); a,b=run('db',z,os.path.join(tmp,'x.db')).split('====1\n'); ok('banco: ida e volta',sorted(a.splitlines())==sorted(b.splitlines()) and len(a.splitlines())>900,(len(a),len(b))); 
# --- exportacao: le os tres arquivos com o csv do Python e confere contra o disco
import csv
rc=run('export',z,os.path.join(tmp,'e')); disco={}
for d,ds,fs in os.walk(z):
    for x in ds: disco[os.path.join(d,x)]=(True,os.stat(os.path.join(d,x)))
    for x in fs: disco[os.path.join(d,x)]=(False,os.stat(os.path.join(d,x)))
disco[z]=(True,os.stat(z)); ft=lambda ns:ns//100+116444736000000000
raw=open(os.path.join(tmp,'e.efu'),'rb').read(); L=list(csv.reader(raw.decode('utf-8-sig').splitlines())); ok('exportar EFU: cabecalho',L[0]==['Filename','Size','Date Modified','Date Created','Attributes'] and raw.count(b'\n')==raw.count(b'\r\n'),L[0]); ok('exportar EFU: caminhos',sorted(x[0] for x in L[1:])==sorted(disco),(len(L)-1,len(disco))); ok('exportar EFU: tamanhos e datas',all((disco[x[0]][0] or int(x[1])==disco[x[0]][1].st_size) and int(x[2])==ft(disco[x[0]][1].st_mtime_ns) for x in L[1:] if x[0] in disco))
raw=open(os.path.join(tmp,'e.txt'),'rb').read(); ok('exportar TXT',sorted(raw.decode('utf-8-sig').splitlines())==sorted(disco)); C_=list(csv.reader(open(os.path.join(tmp,'e.csv'),encoding='utf-8-sig',newline=''))); ok('exportar CSV: nome e caminho',C_[0][:2]==['Name','Path'] and sorted(os.path.join(x[1],x[0]) for x in C_[1:])==sorted(disco),(rc,C_[:2]))
dados.limpa(tmp)
b=sum(not x[1] for x in res); print('%s modulos: %d casos, %d divergencias'%(cfg['nome'],len(res),b)); package.save('modules.json',res); sys.exit(b>0)
