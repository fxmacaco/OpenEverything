#!/usr/bin/env python3
"""Controle negativo: planta erros numa COPIA do repositorio e exige que os testes os detectem."""
import os,sys,shutil,subprocess,tempfile
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T); import package
R=package.ROOT; ED=package.EDITION; res=[]
def caso(nome,arq,de,para,teste):
    t=tempfile.mkdtemp(prefix='evneg_'); d=os.path.join(t,'p')
    try:
        shutil.copytree(R,d,ignore=shutil.ignore_patterns('.git','build','docs','obj*')); f=os.path.join(d,arq); b=open(f,'rb').read(); assert b.count(de)>=1,(nome,'alvo ausente'); open(f,'wb').write(b.replace(de,para,1))
        assert subprocess.run([sys.executable,'build.py',ED,'--exe-only','--tests'],cwd=d,capture_output=True).returncode==0,nome
        r=subprocess.run([sys.executable,os.path.join('tests',teste[0]),*teste[1:],'--edition',ED],cwd=d,capture_output=True,text=True,encoding='utf8',errors='replace'); u=(r.stdout.strip().splitlines() or [''])[-1]
        res.append((nome,r.returncode!=0 and 'divergencias' in u and not u.endswith(' 0 divergencias'),u)); print('ok   ' if res[-1][1] else 'FALHA',nome,'->',u)
    finally: shutil.rmtree(t,ignore_errors=True)
caso('megabyte = 1000000 em vez de 1048576','src/query.c',b'u=1ull<<20',b'u=1000000',['test_core.py','A'])
caso('decodificador UTF-8 validando bytes (como o Windows)','src/rt.c',b'(b&0x1f)<<6|(c1&0x3f)',b'(b&0x1f)<<6|(c1-0x80)',['test_modules.py'])
x=sum(not r[1] for r in res); print('controle negativo: %d casos, %d divergencias'%(len(res),x)); package.save('negative_control.json',res); sys.exit(x>0)
