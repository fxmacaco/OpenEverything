#pragma once
/* 1.5: conversoes e funcoes de numeros, datas, bits, hash, formatos e logica das formulas (casos de 14018ff40 no original) */
#include "fval15.h"
void fmt_size(u64 v,int m,WBuf *b); const WCHAR *T(int id); void fmt_dh(const SYSTEMTIME *t,WBuf *b);
/* ---- matematica da CRT do Windows ---- */
typedef double (*MF1)(double); typedef double (*MF2)(double,double);
static void *mfn(const char *n){ static HMODULE m; if(!m){ m=LoadLibraryW(L"ucrtbase.dll"); if(!m) m=LoadLibraryW(L"msvcrt.dll"); } return m?(void*)GetProcAddress(m,n):0; }
static double m1(const char *n,double x){ MF1 f=(MF1)mfn(n); return f?f(x):0; }
static double m2(const char *n,double x,double y){ MF2 f=(MF2)mfn(n); return f?f(x,y):0; }
/* parte inteira para baixo e para cima (o i64 minimo passa direto) */
static double m_fl(double x){ i64 l=(i64)x; if(l!=(i64)0x8000000000000000ull&&(double)l!=x) return (double)(l-(x<0)); return x; }
static double m_ce(double x){ i64 l=(i64)x; if(l!=(i64)0x8000000000000000ull&&(double)l!=x) return (double)(l+(x<0?0:1)); return x; }
static i64 m_pot(i64 b,i64 e){ i64 r=1; if(e<0) return 1; for(;;){ if(e&1) r=(i64)((u64)r*(u64)b); e>>=1; if(!e) return r; b=(i64)((u64)b*(u64)b); } }
/* 1401a25a0: modo 0 perto, -1 para baixo, 1 para cima; sg: o sinal inverte o modo */
static double m_arr(double x,int modo,int dg,BOOL sg){ if(sg&&x<0) modo=-modo; if(dg>0||dg<0){ double p=(double)m_pot(10,dg<0?-(i64)dg:dg),v=dg>0?x*p:x/p; if(modo>0) v=m_ce(v); else v=m_fl(modo?v:v+.5); return dg>0?v/p:v*p; }
  if(modo>0) return m_ce(x); if(!modo){ if(x<0) return m_ce(x-.5); x+=.5; } return m_fl(x); }
/* ---- texto e numero ---- */
static BOOL iswsp(WCHAR c){ return c==0x85||c==0xa0||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000; }
static int fv_hx(WCHAR c){ return c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1; }
static BOOL fv_eqi(const WCHAR *s,const char *z){ for(;*z;s++,z++){ WCHAR c=*s; if(c>='A'&&c<='Z') c+=32; if(c!=(u8)*z) return FALSE; } return !*s; }
static u64 fv_hex(const WCHAR **p){ u64 v=0; int h; while((h=fv_hx(**p))>=0){ v=v*16+(u64)h; (*p)++; } return v; }
/* 140367e20 */
static i64 tx_int(const WCHAR *s){ BOOL g=FALSE; u64 v=0; if(*s=='0'&&(s[1]|32)=='x'){ s+=2; return (i64)fv_hex(&s); } if(*s=='-') g=TRUE,s++; while(dig(*s)) v=v*10+(*s++-'0'); return (i64)(g?0-v:v); }
/* 140367eb0 e 140367f60: ponto fixo com n casas */
static i64 tx_fix(const WCHAR *s,int n){ BOOL g=FALSE; u64 v=0; int k=0; if(*s=='-') g=TRUE,s++; while(dig(*s)) v=v*10+(*s++-'0'); if(*s=='.') for(s++;k<n&&dig(*s);k++) v=v*10+(*s++-'0'); for(;k<n;k++) v*=10; return (i64)(g?0-v:v); }
/* 140363d10: _fcvt com n casas; tira os zeros do fim, menos a primeira casa */
static void re_cas(WBuf *b,double d,int n){ static int (*fc)(char*,size_t,double,int,int*,int*); char y[40],*z=y+1; int dc=0,sg=0; b->n=0; if(!fc) fc=mfn("_ecvt_s"); if(!fc||fc(z,39,d,17,&dc,&sg)){ wb_str(b,L""); return; }
  /* o _fcvt da CRT antiga: 17 digitos e so entao o arredondamento na casa n */ int k=0; while(z[k]) k++; int q9=dc+n; if(d==0) z[0]=0,dc=-n; else if(q9<0) z[0]=0,dc=-n; else if(q9<k){ BOOL up=z[q9]>='5'; z[q9]=0; if(up){ int i=q9-1; while(i>=0&&z[i]=='9') z[i--]='0'; if(i>=0) z[i]++; else { *--z='1'; dc++; z[q9+1]=0; } } if(!*z) dc=-n; } const char *p=z; if(sg) wb_chr(b,'-'); BOOL zr=FALSE;
  if(dc<1){ wb_str(b,L"0."); for(int k=-dc;k>0;k--){ wb_chr(b,'0'); zr=TRUE; } } else { while(dc--) wb_chr(b,*p?(u8)*p++:'0'); wb_chr(b,'.'); } if(!*p){ if(!zr) wb_chr(b,'0'); } else while(*p) wb_chr(b,(u8)*p++);
  int q=0; while(q<b->n&&b->p[q]!='.') q++; int e=b->n; while(e>q+2&&b->p[e-1]=='0') e--; b->n=e; b->p[e]=0; }
static void re_txt(WBuf *b,double d){ re_cas(b,d,12); int q=0; while(q<b->n&&b->p[q]!='.') q++; if(b->n-q-1>6) re_cas(b,d,16); }
static void in_txt(WBuf *b,i64 v){ if(v<0) wb_chr(b,'-'); wb_u64(b,v<0?0-(u64)v:(u64)v); }
static void fv_para_txt(FV *v){ if(v->t==3) return; WBuf b={0}; if(v->t==1) in_txt(&b,v->i); else if(v->t==2) re_txt(&b,v->d); fv_wb(v,&b); }
static void fv_para_int(FV *v){ i64 i=v->t==1?v->i:v->t==2?(i64)v->d:v->t==3?tx_int(v->s):0; fv_int(v,i); }
static void fv_para_real(FV *v){ double d=v->t==2?v->d:v->t==1?(double)v->i:v->t==3?(double)tx_fix(v->s,6)*1e-06:0; fv_real(v,d); }
/* ---- datas ---- */
#define OLE0 0x14f35a9a90cc000ull
#define KDIA 1.1574074074074074e-12
/* 1401bb800 / 1401bb590: hora local para FILETIME, com vai-um; adj desconta 1 quando houve ajuste */
static i64 st_ft(SYSTEMTIME s,BOOL adj){ u64 k=0; if(!s.wMonth) s.wMonth=1; if(!s.wDay) s.wDay=1; if(s.wMilliseconds>999){ s.wSecond++; s.wMilliseconds=0; k=1; } if(s.wSecond>59){ s.wMinute++; s.wMilliseconds=s.wSecond=0; k=1; } if(s.wMinute>59){ s.wHour++; s.wMilliseconds=s.wSecond=s.wMinute=0; k=1; } BOOL z=s.wHour>23; if(z) s.wDay++;
  for(;;){ if(z){ k=1; s.wHour=s.wMinute=s.wSecond=s.wMilliseconds=0; } if(s.wMonth>12){ s.wYear++; s.wHour=s.wMinute=s.wSecond=s.wMilliseconds=0; s.wDay=s.wMonth=1; k=1; } if(s.wYear>0x786b) return -2; if(s.wYear<0x641) return 0; SYSTEMTIME u; FILETIME f; if(TzSpecificLocalTimeToSystemTime(0,&s,&u)&&SystemTimeToFileTime(&u,&f)) return (i64)((((u64)f.dwHighDateTime<<32)|f.dwLowDateTime)-(adj?k:0)); if(s.wDay==1) return s.wYear>0x641?-1:0; s.wDay=1; s.wMonth++; z=TRUE; } }
