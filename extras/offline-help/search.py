"""The index of words behind the Search tab of a .chm: $FIftiMain and the tables it refers to."""
import html,os,re,struct,unicodedata
NODE=4096
def fold(i):
    c=bytes([i]).decode('cp1252','replace') if i>127 else chr(i); two=dict(zip('ÆæŒœßÐðÞþØø',['ae','ae','oe','oe','ss','d','d','th','th','o','o']))
    if i<128 or c in two: return two.get(c,c)
    k=unicodedata.normalize('NFD',c)[0].lower(); return k if 'a'<=k<='z' else ' '
FOLD=[fold(i) for i in range(256)]
INLINE=re.compile(r'</?(b|i|u|a|font|span|strong|em|code)\b',re.I)
TITLE=re.compile(rb'<title>(.*?)</title>',re.I|re.S)
def words(raw):
    """[(word, 1 in the title)] of a page. None keeps the place of a word that is not stored: one with an apostrophe, equal to an earlier word"""
    s=raw.decode('latin1'); m=TITLE.search(raw); o=[]; plain=set()
    def cut(t,c):
        for x in re.finditer(r"[0-9][0-9a-z_.,']*|[a-z_][0-9a-z_']*",''.join(FOLD[ord(k)] for k in t.lower())):
            k=x.group().rstrip(".,'"); w=k.replace(',','').replace("'",'')
            if "'" in k and w in plain: o.append(None); continue
            if "'" not in k: plain.add(w)
            o.append((w,c))
    def ent(k): v=html.unescape(k.group()); return v if len(v)==1 and ord(v)<256 else ' '
    text=lambda t:re.sub(r'&#?\w[^\s;]*;?',ent,t)
    if m: cut(text(m.group(1).decode('latin1')),1)
    b=s[max(0,s.lower().find('<body')):]; b=re.sub(r'<!--.*?-->|<(script|style)\b.*?</\1>',' ',b,flags=re.S|re.I)
    cut(text(re.sub(r'<[^>]*>',lambda k:'\x01' if INLINE.match(k.group()) else ' ',b)).replace('\x01',''),0); return o
def le(n):
    b=b''
    while n>127: b+=bytes([n&127|128]); n>>=7
    return b+bytes([n])
def sr(v,r):
    """scale and root code of one number"""
    if v<1<<r: return '0'+format(v,'0%db'%r)
    n=v.bit_length(); return '1'*(n-r)+'0'+format(v&(1<<n-1)-1,'0%db'%(n-1))
def common(a,b):
    k=0
    while k<min(len(a),len(b)) and a[k]==b[k]: k+=1
    return k
def index(pages):
    """pages: the result of words() for each topic, in the order of the topics"""
    P={}; total=chars=high=0
    for d,o in enumerate(pages):
        total+=len(o)
        for i,x in enumerate(o):
            if x: P.setdefault((x[0].encode('latin1'),x[1]),{}).setdefault(d,[]).append(i); chars+=len(x[0]); high=max(high,i)
    out=bytearray(0x400); up=[]; leaf=b''; last=b''; prev=0; links=0; short=0
    def close():
        nonlocal leaf,last,prev
        a=len(out); out.extend(struct.pack('<IHH',0,0,NODE-8-len(leaf))+leaf.ljust(NODE-8,b'\0')); up.append((last,a))
        if prev: struct.pack_into('<I',out,prev,a)
        prev=a; leaf=b''; last=b''
    for (w,c),D in sorted(P.items()):
        a=0; post=b''
        for d,L in sorted(D.items()):
            bits=sr(d-a,2)+sr(len(L),1); a=d; q=0; links+=1
            for x in L: bits+=sr(x-q,5); q=x
            bits+='0'*(-len(bits)%8); post+=int(bits,2).to_bytes(len(bits)//8,'big')
        def entry(): k=common(last,w); return bytes([len(w)-k+1,k])+w[k:]+bytes([c])+le(len(D))+struct.pack('<IH',len(out),0)+le(len(post))
        e=entry()
        if len(leaf)+len(e)>NODE-8: close(); e=entry()
        leaf+=e; last=w; out+=post; short+=len(w)
    close(); root=b''; last=b''
    for w,a in up: k=common(last,w); root+=bytes([len(w)-k+1,k])+w[k:]+struct.pack('<IH',a,0); last=w
    assert len(root)<=NODE-2; at=len(out); out+=struct.pack('<H',NODE-2-len(root))+root.ljust(NODE-2,b'\0'); uniq={w for w,_ in P}
    struct.pack_into('<IIIIIIHH',out,0,0x280000,len(pages),at,0,len(up),at,2,7); out[0x1e:0x24]=bytes([2,2,2,1,2,5])
    struct.pack_into('<IIIIIIIIIII',out,0x2e,NODE,1,high,links,max(map(len,uniq)),total,len(uniq),chars,sum(map(len,uniq)),short,links)
    struct.pack_into('<I',out,0x5e,len(pages)-1); struct.pack_into('<II',out,0x7a,1252,1033); return bytes(out)
def urlhash(n):
    h=0
    for c in n: h=(h*43+{'/':44,'_':15}.get(c,ord(c)-(80 if c>='a' else 48)))&0xffffffff
    return h
def topics(src,toc):
    """The pages in the order of the contents, then the ones that are not in it"""
    t=open(os.path.join(src,toc),'rb').read().decode('latin1'); o=[]
    for x in re.findall(r'name="Local" value="([^"]+)"',t,re.I):
        x=x.replace('\\','/').lower().lstrip('/')
        if x not in o: o.append(x)
    rest=[os.path.relpath(os.path.join(d,x),src).replace(os.sep,'/') for d,_,f in os.walk(src) for x in f if x.lower().endswith('.htm')]
    return o,sorted(x for x in rest if x.lower() not in o)
def header(n):
    """#IDXHDR, also stored inside #SYSTEM"""
    f=0xffffffff; return struct.pack('<4s19I',b'T#SM',1,1,n,0,0,f,0,1,*[f]*7,0,1,0,0).ljust(4096,b'\0')
def tables(src,toc):
    a,b=topics(src,toc); names=a+b; raw=[open(os.path.join(src,n),'rb').read() for n in names]; strings=b'\0'; urls=b'\0'; T=[]; at=[]
    for i,n in enumerate(names):
        m=TITLE.search(raw[i]); at.append(len(strings)); strings+=(m.group(1) if m else n.encode())+b'\0'; T.append(len(urls)); urls+=bytes(8)+n.encode()+b'\0'
    order=sorted(range(len(names)),key=lambda i:urlhash(names[i])); place={i:k*12 for k,i in enumerate(order)}
    return {'/#TOPICS':b''.join(struct.pack('<IIIHH',0,at[i],place[i],6 if i<len(a) else 2,0) for i in range(len(names))),
            '/#URLTBL':b''.join(struct.pack('<III',urlhash(names[i]),i,T[i]) for i in order),'/#URLSTR':urls,'/#STRINGS':strings,'/#IDXHDR':header(len(names)),
            '/$FIftiMain':index([words(r) for r in raw]),'/$OBJINST':open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'tables','objinst.bin'),'rb').read()}
