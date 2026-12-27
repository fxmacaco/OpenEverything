"""Client for the protocol of the Everything Server plug-in: login, index snapshot and journal stream (Windows, no extra packages)."""
import ctypes as C,socket,struct
A=C.WinDLL('advapi32',use_last_error=True); P=C.c_void_p; U=C.c_uint32
A.CryptAcquireContextW.argtypes=[C.POINTER(P),C.c_wchar_p,C.c_wchar_p,U,U]; A.CryptCreateHash.argtypes=[P,U,P,U,C.POINTER(P)]; A.CryptHashData.argtypes=[P,C.c_char_p,U,U]; A.CryptDeriveKey.argtypes=[P,U,P,U,C.POINTER(P)]
A.CryptEncrypt.argtypes=[P,P,C.c_int,U,P,C.POINTER(U),U]; A.CryptDecrypt.argtypes=[P,P,C.c_int,U,P,C.POINTER(U)]
SALT=bytes.fromhex('872ff54406ca06550f555814a2353be5a2dae690'+'9c32bdfa3af4e3c683309dd8')
class Closed(Exception): pass
class Client:
    def __init__(s,port,user,password,host='127.0.0.1',timeout=8):
        s.c=socket.create_connection((host,port),5); s.c.settimeout(timeout); h=P()
        assert A.CryptAcquireContextW(C.byref(h),None,None,24,0xF0000000); s.h=h; s.k=[]
        for _ in range(2):
            x,k=P(),P(); assert A.CryptCreateHash(h,0x800c,None,0,C.byref(x)); d=SALT+password; assert A.CryptHashData(x,d,len(d),0); assert A.CryptDeriveKey(h,0x6610,x,0,C.byref(k)); s.k.append(k)
        s.c.sendall(struct.pack('<II',0x118,0)+s.enc((struct.pack('<I',len(user))+user).ljust(0x110,b'\0')))
    def enc(s,b):
        q=C.create_string_buffer(b,len(b)); n=U(len(b)); assert A.CryptEncrypt(s.k[0],None,0,0,q,C.byref(n),len(b)); return q.raw
    def dec(s,b):
        q=C.create_string_buffer(b,len(b)); n=U(len(b)); assert A.CryptDecrypt(s.k[1],None,0,0,q,C.byref(n)); return q.raw
    def rd(s,n):
        b=b''
        while len(b)<n:
            try: k=s.c.recv(n-len(b))
            except ConnectionError: k=b''
            if not k: raise Closed()
            b+=k
        return b
    def msg(s):
        a=s.dec(s.rd(16)); n,t=struct.unpack('<II',a[:8]); m=(n+15)&~15
        if m>16: a+=s.dec(s.rd(m-16))
        return t,a[8:n]
    def ask(s,t,b=b''): m=struct.pack('<II',8+len(b),t)+b; s.c.sendall(s.enc(m.ljust((len(m)+15)&~15,b'\0')))
    def snapshot(s):
        s.ask(1); r=b''
        while True:
            t,b=s.msg(); r+=b
            if not t: return r
    def journal(s,h,i,n): s.ask(2,struct.pack('<QQQ',h,i,n))
    def close(s): s.c.close()
class R:
    def __init__(s,b): s.b=b; s.i=0
    def raw(s,n):
        r=s.b[s.i:s.i+n]
        if len(r)<n: raise EOFError
        s.i+=n; return r
    def u8(s): return s.raw(1)[0]
    def be(s): return int.from_bytes(s.raw(8),'big')
    def num(s,mx=8):
        a=s.u8(); k=0
        while k<8 and a&(0x80>>k): k+=1
        off=sum(1<<(7*(j+1)) for j in range(k))
        if mx==4 and k>=4: return int.from_bytes(s.raw(4),'big')+off
        return ((a&((1<<(7-k))-1) if k<7 else 0)<<(8*k)|int.from_bytes(s.raw(k),'big'))+off
    def date(s):
        if s.b[s.i:s.i+1]==b'\xff': s.i+=1; return -1
        return s.be()
    def len(s): a=s.u8(); return a if a<255 else 255+s.num()
    def str(s): return s.raw(s.len()).decode('utf8','replace')
def snapshot(b):
    """(remap hash, journal id, next item, [(full path, dc, dm, attr)], [(full path, size, dc, dm, attr)])"""
    r=R(b); h=r.be(); j=r.be(); nx=r.num(); nf=r.num(); na=r.num(); out=[]
    for k,n in ((0,nf),(1,na)):
        pv=b''; L=[]
        for _ in range(n):
            p=r.num(); add=r.len(); cut=r.len(); pv=pv[:len(pv)-cut]+r.raw(add); z=(r.num()-1,) if k else (); L.append((p,pv.decode('utf8','replace'),*z,r.date(),r.date(),r.num(4)-1))
        out.append(L)
    assert r.i==len(b),(r.i,len(b)); F,A=out
    def full(i): p,n=F[i][:2]; return n if p>=nf else full(p)+'\\'+n
    return h,j,nx,[(full(i),*x[2:]) for i,x in enumerate(F)],[((full(x[0])+'\\' if x[0]<nf else '')+x[1],*x[2:]) for x in A]
def records(b):
    r=R(b); out=[]
    while True:
        i=r.i
        try:
            a=r.u8(); o=[a]
            if a:
                o+=[r.date(),r.date(),r.str(),r.str()]
                if a in(1,3,4,5,6,8,9,10): o+=[r.num()-1] if a in(6,8,9,10) else []; o+=[r.date(),r.date(),r.num(4)-1]
                if a in(4,9): o+=[r.date(),r.str()]
                if a in(3,4,8,9): o+=[r.str()]
            out.append(tuple(o))
        except EOFError: return out,b[i:]
def replay(x,recs):
    """names of the folders, and files with size, date modified and attributes, after the journal records"""
    F={p for p,*_ in x[3]}; A={p:(z,m,t) for p,z,c,m,t in x[4]}; J=lambda p,n:p+'\\'+n if p else n
    def tira(p): F.discard(p); A.pop(p,None); [F.discard(i) for i in list(F) if i.startswith(p+'\\')]; [A.pop(i) for i in list(A) if i.startswith(p+'\\')]
    def muda(p,q): 
        for S in(F,A):
            for i in [i for i in S if i==p or i.startswith(p+'\\')]:
                if S is F: F.discard(i); F.add(q+i[len(p):])
                else: A[q+i[len(p):]]=A.pop(i)
    for r in recs:
        if not r[0]: continue
        a,p=r[0],J(r[3],r[4])
        if a==1: F.add(p)
        elif a in(2,7): tira(p)
        elif a in(3,8): muda(p,J(r[3],r[-1]))
        elif a in(4,9): muda(p,J(r[-2],r[-1]))
        if a in(6,10): A[p]=(r[5],r[7],r[8])
    return sorted(F),sorted(i for i in A.items() if i[1][2]!=-1)
