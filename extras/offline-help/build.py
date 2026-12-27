#!/usr/bin/env python3
"""Builds Everything.chm from the pages in chm/.   python build.py [--out DIR]
The file is written directly, without HTML Help Workshop. The pages are stored without compression."""
import os,struct,sys
import search
R=os.path.dirname(os.path.abspath(__file__)); SRC=os.path.join(R,'chm')
TITLE,HOME,TOC,INDEX,NAME='Help on Everything','everything.htm','Everything.hhc','index.hhk','everything'
CHUNK=4096; G=bytes.fromhex
def enc(n):
    b=bytes([n&127]); n>>=7
    while n: b=bytes([n&127|128])+b; n>>=7
    return b
def system(head):
    e=lambda c,d:struct.pack('<HH',c,len(d))+d; z=lambda s:s.encode('ascii')+b'\0'
    # 4: language 1033, full-text search on. 13: a copy of #IDXHDR
    return struct.pack('<I',3)+e(4,struct.pack('<III',1033,0,1)+bytes(24))+e(2,z(HOME))+e(3,z(TITLE))+e(6,z(NAME))+e(0,z(TOC))+e(1,z(INDEX))+e(12,bytes(4))+e(13,head)+e(15,bytes(4))
def names():
    w='Uncompressed'; b=struct.pack('<H',len(w))+w.encode('utf-16le')+b'\0\0'; return struct.pack('<HH',len(b)//2+2,1)+b
def files():
    t=search.tables(SRC,TOC); o=[('/',b''),('/#SYSTEM',system(t['/#IDXHDR'])),*t.items(),('::DataSpace/NameList',names())]
    for d,s,f in os.walk(SRC):
        s.sort(); r=os.path.relpath(d,SRC).replace(os.sep,'/'); r='/' if r=='.' else '/'+r+'/'
        if r!='/': o.append((r,b''))
        o+=[(r+x,open(os.path.join(d,x),'rb').read()) for x in f]
    return sorted(o,key=lambda x:x[0].lower())
def chunks(rows,sig,head):
    """rows: encoded entries. Returns [(first row number, entries, quick reference)]"""
    out=[]; cur=[]; size=0
    for i,r in enumerate(rows):
        if cur and head+size+len(r)+2+2*((len(cur)+1)//5+1)>CHUNK: out.append(cur); cur=[]; size=0
        cur.append((i,r)); size+=len(r)
    out.append(cur); return out
def chunk(c,head):
    body=b''; q=[]; k=0
    for k,(_,r) in enumerate(c):
        if k and k%5==0: q.append(len(body))
        body+=r
    tail=b''.join(struct.pack('<H',x) for x in reversed(q))+struct.pack('<H',len(c)); free=CHUNK-len(head(0))-len(body)
    return head(free)+body+bytes(free-len(tail))+tail
def build(out):
    F=files(); data=b''; rows=[]
    for n,d in F: b=n.encode('utf8'); rows.append(enc(len(b))+b+enc(0)+enc(len(data) if d else 0)+enc(len(d))); data+=d
    L=chunks(rows,b'PMGL',20); n=len(L); lang=1033
    D=b''.join(chunk(c,lambda free,i=i:b'PMGL'+struct.pack('<IIii',free,0,i-1,i+1 if i+1<n else -1)) for i,c in enumerate(L)); root=-1; depth=1; total=n
    if n>1:
        up=[enc(len(b))+b+enc(i) for i,c in enumerate(L) for b in [F[c[0][0]][0].encode('utf8')]]; I=chunks(up,b'PMGI',8); assert len(I)==1
        D+=chunk(I[0],lambda free:b'PMGI'+struct.pack('<I',free)); root=n; depth=2; total=n+1
    guid=G('6a92025d2e21d0119df900a0c922e6ec')
    itsp=b'ITSP'+struct.pack('<IIIIIIiIIiII',1,84,10,CHUNK,2,depth,root,0,n-1,-1,total,lang)+guid+struct.pack('<Iiii',84,-1,-1,-1); assert len(itsp)==84
    a=0x60; b=a+0x18; c=b+84+len(D)
    head=b'ITSF'+struct.pack('<III',3,0x60,1)+struct.pack('>I',0)+struct.pack('<I',lang)+G('10fd017caa7bd0119e0c00a0c922e6ec11fd017caa7bd0119e0c00a0c922e6ec')+struct.pack('<QQQQQ',a,0x18,b,84+len(D),c); assert len(head)==0x60
    r=head+struct.pack('<IIQII',0x1fe,0,c+len(data),0,0)+itsp+D+data
    os.makedirs(os.path.dirname(out),exist_ok=True); open(out,'wb').write(r); print('%10d  %s  (%d pages and images)'%(len(r),out,sum(1 for n,d in F if d and n[:2] not in ('/#','/$','::'))-2))
if __name__=='__main__':
    a=sys.argv[1:]; build(os.path.join(os.path.abspath(a[a.index('--out')+1]) if '--out' in a else os.path.join(R,'build'),'Everything.chm'))
