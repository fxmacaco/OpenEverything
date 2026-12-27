#!/usr/bin/env python3
"""es.exe against the original program and this one: every command runs three times and the outputs must be equal
(official es + original program, official es + this program, es built here + original program).
python test_es.py --exe <Everything.exe> --original <Everything.exe> --es <official es.exe> --es2 <es.exe built here> [--journal]
Isolated instances and synthetic files."""
import os,sys,time,subprocess,tempfile,re,shutil
from concurrent.futures import ThreadPoolExecutor
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T); import dataset,package
sys.stdout.reconfigure(line_buffering=True)
a=sys.argv[1:]; opt=lambda k,d=None:a[a.index(k)+1] if k in a else d
import side_by_side as L
exe=os.path.abspath(opt('--exe') or package.binary('Everything.exe')); orig=package.original(); es=os.path.abspath(opt('--es')); es2=os.path.abspath(opt('--es2',es))
tmp=tempfile.mkdtemp(prefix='eves_'); raiz=os.path.join(tmp,'dados'); dataset.cria(raiz,'A')
CONF='index_folder_size=1\nindex_date_created=1\nindex_date_accessed=1\nindex_attributes=1\nindex_date_recently_changed=0\njournal=1\n'
bad=[]; n=0
def run(e,s,args,k):
    out=[x.replace('<OUT>',os.path.join(tmp,'out%d'%k)) for x in args]
    try: p=subprocess.run([e,'-instance',s.inst,*out],capture_output=True,timeout=15,cwd=tmp); r=(p.returncode,p.stdout,p.stderr)
    except subprocess.TimeoutExpired as x: r=('timeout',x.stdout,x.stderr)
    f=[x for x in out if x.startswith(os.path.join(tmp,'out%d'%k))]
    for x in f:
        r+=(open(x,'rb').read() if os.path.exists(x) else None,)
        if os.path.exists(x): os.remove(x)
    return tuple(y.replace(s.inst.encode(),b'INST').replace(b'out%d'%k,b'out') if isinstance(y,bytes) else y for y in r)
R=raiz.replace('\\','/'); COL='-size -dc -dm -da -attributes -ext -name -path-column -full-path-and-name'.split()
# an order written in the search wins over -sort
OWN=[['-search','casa sort:size','-sort','extension'],['-search','casa sort:size-ascending','-sort','extension'],['-search','casa sort:path','-sort','extension'],['-search','casa sort:nada','-sort','extension'],['-search','casa sort:nada-descending','-sort','extension'],['-search','casa sort:dzz','-sort','extension'],['-search','casa sort:length','-sort','extension'],['-search','casa sort:len','-sort','extension'],['-search','casa sort:extension;size','-sort','extension'],['-search','casa sort-ascending:','-sort','extension'],['-search','casa sizedupe:','-sort','extension'],['-search','ext:pdf distinct:size','-sort','extension'],['-search','casa|foto sort:file-id','-sort','extension'],['-search','casa|foto sort:bom','-sort','extension'],['-search','sort:child-occurrence-count','-sort','extension'],['-search','casa|foto sort:child-occurrence-count','-sort','extension']]
C=OWN+[[],['alfa'],['alfa','beta'],['ext:pdf'],['-r','^alfa.*pdf$'],['-i','ALFA'],['-w','nota'],['-p','Fotos'],['-a','relatorio'],['-diacritics','relatorio'],['zzzzqqq'],['folder:'],['/ad'],['/a-d'],['/ah'],['-o','3','-n','5'],['-max-results','4','-offset','2'],['size:>1000'],
   ['-path',raiz+'\\Fotos'],['-parent-path',raiz+'\\Fotos\\2024'],['-parent',raiz],['-s'],['-sort','size'],['-sort','size-ascending'],['-sort','date-modified-descending'],['-sort-extension'],['-sort','path','-sort-descending'],['/on'],['/o-s'],['/oe'],['/od'],['-sort','name','-sort-descending','alfa'],
   COL,COL+['-csv'],COL+['-tsv'],COL+['-efu'],COL+['-json'],COL+['-txt'],COL+['-m3u'],COL+['-m3u8'],['-csv'],['-json','alfa'],['-size','-size-format','1'],['-size','-size-format','2'],['-size','-size-format','3'],['-size','-dm','-date-format','1'],['-dm','-date-format','2'],['-dm','-date-format','3'],['-dm','-date-format','4'],
   ['-size','-no-digit-grouping'],['-size','-size-leading-zero'],['-size','-size-width','20'],['-no-header','-size','-csv'],['-double-quote','alfa'],['-csv','-double-quote'],['-export-csv','<OUT>.csv',*COL],['-export-efu','<OUT>.efu',*COL],['-export-json','<OUT>.json'],['-export-m3u','<OUT>.m3u'],['-export-m3u8','<OUT>.m3u8'],['-export-tsv','<OUT>.tsv',*COL],['-export-txt','<OUT>.txt','alfa'],
   ['-get-result-count'],['-get-result-count','alfa'],['-get-total-size'],['-get-total-size','ext:pdf'],['-get-folder-size',raiz+'\\Fotos'],['-get-run-count',raiz+'\\conteudo utf8.txt'],['-get-everything-version'],['-version'],['-help'],['-h'],
   ['-set-run-count',raiz+'\\conteudo utf8.txt','7'],['-run-count','runcount:>0'],['-inc-run-count',raiz+'\\conteudo utf8.txt'],['-get-run-count',raiz+'\\conteudo utf8.txt'],['-run-count','-date-run-width','10','runcount:>0'],['-set-run-count',raiz+'\\conteudo utf8.txt','0'],['runcount:>0'],
   ['-no-such-switch'],['-n'],['-instance'],['-timeout','2000','alfa'],['-ipc1','alfa'],['-ipc2','alfa'],['-ipc3','alfa'],['-ipc2',*COL],['-highlight','alfa'],['-name-color','12','alfa'],['-pause','alfa'][1:],['-hide-empty-search-results',''],['-empty-search-help'],['-add-columns','size;dm','alfa'],['-columns','name;size','alfa'],['-size;width','alfa'],
   ['alfa|beta'],['!alfa'],['<alfa|beta>','ext:txt'],['"alfa beta"'],['çã'],['*.jpg'],['?????.*'],['-n','0'],['-n','1','-viewport-offset','1'],
   ['content:alfa'],['<ext:txt|ext:md>','content:a'],['-highlight','-columns','path;name;size','alfa'],['-csv','-highlight','-columns','name;full-path','alfa'],['-highlight','-highlight-color','12','path:dados','alfa'],['-sort','size','-columns','size;name','ext:jpg'],['-sort','extension;size-descending','-columns','extension;size'],['-sort','path;name-descending'],['-folders-first-always','-sort','size'],['-folders-first-never','-sort','size']]