static BOOL ft_st(u64 t,SYSTEMTIME *s){ FILETIME f={(DWORD)t,(DWORD)(t>>32)}; return t!=~0ull&&FileTimeToSystemTime(&f,s); }
static BOOL ft_loc(u64 t,SYSTEMTIME *s){ SYSTEMTIME u; if(!ft_st(t,&u)) return FALSE; return SystemTimeToTzSpecificLocalTime(0,&u,s); } /* 1401bba30 */
static i64 loc_utc(u64 t){ SYSTEMTIME s; if(!ft_st(t,&s)) return -1; i64 r=st_ft(s,FALSE); return r==-1?-1:r+(i64)(t%10000); } /* 1401bb790 */
static u64 utc_loc(u64 t){ SYSTEMTIME s; FILETIME f; if(!ft_loc(t,&s)||!SystemTimeToFileTime(&s,&f)) return ~0ull; return (((u64)f.dwHighDateTime<<32)|f.dwLowDateTime)+t%10000; } /* 1401bbab0 */
static double u_d(u64 v){ return (i64)v<0?(double)(i64)v+18446744073709551616.0:(double)(i64)v; }
static double ft_ole(u64 t){ u64 l=utc_loc(t); return l==~0ull||l<OLE0?-1.0:u_d(l-OLE0)*KDIA; } /* 1401ccdc0 */
static i64 ole_ft(double d){ double v=d*864000000000.0+.5; i64 k=0; if(v>9.223372036854776e+18){ v-=9.223372036854776e+18; k=0x7fffffffffffffffll; if(v>9.223372036854776e+18){ v-=9.223372036854776e+18; k=-2; } } return loc_utc((u64)(i64)v+(u64)k+OLE0); } /* 1401cce20 */
static const WCHAR *dt_2(const WCHAR *s,WORD *o){ int n=2; WORD v=0; while(n--&&dig(*s)) v=(WORD)(v*10+(*s++-'0')); *o=v; return s; }
static int dt_ano(u32 y){ if(y>99) return (int)y; SYSTEMTIME n; DWORD mx; GetLocalTime(&n); y+=n.wYear/100*100; if(GetCalendarInfoW(LOCALE_USER_DEFAULT,1,CAL_ITWODIGITYEARMAX|CAL_RETURN_NUMBER,0,0,&mx)&&mx<y) y-=100; return (int)y; }
/* 140368280 / 140368450: aaaa-mm-dd, aaaammdd... com hora e fuso */
static i64 dt_iso(const WCHAR *s){ u64 v=0; int L=0; i64 fr=0; SYSTEMTIME t={0}; while(dig(*s)){ v=v*10+(*s++-'0'); L++; } u32 w=(u32)v; if(*s=='-'){ s++; t.wYear=(WORD)v; if(dig(*s)){ s=dt_2(s,&t.wMonth); if(*s=='-') s++; if(dig(*s)) s=dt_2(s,&t.wDay); } } else if(L==2) t.wDay=t.wMonth=1,t.wYear=(WORD)dt_ano(w); else if(L==4) t.wDay=t.wMonth=1,t.wYear=(WORD)w; else if(L==6){ u32 m=w/100%100; if(m<13) t.wMonth=(WORD)m,t.wDay=(WORD)(w%100),t.wYear=(WORD)dt_ano(w/10000); else t.wDay=1,t.wMonth=(WORD)(w%100),t.wYear=(WORD)(w/100); } else if(L==8) t.wDay=(WORD)(w%100),t.wMonth=(WORD)(w/100%100),t.wYear=(WORD)(w/10000); else return 0;
  if(*s!='T'&&*s!='t'&&*s!=' ') return st_ft(t,TRUE); s++; if(dig(*s)){ s=dt_2(s,&t.wHour); if(*s==':') s++; if(dig(*s)){ s=dt_2(s,&t.wMinute); if(*s==':') s++; if(dig(*s)){ s=dt_2(s,&t.wSecond); if(*s=='.'){ int k=1000000; for(s++;dig(*s);s++){ fr+=(*s-'0')*k; k/=10; } } } } }
  FILETIME f; if((*s|32)=='z'){ if(SystemTimeToFileTime(&t,&f)) return (i64)(((u64)f.dwHighDateTime<<32)|f.dwLowDateTime)+fr; return 0; } if(*s!='+'&&*s!='-') return st_ft(t,TRUE)+fr; WORD h,m; BOOL ng=*s=='-'; s=dt_2(s+1,&h); if(*s==':') s++; dt_2(s,&m); if(!SystemTimeToFileTime(&t,&f)) return 0; i64 z=(i64)(WORD)(m+h*60)*600000000ll,r=(i64)(((u64)f.dwHighDateTime<<32)|f.dwLowDateTime); return (ng?r+z:r-z)+fr; }
/* 1403682c0: texto para FILETIME; -1 = nao e' data */
static i64 tx_data(const WCHAR *s){ if(*s=='0'&&(s[1]|32)=='x'){ s+=2; return (i64)fv_hex(&s); } const WCHAR *p=s+(*s=='-'),*q=p; while(dig(*p)) p++; if(p>q&&*p=='.'&&dig(p[1])){ for(p++;dig(*p);p++); if(!*p) return ole_ft((double)tx_fix(s,9)*1e-09); }
  u64 v=0; for(p=s;dig(*p);p++) v=v*10+(*p-'0'); if(p==s) return -1; if(v>=100000000) return (i64)v; if(v>9999999) return dt_iso(s); if(v<100000&&!*p) return ole_ft((double)v); if(*p=='-'){ const WCHAR *z=p+1; while(dig(*z)) z++; if(v>999||(z>p+1&&p[1]=='-')) return dt_iso(s); }
  static HRESULT (WINAPI *vd)(const WCHAR*,LCID,ULONG,double*); static int (WINAPI *vs)(double,SYSTEMTIME*); if(!vd){ HMODULE m=LoadLibraryW(L"oleaut32.dll"); if(m) vd=(void*)GetProcAddress(m,"VarDateFromStr"),vs=(void*)GetProcAddress(m,"VariantTimeToSystemTime"); } double d; SYSTEMTIME t; i64 r=-1; if(vd&&vs&&vd(s,0x400,0,&d)>=0&&vs(d,&t)) r=st_ft(t,TRUE); return r==-1?dt_iso(s):r; }
/* 14018e910 */
static const WCHAR *fv_ws(const WCHAR *s){ while(*s==' '||(*s>=9&&*s<=13)||(*s>0x7f&&iswsp(*s))) s++; return s; }
static u64 m10(u64 v,int c){ if(v>=0x199999999999999aull) return ~0ull; u64 r=v*10+(u64)c; return r<v*10?~0ull:r; }
static void fv_para_num(FV *v){ if(!v->t){ fv_int(v,0); return; } if(v->t!=3) return; const WCHAR *s=v->s; if(*s=='0'&&(s[1]|32)=='x'){ s+=2; fv_int(v,(i64)fv_hex(&s)); return; } if(fv_eqi(s,"true")){ fv_int(v,1); return; } if(fv_eqi(s,"false")){ fv_int(v,0); return; }
  { const WCHAR *p=s; while(*p=='-') p++; BOOL dt=FALSE; for(;*p;p++) dt|=*p=='-'||*p=='/'; if(dt){ fv_real(v,ft_ole((u64)tx_data(s))); return; } }
  BOOL cy=FALSE,ng=FALSE,pt=FALSE,ch=FALSE; u64 n=0,d=1; s=fv_ws(s); if(*s=='$') cy=TRUE,s=fv_ws(s+1); if(*s=='-') ng=TRUE,s=fv_ws(s+1); if(!cy&&*s=='$') s=fv_ws(s+1);
  for(;*s;s++){ if(!dig(*s)){ if(*s=='`'||*s=='\'') continue; if(*s!='.'||s[1]=='.') break; pt=TRUE; } else if(!pt) n=m10(n,*s-'0'); else if(!ch){ u64 x; if(d*10<d||(x=m10(n,*s-'0'))==~0ull) ch=TRUE; else n=x,d*=10; } }
  if(pt){ double r=u_d(n)/u_d(d); fv_real(v,ng?-r:r); } else fv_int(v,(i64)(ng?0-n:n)); }
