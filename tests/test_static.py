#!/usr/bin/env python3
"""Compara o executavel reconstruido com o original sem executar nenhum: recursos, textos e identidade binaria."""
import os,sys,json,glob,hashlib,re
import pefile
T=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(T); sys.path.insert(0,T); import package; cfg=package.cfg; res=[]
def ok(n,c,d=''): res.append((n,bool(c),str(d)[:300])); print('ok   ' if c else 'FALHA',n,'' if c else str(d)[:300])
def recs(p): return {(t.id or str(t.name),e.id or str(e.name),l.id):p.get_data(l.data.struct.OffsetToData,l.data.struct.Size) for t in p.DIRECTORY_ENTRY_RESOURCE.entries for e in t.directory.entries for l in e.directory.entries}
O=package.original(); N=package.binary('Everything.exe'); o,n=pefile.PE(O),pefile.PE(N); a,b=recs(o),recs(n)
import struct
def grp(r,l): return sorted(hashlib.sha256(r[(3,struct.unpack_from('<H',g,6+14*k+12)[0],l2)]).hexdigest() for (t,i,l2),g in r.items() if t==14 for k in range(struct.unpack_from('<H',g,4)[0]))
for k in sorted(k for k in a if k[0] not in(3,14)): ok('recurso tipo %s id %s idioma %s'%k,a[k].rstrip(b'\0')==b.get(k,b'').rstrip(b'\0'),(len(a[k]),len(b.get(k,b''))))
ok('icones do grupo 101 iguais byte a byte',grp(a,0)==grp(b,0)); ok('nenhum recurso a mais',set(k for k in b if k[0] not in (3,14))<=set(a),set(b)-set(a))
ok('arquitetura e subsistema',(o.FILE_HEADER.Machine,o.OPTIONAL_HEADER.Subsystem)==(n.FILE_HEADER.Machine,n.OPTIONAL_HEADER.Subsystem)); raw=open(O,'rb').read(); src=open(os.path.join(R,'src','en%d.c'%cfg['ver']),encoding='utf8').read(); blob=raw; m=re.findall(r'^"((?:[^"\\]|\\.)*)",$',src,re.M)
def un(s): return re.sub(rb'\\([0-7]{3}|.)',lambda q:bytes([int(q[1],8)]) if len(q[1])==3 else q[1],s.encode('utf8'))
f=[un(s) for s in m if s and un(s)+b'\0' not in blob]; ok('textos em ingles presentes no original (%d)'%sum(bool(s) for s in m),not f and len(m)>1000,(len(f),f[:3]))
bn=open(N,'rb').read(); 
nd=[t for t in ('Everything HTTP Server','200-Query results','EVERYTHING_TASKBAR_NOTIFICATION') if (t.encode() in raw or t.encode('utf-16le') in raw)!=(t.encode() in bn or t.encode('utf-16le') in bn)]; ok('servidores presentes/ausentes como no original',not nd,nd)
ident=hashlib.sha256(raw).hexdigest()==hashlib.sha256(bn).hexdigest(); print('identidade binaria:',ident); x=sum(not r[1] for r in res); print('%s estatico: %d casos, %d divergencias'%(cfg['nome'],len(res),x)); package.save('static.json',res+[('identidade binaria do executavel',ident,'esperado: diferente, pois o codigo e proprio e o original e assinado')]); sys.exit(x>0)
