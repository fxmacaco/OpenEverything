#!/usr/bin/env python3
"""Desempenho lado a lado, intercalado: original x reconstruido, mesma lista sintetica de 200 mil itens, sem volumes.
Mede inicio a frio e a quente, tempo ate a lista de cada busca estar desenhada (mediana e p95; o texto da barra de status pode sair antes ou depois do desenho, por isso nao serve de fim), CPU e memoria.  perf_side_by_side.py [rodadas]"""
import os,sys,time,json,glob,random,shutil,statistics as st,ctypes as C,tempfile
T=os.path.dirname(os.path.abspath(__file__)); R=os.path.dirname(T); sys.path.insert(0,T); import package; from side_by_side import *
cfg=package.cfg; X={'original':package.original(),'reconstruido':package.binary('Everything.exe')}; V=str(cfg['ver']) if not cfg['lite'] else 'L'
K=int(sys.argv[1]) if len(sys.argv)>1 else 4; t=tempfile.mkdtemp(prefix='evdes_'); r=random.Random(7); N=200000
efu=os.path.join(t,'l.efu'); open(efu,'w',encoding='utf8',newline='').write('Filename,Size,Date Modified,Date Created,Attributes\r\n'+''.join('"X:\\d%03d\\%s %d.%s",%d,%d,,32\r\n'%(i%500,r.choice(['casa','relatório','foto','nota']),i,r.choice(['txt','pdf','jpg']),r.randrange(10**7),132e15+r.randrange(10**15)) for i in range(N)))
QS=['casa','ext:pdf','regex:"^foto 1\\d+5\\."','zzz','casa|nota','size:>5mb']; M={k:{'frio':[],'quente':[],'busca':{q:[] for q in QS},'mem':[],'cpu':[],'itens':{}} for k in X}
class PMC(C.Structure): _fields_=[('cb',W.DWORD),('f',W.DWORD)]+[(x,C.c_size_t) for x in ('pw','ws','a','b','c','d','pf','pp','pr')]
def num(s):
    s=''.join(c for c in s.split('object')[0].split('item')[0].split('|')[0] if c.isdigit()); return int(s) if s else -1
def poe(e,q): b=C.create_unicode_buffer(q); sm(e.ed,12,0,C.addressof(b))
def espera(e,ant,lim=20):
    f=time.perf_counter()+lim
    while time.perf_counter()<f:
        s=txt(e.st) if e.st else ''
        if s and s!=ant and 'uery' not in s and num(s)>=0: return s
        time.sleep(.0005)
    return ''
try:
    for i in range(K):
        for k in (list(X) if i%2==0 else list(X)[::-1]):
            b=os.path.join(t,'%s%d'%(k[0],i)); os.makedirs(b+'/dados')
            a=time.perf_counter(); e=Ev(X[k],b,b+'/dados',k[0]+V,lng=package.LNG,args=('-filelist',efu)); s=''
            f=time.perf_counter()+25
            while time.perf_counter()<f and num(s)<N: s=txt(e.st) if e.st else ''; time.sleep(.001)
            M[k]['frio' if i<1 else 'quente'].append((time.perf_counter()-a)*1000)
            try:
                for _ in range(3):
                    for q in QS:
                        poe(e,'nota 1'); time.sleep(.3); w0=txt(e.st); n0=e.n() if e.lista else 0; z=time.perf_counter(); poe(e,q); s=espera(e,w0); LIM=z+2
                        while n0 and e.n()==n0 and time.perf_counter()<LIM: pass  # o texto pode mudar antes da lista; na Lite a lista nao responde e isto nao se aplica
                        z1=time.perf_counter(); u.RedrawWindow(e.h,None,None,0x180); z2=time.perf_counter(); M[k]['busca'][q].append((z2-z)*1000); M[k].setdefault('ate_texto',{}).setdefault(q,[]).append((z1-z)*1000); time.sleep(.15); M[k]['itens'][q]=num(txt(e.st))
                h=k_=C.windll.kernel32.OpenProcess(0x410,0,e.p.pid); p=PMC(); p.cb=C.sizeof(p); C.windll.psapi.GetProcessMemoryInfo(W.HANDLE(h),C.byref(p),p.cb); T4=[C.c_uint64() for _ in range(4)]; C.windll.kernel32.GetProcessTimes(W.HANDLE(h),*[C.byref(x) for x in T4]); C.windll.kernel32.CloseHandle(W.HANDLE(h)); M[k]['mem'].append(p.pw/2**20 if 0 else p.pf/2**20); M[k]['cpu'].append((T4[2].value+T4[3].value)/1e4)
            finally: e.fecha()
    p95=lambda v:sorted(v)[max(0,-(-95*len(v)//100)-1)]; o={}
    for k,m in M.items(): o[k]={'inicio_frio_ms':round(m['frio'][0]),'inicio_quente_mediana_ms':round(st.median(m['quente'])) if m['quente'] else None,'memoria_mediana_mb':round(st.median(m['mem']),1),'cpu_mediana_ms':round(st.median(m['cpu'])),'buscas':{q:{'mediana_ms':round(st.median(v),1),'p95_ms':round(p95(v),1),'resultados':m['itens'][q]} for q,v in m['busca'].items()}}
    o['rodadas']=K; o['mesmos_resultados']=M['original']['itens']==M['reconstruido']['itens']; package.save('perf_side_by_side.json',o); print(json.dumps(o,ensure_ascii=False))
finally: time.sleep(.3); shutil.rmtree(t,ignore_errors=True)