/* logico: texto vale o inteiro cru (14018e880) */
static i64 fv_bool(FV *v){ i64 r=v->t==1?v->i!=0:v->t==2?v->d!=0:v->t==3&&v->n?tx_int(v->s):0; fv_int(v,r); return r; }
/* argumento de data (14018fcb0): FILETIME em v->i ou nulo; f: inteiro pequeno e' data OLE */
static BOOL fv_data(FV *v,BOOL f){ i64 t; if(v->t==3){ t=v->n?tx_data(v->s):-1; if(t==-1){ fv_nulo(v); return FALSE; } fv_int(v,t); return TRUE; } if(v->t==2){ fv_int(v,ole_ft(v->d)); return TRUE; } if(!v->t) return FALSE; if(f&&v->i<10000000) fv_int(v,ole_ft((double)v->i)); return TRUE; }
/* inteiro ou nulo, real ou nulo (14018e7d0, 14018e820) */
static BOOL fv_ion(FV *v){ if(!v->t||(v->t==3&&!v->n)){ fv_nulo(v); return FALSE; } fv_para_int(v); return TRUE; }
static BOOL fv_ron(FV *v){ if(!v->t||(v->t==3&&!v->n)){ fv_nulo(v); return FALSE; } fv_para_real(v); return TRUE; }
/* 140195970: dia, mes e ano em data OLE; -1 = invalida */
static double dt_ole(int y,int m,int d){ WORD a=(WORD)y; m--; if(m<0){ a=(WORD)(a-1+m/12); m=m%12+12; } else if(m>11){ a=(WORD)(a+m/12); m%=12; } SYSTEMTIME s={0}; FILETIME f; s.wYear=a; s.wMonth=(WORD)(m+1); s.wDay=1; if(!SystemTimeToFileTime(&s,&f)) return -1; return u_d((((u64)f.dwHighDateTime<<32)|f.dwLowDateTime)-OLE0)*KDIA+(double)(d-1); }
static double tm_ole(int h,int m,int s){ if(s<0){ m+=s/60-1; s=s%60+60; } else if(s>59){ m+=s/60; s%=60; } if(m<0){ h+=m/60-1; m=m%60+60; } else if(m>59){ h+=m/60; m%=60; } return (double)((h%24*60+m)*60+s)*1.1574074074074073e-05; }
static BOOL bis(int y){ return (y%4==0&&y%100)||y%400==0; }
static int dmes(int y,int m){ static const u8 D[]={0,31,28,31,30,31,30,31,31,30,31,30,31}; return m==2&&bis(y)?29:D[m]; }
static int dano(int y,int m,int d){ static const short A[]={31,0,31,59,90,120,151,181,212,243,273,304,334}; return A[m]+(m>2&&bis(y))+d; }
static BOOL dt_dif(u64 p,u64 q,const WCHAR *u,int *o){ SYSTEMTIME a={0},b={0}; int r; if(p>q) return FALSE; ft_loc(p,&a); ft_loc(q,&b);
  if(fv_eqi(u,"y")){ r=b.wYear-a.wYear; if(b.wMonth*32+b.wDay<a.wMonth*32+a.wDay&&r) r--; } else if(fv_eqi(u,"m")){ r=(b.wYear-a.wYear)*12-a.wMonth+b.wMonth; if(b.wDay<a.wDay&&r) r--; } else if(fv_eqi(u,"d")) r=(int)ft_ole(q)-(int)ft_ole(p);
  else if(fv_eqi(u,"md")){ if(a.wDay<=b.wDay) r=b.wDay-a.wDay; else { int y=b.wYear,m=b.wMonth-1; if(m<1) m=12,y--; int n=dmes(y,m); r=b.wDay-(a.wDay<n?a.wDay:n)+n; } } else if(fv_eqi(u,"ym")){ r=b.wMonth-a.wMonth; if(b.wDay<a.wDay) r--; if(r<0) r+=12; }
  else if(fv_eqi(u,"yd")){ int y=b.wYear,n=dmes(y,a.wMonth),k=a.wDay<n?a.wDay:n; if(b.wMonth<a.wMonth||(b.wMonth==a.wMonth&&b.wDay<k)){ y--; n=dmes(y,a.wMonth); k=a.wDay<n?a.wDay:n; } r=dano(b.wYear,b.wMonth,b.wDay)-dano(y,a.wMonth,k); if(y<b.wYear) r+=bis(y)+365; } else return FALSE; *o=r; return TRUE; }
/* ---- formatos ---- */
/* 140359c70 */
static void f_data(WBuf *b,const SYSTEMTIME *t,u64 v,const WCHAR *f){ while(*f){ if(*f=='\\'&&f[1]){ wb_chr(b,f[1]); f+=2; continue; } const WCHAR *e=f+1; while(*e==*f) e++; int n=(int)(e-f); WCHAR c=*f,z[64],o[264]; if(c=='D'||c=='G'||c=='M'||c=='Y'||c=='d'||c=='g'||c=='y'||c=='H'||c=='T'||c=='h'||c=='m'||c=='s'||c=='t'){ BOOL dt=c=='D'||c=='G'||c=='M'||c=='Y'||c=='d'||c=='g'||c=='y'; if(c=='D'||c=='G'||c=='Y'||c=='T') c+=32; int k=n<63?n:63; for(int i=0;i<k;i++) z[i]=c; z[k]=0; if(!(dt?GetDateFormatW(LOCALE_USER_DEFAULT,0,t,z,o,260):GetTimeFormatW(LOCALE_USER_DEFAULT,0,t,z,o,260))) *o=0; wb_str(b,o); }
    else if(c=='S'){ u32 r=(u32)(v%10000000),d=1000000; for(int i=0;i<n;i++){ wb_chr(b,d?(WCHAR)('0'+r/d%10):'0'); d/=10; } } else wb_add(b,f,n); f=e; } }
static void f_dhora(WBuf *b,u64 v,const FV *f,BOOL utc){ SYSTEMTIME t; if(!(utc?ft_st(v,&t):ft_loc(v,&t))) return; if(f->n){ f_data(b,&t,v,f->s); return; } fmt_dh(&t,b); }
/* 14035abc0 */
static WCHAR lw(WCHAR c){ return c>='A'&&c<='Z'?c+32:c; }
static void f_fra(WBuf *b,u64 v,int n){ u32 r=(u32)(v%10000000),d=1000000; for(int i=0;i<n;i++){ wb_chr(b,d?(WCHAR)('0'+r/d%10):'0'); d/=10; } }
static void f_dur(WBuf *b,u64 v,const WCHAR *f){ if(v==~0ull) return; u64 tt=v/10000,r=tt; if(!f||!*f) f=tt/86400000?L"d:hh:mm:ss":tt/3600000?L"hh:mm:ss":L"mm:ss"; static const struct { char c; u32 u; } U[]={{'d',86400000},{'h',3600000},{'m',60000},{'s',1000}};
  while(*f){ if(*f=='\\'){ if(f[1]) wb_chr(b,f[1]),f+=2; else f++; continue; } if(*f=='['){ f++; r=tt; continue; } if(*f==']'){ f++; continue; } WCHAR c=lw(*f); if(c=='s'&&lw(f[1])=='s'&&lw(f[2])=='s'){ int n=0; while(lw(f[n])=='s') n++; f_fra(b,v,n); f+=n; continue; } if(*f=='0'||c=='f'){ int n=1,p=b->n; while(f[n]==*f) n++; f_fra(b,v,n); if(*f=='F'){ while(b->n>p+1&&b->p[b->n-1]=='0') b->n--; b->p[b->n]=0; } f+=n; continue; }
    int k=0; while(k<4&&U[k].c!=(char)c) k++; if(k==4||c>0x7f){ wb_chr(b,*f++); continue; } u64 q=r/U[k].u; r-=q*U[k].u; if(lw(f[1])==c){ if(q<10) wb_chr(b,'0'); f+=2; } else f++; wb_u64(b,q); } }
