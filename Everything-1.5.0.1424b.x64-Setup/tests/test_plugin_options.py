#!/usr/bin/env python3
"""Options of 1.5 with plug-ins: every page, the dialogs of Everything Server and what Apply writes, compared control by control.
python test_plugin_options.py --exe <Everything.exe> --original <Everything.exe> --plugins <folder> [--plugins2 <folder for this program>]
Opens windows: run it on a separate desktop or in a virtual machine."""
import sys,os,time,difflib,shutil,ctypes as C
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T)
src=open(os.path.join(T,'test_plugins.py'),encoding='utf8').read(); exec(compile(src[:src.index("\ntry:")],'test_plugins.py','exec')) # Side, dataset, ports
u=L.u; sm=L.sm; TV=0x1100
def items(tv):
    o=[]; it=sm(tv,TV+10,0,0)
    while it: o.append(it); it=sm(tv,TV+10,6,it)
    return o
def openopt(s):
    u.PostMessageW(s.h,0x111,0x9c8a,0); z=time.time()+8; d=None
    while time.time()<z and not d: d=next((x for x in s.tops() if L.cls(x)=='#32770'),None); time.sleep(.05)
    time.sleep(.5); return d
def ctl(s,d):
    o=[]
    for c in s.controles(d):
        if not c['vis'] or c['cls']=='SysTreeView32': continue
        t=c['txt'].replace(s.dir,'<DIR>').replace(str(s.ph),'<P>').replace(str(s.pe),'<P>').replace(str(s.ps),'<P>').replace('REA_'+os.path.basename(s.dir),'REA_X')
        if c['cls']=='ListBox': 
            n=sm(L.filhos(d)[[x['id'] for x in s.controles(d)].index(c['id'])],0x18b); t='items %s'%n
        o.append((c['id'],c['cls'],t,c['x'],c['y'],c['w'],c['h'],c['on'],hex(c['st']),hex(c['ex'])))
    return o
O=N=None; fail=True
try:
    O=Side(orig,'orig',DLL); N=Side(exe,'novo',DLL2); time.sleep(1.5); R=[]
    for s in(O,N):
        d=openopt(s); 
        if not d: print('no dialog',[(L.cls(x),L.txt(x)) for x in s.tops()]); R.append({}); continue
        tv=next(x for x in L.filhos(d) if L.cls(x)=='SysTreeView32'); I=items(tv); P={}
        for k,it in enumerate(I):
            sm(tv,TV+11,9,it); time.sleep(.12); P[k]=ctl(s,d)
        R.append(P); print(s.dir[-4:],'pages',len(I)); s.d=d; s.tv=tv; s.I=I
    A,B=R; tot=0
    for k in sorted(set(A)|set(B)):
        x,y=A.get(k,[]),B.get(k,[]); 
        if x!=y:
            print('PAGE',k,len(x),len(y)); 
            for l in x:
                if l not in y: print('   orig',l)
            for l in y:
                if l not in x: print('   ours',l)
        else: tot+=1
    print('same pages',tot,'of',len(set(A)|set(B)))
    def norm(s,t): return t.replace(s.dir,'<DIR>').replace(str(s.ph),'<P>').replace(str(s.pe),'<P>').replace(str(s.ps),'<P>').replace('REA_'+os.path.basename(s.dir),'REA_X').replace(raiz,'<R>')
    def dlgs(s,known): return [x for x in s.tops() if x not in known and L.cls(x)=='#32770']
    def find(s,id): return next((x for x in L.filhos(s.d) if u.GetDlgCtrlID(x)==id and u.IsWindowVisible(x)),None)
    def click(s,h): u.PostMessageW(u.GetParent(h),0x111,u.GetDlgCtrlID(h),h)
    def settext(h,t): b=C.create_unicode_buffer(t); sm(h,12,0,C.addressof(b)); u.SendMessageW(u.GetParent(h),0x111,u.GetDlgCtrlID(h)|0x3000000,h)
    out=[]
    for s in(O,N):
        X=[]
        def page(k): sm(s.tv,TV+11,9,s.I[k]); time.sleep(.3)
        page(22)
        for b in(1007,1008,1014,1015):
            h=find(s,b)
            if not h or not u.IsWindowEnabled(h): X.append(('button',b,bool(h))); continue
            kn=s.tops(); click(s,h); z=time.time()+3; d=None
            while time.time()<z and not d: d=next(iter(dlgs(s,kn)),None); time.sleep(.05)
            time.sleep(.3)
            if not d: X.append(('no dialog',b)); continue
            r=L.rect(d); o=L.rect(s.d); X.append((b,L.txt(d),r[2]-r[0],r[3]-r[1],r[0]-o[0],r[1]-o[1],hex(u.GetWindowLongW(d,-16)&0xffffffff),hex(u.GetWindowLongW(d,-20)&0xffffffff)))
            for c in ctl(s,d): X.append(('   ',c))
            e=[x for x in L.filhos(d) if L.cls(x)=='Edit']
            if b==1007 and e: settext(e[0],'novo'); time.sleep(.2); X.append(('after typing',[(u.GetDlgCtrlID(x),bool(u.IsWindowEnabled(x))) for x in L.filhos(d)])); u.PostMessageW(d,0x111,1,0)
            else: u.PostMessageW(d,0x111,2,0)
            time.sleep(.3)
        X+= [('list',c) for c in ctl(s,s.d)]
        page(23); h=find(s,18); settext(h,'maria'); time.sleep(.1); page(21); settext(find(s,1002),'127.0.0.1;::1'); time.sleep(.1)
        X.append(('apply on',bool(u.IsWindowEnabled(u.GetDlgItem(s.d,0x3e9)))))
        u.PostMessageW(s.d,0x111,0x3e9,0); time.sleep(1.2); X.append(('apply off',bool(u.IsWindowEnabled(u.GetDlgItem(s.d,0x3e9)))))
        X+=[('ini',l) for l in norm(s,open(s.pini,encoding='utf8').read()).splitlines()]
        out.append([tuple([a]+[norm(s,str(z)) for z in b]) for a,*b in X])
    a1,b1=out; print('lines',len(a1),len(b1))
    dif=list(difflib.unified_diff([str(x) for x in a1],[str(x) for x in b1],'original','ours',n=1,lineterm='')); fail=bool(dif) or tot<len(set(A)|set(B))
    for l in dif: print(l[:260])
    if '-v' in a: print(*a1,sep=chr(10))
finally:
    for s in(O,N):
        if s: s.fecha()
    shutil.rmtree(tmp,ignore_errors=True)
sys.exit(fail)
