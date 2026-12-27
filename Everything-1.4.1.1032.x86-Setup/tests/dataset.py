#!/usr/bin/env python3
"""Cria os dados sinteticos. python dataset.py <pasta> <A|B>   (A = desenvolvimento, B = conjunto reservado)"""
import os,random,shutil,struct,sys,time,calendar
A_NOMES=['relatório final.txt','relatorio final.txt','Relatório Final 2025.pdf','README','readme','README.md','leiame.TXT','notas.txt','foto férias.png','foto.bmp','música.mp3','arquivo sem extensao','.gitignore','a.b.c','ação.doc','AÇÃO.DOC','x!y.txt','par(1).txt','par (2).txt','[abc].log','maiúsculas É.txt','日本語.txt','emoji😀.txt','vazio.dat','size1.bin','size1024.bin','size1048576.bin','size1048577.bin','size3000000.bin','oculto.ini','sistema.sys','somente leitura.txt','casa.txt','casarão.txt','minha casa azul.txt','casa_velha.txt','ponto..duplo.txt','%porcento%.txt',"d'água.txt",'a&b.txt','ZETA','zeta.zip','duplicado.txt']
B_NOMES=['orçamento anual.xls','ORÇAMENTO ANUAL.XLSX','plano-de-voo.csv','Plano De Voo.CSV','índice.htm','indice.html','kiwi','Kiwi.jpg','çedilha','CEDILHA.txt','naïve.txt','über alles.doc','Ünïcödé','тест.txt','ТЕСТ','αβγ.dat','tab-la.md','x1048576x.bin','#hash.txt','til~.txt','final','final.final','relatório final (cópia).txt','ext.PDF','duplicado.txt','grande.iso','pequeno.iso','2026-12-01.log','20261201.log']
def limpa(p):
    'apaga a pasta temporaria do teste, inclusive os arquivos somente leitura que ele mesmo criou'
    import shutil,os,stat
    def f(fn,x,_): os.chmod(x,stat.S_IWRITE); fn(x)
    try: shutil.rmtree(p,onerror=f)
    except OSError: pass
def cria(raiz,qual):
    r=random.Random(1000 if qual=='A' else 77); shutil.rmtree(raiz,ignore_errors=True); os.makedirs(raiz)
    nomes=A_NOMES if qual=='A' else B_NOMES
    pastas=['','Documentos','Documentos\\Antigos','Documentos\\Antigos\\2019','Fotos','Fotos\\Férias','projeto x','projeto x\\src','projeto x\\vazia','vazia2','Relatório Final','a\\b\\c\\d'] if qual=='A' else ['','Contas','Contas\\Orçamento','Contas\\Orçamento\\q1','midia','midia\\kiwi','ÇA VA','ÇA VA\\sub vazia','n1\\n2\\n3\\n4\\n5']
    for p in pastas: os.makedirs(os.path.join(raiz,p),exist_ok=True)
    cheias=[p for p in pastas if 'vazia' not in p]; base=calendar.timegm((2024,1,10,12,0,0))
    def arq(p,n,tam,t,cont=None):
        f=os.path.join(raiz,p,n)
        if os.path.exists(f): return
        with open(f,'wb') as h:
            if cont is not None: h.write(cont)
            elif tam: h.truncate(tam)
        os.utime(f,(t+86400*400,t))
    for i,n in enumerate(nomes):
        if n.startswith('size') : tam=int(''.join(c for c in n if c.isdigit()))
        elif n.startswith('grande'): tam=200*1024*1024
        elif 'x1048576x' in n: tam=1048576
        elif n in('vazio.dat','final'): tam=0
        else: tam=r.choice([0,5,777,1024,10240,10241,102400,524288,1048576,1048577,5000000])
        arq(r.choice(cheias),n,tam,base+86400*r.randrange(0,1060)+r.randrange(86400))
        if n=='duplicado.txt':
            for p in cheias[:3]: arq(p,n,42,base)
    for i in range(400 if qual=='A' else 900):
        p=r.choice(cheias); w=r.choice(['alfa','beta','Gama','delta','CASA','final','nota','ítem','data']); arq(p,'%s %03d%s'%(w,i,r.choice(['.txt','.pdf','.PDF','.jpg','.exe','.tar.gz','','.Txt'])),r.choice([0,1,1023,1024,1025,65536,1048575,1048576,1048577,3*1048576]),base+r.randrange(86400*1060))
    png=lambda w,h:b'\x89PNG\r\n\x1a\n'+struct.pack('>I4sIIBBBBB',13,b'IHDR',w,h,8,6,0,0,0)+b'\0'*32
    arq('Fotos' if qual=='A' else 'midia','paisagem.png',0,base,png(640,480)); arq('Fotos' if qual=='A' else 'midia','retrato.png',0,base,png(300,900))
    arq('','conteudo utf8.txt',0,base,'\ufeffA palavra mágica é abacaxi.'.encode('utf8')); arq('','conteudo16.txt',0,base,'A palavra mágica é ABACAXI.'.encode('utf-16')); arq('','conteudo ansi.txt',0,base,b'linha simples com abacaxi')
    import ctypes
    for n,a in (('oculto.ini',2),('sistema.sys',4),('somente leitura.txt',1)):
        for d,_,fs in os.walk(raiz):
            if n in fs: ctypes.windll.kernel32.SetFileAttributesW(os.path.join(d,n),a|0x20)
if __name__=='__main__': cria(os.path.abspath(sys.argv[1]),sys.argv[2])