/* 14035d9c0 */
static void f_num(WBuf *b,const WCHAR *s,UINT cs){ WCHAR d[8]=L".",m[8]=L",",o[400]; GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_SDECIMAL,d,8); GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_STHOUSAND,m,8); NUMBERFMTW f={cs,1,3,d,m,1}; if(GetNumberFormatW(LOCALE_USER_DEFAULT,0,s,&f,o,400)) wb_str(b,o); else wb_str(b,s); }
static void f_tam(WBuf *b,u64 v,int t){ if(v==~0ull) return; if(t==5||t==6){ WBuf x={0},y={0}; wb_commas(&x,v); fmt_size(v,0,&y); wb_str(b,t==5?x.p:y.p); wb_str(b,L" ("); wb_str(b,t==5?y.p:x.p); if(t==6){ wb_chr(b,' '); wb_str(b,T(1171)); } wb_chr(b,')'); wb_free(&x); wb_free(&y); return; } fmt_size(v,t<0||t>4?2:t,b); }
static void f_atr(WBuf *b,u32 v){ static const struct { u32 m; char c; } M[]={{1,'R'},{2,'H'},{4,'S'},{0x10,'D'},{0x20,'A'},{0x8000,'V'},{0x20000,'X'},{0x80,'N'},{0x100,'T'},{0x400,'L'},{0x800,'C'},{0x1000,'O'},{0x2000,'I'},{0x4000,'E'},{0x100000,'U'},{0x80000,'P'},{0x400000,'M'}}; if(v!=~0u) for(int i=0;i<17;i++) if(v&M[i].m) wb_chr(b,(u8)M[i].c); }
static void f_rom(WBuf *b,i64 v){ static const char *const C[]={"","C","CC","CCC","CD","D","DC","DCC","DCCC","CM"},*const X[]={"","X","XX","XXX","XL","L","LX","LXX","LXXX","XC"},*const I[]={"","I","II","III","IV","V","VI","VII","VIII","IX"}; if(v<1||v>3999) return; for(i64 k=v/1000;k;k--) wb_chr(b,'M'); const char *z[3]={C[v/100%10],X[v/10%10],I[v%10]}; for(int k=0;k<3;k++) for(;*z[k];z[k]++) wb_chr(b,(u8)*z[k]); }
static void f_hx(WBuf *b,u64 v,int d){ int n=1; while(n<16&&v>>(n*4)) n++; for(;d>n;d--) wb_chr(b,'0'); while(n--) wb_chr(b,L"0123456789ABCDEF"[v>>(n*4)&15]); }
static void f_hxb(WBuf *b,const u8 *p,int n){ for(int i=0;i<n;i++){ wb_chr(b,L"0123456789ABCDEF"[p[i]>>4]); wb_chr(b,L"0123456789ABCDEF"[p[i]&15]); } }
/* ---- EVAL: a calculadora da caixa de pesquisa (140174860) ---- */
typedef struct { const WCHAR *p; int n,par,tern; } CA; typedef struct { BOOL r; i64 i; double d; } CN;
static void ca_i(CN *v){ if(v->r) v->r=FALSE,v->i=(i64)v->d; } static double ca_d(const CN *v){ return v->r?v->d:(double)v->i; } static BOOL ca_t(const CN *v){ return v->r?v->d!=0:v->i!=0; }
static BOOL ca_kw(CA *c,const char *k,BOOL cast){ const WCHAR *s=c->p; if(cast){ if(*s!='(') return FALSE; s=fv_ws(s+1); } for(;*k;k++,s++) if(lw(*s)!=(u8)*k) return FALSE; if(cast){ s=fv_ws(s); if(*s!=')') return FALSE; s++; } else if(*s>0x7f||dig(*s)||(lw(*s)>='a'&&lw(*s)<='z')||*s=='_') return FALSE; c->p=s; return TRUE; }
static BOOL ca_dec(const WCHAR *s){ while(dig(*s)) s++; return *s=='.'&&s[1]!='.'; }
static double ca_real(const WCHAR **p){ const WCHAR *s=*p; u64 n=0,d=1; BOOL ch=FALSE; while(dig(*s)) n=m10(n,*s++-'0'); if(*s=='.'&&s[1]!='.') for(s++;dig(*s);s++) if(!ch){ u64 x; if(d*10<d||(x=m10(n,*s-'0'))==~0ull) ch=TRUE; else n=x,d*=10; } *p=s; return u_d(n)/u_d(d); }
static i64 ca_int(const WCHAR **p){ const WCHAR *s=*p; u64 v=0; if(*s=='0'&&(s[1]|32)=='x'){ int h; for(s+=2;(h=fv_hx(*s))>=0;s++){ if(v>>60) return -1; v=v*16+(u64)h; } } else if(*s=='\''){ for(s++;*s;s++){ if(*s=='\''){ s++; break; } v=v*256+*s; } } else for(;*s;s++){ if(dig(*s)){ u64 x=v*10; if(x<v||x+(*s-'0')<x) return -1; v=x+(*s-'0'); } else if(*s!=','&&*s!='`'&&*s!='\''&&!((*s==' '||*s==0xa0)&&dig(s[1]))) break; } *p=s; return (i64)v; }
static BOOL ca_str(CA *c,CN *o){ if(*c->p!='"') return FALSE; WBuf a={0},b={0}; const WCHAR *s=c->p; int eq=0; for(int k=0;k<2;k++){ WBuf *w=k?&b:&a; for(s++;*s&&*s!='"';){ u32 u; const WCHAR *z; if(*s=='\\'&&(z=esc15(s+1,&u))){ wb_chr(w,(WCHAR)u); s=z; } else wb_chr(w,*s++); } if(*s) s++; if(!k){ int e=*s=='='?s[1]=='='?2:1:0; if(!e||s[e]!='"') break; c->p=s; s+=e; eq=e; } } const WCHAR *x=a.p?a.p:L"",*y=b.p?b.p:L""; if(eq){ o->r=FALSE; o->i=eq==1?eqf(x,a.n,y,b.n,0):!lstrcmpW(x,y)&&a.n==b.n; } else if(ca_dec(x)) o->r=TRUE,o->d=ca_real(&x); else o->r=FALSE,o->i=ca_int(&x); c->p=s; wb_free(&a); wb_free(&b); return TRUE; }
static void ca_ev(CA *c,int pr,CN *o){ if(++c->n>0x100){ while(*c->p) c->p++; return; } c->p=fv_ws(c->p); WCHAR k=*c->p; if(k=='!'){ c->p++; ca_ev(c,0xff,o); i64 z=!ca_t(o); o->r=FALSE; o->i=z; } else if(k=='~'){ c->p++; ca_ev(c,0xff,o); ca_i(o); o->i=~o->i; } else if(k=='-'){ c->p++; ca_ev(c,0xff,o); if(o->r) o->d=-o->d; else o->i=(i64)(0-(u64)o->i); }
  else if(ca_kw(c,"int64",TRUE)||ca_kw(c,"int",TRUE)){ ca_ev(c,0xff,o); ca_i(o); } else if(ca_kw(c,"double",TRUE)||ca_kw(c,"float",TRUE)){ ca_ev(c,0xff,o); if(!o->r) o->d=(double)o->i,o->r=TRUE; } else if(k=='('){ c->par++; c->p++; ca_ev(c,0,o); c->par--; if(*c->p==')') c->p++; } else if(ca_kw(c,"true",FALSE)) o->r=FALSE,o->i=1; else if(ca_kw(c,"false",FALSE)) o->r=FALSE,o->i=0; else if(ca_str(c,o)); else if(ca_dec(c->p)) o->r=TRUE,o->d=ca_real(&c->p); else o->r=FALSE,o->i=ca_int(&c->p);
  for(;*c->p&&!(c->par&&*c->p==')')&&!(c->tern&&*c->p==':');){ c->p=fv_ws(c->p); static const struct { const char *t; u8 l,r,op; } O[]={{"&&",4,5,1},{"||",3,4,2},{"<<",10,11,3},{">>",10,11,4},{"<=",9,10,5},{">=",9,10,6},{"==",8,9,7},{"!=",8,9,8},{"<>",8,9,8},{"*",13,14,9},{"/",13,14,10},{"%",13,14,11},{"+",12,13,12},{"-",12,13,13},{"<",9,10,14},{">",9,10,15},{"&",7,8,16},{"^",6,7,17},{"|",5,6,18},{"?",2,0,19},{"=",8,9,7}}; int i=0; for(;i<21;i++) if(*c->p==(u8)O[i].t[0]&&(!O[i].t[1]||c->p[1]==(u8)O[i].t[1])) break; if(i==21||pr>O[i].l) break; c->p+=O[i].t[1]?2:1; CN v={0}; int op=O[i].op;
    if(op==19){ BOOL t=ca_t(o); c->tern++; ca_ev(c,0,t?o:&v); c->tern--; if(*c->p==':') c->p++; ca_ev(c,0,t?&v:o); continue; } ca_ev(c,O[i].r,&v); BOOL r=o->r||v.r; double x=ca_d(o),y=ca_d(&v); i64 z=0; if(op==3||op==4||op==11||(op>=16&&op<=18)){ ca_i(o); ca_i(&v); z=op==3?(i64)((u64)o->i<<(v.i&63)):op==4?o->i>>(v.i&63):op==16?o->i&v.i:op==17?o->i^v.i:op==18?o->i|v.i:!v.i||v.i==-1?-!v.i:o->i%v.i; }
    else if(op==1) z=ca_t(o)&&ca_t(&v); else if(op==2) z=ca_t(o)||ca_t(&v); else if(op>=9){ if(op<=13){ if(r){ o->d=op==9?x*y:op==10?x/y:op==12?x+y:x-y; o->r=TRUE; continue; } u64 a=(u64)o->i,b=(u64)v.i; z=op==9?(i64)(a*b):op==12?(i64)(a+b):op==13?(i64)(a-b):v.i==0?(i64)((o->i<0)+0x7fffffffffffffffull):v.i==-1?(i64)(0-a):o->i/v.i; } else z=op==14?(r?x<y:o->i<v.i):(r?x>y:o->i>v.i); }
    else if(op==5) z=r?!(y<x):o->i<=v.i; else if(op==6) z=r?!(x<y):o->i>=v.i; else { z=r?x==y:o->i==v.i; if(op==8) z=!z; } o->r=FALSE; o->i=z; } c->n--; }
