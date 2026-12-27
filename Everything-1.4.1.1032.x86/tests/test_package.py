#!/usr/bin/env python3
"""Confere o ZIP: nomes, ordem, integridade e conteudo. Nao abre janela nenhuma."""
import os,sys,zipfile
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T); import package; cfg=package.cfg; B=package.BUILD; res=[]
PK=os.path.join(B,package.PACKAGE)
def ok(n,c,d=''): res.append((n,bool(c),str(d)[:300])); print('ok   ' if c else 'FALHA',n,'' if c else str(d)[:300])
rd=lambda p:open(p,'rb').read()
z=zipfile.ZipFile(PK); ok('ZIP: mesmos nomes e ordem do original',z.namelist()==['Everything.exe','Everything.lng'],z.namelist()); ok('ZIP: integridade',z.testzip() is None); ok('ZIP: lng',z.read('Everything.lng')==rd(package.LNG)); ok('ZIP: exe e o reconstruido',z.read('Everything.exe')==rd(os.path.join(B,'Everything.exe')))
b=sum(not x[1] for x in res); print('%s pacote: %d casos, %d divergencias'%(cfg['nome'],len(res),b)); package.save('package_zip.json',res); sys.exit(b>0)
