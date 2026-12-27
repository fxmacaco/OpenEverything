#!/usr/bin/env python3
"""Compara a consulta reconstruida com um oraculo independente (Python). python test_core.py [A|B]
Os resultados esperados vem das regras lidas no original e na ajuda dele (strings 932/934), nao do C."""
import os,re,sys,subprocess,datetime,json,unicodedata,tempfile,bz2,random,shutil
T=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(T); sys.path.insert(0,T); import dataset as dados,package
Q=(sys.argv[1:] or ['A'])[0]; tmp=os.path.join(tempfile.gettempdir(),'evrea_%s_%d'%(Q,os.getpid())); raiz=os.path.join(tmp,'dados')
dados.cria(raiz,Q)
class I: pass
def fold(s): return ''.join(c.lower() if len(c.lower())==1 else c for c in s)
def nodia(s):
    o=''
    for c in s:
        d=unicodedata.normalize('NFD',c); o+=d[0] if len(d)>1 and unicodedata.combining(d[1]) else c
    return o
F=lambda s:nodia(fold(s))
its=[]
def add(p,parent):
    i=I(); st=os.stat(p); i.full=p; i.name=os.path.basename(p) if parent else p; i.parent=parent; i.dir=os.path.isdir(p); i.size=st.st_size; i.dm=st.st_mtime_ns//100; i.attr=st.st_file_attributes; i.kids=[]; its.append(i)
    if parent: parent.kids.append(i)
    if i.dir:
        for n in os.listdir(p): add(os.path.join(p,n),i)
add(raiz,None)
MB=1048576; day=lambda y,m,d:int(datetime.datetime(y,m,d).timestamp())*10**7
ext=lambda i:'' if i.dir or '.' not in i.name else i.name.rsplit('.',1)[1]
has=lambda t:(lambda i:F(t) in F(i.name)); f=lambda i:not i.dir
def ww(t):
    def g(i):
        n,s=F(i.name),F(t); k=n.find(s)
        while k>=0:
            if not(k and n[k-1].isalnum() and n[k].isalnum()) and not(k+len(s)<len(n) and n[k+len(s)].isalnum() and s[-1].isalnum()): return True
            k=n.find(s,k+1)
        return False
    return g