/* ---- propriedades ---- */
static Item *fv_it; /* item em avaliacao */
static BOOL fv_agok; static u64 fv_ag; static u64 fv_agora(void){ if(!fv_agok){ FILETIME f; GetSystemTimeAsFileTime(&f); fv_ag=((u64)f.dwHighDateTime<<32)|f.dwLowDateTime; fv_agok=TRUE; } return fv_ag; }
static const WCHAR *cv_get(const Item *i,int k);
void item_col(Item *i,int c,WBuf *b);
/* valor da propriedade como o motor ve (140195ba0): inteiros e reais crus, o resto e' o texto da coluna */
#define C_CONT 0x7000 /* content: nao tem coluna */
static void fv_prop(Item *i,int c,FV *r){ WBuf b={0}; u64 v=0; fv_nulo(r); if(c==C_CONT){ if(!i->folder){ WBuf f={0}; item_full(i,&f); if(ct_texto(f.p,&b)<0) b.n=0; wb_free(&f); } if(b.p) b.p[b.n]=0; fv_wb(r,&b); return; } if(c<S_N){ switch(c){ case S_FLIST: if(!i->flist){ fv_txt(r,L"",0); return; } item_col(i,c,&b); fv_wb(r,&b); return; case S_NAME: fv_txt(r,i->name,i->len); return; case S_SIZE: if(!i->folder||i->hs) fv_int(r,(i64)i->size); return; case S_DM: v=i->dm; break; case S_DC: v=i->dc; break; case S_DA: v=i->da; break; case S_DR: v=i->dr; break; case S_RC: v=i->rc; break; case S_ATTR: fv_int(r,i->attr); return; case S_RUNS: fv_int(r,i->runs); return; default: item_col(i,c,&b); fv_wb(r,&b); return; } if(v&&v!=~0ull) fv_int(r,(i64)v); return; }
  int p=c-S_N; if(p>=235&&p<=237) return; if(p==238){ fv_int(r,0); wb_free(&b); for(int z=0;z<10;z++){ if(z) wb_chr(&b,';'); if(cv_rx&&col_q) q_cap(col_q->root,i,z,&b); } fv_wb(r,&b); return; } if(p>=210&&p<=219&&!cv_rx){ fv_txt(r,L"",0); return; } if(p>=328&&p<=343){ const WCHAR *s=cv_get(i,p-328); fv_txt(r,s?s:L"",wlen(s?s:L"")); return; } int k=px_get(i,p,&v,&b); if(!k){ wb_free(&b); switch(px_ty(p)){ case 1: case 2: case 3: case 4: case 5: case 6: case 11: case 12: case 13: return; } fv_txt(r,L"",0); return; }  switch(p){
    case 261: case 347: case 207: wb_free(&b); ZeroMemory(&b,sizeof b); item_col(i,c,&b); fv_wb(r,&b); return; /* nomes em texto */
    case 172: fv_int(r,k=='T'&&b.n&&b.p[0]=='L'?2:0); wb_free(&b); return; case 189: { const WCHAR *z=b.p?b.p:L""; fv_int(r,(i64)fv_hex(&z)); wb_free(&b); return; }
    case 205: case 208: { WBuf f={0}; DWORD a=0; item_full(i,&f); if(p==205){ HMODULE m=GetModuleHandleW(L"advapi32.dll"); BOOL (WINAPI *e)(LPCWSTR,LPDWORD)=m?(void*)GetProcAddress(m,"FileEncryptionStatusW"):0; if(e) e(f.p,&a); } else { WCHAR z[4]={f.p[0],':','\\',0}; a=GetDriveTypeW(f.p[1]==':'?z:f.p); } wb_free(&f); wb_free(&b); fv_int(r,a); return; }
    case 15: { int o=0; if(!b.n) item_col(i,c,&b); for(int z=0;z<b.n;z++) if(b.p[z]!=' ') b.p[o++]=b.p[z]; b.n=o; if(b.p) b.p[o]=0; fv_wb(r,&b); return; }
    case 274: case 275: case 276: wb_free(&b); fv_int(r,(i64)(v/10000)); return; case 277: case 278: case 279: { SYSTEMTIME t; wb_free(&b); if(ft_loc(v,&t)) fv_int(r,(t.wYear*13+t.wMonth)*32+t.wDay); return; } }
  if(px_ty(p)==20){ BOOL y=k=='T'?b.n&&(b.p[0]=='Y'||b.p[0]=='1'):v!=0; wb_free(&b); fv_txt(r,y?L"1":L"0",1); return; } if(k=='T'){ fv_wb(r,&b); return; } wb_free(&b); switch(px_ty(p)){ case 4: case 12: fv_real(r,(double)((float)(int)v*.001f)); return; case 13: fv_real(r,(double)((float)(int)v*1e-6f)); return; case 1: case 2: case 3: case 5: case 6: case 11: fv_int(r,(i64)v); return; } if(k=='D'){ fv_int(r,(i64)v); return; } item_col(i,c,&b); fv_wb(r,&b); }
