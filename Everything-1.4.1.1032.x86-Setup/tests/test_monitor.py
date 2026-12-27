#!/usr/bin/env python3
"""Pasta monitorada sob carga: cria, renomeia, move, muda e apaga em lotes e confere a lista com o disco e a ordem por nome e tamanho.
test_monitor.py [lotes] [--exe caminho]"""
import os,sys,time,random,tempfile,shutil,json
T=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(T); sys.path.insert(0,T); import side_by_side as lado,package
A=sys.argv[1:]; X=package.binary('Everything.exe')
if '--exe' in A: i=A.index('--exe'); X=A[i+1]; del A[i:i+2]
K=int(A[0]) if A else 6; t=tempfile.mkdtemp(prefix='evobs_'); D=os.path.join(t,'dados'); r=random.Random(5); os.makedirs(D); L=package.LNG; cfg=package.cfg
for d in range(6): os.makedirs(D+'\\p%d'%d)
def novo(): return D+'\\p%d\\%s %d.%s'%(r.randrange(6),r.choice(['nota','Foto','água','x_y']),r.randrange(10**6),r.choice(['txt','pdf','JPG']))
def todos(): return [os.path.join(a,f) for a,_,c in os.walk(D) for f in c]
for _ in range(400): open(novo(),'w').write('x'*r.randrange(3000))
e=lado.Ev(os.path.abspath(X),t,D,'mon',lng=L if cfg['ver']==14 else None); mal=0
try:
    time.sleep(1)
    for k in range(K):
        for _ in range(60):
            q=r.randrange(5); F=todos()
            try:
                if q==0: open(novo(),'w').write('y'*r.randrange(3000))
                elif q==1: f=r.choice(F); os.rename(f,os.path.dirname(f)+'\\renomeado %d.txt'%r.randrange(10**6))
                elif q==2: os.rename(r.choice(F),novo())
                elif q==3: open(r.choice(F),'a').write('z'*500)
                else: os.remove(r.choice(F))
            except OSError: pass
            if r.random()<.1: e.busca(r.choice(['nota','renomeado','ext:txt','']),.02,1)
        for s in ('file:','renomeado','ext:pdf','foto'):
            v=sorted(f for f in todos() if s=='file:' or s=='renomeado' and s in f or s=='ext:pdf' and f.endswith('.pdf') or s=='foto' and 'Foto' in f); z=time.time()+6; g=None
            while time.time()<z:
                e.busca(s,.1); g=sorted(b+'\\'+a for a,b in e.linhas(2))
                if g==v: break
                time.sleep(.2)
            if g!=v: mal+=1; print('FALHA lote',k,s,len(g),len(v),sorted(set(g)^set(v))[:4])
    def cont(q,x):
        z=time.time()+5; e.busca(q,.02,1)
        while time.time()<z and e.n()!=x: time.sleep(.02)
        return e.n()
    for k in range(25): # criar, renomear em seguida e apagar: a troca de nome tem de chegar a pesquisa aberta
        f=D+'\\criado agora%d.tmp'%k; open(f,'w').write('x'); a=cont('criado agora%d'%k,1); os.rename(f,f[:-3]+'ren'); v=(a,cont('agora%d.ren'%k,1),cont('agora%d.tmp'%k,0)); os.remove(f[:-3]+'ren'); v+=(cont('criado agora%d'%k,0),)
        if v!=(1,1,0,0): mal+=1; print('FALHA renomear',k,v)
    # renomear na propria lista: a caixa de edicao da linha, com mensagens so para a janela de teste
    u=lado.u; W=lado.W; C=lado.C; u.PostMessageW.argtypes=[W.HWND,W.UINT,C.c_size_t,C.c_ssize_t]; feitos=0
    for k in range(20):
        f=D+'\\p1\\linha %d.txt'%k; open(f,'w').write('x'); cont('linha %d.txt'%k,1); l=e.lista; u.PostMessageW(l,0x201,1,(30<<16)|60); u.PostMessageW(l,0x202,0,(30<<16)|60); x=0; z=time.time()+3
        while not x and time.time()<z: time.sleep(.05); x=lado.sm(l,0x1076,0,0) # com o computador ocupado a caixa pode levar mais que um instante
        if not x: os.remove(f); mal+=1; print('FALHA a caixa de edicao nao abriu',k); continue
        b=C.create_unicode_buffer('AA trocado %d.txt'%k); lado.sm(x,12,0,C.addressof(b)); u.PostMessageW(x,0x100,13,0); feitos+=1; g=D+'\\p1\\AA trocado %d.txt'%k; z=time.time()+3
        while time.time()<z and not os.path.exists(g): time.sleep(.02)
        v=(os.path.exists(g),os.path.exists(f),cont('trocado %d.txt'%k,1),cont('linha %d.txt'%k,0)); e.busca('file:',.1); n=[a for a,_ in e.linhas(2)]; q=[a for a in n if a.startswith('AA trocado')]
        if v!=(True,False,1,0) or n[:len(q)]!=q or len(q)!=feitos: mal+=1; print('FALHA renomear na lista',k,v,n[:3],len(q))
    if feitos<20: mal+=1; print('FALHA: a caixa de edicao abriu so',feitos,'vezes')
finally: e.fecha(); time.sleep(.3); shutil.rmtree(t,ignore_errors=True)
print(cfg['nome'],'monitor: %d conferencias, %d divergencias'%(K*4+45,mal)); sys.exit(mal>0)