if '--props' in a or '--sorts' in a: # every property as a column, eight at a time, or as the order of the list
    PR=[x for x in re.findall(r'^ *\{"[^"]*",\d+,\d+,-?\d+,"([^"]*)"',open(os.path.join(T,'..','src','propx15.h'),encoding='utf8').read(),re.M) if x and not any(k in x for k in('Free Disk','Used Disk','Date Indexed'))] # these three change while the test runs
    C=[['-csv','-n','8','<ext:txt|ext:pdf|folder:foto>','-columns','name;'+';'.join(PR[i:i+8])] for i in range(0,len(PR),8)] if '--props' in a else [['-sort',x+d] for i,x in enumerate(PR) for d in(('','-ascending','-descending')[i%3],)]
if opt('--part'): # --part 2/3: a third of the commands, to run several at once; those with run counts depend on each other and stay in the first
    k,m=map(int,opt('--part').split('/')); st=lambda c:'run-count' in ' '.join(c) or 'runcount' in ' '.join(c); u=[c for c in C if not st(c)]; C=([c for c in C if st(c)] if k==1 else [])+u[k-1::m]
O=N=None
try:
    O=L.Ev(orig,tmp,raiz,'orig',CONF,lng=package.LNG); N=L.Ev(exe,tmp,raiz,'novo',CONF,lng=package.LNG); z=time.time()+20
    while time.time()<z and not(O.n() and O.n()==N.n()): time.sleep(.1)
    print('items',O.n(),N.n()); time.sleep(.5)
    with ThreadPoolExecutor(3) as ex:
        for c in C:
            t0=time.time()
            x,y,*w=ex.map(lambda t:run(*t),[(es,O,c,0),(es,N,c,1),(es2,O,c,2)] if '-inc-run-count' not in c else [(es,O,c,0),(es,N,c,1)]); n+=1+len(w)
            for nome,v in(('this program',y),*(('es built here',v) for v in w)):
                if x!=v:
                    bad.append((nome,c)); print('DIFF',nome,c); q=next((i for i,(p,r) in enumerate(zip(x,v)) if p!=r),0); p,r=x[q],v[q]
                    if isinstance(p,bytes) and isinstance(r,bytes): i=next((i for i,(f,g) in enumerate(zip(p,r)) if f!=g),min(len(p),len(r))); print('   field',q,'at',i,len(p),len(r),'\n   original',p[max(0,i-60):i+90],'\n   other   ',r[max(0,i-60):i+90])
                    else: print('   original',str(x)[:200],'\n   other   ',str(v)[:200])
            if '-v' in a: print('%.1fs'%(time.time()-t0),c,x[0],len(x[1] or b''),(x[1] or b'')[:70])
finally:
    for s in(O,N):
        if s: s.fecha()
    for i in range(20): # the programs may still be closing their files
        if '--keep' in a or not os.path.exists(tmp): break
        shutil.rmtree(tmp,ignore_errors=True); time.sleep(.1)
print('%d checks, %d different'%(n,len(bad))); sys.exit(1 if bad else 0)