/* item provisorio de um caminho do disco */
static BOOL it_disco(const WCHAR *f,Item *t,Item *pai,WCHAR **nm,WCHAR **dir){ int L=wlen(f),s; if(L&&f[L-1]=='\\') L--; for(s=L;s>0&&f[s-1]!='\\';) s--; *nm=wndup(f+s,L-s); *dir=wndup(f,s>1?s-1:s); ZeroMemory(t,sizeof *t); ZeroMemory(pai,sizeof *pai); pai->name=*dir; pai->len=wlen(*dir); pai->folder=pai->root=1; t->name=*nm; t->len=L-s; t->parent=pai; WIN32_FILE_ATTRIBUTE_DATA d; if(!GetFileAttributesExW(f,GetFileExInfoStandard,&d)) return FALSE; t->attr=d.dwFileAttributes; t->folder=(d.dwFileAttributes&16)!=0; t->size=t->folder?0:((u64)d.nFileSizeHigh<<32)|d.nFileSizeLow; t->dm=((u64)d.ftLastWriteTime.dwHighDateTime<<32)|d.ftLastWriteTime.dwLowDateTime; t->dc=((u64)d.ftCreationTime.dwHighDateTime<<32)|d.ftCreationTime.dwLowDateTime; t->da=((u64)d.ftLastAccessTime.dwHighDateTime<<32)|d.ftLastAccessTime.dwLowDateTime; return TRUE; }
static BOOL abs15(const WCHAR *s){ if(*s=='\\'&&s[1]=='\\') return TRUE; if(*s&&s[1]==':'&&((lw(*s)>='a'&&lw(*s)<='z')||*s==':')) return TRUE; for(;*s&&*s!=':';s++) if(!((lw(*s)>='a'&&lw(*s)<='z')||*s=='+'||*s=='-'||*s=='.')) return FALSE; return *s==':'&&s[1]=='/'&&s[2]=='/'; }
static Item *it_acha(const WCHAR *s,BOOL cs){ int L=wlen(s); if(!pdb||!L||!abs15(s)) return 0; WCHAR *z=wndup(s,L>3&&s[L-1]=='\\'?L-1:L); Item *i=db_find(pdb,z); if(i&&cs){ WBuf b={0}; item_full(i,&b); if(lstrcmpW(b.p,z)) i=0; wb_free(&b); } mem_free(z); return i; }
static int fv_nome(const WCHAR *s,int n){ WCHAR w[24]; int m=0; for(int i=0;i<n&&m<23;i++) if(s[i]!='-') w[m++]=s[i]; w[m]=0; if(fv_eqi(w,"content")) return C_CONT; if(fv_eqi(w,"attribute")||fv_eqi(w,"casesensitivedir")) return -1; if(fv_eqi(w,"filelistname")||fv_eqi(w,"filelistfilename")) return S_FLIST; return col_named(s,n); }
static void fn_prop(FV *a,FV *b,int m,FV *r){ /* m: 0 indice, 1 indice ou disco, 2 disco */ int c; if(!a->n||(c=fv_nome(b->s,b->n))<0) return; WBuf f={0}; if(!abs15(a->s)&&fv_it){ item_path(fv_it,&f); if(f.n&&f.p[f.n-1]!='\\') wb_chr(&f,'\\'); } wb_add(&f,a->s,a->n); if(m<2){ Item *i=it_acha(f.p,FALSE); if(i&&(m||c<S_N||c==C_CONT||pr_idx(px_key(c-S_N)-K_P0))) fv_prop(i,c,r); if(i||!m){ wb_free(&f); return; } }
  Item t,p; WCHAR *n,*d; BOOL ok=it_disco(f.p,&t,&p,&n,&d); if(c==S_NAME||c==S_EXT||ok) if(c!=S_PATH) fv_prop(&t,c,r); mem_free(n); mem_free(d); wb_free(&f); }