fd=lambda a:(lambda i:f(i) and a(i)); wl=lambda rx:(lambda i:re.fullmatch(rx,F(i.name),re.S) is not None)
from collections import Counter
cn=Counter(fold(i.name) for i in its); cs=Counter(i.size for i in its if f(i))
C=[('',lambda i:True),('"relatório final"',has('relatorio final')),('relatorio final',has('relatorio') and (lambda i:'relatorio' in F(i.name) and 'final' in F(i.name))),('"relatório final',has('relatorio final')),
 ('*.txt',wl(r'.*\.txt')),('?eta*',wl(r'.eta.*')),('*a*',has('a')),('*',lambda i:True),('final*',wl(r'final.*')),('nowfn:nota*1',lambda i:re.search('nota.*1',F(i.name))),
 ('ext:pdf',lambda i:fold(ext(i))=='pdf'),('ext:pdf;txt',lambda i:fold(ext(i)) in('pdf','txt')),('ext:',lambda i:f(i) and ext(i)==''),('!ext:pdf',lambda i:fold(ext(i))!='pdf'),
 ('case:README',lambda i:'README' in nodia(i.name)),('case:ext:PDF',lambda i:ext(i)=='PDF'),('diacritics:relatório',lambda i:'relatório' in fold(i.name)),('diacritics:relatorio',lambda i:'relatorio' in fold(i.name)),
 ('size:>1mb',fd(lambda i:i.size>MB)),('size:>=1mb',fd(lambda i:i.size>=MB-1023)),('size:<1kb',fd(lambda i:i.size<1)),('size:1mb',fd(lambda i:MB-1023<=i.size<=MB)),('size:<=1024',fd(lambda i:i.size<=1024)),('size:1024',fd(lambda i:i.size==1024)),('size:1kb..1mb',fd(lambda i:1<=i.size<=MB)),('size:empty',fd(lambda i:i.size==0)),('size:tiny',fd(lambda i:0<i.size<=10240)),('size:large',fd(lambda i:MB<i.size<=16*MB)),('size:gigantic',fd(lambda i:i.size>128*MB)),('size:1.5mb..5mb',fd(lambda i:MB*3//2-1023<=i.size<=5*MB)),('!size:>1mb',lambda i:not(f(i) and i.size>MB)),
 ('final|nota',lambda i:'final' in F(i.name) or 'nota' in F(i.name)),('txt final|nota',lambda i:'txt' in F(i.name) and('final' in F(i.name) or 'nota' in F(i.name))),('final !txt',lambda i:'final' in F(i.name) and 'txt' not in F(i.name)),('<final txt>|<nota pdf>',lambda i:('final' in F(i.name) and 'txt' in F(i.name)) or ('nota' in F(i.name) and 'pdf' in F(i.name))),('!<final|nota>',lambda i:not('final' in F(i.name) or 'nota' in F(i.name))),
 ('file:final',lambda i:f(i) and 'final' in F(i.name)),('folder:',lambda i:i.dir),('folder:final',lambda i:i.dir and 'final' in F(i.name)),('file:<final|a>',lambda i:f(i) and('final' in F(i.name) or 'a' in F(i.name))),('!file:final',lambda i:not(f(i) and 'final' in F(i.name))),
 ('ww:casa',ww('casa')),('wholeword:final',ww('final')),('wfn:readme',lambda i:F(i.name)=='readme'),('exact:final',lambda i:F(i.name)=='final'),('startwith:rel',lambda i:F(i.name).startswith('rel')),('endwith:.txt',lambda i:F(i.name).endswith('.txt')),
 ('path:final',lambda i:'final' in F(i.full)),('\\documentos\\',lambda i:'\\documentos\\' in F(i.full)),(raiz+'\\',lambda i:F(raiz+'\\') in F(i.full)),('infolder:"%s"'%raiz,lambda i:i.parent and i.parent.full==raiz),('parent:"%s\\"'%raiz,lambda i:i.parent and i.parent.full==raiz),
 (r'regex:^[a-c].*\d+',lambda i:re.search(r'^[a-c].*\d+',i.name,re.I|re.A)),(r'regex:"(a|e)l(.)\1"',lambda i:re.search(r'(a|e)l(.)\1',i.name,re.I)),('regex:"fi(?:n|x)al$"',lambda i:re.search('fi(?:n|x)al$',i.name,re.I)),('regex:[',lambda i:False),(r'case:regex:\bCASA\b',lambda i:re.search(r'\bCASA\b',i.name,re.A)),(r'regex:0{2}\d',lambda i:re.search(r'0{2}\d',i.name,re.A)),
 ('dm:2024',lambda i:day(2024,1,1)<=i.dm-UE<day(2025,1,1)),('dm:2025-03',lambda i:day(2025,3,1)<=i.dm-UE<day(2025,4,1)),('dm:>2025-06-15',lambda i:i.dm-UE>=day(2025,6,16)),('dm:<2024-06',lambda i:i.dm-UE<day(2024,6,1)),('dm:2024-02-01..2024-04-30',lambda i:day(2024,2,1)<=i.dm-UE<day(2024,5,1)),('dm:20250301-20250302',lambda i:day(2025,3,1)<=i.dm-UE<day(2025,3,3)),('dm:2025-03-01T10..2025-03-20T12:30',lambda i:day(2025,3,1)+36000*10**7<=i.dm-UE<day(2025,3,20)+(45000+60)*10**7),('dm:march',lambda i:day(TY,3,1)<=i.dm-UE<day(TY,4,1)),('dm:thisyear',lambda i:day(TY,1,1)<=i.dm-UE<day(TY+1,1,1)),('dm:lastyear',lambda i:day(TY-1,1,1)<=i.dm-UE<day(TY,1,1)),
 ('dupe:',lambda i:cn[fold(i.name)]>1),('sizedupe:',lambda i:f(i) and cs[i.size]>1),('empty:',lambda i:i.dir and not i.kids),('root:',lambda i:not i.parent),('len:<6',lambda i:len(i.name.encode('utf-16-le'))//2<6),('len:4..5',lambda i:4<=len(i.name.encode('utf-16-le'))//2<=5),('parents:2',lambda i:i.full.count('\\')-raiz.count('\\')==2),('childcount:>50',lambda i:i.dir and len(i.kids)>50),('childfilecount:0',lambda i:i.dir and not sum(not k.dir for k in i.kids)),('childfoldercount:1',lambda i:i.dir and sum(k.dir for k in i.kids)==1),('child:readme*',lambda i:any(re.fullmatch('readme.*',F(k.name)) for k in i.kids)),
 ('attrib:h',lambda i:i.attr&2),('attrib:rs',lambda i:i.attr&5==5),('attrib:d',lambda i:i.dir),('content:abacaxi',lambda i:i.name.startswith('conteudo')),('case:content:ABACAXI',lambda i:i.name=='conteudo16.txt'),('width:640',lambda i:i.name=='paisagem.png'),('height:>500',lambda i:i.name=='retrato.png'),('dimensions:640x480',lambda i:i.name=='paisagem.png'),('orientation:portrait',lambda i:i.name=='retrato.png'),
 ('pic:',lambda i:fold(ext(i)) in('png','bmp')),('pic: foto',lambda i:fold(ext(i)) in('png','bmp') and 'foto' in F(i.name)),('#33:y',has('!y')),('#x66:inal',has('final')),('quot:',lambda i:False),('"size:>1mb"',has('size:>1mb')),('filelist:"readme|final"',lambda i:fold(i.name) in('readme','final')),('filelist:readme|final',lambda i:fold(i.name)=='readme' or 'final' in F(i.name)),('SIZE:>1mb',has('size:>1mb')),('!',lambda i:False),('final |',lambda i:True),('<final',has('final'))]
UE=0; TY=datetime.date.today().year
cfg=package.cfg; MED=json.load(open(os.path.join(T,'original_measured.json'),encoding='utf8')) # respostas do proprio original onde a regra do oraculo Python diferia dele
exe=package.binary('core.exe'); opts=['']*len(C)
X=[('l','final OR nota',lambda i:'final' in F(i.name) or 'nota' in F(i.name)),('l','final NOT txt',lambda i:'final' in F(i.name) and 'txt' not in F(i.name)),('l','final AND txt',lambda i:'final' in F(i.name) and 'txt' in F(i.name)),('b','(final|nota) txt',lambda i:'txt' in F(i.name) and('final' in F(i.name) or 'nota' in F(i.name))),('a','txt final|nota',lambda i:('txt' in F(i.name) and 'final' in F(i.name)) or 'nota' in F(i.name)),('c','README',lambda i:'README' in nodia(i.name)),('w','casa',ww('casa')),('p','final',lambda i:'final' in F(i.full)),('d','relatório',lambda i:'relatório' in fold(i.name)),('r','^a.*t$',lambda i:re.search('^a.*t$',i.name,re.I)),('r','a b|c',lambda i:re.search('a b|c',i.name,re.I))]
C=[('',q,p) for q,p in C]+X
L=['scan '+raiz]; 
for o,q,_ in C: L+=['opt '+o,'q '+q]
key={0:lambda i:F(i.name),2:lambda i:i.size if f(i) else 0,5:lambda i:i.dm,3:lambda i:F(ext(i))}
for s in key:
    for a in(0,1): L+=['sort %d %d'%(s,a),'q ']
ent=os.path.join(tmp,'e.txt'); sai=os.path.join(tmp,'s.txt'); open(ent,'w',encoding='utf8',newline='\n').write('\n'.join(L)); subprocess.run([exe,ent,sai],check=True,timeout=100)
S=open(sai,encoding='utf8').read().split('\n'); bad=0; log=[]
def ver(nome,ok,det=''):
    global bad; bad+=not ok; log.append({'caso':nome,'ok':bool(ok),'detalhe':det[:300]})
    if not ok: print('DIVERGE',nome,det[:300])
ver('varredura',int(S[0])==len(its),'%s x %d'%(S[0],len(its)))
for (o,q,p),l in zip(C,S[1:]):
    g=sorted(l.split('\t')) if l else []; m=MED.get('%d|%s|%s|%s'%(cfg['ver'],Q,o,q)) if not(q.startswith('pic:') or (q=='dm:lastyear' and TY!=2026)) else None; e=sorted(i.full for i in its if p(i)) if m is None else sorted(os.path.normpath(os.path.join(raiz,x)) for x in m); ver('consulta[%s] %s'%(o,q.replace(raiz,'<raiz>')),g==e,'esperado %d obtido %d; faltam %s; sobram %s'%(len(e),len(g),[os.path.basename(x) for x in e if x not in g][:4],[os.path.basename(x) for x in g if x not in e][:4]))
by={i.full:i for i in its}; k=1+len(C)
for s in key:
    for a in(0,1):
        v=[by[x] for x in S[k].split('\t')]; k+=1; ks=[(i.dir if not a else not i.dir) and 1 or 0 for i in v]; ok=len(v)==len(its) and ks==sorted(ks)
        for d in(0,1):
            z=[key[s](i) for i in v if i.dir==d]; ok=ok and all((x<=y if a else x>=y) for x,y in zip(z,z[1:]))
        ver('ordem coluna %d %s'%(s,'asc' if a else 'desc'),ok)
rnd=random.Random(5); L=[]; esp=[]
for n,d in enumerate([b'',b'a',b'a'*100000,os.urandom(50000),bytes(rnd.choice(b'abcd') for _ in range(300000)),b'\0'*2000000,('ação '*50000).encode()]):
    a=os.path.join(tmp,'z%d'%n); open(a,'wb').write(bz2.compress(d,1+n%9)); L.append('bz2 %s|%s.o'%(a,a)); esp.append((a+'.o',d))
open(ent,'w',encoding='utf8',newline='\n').write('\n'.join(L)); subprocess.run([exe,ent,sai],check=True,timeout=100)
for a,d in esp: ver('bz2 %d bytes'%len(d),os.path.exists(a) and open(a,'rb').read()==d)
print('%s nucleo %s: %d casos, %d divergencias'%(cfg['nome'],Q,len(log),bad)); package.save('core_%s.json'%Q,log); shutil.rmtree(tmp,ignore_errors=True); sys.exit(bad!=0)