static u64 fn_rnd(void){ static u64 s; if(!s){ LARGE_INTEGER q; FILETIME f; QueryPerformanceCounter(&q); GetSystemTimeAsFileTime(&f); s=(u64)q.QuadPart*0x9e3779b97f4a7c15ull^(((u64)f.dwHighDateTime<<32)|f.dwLowDateTime)^((u64)GetCurrentProcessId()<<40); if(!s) s=1; } s^=s>>12; s^=s<<25; s^=s>>27; return s*0x2545f4914f6cdd1dull; }
static BOOL fv_igual(FV *a,FV *b){ if(a->t==3||b->t==3){ fv_para_txt(a); fv_para_txt(b); return eqf(a->s,a->n,b->s,b->n,F_DIA); } if(!a->t||!b->t) return a->t==b->t; if(a->t!=2&&b->t!=2) return a->i==b->i; fv_para_real(a); fv_para_real(b); return a->d==b->d; }
static void fv_copia(FV *r,const FV *v){ switch(v->t){ case 1: fv_int(r,v->i); break; case 2: fv_real(r,v->d); break; case 3: fv_txt(r,v->s,v->n); break; default: fv_nulo(r); } }
static BOOL fq(const char *a,const char *b){ while(*a&&*a==*b) a++,b++; return *a==*b; }
#define E(s) fq(nome,s)
static BOOL fn_func(const char *nome,FV *a,int na,FV *r){ static FV nl[6]; FV *A[5]; for(int i=0;i<5;i++){ if(i>=na) fv_nulo(&nl[i]); A[i]=i<na?&a[i]:&nl[i]; } FV *x=A[0],*y=A[1],*z=A[2]; WBuf b={0};
#define INT(v) (fv_para_int(v),(v)->i)
#define REA(v) (fv_para_real(v),(v)->d)
#define TXT(v) (fv_para_txt(v),(v)->s)
#define RI(e) do{ fv_int(r,(i64)(e)); return TRUE; }while(0)
#define RD(e) do{ fv_real(r,(e)); return TRUE; }while(0)
#define RB do{ fv_wb(r,&b); return TRUE; }while(0)
  static const char *const T1[]={"acos","asin","atan","cos","cosh","exp","log10","sin","sinh","tan","tanh"};
  switch(*nome){
  case 'a': if(E("abs")){ if(!x->t) return TRUE; fv_para_num(x); if(x->t==2) RD(x->d<0?-x->d:x->d); RI(x->i<0?0-(u64)x->i:(u64)x->i); }
    if(E("acosh")){ double v=REA(x); RD(m1("log",m1("sqrt",v*v-1)+v)); } if(E("asinh")){ double v=REA(x); RD(m1("log",m1("sqrt",v*v+1)+v)); } if(E("atanh")){ double v=REA(x); RD((m1("log",v+1)-m1("log",1-v))*.5); } if(E("atan2")) RD(m2("atan2",REA(y),REA(x)));
    if(E("and")){ if(!na) RI(0); for(int i=0;i<na;i++) if(!fv_bool(&a[i])) RI(0); RI(1); } break;
  case 'b': if(E("bitand")) RI(INT(x)&INT(y)); if(E("bitor")) RI(INT(x)|INT(y)); if(E("bitxor")) RI(INT(x)^INT(y)); if(E("bitlshift")) RI((u64)INT(x)<<(INT(y)&63)); if(E("bitrshift")) RI(INT(x)>>(INT(y)&63));
    if(E("byteswapuint16")){ u16 v=(u16)INT(x); RI((u16)(v>>8|v<<8)); } if(E("byteswapuint32")) RI(__builtin_bswap32((u32)INT(x))); if(E("byteswapuint64")) RI(__builtin_bswap64((u64)INT(x))); break;
  case 'c': if(E("ceiling")){ double v=REA(x),s=1; if(fv_ron(y)){ s=y->d; if(s==0) return TRUE; } RD(m_ce(v/s)*s); } if(E("crc32")||E("crc64")){ hash:; int k=E("crc32")?0:E("crc64")?1:E("md5")?2:E("sha1")?3:E("sha256")?4:E("sha384")?5:6,n; TXT(x); char *u=w_to_utf8(x->s,x->n,&n); Hs h; u8 o[64]; ZeroMemory(&h,sizeof h); if(hs_on(&h,k)){ if(n) hs_up(&h,(u8*)u,(DWORD)n); hs_off(&h,o); hs_txt(&b,k,o); } mem_free(u); RB; } break;
  case 'd': if(E("date")){ if(fv_ion(x)&fv_ion(y)&fv_ion(z)){ double v=dt_ole((int)x->i,(int)y->i,(int)z->i); if(v>=0) RD(v); } return TRUE; } if(E("datedif")){ int o; if((fv_data(x,TRUE)&fv_data(y,TRUE))&&dt_dif((u64)x->i,(u64)y->i,TXT(z),&o)) RI(o); return TRUE; }
    if(E("datevalue")){ if(fv_data(x,FALSE)){ u64 l=utc_loc((u64)x->i); if(l!=~0ull&&(l=l/DAY*DAY)>=OLE0) RD(u_d(l-OLE0)*KDIA); } return TRUE; } if(E("day")){ parte:; if(!fv_data(x,TRUE)) return TRUE; SYSTEMTIME t; if(!ft_loc((u64)x->i,&t)) return TRUE; if(E("day")) RI(t.wDay); if(E("hour")) RI(t.wHour); if(E("minute")) RI(t.wMinute); if(E("month")) RI(t.wMonth); if(E("second")) RI(t.wSecond); if(E("year")) RI(t.wYear); int w=t.wDayOfWeek; i64 k=fv_ion(y)?y->i:1; if(k==1) RI(w+1); if(k==2) RI(w?w:7); if(k==3) RI(w?w-1:6); return TRUE; }
    if(E("dec2hex")){ if(fv_ion(x)){ i64 d=0; if(na>1&&(d=INT(y))<0) d=0; f_hx(&b,(u64)x->i,d>256?256:(int)d); } RB; } if(E("degrees")) RD(REA(x)*180.0*0.3183098861837907); break;
  case 'e': if(E("edate")){ BOOL k=fv_data(x,TRUE); i64 n=INT(y); SYSTEMTIME t; if(k&&ft_loc((u64)x->i,&t)){ double v=dt_ole(t.wYear,(int)(t.wMonth+(int)n),t.wDay); if(v>=0) RD(v); } return TRUE; } if(E("eval")){ CA c={TXT(x),0,0,0}; CN o={0}; ca_ev(&c,0,&o); if(o.r) RD(o.d); RI(o.i); }
    if(E("even")){ fv_para_num(x); if(x->t==2) RD(m_arr(x->d*.5,1,0,TRUE)*2); RI((x->i<0?x->i-1:x->i+1)/2*2); } if(E("exefilename")||E("exelocation")){ WCHAR w[1024]; int L=(int)GetModuleFileNameW(0,w,1024); if(E("exelocation")){ while(L>0&&w[L-1]!='\\') L--; if(L) L--; } wb_add(&b,w,L); RB; }
    if(E("exists")){ existe:; TXT(x); i64 c=INT(y); Item *i=it_acha(x->s,c!=0); RI(i&&(E("exists")||!i->folder==E("fileexists"))); } if(E("existsondisk")){ disco:; DWORD v=x->t||1?GetFileAttributesW(TXT(x)):0; RI(v!=~0u&&(E("existsondisk")||!(v&16)==E("fileexistsondisk"))); } break;
  case 'f': if(E("fileexists")||E("folderexists")) goto existe; if(E("fileexistsondisk")||E("folderexistsondisk")) goto disco; if(E("floor")){ double v=REA(x),s=1; if(fv_ron(y)){ s=y->d; if(s==0) return TRUE; } RD(m_fl(v/s)*s); } if(E("filetime")){ if(fv_data(x,TRUE)) RI(x->i); return TRUE; } if(E("filetimetolocalfiletime")){ if(fv_data(x,TRUE)){ u64 l=utc_loc((u64)x->i); if(l!=~0ull) RI(l); } return TRUE; }
    if(E("formataspectratio")){ if(!fv_ron(x)) return TRUE; u32 v=(u32)(i64)((x->d+.0005)*1000.0); static const struct { u16 v; const char *t; } P[]={{0x232,"9:16"},{0x233,"9:16"},{0x271,"10:16"},{0x4a3,"19:16"},{0x4a4,"19:16"},{0x4e2,"5:4"},{0x535,"4:3"},{0x55f,"11:8"},{0x5dc,"3:2"},{0x613,"14:9"},{0x640,"16:10"},{0x682,"5:3"},{0x6d6,"7:4"},{0x6f1,"16:9"},{0x91d,"21:9"},{0xde3,"32:9"},{0x14d5,"48:9"}}; for(int i=0;i<17;i++) if(P[i].v==v){ for(const char *q=P[i].t;*q;q++) wb_chr(&b,(u8)*q); RB; } wb_u64(&b,v/1000); u32 f=v%1000; if(f){ WCHAR d[8]=L"."; GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_SDECIMAL,d,8); wb_str(&b,d); for(u32 k=100;f;k/=10){ wb_chr(&b,(WCHAR)('0'+f/k)); f%=k; } } wb_str(&b,L":1"); RB; }
    if(E("formatattributes")){ if(!fv_ion(x)) return TRUE; f_atr(&b,(u32)x->i); RB; } if(E("formatfileattributes")){ if(fv_ion(x)) f_atr(&b,(u32)x->i); RB; } if(E("formatdatetime")||E("formatfiletime")||E("formatfiletimeutc")){ BOOL k=fv_data(x,TRUE); TXT(y); if(k) f_dhora(&b,(u64)x->i,y,E("formatfiletimeutc")); RB; }
    if(E("formatduration")){ BOOL k=fv_ion(x)||(x->t==3); if(k){ TXT(y); if(x->i<0) wb_chr(&b,'-'); f_dur(&b,x->i<0?0-(u64)x->i:(u64)x->i,y->s); } RB; } if(E("formatindexjournalaction")){ if(fv_ion(x)){ int v=(int)(x->i&255); if(v>=1&&v<=10) wb_str(&b,T(2647+v)); } RB; }
    if(E("formatnumber")){ if(!x->t) RB; fv_para_num(x); WBuf q={0}; if(x->t==2) re_txt(&q,x->d); else in_txt(&q,x->i); f_num(&b,q.p,x->t==2?9:0); wb_free(&q); RB; } if(E("formatsize")){ if(fv_ion(x)) f_tam(&b,(u64)x->i,(int)INT(y)); RB; } break;
  case 'g': if(E("getproperty")||E("getindexedproperty")||E("getpropertyfromdisk")){ TXT(x); TXT(y); fn_prop(x,y,E("getproperty")?1:E("getindexedproperty")?0:2,r); return TRUE; } break;
  case 'h': if(E("hour")) goto parte; if(E("hex")){ if(x->t==1) f_hx(&b,(u64)x->i,0); else if(x->t==2) f_hx(&b,(u64)(i64)x->d,0); else if(x->t==3){ int n; char *u=w_to_utf8(x->s,x->n,&n); f_hxb(&b,(u8*)u,n); mem_free(u); } RB; } if(E("hex2dec")){ const WCHAR *s=TXT(x); if(*s=='0'&&(s[1]|32)=='x') s+=2; else if((*s|32)=='h') s++; RI(fv_hex(&s)); } break;
  case 'i': if(E("if")||E("iflen")){ BOOL t=E("if")?INT(x)!=0:(TXT(x),x->n!=0); fv_copia(r,t?y:z); return TRUE; } if(E("ifs")){ for(int i=0;i<na;i+=2) if(INT(&a[i])){ if(i+1<na) fv_copia(r,&a[i+1]); return TRUE; } return TRUE; } if(E("int")){ fv_para_num(x); RI(x->t==2?(i64)x->d:x->i); }
    if(E("isblank")){ TXT(x); RI(!x->n); } if(E("iserr")||E("iserror")) RI(!x->t); if(E("iseven")) RI(~INT(x)&1); if(E("isodd")) RI(INT(x)&1); if(E("islogical")) RI(x->t==1&&(x->i==0||x->i==1)); if(E("istext")) RI(x->t==3); if(E("isnontext")) RI(x->t!=3); if(E("isnumber")) RI(x->t==1||x->t==2);
    if(E("isabsolute")||E("isrelative")){ const WCHAR *s=TXT(x); BOOL t=(*s&&s[1]==':')||(*s=='\\'&&s[1]=='\\')||*s=='/'; if(!t&&*s){ while(*s&&*s!=':'&&((lw(*s)>='a'&&lw(*s)<='z')||*s=='+'||*s=='-'||*s=='.')) s++; t=*s==':'; } RI(t==E("isabsolute")); } break;
  case 'l': if(E("localfiletimetofiletime")){ if(fv_data(x,TRUE)){ i64 l=loc_utc((u64)x->i); if(l!=-1) RI(l); } return TRUE; } if(E("log")){ double v=REA(x); if(na<2) RD(m1("log10",v)); double s=REA(y); if(s==10) RD(m1("log10",v)); s=m1("log",s); RD(s!=0?m1("log",v)/s:0); } break;
  case 'm': if(E("minute")||E("month")) goto parte; if(E("md5")) goto hash; if(E("max")||E("min")){ BOOL mx=E("max"); FV *g=0; for(int i=0;i<na;i++){ FV *v=&a[i]; fv_para_num(v); if(!g){ g=v; continue; } BOOL t; if(v->t==2||g->t==2){ double p=v->t==2?v->d:(double)v->i,q=g->t==2?g->d:(double)g->i; t=mx?p>q:p<q; } else t=mx?v->i>g->i:v->i<g->i; if(t) g=v; } if(g) fv_copia(r,g); return TRUE; }
    if(E("mod")){ fv_para_num(x); fv_para_num(y); if(x->t==2||y->t==2){ if(REA(y)!=0) RD(m2("fmod",REA(x),y->d)); } else if(y->i) RI(y->i==-1?0:x->i%y->i); return TRUE; } break;
  case 'n': if(E("n")){ if(x->t==2) RD(x->d); if(x->t==1) RI(x->i); RI(x->t==3&&fv_eqi(x->s,"true")); } if(E("not")) RI(!fv_bool(x)); if(E("now")) RD(ft_ole(fv_agora())); break;
  case 'o': if(E("or")){ for(int i=0;i<na;i++) if(fv_bool(&a[i])) RI(1); RI(0); } break;
  case 'p': if(E("pi")) RD(3.141592653589793); if(E("power")){ fv_para_num(x); fv_para_num(y); if(x->t==2||y->t==2) RD(m2("pow",REA(x),REA(y))); RI(m_pot(x->i,y->i)); } if(E("product")){ soma:; BOOL p=E("product"),re=FALSE; i64 i=p; double d=p; for(int k=0;k<na;k++){ FV *v=&a[k]; fv_para_num(v); if(v->t==2&&!re) re=TRUE,d=(double)i; if(re){ double q=REA(v); d=p?d*q:d+q; } else i=p?(i64)((u64)i*(u64)v->i):(i64)((u64)i+(u64)v->i); } if(re) RD(d); RI(i); } break;
  case 'q': if(E("quotient")){ fv_para_num(x); fv_para_num(y); if(x->t==1&&y->t==1){ if(y->i) RI(y->i==-1?(i64)(0-(u64)x->i):x->i/y->i); } else if(REA(y)!=0) RI((i64)(REA(x)/y->d)); return TRUE; } break;
  case 'r': if(E("radians")) RD(REA(x)*3.141592653589793*0.005555555555555556); if(E("rand")) RI(fn_rnd()&0x7fffffffffffffffull); if(E("randbetween")){ i64 p=INT(x),q=INT(y); if(q<p){ i64 t=p; p=q; q=t; } i64 n=(i64)((u64)q-(u64)p+1); if(n>0) RI(fn_rnd()%(u64)n+(u64)p); return TRUE; }
    if(E("readuint8")||E("readuint16")||E("readuint32")||E("readuint64")){ int n=E("readuint8")?1:E("readuint16")?2:E("readuint32")?4:8; TXT(x); if(!x->n||!fv_ion(y)) return TRUE; HANDLE h=CreateFileW(x->s,GENERIC_READ,7,0,OPEN_EXISTING,0,0); if(h==INVALID_HANDLE_VALUE) return TRUE; LARGE_INTEGER o; u64 v=0; DWORD k=0; o.QuadPart=y->i; BOOL ok=SetFilePointerEx(h,o,0,0)&&ReadFile(h,&v,(DWORD)n,&k,0)&&k==(DWORD)n; CloseHandle(h); if(ok) RI(v); return TRUE; }
    if(E("roman")){ f_rom(&b,INT(x)); RB; } if(E("round")||E("rounddown")||E("roundup")){ double v=REA(x); int d=(int)INT(y); BOOL p=E("round"); RD(m_arr(v,p?0:E("roundup")?1:-1,d,!p)); } break;
  case 's': if(E("second")) goto parte; if(E("sha1")||E("sha256")||E("sha384")||E("sha512")) goto hash; if(E("sum")) goto soma; if(E("sign")){ fv_para_num(x); if(x->t==2) RI((x->d>0)-(x->d<0)); RI((x->i>0)-(x->i<0)); } if(E("sqrt")){ if(REA(x)>=0) RD(m1("sqrt",x->d)); return TRUE; }
    if(E("switch")){ for(int i=1;i<na;i+=2){ if(i==na-1){ fv_copia(r,&a[i]); return TRUE; } if(fv_igual(x,&a[i])){ fv_copia(r,&a[i+1]); return TRUE; } } return TRUE; } break;
  case 't': if(E("t")){ if(x->t==3) wb_add(&b,x->s,x->n); RB; } if(E("time")){ if(fv_ion(x)&fv_ion(y)&fv_ion(z)) RD(tm_ole((int)x->i,(int)y->i,(int)z->i)); return TRUE; } if(E("timevalue")){ if(fv_data(x,FALSE)){ u64 l=utc_loc((u64)x->i); if(l!=~0ull) RD(u_d(l%DAY)*KDIA); } return TRUE; } if(E("today")){ SYSTEMTIME t; if(ft_loc(fv_agora(),&t)){ double v=dt_ole(t.wYear,t.wMonth,t.wDay); if(v>=0) RD(v); } return TRUE; }
    if(E("trunc")){ fv_para_num(x); int d=(int)INT(y); if(x->t==1||d<1){ i64 v=INT(x); if(d<0){ i64 p=m_pot(10,-(i64)d); v=p?v/p*p:0; } RI(v); } double p=(double)m_pot(10,d); RD((double)(i64)(p*x->d)/p); } break;
  case 'v': if(E("value")){ if(!x->t) return TRUE; fv_para_num(x); if(x->t==2) RD(x->d); RI(x->i); } if(E("version")){ wb_str(&b,L"1.5.0.1424"); RB; } break;
  case 'w': if(E("weekday")) goto parte; break; case 'x': if(E("xor")){ i64 v=0; for(int i=0;i<na;i++) v^=fv_bool(&a[i]); RI(v); } break; case 'y': if(E("year")) goto parte; break; }
  for(int i=0;i<11;i++) if(E(T1[i])) RD(m1(T1[i],REA(x))); return FALSE; }
#undef E
#undef INT
#undef REA
#undef TXT
#undef RI
#undef RD
#undef RB
