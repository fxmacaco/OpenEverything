/* Consulta: analisador e avaliador, seguindo _db_query_term_parse_all do 1.4 (0044e5a0, 00448550, 00411e60). */
#include "db.h"
#include <shlobj.h>
#include <objbase.h>
#include <filter.h>
enum { F_CASE=1,F_WW=2,F_PATH=4,F_DIA=8,F_FILE=0x10,F_FOLDER=0x20,F_WILD=0x100,F_EXACT=0x200,F_REGEX=0x800,F_WWHOLE=0x1000,F_PRE=0x2000,F_SUF=0x4000,F_NP=0x8000,F_NW=0x10000,F_ST=0x20000,F_EN=0x40000,F_STEM=0x80000,F_LOC=0x100000,F_PW=0x200000,F_NOP=0x800000 /* 1.5: nopath: nem uma barra no termo procura no caminho */,F_ESC=0x2000000 /* 1.5: dentro de name:, stem: ou location: */,F_INI=0x1000000 /* 1.5: padrao terminado em barra: casa com qualquer pasta acima */,F_WC=0x400000 /* 1.5: wildcards: vale para o nome inteiro e nao realca */ };
enum { N_AND,N_OR,N_NOT,N_TERM };
enum { K_CHAR=200,K_ALL=0,K_NONE,K_TEXT,K_WILD,K_REGEX,K_SIZE,K_DATE,K_LEN,K_PARENTS,K_RUNS,K_CCOUNT,K_CFILES,K_CFOLD,K_EXT,K_ATTR,K_TYPE,K_INFOLDER,K_CHILD,K_ROOT,K_EMPTY,K_DUPE,K_START,K_END,K_COUNT,K_FLIST,K_FLISTNAME,K_CONTENT,K_IMG,K_BITS,K_ORIENT,K_MEDIA,K_TRACK,K_FSI,K_FRN,K_SHELL,K_PROP,K_REL,K_ANC,K_AATTR,K_PDEP,K_DPART,K_HEXN,K_EXIST,K_CVAL,K_DUP15,K_SIG,K_LEAF,K_ATRIB,K_COLF };
int q_dup14=0x3e; /* 1.4 (FUN_00411e60): sizedupe:, dcdupe:, dmdupe:, dadupe: e attribdupe: so valem com a propriedade indexada e com ordenacao rapida; bit 0: tamanho das pastas */
typedef struct QN { int op,kind,flags,sub; struct QN *a,*b; WCHAR *txt; int len; u64 lo,hi,lo2,hi2; Regex *rx; WCHAR **list; int nlist; u32 limit,seen; Item **dv; int nd; struct Term *inner; struct QN *next; short dk[6]; u8 da[6],nk,dm;
 struct FCod *fc; struct QN *cf; u8 fm; /* termo filter: 1 existe, 2 nao existe */
 } QN;
struct Query { QN *root,*all; QOpt o; int max;
 struct CVT *cv; BOOL atr;
};
typedef struct { const WCHAR *p; int depth; Query *q; const QMacro *m; int nm; BOOL neg;  int lk; BOOL nf; } PS; static BOOL q_ipc; /* pesquisa pedida pela linha de comando ou por outro programa: formula de coluna nao acha nada */
static QN *nn(Query *q,int op){ QN *n=mem_zalloc(sizeof *n); n->op=op; n->next=q->all; q->all=n; return n; }
static BOOL lit(const WCHAR **p,const char *s){ const WCHAR *q=*p; while(*s){ if(*q!=(WCHAR)*s) return FALSE; q++; s++; } *p=q; return TRUE; }
static BOOL liti(const WCHAR **p,const char *s){ const WCHAR *q=*p; while(*s){ WCHAR c=*q; if(c>='A'&&c<='Z') c+=32; if(c!=(WCHAR)*s) return FALSE; q++; s++; } *p=q; return TRUE; }
static BOOL peek(const WCHAR *p,const char *s){ return lit(&p,s); }
static void ws(const WCHAR **p){ while(**p==' '||**p=='\t'||**p=='\r'||**p=='\n') (*p)++; }
static BOOL dig(WCHAR c){ return c>='0'&&c<='9'; }
/* ---- numeros, tamanhos e datas ---- */
static int szu; /* unidade escrita no ultimo tamanho lido */
static u64 pnum(const WCHAR **p){ u64 v=0; while(dig(**p)||**p==','){ if(**p!=',') v=v*10+(**p-'0'); (*p)++; } return v; }
static int pcmp(const WCHAR **p){ const WCHAR *s=*p; if(*s=='>'){ if(s[1]=='='){ *p=s+2; return 1; } *p=s+1; return 2; } if(*s=='<'){ if(s[1]=='='){ *p=s+2; return 3; } *p=s+1; return 4; } if(*s=='='){ s++; if(*s=='=') s++; *p=s; return 5; } return 0; }
static u64 gsz[5]={10240,102400,1048576,16777216,134217728};
static void psize(const WCHAR **p,u64 *lo,u64 *hi,BOOL range){ if(!**p){ *lo=0; *hi=~1ull; if(((*p)[-1]=='>'||(*p)[-1]=='<'||(*p)[-1]=='=')) *lo=~0ull,*hi=0; return; } u64 a,b;
  if(liti(p,"empty")) a=b=0; else if(liti(p,"tiny")) a=1,b=gsz[0]; else if(liti(p,"small")) a=gsz[0]+1,b=gsz[1]; else if(liti(p,"medium")) a=gsz[1]+1,b=gsz[2]; else if(liti(p,"large")) a=gsz[2]+1,b=gsz[3]; else if(liti(p,"huge")) a=gsz[3]+1,b=gsz[4]; else if(liti(p,"gigantic")) a=gsz[4]+1,b=~1ull; else if(liti(p,"unknown")) a=b=~0ull;
  else { u64 v=pnum(p),f=0,d=1,u=0; if(!peek(*p,"..")&&**p=='.'){ (*p)++; while(dig(**p)){ f=f*10+(**p-'0'); d*=10; (*p)++; } }
    if(liti(p,"eb")) u=1ull<<60; else if(liti(p,"pb")) u=1ull<<50; else if(liti(p,"tb")) u=1ull<<40; else if(liti(p,"gb")) u=1ull<<30; else if(liti(p,"mb")) u=1ull<<20; else if(liti(p,"kb")) u=1024; else liti(p,"b");
    if(!u) a=b=v+f/d; else { a=v*u+f*u/d; b=range?a+u/d-1:a; } }
  if(range&&(lit(p,"..")||lit(p,"-"))){ u64 x; psize(p,&x,&b,FALSE); } *lo=a; *hi=b; (void)szu; }
static u64 st2ft(SYSTEMTIME *s){ SYSTEMTIME u; FILETIME f; if(!TzSpecificLocalTimeToSystemTime(0,s,&u)||!SystemTimeToFileTime(&u,&f)) return 0; return ((u64)f.dwHighDateTime<<32)|f.dwLowDateTime; }
static void setmon(SYSTEMTIME *s,int m){ int k=m-1,y=s->wYear; if(k>11){ y+=k/12; k%=12; } else if(k<0){ y+=-1+m/12; k=11-(-1-k)%12; } s->wYear=(WORD)y; s->wMonth=(WORD)(k+1); }
static u64 ymd(int y,int m,int d){ SYSTEMTIME s={0}; if(y>=0x786c||y<0) return 0; s.wYear=(WORD)y; s.wDay=(WORD)d; setmon(&s,m); return st2ft(&s); }
#define DAY 864000000000ull
static void yfix(int *y){ if(*y<100){ SYSTEMTIME n; GetLocalTime(&n); *y+=n.wYear/100*100; DWORD mx=0; if(GetCalendarInfoW(LOCALE_USER_DEFAULT,1,CAL_ITWODIGITYEARMAX|CAL_RETURN_NUMBER,0,0,&mx)&&(int)mx<*y) *y-=100; } }
static int two(const WCHAR **p,int n){ int v=0; while(n--&&dig(**p)) v=v*10+*(*p)++-'0'; return v; }
static const char *MON[]={"january","february","march","april","may","june","july","august","september","october","november","december","jan","feb","mar","apr","may","jun","jul","aug","sep","oct","nov","dec"};
static const char *WDN[]={"sunday","monday","tuesday","wednesday","thursday","friday","saturday","sun","mon","tue","wed","thu","fri","sat"};
/* datas escritas com / . ou com o nome do mes: 2026/12/26, 26/12, 12/2026, 4/mar/2020, 26dec2026. Palavras desconhecidas sao puladas. FALSE: outro formato */
static BOOL dia_ok(int y,int m,int d){ static const u8 D[]={31,28,31,30,31,30,31,31,30,31,30,31}; return m>0&&m<13&&d>0&&d<=D[m-1]+(m==2&&!(y%4)&&(y%100||!(y%400))); }
static BOOL dpartes(const WCHAR **p,const SYSTEMTIME *n,u64 *a,u64 *b){ const WCHAR *q=*p; int v[3]={0},c=0,mi=-1; WCHAR sp=0; BOOL uso=FALSE,ja=FALSE; while(c<3){ if(ja&&(*q=='/'||(*q=='.'&&q[1]!='.')||*q=='-')){ if(sp&&*q!=sp) break; if(*q=='-'){ BOOL mes=mi>0; for(int i=0;i<24&&!mes&&mi<0;i++) mes=liti(&(const WCHAR*){q+1},MON[i]); if(!mes||(!dig(q[1])&&mi>=0)) break; } else uso=TRUE; sp=*q++; } else if(!ja&&*q=='/'){ q++; uso=TRUE; }
    if(dig(*q)){ v[c++]=(int)pnum(&q); ja=TRUE; continue; } if(!((*q|32)>='a'&&(*q|32)<='z')&&*q<0x80) break; if(c&&sp!='/'&&(*q|32)=='t'&&dig(q[1])) break; int m=0; if(mi<0) for(int i=0;i<24&&!m;i++) if(liti(&q,MON[i])) m=i%12+1; while(((*q|32)>='a'&&(*q|32)<='z')||*q>=0x80) q++; if(m){ if(c||dig(*q)||*q=='/'||*q=='.') uso=TRUE; mi=c; v[c++]=m; } ja=TRUE; }
  if(!uso||(!c&&!ja)) return FALSE; WCHAR w[8]; int ord=1,y=0,m=0,d=0; if(GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_IDATE,w,8)) ord=w[0]-'0'; *a=1; *b=0; *p=q; if(!c) return TRUE;
  if(c==1){ if(mi==0) y=n->wYear,m=v[0]; else y=v[0]; } else if(c==2){ if(mi==0) m=v[0],y=v[1]; else if(v[0]>31) y=v[0],m=v[1]; else if(mi==1) d=v[0],m=v[1],y=n->wYear; else if(v[1]>(ord?12:31)) m=v[0],y=v[1]; else { y=n->wYear; if(ord) d=v[0],m=v[1]; else m=v[0],d=v[1]; if(!d) return TRUE; } }
  else { if(mi==0||mi==2) return TRUE; if(v[0]>31||(ord==2&&mi<0)) y=v[0],m=v[1],d=v[2]; else if(ord||mi==1) d=v[0],m=v[1],y=v[2]; else m=v[0],d=v[1],y=v[2]; if(!d) return TRUE; }
  if(y<100) yfix(&y); if(c==1&&mi<0){ *a=ymd(y,1,1); *b=ymd(y+1,1,1)-1; return TRUE; } if(!dia_ok(y,m,d?d:1)) return TRUE; if(!d){ *a=ymd(y,m,1); *b=m==12?ymd(y+1,1,1)-1:ymd(y,m+1,1)-1; return TRUE; }
  SYSTEMTIME s={0}; u64 u=DAY; s.wYear=(WORD)y; s.wMonth=(WORD)m; s.wDay=(WORD)d; if(((**p|32)=='t'||**p==' ')&&dig((*p)[1])){ (*p)++; s.wHour=(WORD)pnum(p); u=36000000000ull; if(lit(p,":")){ s.wMinute=(WORD)pnum(p); u=600000000; if(lit(p,":")){ s.wSecond=(WORD)pnum(p); u=10000000; if(!peek(*p,"..")&&lit(p,".")){ s.wMilliseconds=(WORD)pnum(p); u=10000; } } } } *a=st2ft(&s); *b=*a+u-1; return TRUE; }
static void pdate(const WCHAR **p,u64 *lo,u64 *hi,BOOL range){ u64 a=0,b=0; BOOL iso=FALSE; SYSTEMTIME n; GetLocalTime(&n); u64 today=ymd(n.wYear,n.wMonth,n.wDay); if(!**p){ *lo=0; *hi=~1ull; return; }
  if(dpartes(p,&n,&a,&b)) ; else
  if(liti(p,"today")) a=today,b=a+DAY-1; else if(liti(p,"yesterday")) a=today-DAY,b=a+DAY-1; else if(liti(p,"tomorrow")) a=today+DAY,b=a+DAY-1; else if(liti(p,"unknown")) a=b=~0ull;
  else { int dir=0,rel=1; const WCHAR *p0=*p; BOOL cal=TRUE,prev=FALSE; { prev=peek(p0,"prev"); cal=!(peek(p0,"last")||peek(p0,"past")); if(liti(p,"previous")){ dir=-1; goto temrel; } if(liti(p,"ytd")){ *lo=ymd(n.wYear,1,1); *hi=today-1; return; } if(liti(p,"mtd")){ *lo=ymd(n.wYear,n.wMonth,1); *hi=today-1; return; } } if(liti(p,"prev")||liti(p,"last")||liti(p,"past")) dir=-1; else if(liti(p,"next")||liti(p,"coming")) dir=1; else if(liti(p,"this")||liti(p,"current")) dir=0; else rel=0; temrel:;
    int done=0; if(rel){ if(dig(**p)){ u64 k=0; while(dig(**p)) k=k*10+*(*p)++-'0'; static const struct { const char *n; u64 u; int t; } U[]={{"seconds",10000000,0},{"secs",10000000,0},{"minutes",600000000,0},{"mins",600000000,0},{"hours",36000000000ull,0},{"weeks",7*DAY,0},{"months",0,1},{"years",0,2},{"days",DAY,0},{"second",10000000,0},{"sec",10000000,0},{"minute",600000000,0},{"min",600000000,0},{"hour",36000000000ull,0},{"week",7*DAY,0},{"month",0,1},{"year",0,2},{"day",DAY,0}};
          for(int i=0;i<(18)&&!done;i++) if(liti(p,U[i].n)){ done=1;
           if(prev&&(U[i].t||i==5||i==14)){ if(U[i].t==2){ a=ymd(n.wYear-(int)k,1,1); b=ymd(n.wYear,1,1)-1; } else if(U[i].t==1){ a=ymd(n.wYear,n.wMonth-(int)k,1); b=ymd(n.wYear,n.wMonth,1)-1; } else { u64 t0=today-(u64)n.wDayOfWeek*DAY; a=t0-k*7*DAY; b=t0-1; } break; } u64 now=st2ft(&n); SYSTEMTIME s=n; if(!U[i].t){ if(dir<1) a=now-k*U[i].u,b=~1ull; else a=now,b=now+k*U[i].u; } else { if(U[i].t==1) setmon(&s,n.wMonth+(dir<1?-(int)k:(int)k)); else s.wYear=(WORD)(s.wYear+(dir<1?-(int)k:(int)k)); if(dir<1) a=st2ft(&s),b=~1ull; else a=now,b=st2ft(&s); } } }
      else if(!cal&&(peek(*p,"week")||peek(*p,"month")||peek(*p,"year"))){ SYSTEMTIME s=n; if(liti(p,"week")) a=st2ft(&n)-7*DAY; else if(liti(p,"month")){ setmon(&s,n.wMonth-1); a=st2ft(&s); } else { liti(p,"year"); s.wYear--; a=st2ft(&s); } b=~1ull; done=1; }
      else if(liti(p,"week")){ int fd=0; WCHAR w[4]; if(GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_IFIRSTDAYOFWEEK,w,4)&&w[0]>='0'&&w[0]<='6'){ fd=w[0]-'0'+1; if(fd==7) fd=0; } int k=n.wDayOfWeek-fd; if(k<0) k+=7; a=today+(i64)(dir*7-k)*(i64)DAY; b=a+7*DAY-1; done=1; }
      else if(liti(p,"month")){ a=ymd(n.wYear,n.wMonth+dir,1); b=ymd(n.wYear,n.wMonth+dir+1,1)-1; done=1; } else if(liti(p,"year")){ a=ymd(n.wYear+dir,1,1); b=ymd(n.wYear+dir+1,1,1)-1; done=1; } }
    for(int i=0;i<24&&!done;i++) if(liti(p,MON[i])){ a=ymd(n.wYear+dir,i%12+1,1); b=ymd(n.wYear+dir,i%12+2,1)-1; done=1; }
    for(int i=0;i<14&&!done;i++) if(liti(p,WDN[i])){ a=today+(i64)(dir*7-n.wDayOfWeek+i%7)*(i64)DAY; b=a+DAY-1; done=1; }
    if(!done&&!rel){ const WCHAR *q=*p; u64 v=pnum(&q); if(v>99&&*q=='-'){ q++; const WCHAR *z=q; u64 m=pnum(&z); if(m<13){ iso=TRUE; done=1; } }
      SYSTEMTIME s={0}; u64 u; if(done){ s.wYear=(WORD)v; s.wMonth=s.wDay=1; *p=q; if(!dig(**p)){ a=st2ft(&s); s.wYear++; b=st2ft(&s)-1; } else { s.wMonth=(WORD)pnum(p); BOOL dash=lit(p,"-"); if(!dash||!dig(**p)){ a=st2ft(&s); b=ymd(s.wYear,s.wMonth+1,1)-1; }
            else { s.wDay=(WORD)pnum(p); u=DAY; if(liti(p,"t")&&dig(**p)){ s.wHour=(WORD)pnum(p); u=36000000000ull; lit(p,":"); if(dig(**p)){ s.wMinute=(WORD)pnum(p); u=600000000; lit(p,":"); if(dig(**p)){ s.wSecond=(WORD)pnum(p); u=10000000; if(!peek(*p,"..")&&lit(p,".")){ s.wMilliseconds=(WORD)pnum(p); u=10000; } } } } a=st2ft(&s); b=a+u-1; } } }
      else { int k=0; while(k<6&&dig((*p)[k])) k++; if(k==6){ done=1; iso=TRUE; s.wYear=(WORD)two(p,4); s.wMonth=(WORD)two(p,2); s.wDay=1; if(!(dig((*p)[0])&&dig((*p)[1]))){ a=st2ft(&s); b=ymd(s.wYear,s.wMonth+1,1)-1; } else { s.wDay=(WORD)two(p,2); u=DAY;
              #define TWO (dig((*p)[0])&&dig((*p)[1]))
              if(liti(p,"t")&&TWO){ s.wHour=(WORD)two(p,2); u=36000000000ull; lit(p,":"); if(TWO){ s.wMinute=(WORD)two(p,2); u=600000000; lit(p,":"); if(TWO){ s.wSecond=(WORD)two(p,2); u=10000000; if(!peek(*p,"..")&&lit(p,".")){ s.wMilliseconds=(WORD)two(p,3); u=10000; } } } } a=st2ft(&s); b=a+u-1; } } }
      if(!done){ int v3[3]={0},c=0,nd=0; BOOL dash=!range; if(range) for(const WCHAR *z=*p;*z;z++) if(*z=='-'&&++nd==2){ dash=TRUE; break; }
        for(;c<3;c++){ if(c&&!lit(p,"/")){ if(peek(*p,"..")) break; if(!lit(p,".")&&!(dash&&lit(p,"-"))) break; } v3[c]=(int)pnum(p); } if(c>3) c=3; WCHAR w[8]; int ord=1; if(GetLocaleInfoW(LOCALE_USER_DEFAULT,LOCALE_IDATE,w,8)) ord=w[0]-'0';
        if(c==1){ yfix(&v3[0]); a=ymd(v3[0],1,1); b=ymd(v3[0]+1,1,1)-1; } else if(c==2){ int m=ord==2?v3[1]:v3[0],y=ord==2?v3[0]:v3[1]; yfix(&y); a=ymd(y,m,1); b=ymd(y,m+1,1)-1; }
        else { int d,m,y; if(ord==0) m=v3[0],d=v3[1],y=v3[2]; else if(ord==2) y=v3[0],m=v3[1],d=v3[2]; else d=v3[0],m=v3[1],y=v3[2]; yfix(&y); if(!liti(p,"t")){ a=ymd(y,m,d); b=a+DAY-1; } else { ZeroMemory(&s,sizeof s); s.wYear=(WORD)y; s.wMonth=(WORD)m; s.wDay=(WORD)d; s.wHour=(WORD)pnum(p); u=36000000000ull; if(lit(p,":")){ s.wMinute=(WORD)pnum(p); u=600000000; if(lit(p,":")){ s.wSecond=(WORD)pnum(p); u=10000000; if(!peek(*p,"..")&&lit(p,".")){ s.wMilliseconds=(WORD)pnum(p); u=10000; } } } a=st2ft(&s); b=a+u-1; } } } } }
  if(range&&(lit(p,"..")||lit(p,"-")||(iso&&lit(p,"/")))){ u64 x,b0=b; pdate(p,&x,&b,FALSE); if(b<a){ a=x; b=b0; } /* ao contrario tambem vale */ } *lo=a; *hi=b; }
typedef void (*PR)(const WCHAR**,u64*,u64*,BOOL);
static void pint(const WCHAR **p,u64 *lo,u64 *hi,BOOL range){ u64 a=(u32)pnum(p); *lo=*hi=a; if(range&&(lit(p,"..")||lit(p,"-"))) *hi=(u32)pnum(p); }
static void prange(const WCHAR *p,PR f,u64 *lo,u64 *hi){ int c=pcmp(&p); f(&p,lo,hi,TRUE); if(f==psize&&c){ if(*lo>*hi) return; *hi=*lo; } if(c==1) *hi=~1ull; else if(c==2){ *lo=*hi+1; *hi=~1ull; } else if(c==3) *lo=0; else if(c==4){ if(!*lo){ *lo=1; *hi=0; } else { *hi=*lo-1; *lo=0; } } }
static void pintr(const WCHAR *p,u64 *lo,u64 *hi){ if(!*p){ *lo=1; *hi=0x7fffffff; return; } prange(p,pint,lo,hi); if(*hi==~1ull) *hi=0x7fffffff; }
/* char: (1.5): cada valor e um numero (0x aceito) ou um caractere; os operadores da calculadora valem 0 */
static BOOL chr15(const WCHAR *p,WBuf *o){ BOOL cm=FALSE; while(*p=='<'||*p=='>'||*p=='='||*p=='!'){ cm|=*p!='='; wb_chr(o,*p++); } if(!*p){ o->n=0; if(o->p) *o->p=0; return !cm; }
  for(;;){ if(*p&&!(p[0]=='.'&&p[1]=='.')){ u32 v=0; if(p[0]=='0'&&(p[1]|32)=='x'){ p+=2; for(;dig(*p)||((*p|32)>='a'&&(*p|32)<='f');p++) v=v*16+(dig(*p)?*p-'0':(*p|32)-'a'+10); } else if(dig(*p)) while(dig(*p)) v=v*10+(*p++-'0'); else { static const char OP[]="!%&'(*+,-./<>?^`~"; v=*p++; if(v>=0xd800&&v<0xdc00&&*p>=0xdc00&&*p<0xe000) v=0x10000+((v-0xd800)<<10)+(*p++-0xdc00); for(const char *z=OP;*z;z++) if(v==(u32)*z){ wb_chr(o,'0'); return TRUE; } } wb_fmt(o,L"%u",v); }
    while(*p&&*p!='-'&&!(p[0]=='.'&&p[1]=='.')) p++; if(!*p) return TRUE; if(*p=='-') p++; else p+=2; wb_str(o,L".."); if(!*p){ wb_str(o,L"2147483647"); return TRUE; } } }
/* ---- termo ---- */
static int pr_find(const WCHAR *s,int n); static BOOL pr_num(int k); static BOOL pr_txt(int k); static BOOL pr_ext(int k); static void pr_parse(PS *s,QN *n,int k,WCHAR *a);
/* pasta raiz: a haste e so a ultima parte do caminho */
static int stem_ini(const Item *i){ int k=i->len; if(!i->root) return 0; while(k>0&&i->name[k-1]!='\\') k--; return k?k:i->len; }
static int stem15(const Item *i){ if(!i->folder) for(int k=i->len-1;k>=0;k--) if(i->name[k]=='.') return k; return i->len; }
static const char *CMPF[]={"bitdepth","childcount","childfilecount","childfoldercount","count","dateaccessed","datecreated","datemodified","daterun","da","dc","dm","dr","frn","fsi","len","depth","parents","rc","recentchange","runcount","size","wide","width","high","height","dimension","dimensions","track","year","char"};
static BOOL chref(const WCHAR **p,WCHAR *o){ const WCHAR *s=*p; if(*s!='#') return FALSE; s++; u32 v=0; if(*s=='x'||*s=='X'){ for(s++;;s++){ int d=dig(*s)?*s-'0':*s>='a'&&*s<='f'?*s-'a'+10:*s>='A'&&*s<='F'?*s-'A'+10:-1; if(d<0) break; v=v*16+d; } } else while(dig(*s)) v=v*10+*s++-'0'; if(*s!=':') return FALSE; *p=s+1; *o=(WCHAR)v; return TRUE; }
static void gettext(PS *s,WBuf *b){ for(int i=0;i<(31);i++){ const WCHAR *q=s->p; if(lit(&q,CMPF[i])&&*q==':'&&(q[1]=='>'||q[1]=='<')){ wb_add(b,s->p,(int)(q+2-s->p)); s->p=q+2; break; } }
  /* opcoes sem termo: o operador logo depois de ':' faz parte do valor; nas quatro primeiras tambem o '>' */
  if(!b->n){ static const char *O[]={"nonewresults:","newresultsonly:","requery:","selectall:","secondarysort:","nop:","view:","dupe:","distinct:"}; for(int i=0;i<9;i++){ const WCHAR *q=s->p; if(lit(&q,O[i])&&(*q=='<'||(*q=='>'&&i<4))){ wb_add(b,s->p,(int)(q+1-s->p)); s->p=q+1; break; } } }
  if(!b->n){ const WCHAR *q=s->p; while((*q>='a'&&*q<='z')||dig(*q)) q++; if(*q==':'&&(q[1]=='>'||q[1]=='<')){ int k=pr_find(s->p,(int)(q-s->p)); if(k>=0&&pr_num(k)){ wb_add(b,s->p,(int)(q+2-s->p)); s->p=q+2; } } }
  BOOL qt=FALSE; while(*s->p){ WCHAR c=*s->p; if(c=='"'){ qt=!qt; s->p++; continue; } if(!qt){ if(c==' '||c=='\t'||c=='\r'||c=='\n'||c=='|'||c=='<'||(s->depth&&(c=='>'||(s->q->o.round_br&&c==')')))) break; WCHAR w;
      if(lit(&s->p,"quot:")){ wb_chr(b,'"'); continue; } if(lit(&s->p,"apos:")){ wb_chr(b,'\''); continue; } if(lit(&s->p,"amp:")){ wb_chr(b,'&'); continue; } if(lit(&s->p,"lt:")){ wb_chr(b,'<'); continue; } if(lit(&s->p,"gt:")){ wb_chr(b,'>'); continue; } if(chref(&s->p,&w)){ wb_chr(b,w); continue; } }
    wb_chr(b,c); s->p++; } }
static WCHAR ff(WCHAR c,int f){ return f&F_CASE?(f&F_DIA?c:fold_mark[c]):f&F_DIA?fold_case[c]:fold_all[c]; }
/* 1.5 sem distinguir acentos: os sinais combinantes somem do texto; mp guarda a posicao original */
static BOOL temsin(const WCHAR *s,int n){ for(int i=0;i<n;i++) if(s[i]>=0x80&&fold_mark[s[i]]==0x36f) return TRUE; return FALSE; }
static int semsin(const WCHAR *s,int n,WCHAR *o,int *mp){ int k=0; for(int i=0;i<n;i++) if(fold_mark[s[i]]!=0x36f){ if(mp) mp[k]=i; o[k++]=s[i]; } o[k]=0; return k; }
static BOOL alnum(WCHAR c){ return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c>0x7f; } /* FUN_00440c60 */
/* 1.5: caractere ignorado por "Ignore Punctuation"/"Ignore White-space" */
static BOOL skipc(WCHAR c,int f){ if(c==' '||c=='\t'||c==0xa0||c==0x3000||(c>=0x2000&&c<=0x200a)) return (f&F_NW)!=0; WORD t=0; if(!(f&F_NP)) return FALSE; if(c<128) return !((c>='0'&&c<='9')||((c|32)>='a'&&(c|32)<='z'))&&c>' '; GetStringTypeW(CT_CTYPE1,&c,1,&t); return (t&C1_PUNCT)!=0; }
static int skip_len; static int find_from(const WCHAR *s,int n,const WCHAR *t,int tn,int f,int st){ skip_len=tn;
  if(f&(F_PRE|F_SUF|F_NP|F_NW)){ for(int i=st;i<=n;i++){ if(i<n&&tn&&ff(s[i],f)!=ff(t[0],f)) continue; int j=0,k=i; while(j<tn){ while(k<n&&ff(s[k],f)!=ff(t[j],f)&&skipc(s[k],f)) k++; if(k>=n||ff(s[k],f)!=ff(t[j],f)) break; j++; k++; } if(j<tn) continue; if((f&F_WW)&&((i&&alnum(s[i-1])&&i<n&&alnum(s[i]))||(k<n&&alnum(s[k])&&k>i&&alnum(s[k-1])))) continue; if((f&F_PRE)&&i&&alnum(s[i-1])&&i<n&&alnum(s[i])) continue; if((f&F_SUF)&&k<n&&alnum(s[k])&&k>i&&alnum(s[k-1])) continue; skip_len=k-i; return i; } return -1; }
  const u16 *tb=f&F_CASE?(f&F_DIA?0:fold_mark):f&F_DIA?fold_case:fold_all; WCHAR c0=tn?tb?tb[t[0]]:t[0]:0; for(int i=st;i+tn<=n;i++){ if(tn&&(tb?tb[s[i]]:s[i])!=c0) continue; int j=0; while(j<tn&&ff(s[i+j],f)==ff(t[j],f)) j++; if(j==tn){ if((f&F_WW)&&((i&&alnum(s[i-1])&&alnum(s[i]))||(i+tn<n&&alnum(s[i+tn])&&tn&&alnum(s[i+tn-1])))) continue; return i; } } return -1; }
static BOOL wsub(const WCHAR *p,int pn,const WCHAR *s,int n,int f){ WCHAR *t=mem_alloc((pn+2)*2); t[0]='*'; for(int i=0;i<pn;i++) t[i+1]=p[i]; t[pn+1]='*'; BOOL r=wild_match(t,pn+2,s,n,(f&F_CASE)!=0,(f&F_DIA)!=0); mem_free(t); return r; }
static int wclass(WCHAR *t){ int n=0; WCHAR *o=t; for(WCHAR *p=t;*p;p++){ if(*p=='*'){ while(p[1]=='*') p++; n++; } else if(*p=='?') n++; *o++=*p; } *o=0; return n; }
static void settext(QN *n,const WCHAR *t){ n->txt=wdup(t); n->len=wlen(t); }
static void slashes(WCHAR *t){ for(;*t;t++) if(*t=='/') *t='\\'; }
static BOOL absp(const WCHAR *t){ return (t[0]=='\\'&&t[1]=='\\')||(t[0]&&t[1]==':'&&((t[0]>='a'&&t[0]<='z')||(t[0]>='A'&&t[0]<='Z'))); }
/* texto simples: usado no termo, em type:, child: e parte de outros */
static void plain(Query *q,QN *n,WCHAR *t,BOOL infn){ int f=n->flags; if(!(f&(F_DIA|F_REGEX))) semsin(t,wlen(t),t,0); if((f&F_WC)&&!(f&F_REGEX)){ settext(n,t); n->kind=*t?K_WILD:K_ALL; return; }
  if(!infn&&!(f&(F_REGEX|F_ESC))&&(*t=='\\'||*t=='/')&&!t[1]){ n->flags|=F_FOLDER; settext(n,t); n->kind=K_ALL; n->sub=77; return; } /* so a barra: as pastas */
  if(!(f&F_REGEX)&&(f&F_WILD)&&!infn){ BOOL w=FALSE,b=FALSE; for(WCHAR *p=t;*p;p++){ w|=*p=='*'||*p=='?'; b|=(*p=='\\'||*p=='/')||(*p=='*'&&p[1]=='*'); } if(w&&b&&!(f&F_NOP)){ slashes(t); n->flags|=F_PW; int L=wlen(t); if(t[L-1]=='\\'&&(t[0]!='*'||t[1]!='*')) n->flags|=F_INI; settext(n,t); n->kind=K_WILD; return; } }
  if(f&F_REGEX){ settext(n,t); if(!*t){ n->kind=K_ALL; return; } if(q->o.path_sep&&!infn){ if(t[1]==':'&&absp(t)) n->flags|=F_PATH; for(WCHAR *p=t;*p;p++) if(p[0]=='\\'&&p[1]=='\\'){ n->flags|=F_PATH; break; } } n->rx=(rx_new15)(t,n->len,(f&F_CASE)!=0); n->kind=n->rx?K_REGEX:K_NONE; return; }
  int w=0; if(f&F_WILD){ w=wclass(t); if(w==1&&t[0]=='*'&&!t[1]){ w=0; t[0]=0; f&=~F_EXACT; } else if(w==2){ int L=wlen(t); if(t[0]=='*'&&t[L-1]=='*'){ BOOL mid=FALSE; for(int i=1;i<L-1;i++) mid|=t[i]=='*'||t[i]=='?'; if(!mid){ for(int i=0;i<L-2;i++) t[i]=t[i+1]; t[L-2]=0; w=0; f&=~F_EXACT; } } } }
  if(q->o.slash||(!infn&&!(f&F_ESC))) slashes(t); if(*t&&!infn&&!(f&F_WC)){ WCHAR *o=t+1; for(WCHAR *p=t+1;*p;p++) if(!(*p=='\\'&&o[-1]=='\\'&&o>t+1)) *o++=*p; *o=0; } if(f&F_NOP) f&=~F_PATH; if(q->o.path_sep&&!(f&(F_PATH|F_NOP))&&!infn){ BOOL hit=absp(t); for(WCHAR *p=t;*p;p++) hit|=*p=='\\'; if(hit) f|=F_PATH; }
  n->flags=f; settext(n,t); if(!w&&!*t){ n->kind=(f&F_EXACT)?K_NONE:K_ALL; return; } n->kind=w?K_WILD:K_TEXT; }
#include "sint15.h"
#include "premac15.h"
WCHAR *q_pm(const WCHAR *t,const QMacro *m,int nm){ PmB b={0}; b.m=m; b.nm=nm; b.disco=TRUE; WBuf o={0}; pm_ambas(&b,t,0,&o); return o.p?o.p:wdup(L""); } /* testes: as duas passagens sobre um texto */
static BOOL text_match(QN *n,const WCHAR *s,int L){ int f=n->flags; if(!(f&(F_DIA|F_REGEX))&&temsin(s,L)){ WCHAR *o=mem_alloc((L+1)*2); int k=semsin(s,L,o,0); BOOL r=text_match(n,o,k); mem_free(o); return r; } if(f&F_PW) return wpath15(n,s,L); if((f&(F_ST|F_EN))&&n->kind==K_TEXT){ if(L<n->len) return FALSE; return find_from(s+(f&F_EN?L-n->len:0),n->len,n->txt,n->len,f&~(F_WW|F_PRE|F_SUF),0)==0; } switch(n->kind){ case K_ALL: return TRUE; case K_NONE: return FALSE; case K_REGEX: return rx_find(n->rx,s,L,0,0,0); case K_WILD: if((f&F_WC)) return wm15(n->txt,n->txt+n->len,s,s+L,f); if(f&(F_WWHOLE|F_EXACT)) return wild_match(n->txt,n->len,s,L,(f&F_CASE)!=0,(f&F_DIA)!=0); return wsub(n->txt,n->len,s,L,f);
    default: if(f&F_EXACT) return L==n->len&&find_from(s,L,n->txt,n->len,f&~F_WW,0)==0; return find_from(s,L,n->txt,n->len,f,0)>=0; } }
typedef struct { const char *n; int kind,sub; } FN;
static const FN FNS[]={ {"size:",K_SIZE,0},{"datemodified:",K_DATE,0},
  {"date:",K_DATE,0},{"attribs:",K_ATTR,0},{"sz:",K_SIZE,0},{"totalsize:",K_SIZE,0},{"bpp:",K_BITS,0},{"bitsperpixel:",K_BITS,0},{"attr:",K_ATTR,0},{"binarycontent:",K_CONTENT,5},{"bytestreamcontent:",K_CONTENT,6},{"octetstreamcontent:",K_CONTENT,6},{"exts:",K_EXT,0},{"contains:",K_CONTENT,0},{"asciicontent:",K_CONTENT,1},{"textplaincontent:",K_CONTENT,1},{"hexcontent:",K_CONTENT,7},{"unicodeoffset1content:",K_CONTENT,8},{"utf16leoffset1content:",K_CONTENT,8},{"utf16offset1content:",K_CONTENT,8},{"wcharoffset1content:",K_CONTENT,8},{"contentwoffset1:",K_CONTENT,8},{"utf16beoffset1content:",K_CONTENT,9},{"plaintextcontent:",K_CONTENT,1},
 {"dm:",K_DATE,0},{"datecreated:",K_DATE,1},{"dc:",K_DATE,1},{"dateaccessed:",K_DATE,2},{"da:",K_DATE,2},{"daterun:",K_DATE,3},{"dr:",K_DATE,3},{"recentchange:",K_DATE,4},{"rc:",K_DATE,4},
  {"len:",K_LEN,0},{"parents:",K_PARENTS,0},{"depth:",K_PARENTS,0},{"runcount:",K_RUNS,0},{"childcount:",K_CCOUNT,0},{"childfilecount:",K_CFILES,0},{"childfoldercount:",K_CFOLD,0},{"ext:",K_EXT,0},{"attributes:",K_ATTR,0},{"attribute:",K_ATTR,0},{"attrib:",K_ATTR,0},{"type:",K_TYPE,0},

 {"stemlen:",K_LEN,1},{"char:",K_CHAR,0},{"infolder:",K_INFOLDER,0},{"parent:",K_INFOLDER,0},{"nosubfolders:",K_INFOLDER,0},{"child:",K_CHILD,0},{"startwith:",K_START,0},{"endwith:",K_END,0},{"count:",K_COUNT,0},{"filelistfilename:",K_FLISTNAME,0},{"filelist:",K_FLIST,0},{"pathlist:",K_FLIST,1},{"fsi:",K_FSI,0},
 {"shell:",K_SHELL,0},
  {"content:",K_CONTENT,0},{"ansicontent:",K_CONTENT,1},{"contenta:",K_CONTENT,1},{"wcharcontent:",K_CONTENT,2},{"unicodecontent:",K_CONTENT,2},{"contentw:",K_CONTENT,2},{"utf16content:",K_CONTENT,2},{"utf16lecontent:",K_CONTENT,2},{"utf16becontent:",K_CONTENT,3},{"utf8content:",K_CONTENT,4},
  {"width:",K_IMG,1},{"wide:",K_IMG,1},{"height:",K_IMG,2},{"high:",K_IMG,2},{"dimensions:",K_IMG,3},{"dimension:",K_IMG,3},{"bitdepth:",K_BITS,0},{"orientation:",K_ORIENT,0},{"title:",K_MEDIA,0},{"artist:",K_MEDIA,1},{"album:",K_MEDIA,2},{"comment:",K_MEDIA,3},{"genre:",K_MEDIA,4},{"track:",K_TRACK,0},{0,0,0} };
static const FN DUP[]={ {"root:",K_ROOT,0},{"empty:",K_EMPTY,0},{"dupe:",K_DUPE,0},{"sizedupe:",K_DUPE,1},{"dupesize:",K_DUPE,1},{"datecreateddupe:",K_DUPE,2},{"dcdupe:",K_DUPE,2},{"dupedc:",K_DUPE,2},{"datemodifieddupe:",K_DUPE,3},{"dmdupe:",K_DUPE,3},{"dupedm:",K_DUPE,3},{"dateaccesseddupe:",K_DUPE,4},{"dadupe:",K_DUPE,4},{"dupeda:",K_DUPE,4},{"attributesdupe:",K_DUPE,5},{"attribdupe:",K_DUPE,5},{"dupeattrib:",K_DUPE,5},{"namepartdupe:",K_DUPE,6},{"dupenamepart:",K_DUPE,6},{"attributedupe:",K_DUPE,5},{"namedupe:",K_DUPE,0x101},{"dupename:",K_DUPE,0x101},{0,0,0} };
static void dims(const WCHAR **p,QN *n,BOOL range){ u64 w=pnum(p),h=0,h2=~0u; if(liti(p,"x")||lit(p,"*")){ h=pnum(p); h2=h; } n->lo=n->hi=w; n->lo2=h; n->hi2=h2; if(range&&(lit(p,"..")||lit(p,"-"))){ QN t={0}; dims(p,&t,FALSE); n->hi=t.hi; n->hi2=t.hi2; } }
static u32 attrs(const WCHAR *p){ u32 v=0; if(lit(&p,"0x")){ for(;;p++){ int d=dig(*p)?*p-'0':(*p|32)>='a'&&(*p|32)<='f'?(*p|32)-'a'+10:-1; if(d<0) return v; v=v*16+d; } } if(dig(*p)){ while(dig(*p)) v=v*10+(*p++-'0'); return v; } static const struct { char c; u16 a; } T[]={{'a',0x20},{'c',0x800},{'d',0x10},{'e',0x4000},{'h',2},{'i',0x2000},{'l',0x400},{'n',0x80},{'o',0x1000},{'p',0x200},{'r',1},{'s',4},{'t',0x100},{'v',0x40}}; for(;*p;p++) for(int i=0;i<14;i++) if((WCHAR)T[i].c==fold_case[*p]) v|=T[i].a; return v; }
static void tolist(QN *n,const WCHAR *p,WCHAR sep){ for(;;){ const WCHAR *e=p; while(*e&&*e!=sep) e++; n->list=mem_realloc(n->list,(n->nlist+1)*sizeof(WCHAR*)); n->list[n->nlist++]=wndup(p,(int)(e-p)); if(!*e||!e[1]) break; p=e+1; } }
#include "fun15.h"
static BOOL function(PS *s,QN *n,WCHAR *t){ const WCHAR *p=t; for(const FN *f=FNS;f->n;f++) if(lit(&p,f->n)){ n->kind=f->kind; n->sub=f->sub; WCHAR *a=t+(p-t); switch(n->kind){
      case K_SIZE: prange(p,psize,&n->lo,&n->hi); if(!*p) n->lo=1; break; case K_DATE: prange(p,pdate,&n->lo,&n->hi); break;
      case K_LEN: case K_PARENTS: case K_RUNS: case K_CCOUNT: case K_CFILES: case K_CFOLD: case K_FSI: case K_BITS: case K_TRACK: pintr(p,&n->lo,&n->hi); if(n->kind==K_TRACK) for(const WCHAR *z=p;*z;z++) if(*z=='/') n->kind=K_NONE; break;
      case K_CHAR: { WBuf b={0}; if(chr15(p,&b)) pintr(b.p?b.p:L"",&n->lo,&n->hi); else n->kind=K_NONE; wb_free(&b); break; }
      case K_IMG: if(n->sub==1||n->sub==2){ u64 x,y; pintr(p,&x,&y); n->lo=0; n->hi=~0u; n->lo2=0; n->hi2=~0u; if(n->sub==1) n->lo=x,n->hi=y; else n->lo2=x,n->hi2=y; } else if(!*p){ n->hi=n->hi2=~0u; } else { int c=pcmp(&p); if((c||!dig(*p))){ BOOL x=FALSE; for(const WCHAR *z=p;*z;z++) x|=*z=='x'||*z=='*'; if(!dig(*p)&&!c){ n->hi=n->hi2=~0u; break; } if(!x){ n->kind=K_NONE; break; } } dims(&p,n,TRUE); if(c==1){ n->hi=n->hi2=~0u; } else if(c==2){ n->lo++; n->lo2++; n->hi=n->hi2=~0u; } else if(c==3){ n->lo=n->lo2=0; } else if(c==4){ if(n->hi) n->hi--; if(n->hi2) n->hi2--; n->lo=n->lo2=0; } } break;
      case K_EXT: for(WCHAR *z=a;*z;z++) if(*z=='|') *z=';'; if(((!*p&&(n->flags&F_ESC))||(n->flags&F_LOC))){ n->kind=K_NONE; break; } tolist(n,p,';'); break; case K_ATTR: n->lo=attrs(p); break; case K_COUNT: n->limit=(u32)pnum(&p); if(s->q->max<0||(int)n->limit<s->q->max) s->q->max=(int)n->limit; break;
      case K_INFOLDER: if(s->q->o.slash) slashes(a); { int L=wlen(a); if(L==1&&*a=='\\'){ n->kind=K_NONE; break; } /* so a barra: nenhuma pasta */ if(L&&a[L-1]=='\\') a[L-1]=0; } settext(n,a); break;
      case K_FLIST: if(s->q->o.slash) slashes(a); tolist(n,a,';'); for(int k=0;k<n->nlist;k++) for(WCHAR *z=n->list[k];*z;z++) if(*z==0xe03b) *z=';'; break; case K_FRN: { u64 v=0; if(p[0]=='0'&&(p[1]=='x'||p[1]=='X')){ for(p+=2;;p++){ int d=dig(*p)?*p-'0':*p>='a'&&*p<='f'?*p-'a'+10:*p>='A'&&*p<='F'?*p-'A'+10:-1; if(d<0) break; v=v*16+d; } } else while(dig(*p)) v=v*10+*p++-'0'; n->lo=v; break; }
      case K_ORIENT: n->sub=liti(&p,"portrait")?2:liti(&p,"landscape")?1:0;
        if(!n->sub){ n->kind=K_PROP; n->sub=pr_find(L"latitude",8); n->lo2=2; n->hi2=1+201; if(*p){ QN *t=nn(s->q,N_TERM); t->flags=n->flags; plain(s->q,t,a,TRUE); n->a=t; } } /* orientation:normal, orientation:rotate: pelo texto da coluna */
        break;
      case K_SHELL: { WCHAR *full=wfmt(L"shell:%s",a); IShellItem *it=0; settext(n,L""); if(SUCCEEDED(SHCreateItemFromParsingName(full,0,&IID_IShellItem,(void**)&it))){ LPWSTR z; if(SUCCEEDED(it->lpVtbl->GetDisplayName(it,SIGDN_FILESYSPATH,&z))){ mem_free(n->txt); settext(n,z); CoTaskMemFree(z); } it->lpVtbl->Release(it); } mem_free(full); if(!n->len) n->kind=K_NONE; break; }
      case K_TYPE: case K_CHILD: case K_FLISTNAME: case K_MEDIA: { QN *i=nn(s->q,N_TERM); i->flags=n->flags; WCHAR *c=wdup(a); plain(s->q,i,c,TRUE); mem_free(c); n->a=i; break; }
      default: settext(n,a); } return TRUE; }

  if(fun15(s,n,t)) return TRUE;
  { int m=0; while((t[m]>='a'&&t[m]<='z')||dig(t[m])) m++; int k=t[m]==':'?pr_find(t,m):-1; if(k>=0){ n->kind=K_PROP; pr_parse(s,n,k,t+m+1); return TRUE; } p=t; if(lit(&p,"eval:")){ n->kind=dig(*p)&&pnum(&p)?K_ALL:K_NONE; return TRUE; } static const char *AL[]={"filtergroup:","include:","row:","sort:","view:",0}; for(int i=0;AL[i];i++){ p=t; if(lit(&p,AL[i])){ n->kind=K_ALL; return TRUE; } } }
  for(const FN *f=DUP;f->n;f++){ p=t; if(lit(&p,f->n)&&!*p){ n->kind=f->kind; n->sub=f->sub; return TRUE; } } return FALSE; }
static QN *restrict_ff(Query *q,QN *n,int f){ (void)q; if(n->kind==K_ALL&&n->sub==77) f|=F_FOLDER; n->flags=(n->flags&~(F_FILE|F_FOLDER))|(f&(F_FILE|F_FOLDER)); return n; }
static QN *primary(PS *s,int f);
static int ap_acha(PS *s,const WCHAR **p){ static const struct { const char *a,*m; } AP[]={{"zips:","zip"},{"videos:","video"},{"vid:","video"},{"programs:","exe"},{"program:","exe"},{"pics:","image"},{"pic:","image"},{"photos:","image"},{"photo:","image"},{"imgs:","image"},{"img:","image"},{"images:","image"},{"exes:","exe"},{"executables:","exe"},{"executable:","exe"},{"docs:","doc"},{"audios:","audio"},{"aud:","audio"},{"apps:","exe"},{"applications:","exe"},{"application:","exe"},{"app:","exe"}}; for(int k=0;k<22;k++){ const WCHAR *q=*p; if(!lit(&q,AP[k].a)) continue; for(int i=0;i<s->nm;i++){ const WCHAR *z=s->m[i].macro; if(lit(&z,AP[k].m)&&!*z){ *p=q; return i; } } } return -1; }
#include "colt15.h"
/* 1.5: X:\a;X:\b no texto simples: cada caminho vale como um "ou"; o ; sem unidade depois e' letra */
static const WCHAR *corte(const WCHAR *t){ for(;*t;t++) if(*t==';'&&t[1]!='\\'&&t[1]!='/'&&absp(t+1)) return t; return 0; }
static QN *caminhos(PS *s,QN *n,int f){ if(n->kind!=K_TEXT||!absp(n->txt)||(n->flags&(F_REGEX|F_EXACT|F_EN|F_ESC|F_WC|F_WW))||!corte(n->txt)) return 0;
  QN *o=0; for(const WCHAR *t=n->txt,*z;t;t=z?z+1:0){ z=corte(t); WCHAR *p=wndup(t,z?(int)(z-t):wlen(t)); QN *k=nn(s->q,N_TERM); k->flags=f; plain(s->q,k,p,FALSE); mem_free(p); k=restrict_ff(s->q,k,f); if(o){ QN *u=nn(s->q,N_OR); u->a=o; u->b=k; k=u; } o=k; } return o; }
static QN *term(PS *s,int f){
  { QN *c=col_termo(s,f); if(c) return c; }
  { int m=fnlen(s->p); if(m){ BOOL vz=sepc(s->p[m+1]); int k=vz?-1:dmod(s->p,m),g=-1; static const char *const SG[]={"isbmp","isgif","isico","isjpg","ispcx","ispng","ispsd","istga","istif","iswebp"}; if(nome("isjpeg",s->p,m)) g=3; if(nome("istiff",s->p,m)) g=8; for(int i=0;i<10;i++) if(nome(SG[i],s->p,m)) g=i; BOOL tv=nome("notreeviewsubfolders",s->p,m)||nome("treeviewnosubfolders",s->p,m); BOOL lf=nome("leaf",s->p,m); if(k>=0||g>=0||tv||lf){ QN *u=nn(s->q,N_TERM),*a=nn(s->q,N_AND); u->flags=f; if(k>=0){ u->nk=1; u->dk[0]=(short)k; u->da[0]=(u8)!(k==S_SIZE||k==S_DC||k==S_DM||k==S_DA); dset(s,u,D_DUPE); } else if(tv) u->kind=K_ROOT; else if(lf) u->kind=K_LEAF; else u->kind=K_SIG,u->sub=g; s->p+=m+1; if(vz) return u; a->a=u; a->b=primary(s,f); return a; } } }
  QN *n=nn(s->q,N_TERM); n->flags=f; QN *cam; const WCHAR *st=s->p; const WCHAR *k=st; while((*k>='a'&&*k<='z')||dig(*k)) k++; BOOL fn=!*k||*k==':'; WBuf b={0}; for(const FN *d=DUP;d->n;d++){ const WCHAR *z=s->p; if(lit(&z,d->n)&&!((!sepc(*z)||(*z=='>'&&!s->depth&&z[1]))&&d->kind==K_DUPE)){ wb_add(&b,s->p,(int)(z-s->p)); s->p=z; break; } } if(!b.n) gettext(s,&b); if(!b.p) wb_str(&b,L""); if(!fn||!function(s,n,b.p)){ plain(s->q,n,b.p,FALSE); if((cam=caminhos(s,n,f))!=0){ wb_free(&b); return cam; } } wb_free(&b); return restrict_ff(s->q,n,f); }
static BOOL word_op(PS *s,const char *w){ if(!s->q->o.lit_ops) return FALSE; const WCHAR *q=s->p; if(!lit(&q,w)) return FALSE; if(*q&&*q!=' '&&*q!='\t'&&*q!='\r'&&*q!='\n'&&*q!='<'&&*q!='!'&&!(s->q->o.round_br&&(*q=='('||*q==')'))&&!(s->depth&&*q=='>')) return FALSE; s->p=q; return TRUE; }
static BOOL is_or(PS *s){ if(lit(&s->p,"|")) return TRUE; return word_op(s,"OR"); }
static QN *expr(PS *s,int f,int lvl);
static const struct { const char *n; int set,clr; } MOD[]={ {"wholefilename:",F_EXACT|F_WWHOLE,0},{"wfn:",F_EXACT|F_WWHOLE,0},{"exact:",F_EXACT|F_WWHOLE,0},{"nowholefilename:",0,F_EXACT|F_WWHOLE},{"nowfn:",0,F_EXACT|F_WWHOLE},{"noexact:",0,F_EXACT|F_WWHOLE},{"file:",F_FILE,F_FOLDER},{"files:",F_FILE,F_FOLDER},{"nofolders:",F_FILE,F_FOLDER},{"folders:",F_FOLDER,F_FILE},{"folder:",F_FOLDER,F_FILE},{"nofiles:",F_FOLDER,F_FILE},{"nofileonly:",0,F_FILE},{"nofolderonly:",0,F_FOLDER},{"path:",F_PATH,0},{"nopath:",F_NOP,F_PATH},{"case:",F_CASE,0},{"nocase:",0,F_CASE},{"regex:",F_REGEX,0},{"noregex:",0,F_REGEX},{"diacritics:",F_DIA,0},{"nodiacritics:",0,F_DIA},{"wholeword:",F_WW,0},{"ww:",F_WW,0},{"wholewords:",F_WW,0},{"nowholeword:",0,F_WW},{"noww:",0,F_WW},{"nowholewords:",0,F_WW},{"utf8:",0,0},{"noascii:",0,0},{"ascii:",0,0},{"wildcards:",F_WILD|(F_WC),0},{"nowildcards:",0,F_WILD|F_WC},
 {"hideemptysearchresults:",0,0},{"nohideemptysearchresults:",0,0},{"literal:",0,0},{"menubreak:",0,0},{"andsearch:",0,0},{"orsearch:",0,0},{"detail:",0,0},{"details:",0,0},{"foldersfirstascending:",0,0},{"foldersfirstdescending:",0,0},{"nofoldersfirst:",0,0},{"nofolderslast:",0,0},{"noalternaterowcolor:",0,0},{"preview:",0,0},{"filterssidebar:",0,0},{"folderssidebar:",0,0},{"filterbar:",0,0},{"statusbar:",0,0},{"header:",0,0},{"menu:",0,0},{"menubar:",0,0},{"gridlines:",0,0},{"grouplines:",0,0},{"groupcolors:",0,0},{"fullscreenmenu:",0,0},{"fullscreenmenubar:",0,0},{"bookmarkssidebar:",0,0},{"alternaterowcolor:",0,0},{"nobackgroundsearch:",0,0},{"nobookmarkssidebar:",0,0},{"noclearfocus:",0,0},{"noclearselected:",0,0},{"noclearselection:",0,0},{"nofilterbar:",0,0},{"nofilterssidebar:",0,0},{"nofolderssidebar:",0,0},{"nofullscreenmenu:",0,0},{"nofullscreenmenubar:",0,0},{"nogridlines:",0,0},{"nogroupcolors:",0,0},{"nogrouplines:",0,0},{"noheader:",0,0},{"nomenu:",0,0},{"nomenubar:",0,0},{"nomixsort:",0,0},{"mixsort:",0,0},{"sortmix:",0,0},{"foldersfirst:",0,0},{"folderslast:",0,0},{"sortascending:",0,0},{"sortdescending:",0,0},{"nosortmix:",0,0},{"noontop:",0,0},{"ontop:",0,0},{"nopreview:",0,0},{"nostatusbar:",0,0},{"randomize:",0,0},{"shuffle:",0,0},{"secondarysortascending:",0,0},{"secondarysortdescending:",0,0},{"menuseparator:",0,0},{"online:",0,0},{"sortascending:",0,0},{"treeview:",0,0},{"andfilter:",0,0},{"punc:",0,0},{"ws:",0,0},{"longname:",0,F_PATH|F_STEM|F_LOC},{"basename:",0,F_PATH|F_STEM|F_LOC},{"ignorepunctuation:",F_NP,0},{"noignorepunctuation:",0,F_NP},{"ignorewhitespace:",F_NW,0},{"noignorewhitespace:",0,F_NW},{"longfullpath:",F_PATH,F_STEM|F_LOC},{"longfilename:",F_PATH,F_STEM|F_LOC},{"longpathandname:",F_PATH,F_STEM|F_LOC},{"longpathname:",F_PATH,F_STEM|F_LOC},{"loc:",F_LOC,F_PATH|F_STEM},{"prefix:",F_PRE,0},{"noprefix:",0,F_PRE},{"suffix:",F_SUF,0},{"nosuffix:",0,F_SUF},{"ignorepunc:",F_NP,0},{"nopunc:",F_NP,0},{"noignorepunc:",0,F_NP},{"ignorews:",F_NW,0},{"nows:",F_NW,0},{"noignorews:",0,F_NW},{"whole:",F_EXACT|F_WWHOLE,0},{"nowhole:",0,F_EXACT|F_WWHOLE},{"startwith:",F_ST,0},{"endwith:",F_EN,0},{"name:",0,F_PATH|F_STEM|F_LOC},{"filename:",F_PATH,F_STEM|F_LOC},{"stem:",F_STEM,F_PATH|F_LOC},{"location:",F_LOC,F_PATH|F_STEM},{"pathpart:",F_LOC,F_PATH|F_STEM},{"parentfullpath:",F_LOC,F_PATH|F_STEM},{"fullpath:",F_PATH,0},{"binary:",0,0},{"tostring:",0,0},{"tonumber:",0,0},{"\1hx:",F_CASE|F_DIA,F_WILD|F_WC|F_REGEX} /* de hex:, nenhum modificador de fora muda */,
 {0,0,0} };
static BOOL pm_modif(const WCHAR *p,int *n){ for(int i=0;MOD[i].n;i++){ const WCHAR *z=p; if(lit(&z,MOD[i].n)){ *n=(int)(z-p); return TRUE; } } return FALSE; }
static void nega_ff(QN *n,BOOL neg){ if(n->op==N_NOT){ nega_ff(n->a,!neg); return; } if(n->op!=N_TERM){ nega_ff(n->a,neg); nega_ff(n->b,neg); return; } if((n->flags&F_FILE)&&(n->flags&F_FOLDER)&&neg){ n->kind=K_ALL; n->flags&=~F_FILE; } }
/* filter:nome;nome2 = pesquisa do filtro com esse nome (nao a macro), com as opcoes dele */
static QN *filtro_nome(PS *s,int f){ WBuf b={0}; BOOL asp=*s->p=='"'; if(*s->p&&*s->p!='<') gettext(s,&b); QN t,*r=0; ZeroMemory(&t,sizeof t); tolist(&t,b.p?b.p:L"",asp?0:';'); wb_free(&b);
  for(int i=0;i<t.nlist;i++){ for(int k=0;k<s->nm;k++) if(s->m[k].name&&*t.list[i]&&!wcmpi_ascii(s->m[k].name,t.list[i])){ int l=s->m[k].fl; PS z={s->m[k].search,0,s->q,s->m,k}; QN *n; ws(&z.p); if(*z.p) n=expr(&z,(f&(F_FILE|F_FOLDER))|F_WILD|(l&1?F_CASE:0)|(l&2?F_WW:0)|(l&4?F_PATH:0)|(l&8?F_DIA:0)|(l&16?F_REGEX:0),0); else { n=nn(s->q,N_TERM); n->kind=K_ALL; n->flags=f&(F_FILE|F_FOLDER); } if(r){ QN *o=nn(s->q,N_OR); o->a=r; o->b=n; r=o; } else r=n; break; } mem_free(t.list[i]); } mem_free(t.list);
  if(r){ QN *o=nn(s->q,N_AND),*a=nn(s->q,N_TERM); a->kind=K_ALL; o->a=a; o->b=r; o->fm=1; return o; } r=nn(s->q,N_TERM); r->kind=K_NONE; r->fm=2; return r; }
/* numa sequencia de |, o primeiro filter: fica sozinho; se ele nao existe, o que vem depois dele nao conta */
static QN *ou_filtro(QN *l,QN *r){ if(l->fm) return l; if(r->fm==1) return r; if(r->fm==2){ l->fm=2; return l; } return 0; }
static QN *primary(PS *s,int f){ ws(&s->p);
  if((s->lk&F_ESC)&&*s->p!='<'){ const WCHAR *p=s->p; if(*p=='!'&&p[1]!='<') return term(s,f); while(kch(*p)) p++; int m=(int)(p-s->p); if(*p==':'&&m>1&&!lit(&(const WCHAR*){s->p},"ext:")){ BOOL mm=FALSE; for(int i=0;MOD[i].n&&!mm;i++) mm=lit(&(const WCHAR*){s->p},MOD[i].n); for(int i=0;i<s->nm&&!mm;i++) mm=wlen(s->m[i].macro)==m&&!wncmpi_ascii(s->p,s->m[i].macro,m); if(!mm){ (void)term(s,f); QN *n=nn(s->q,N_TERM); n->kind=K_NONE; return n; } } }
  if(*s->p=='!'&&dpeek(s->p)){ while(*s->p=='!') s->p++,s->neg=!s->neg; QN *n=primary(s,f); s->neg=FALSE; return n; } /* !dupe: inverte a etapa, nao o termo */
  if(lit(&s->p,"!")||lit(&s->p,"not:")||word_op(s,"NOT")){ QN *n=nn(s->q,N_NOT);
    /* folder:!...file:...: a negacao vai ate o termo, e o que so aceita arquivos deixa as pastas de fora */
    if(f&F_FOLDER){ BOOL o=s->nf; s->nf=TRUE; n->a=primary(s,f); s->nf=o; if(!o) nega_ff(n->a,TRUE); return n; }
    int ff=f&(F_FILE); n->a=primary(s,f&~ff);
    if(n->a->fm==1){ n=nn(s->q,N_TERM); n->kind=K_NONE; n->fm=1; return n; }
    if(ff){ QN *a=nn(s->q,N_AND),*t=nn(s->q,N_TERM); t->kind=K_ALL; t->flags=ff; a->a=t; a->b=n; return a; } return n; }
  if((lit(&s->p,"and:")||lit(&s->p,"or:"))) return primary(s,f);
  if(lit(&s->p,"<")||(lit(&s->p,"groupstart:"))||(s->q->o.round_br&&lit(&s->p,"("))){ s->depth++; QN *n=expr(s,f,0); ws(&s->p); if(*s->p=='>'||(s->q->o.round_br&&*s->p==')')) s->p++; s->depth--;
    n->fm=0;
    return n; }
  if(lit(&s->p,"namepart:")){ if(!sepc(*s->p)||*s->p=='<') (void)primary(s,f); QN *n=nn(s->q,N_TERM); n->kind=K_NONE; return n; } /* existe na tabela, mas nunca acha nada */
  for(int i=0;MOD[i].n;i++) if(lit(&s->p,MOD[i].n)){ int st=MOD[i].set,cl=MOD[i].clr; if(*MOD[i].n==1){ int o=s->lk; s->lk|=st|cl; QN *n=primary(s,(f&~cl)|st); s->lk=o; return n; }
    /* o modificador de fora vence o de dentro; na 1.5 file: e folder: se somam */
    if((st&(F_FILE|F_FOLDER))) cl=0; int o=s->lk,lk=o;
    /* dentro de name:, stem: ou location: o resto e texto: um modificador (menos stem:) nao vale e nada casa */
    BOOL esc=(cl&(F_STEM|F_LOC))!=0,sm=(st&F_STEM)!=0; if((o&F_ESC)&&!sm){ QN *n=primary(s,f); (void)n; n=nn(s->q,N_TERM); n->kind=K_NONE; return n; }
    if(esc){ if(!(o&F_ESC)) lk&=~F_PATH; s->lk|=F_ESC; if(!(st&(F_LOC|F_PATH))) st|=F_NOP|F_ESC; } if((st|cl)&(F_PATH|F_NOP)) s->lk|=F_PATH|F_NOP;
    /* modificador seguido de espaco e' um termo sozinho: nao vale para o proximo */
    if(*s->p==' '){ PS t=*s; t.p=L""; t.lk|=st|cl; QN *n=primary(&t,(f&~(cl&~lk))|(st&~lk)); s->lk=o; return n; }
    s->lk|=st|cl; QN *n=primary(s,(f&~(cl&~lk))|(st&~lk)); s->lk=o; return n;
  }
  if(!(s->lk&F_ESC)&&lit(&s->p,"filter:")) return filtro_nome(s,f);
  for(int i=0;i<s->nm;i++){ int L=wlen(s->m[i].macro); if(L&&!wncmpi_ascii(s->p,s->m[i].macro,L)&&s->p[L]==':'){ s->p+=L+1; PS t={s->m[i].search,0,s->q,s->m,i}; t.lk=s->lk; return expr(&t,f,0); } }
  /* apelidos fixos dos filtros da 1.5 (tabela em 0x42bd60 do original) */
  { const WCHAR *q=s->p; int i=ap_acha(s,&q); if(i>=0){ s->p=q; PS t={s->m[i].search,0,s->q,s->m,i}; t.lk=s->lk; return expr(&t,f,0); } }
  return term(s,f); }
static BOOL ended(PS *s){ ws(&s->p); return !*s->p||(s->depth&&(*s->p=='>'||(s->q->o.round_br&&*s->p==')'))); }
/* lvl 0 = operador mais fraco. Por omissao OR liga mais forte que AND. */
static QN *expr(PS *s,int f,int lvl){ BOOL or_here=s->q->o.and_first?lvl==0:lvl==1; QN *l=lvl==1?primary(s,f):expr(s,f,1); for(;;){ if(ended(s)) return l; const WCHAR *sv=s->p; if(or_here){ if(!is_or(s)) return l; } else { if(is_or(s)){ s->p=sv; return l; } word_op(s,"AND"); if(ended(s)) return l; }
    QN *r=lvl==1?primary(s,f):expr(s,f,1);
    { QN *z=or_here?ou_filtro(l,r):0; if(z){ l=z; continue; } }
    QN *n=nn(s->q,or_here?N_OR:N_AND); n->a=l; n->b=r; l=n; } }
static Query *q_parse0(const WCHAR *t,const QOpt *o,const QMacro *m,int nm);
void q_fora(BOOL v){ q_ipc=v; } BOOL q_efora(void){ return q_ipc; }
Query *q_parse(const WCHAR *t,const QOpt *o,const QMacro *m,int nm){ if(o->regex) return q_parse0(t,o,m,nm);
  fold_init(); WCHAR *e=pm_busca(t,m,nm,o->lit_ops),*z=pre15(e); Query *q=q_parse0(z,o,m,nm); mem_free(e); mem_free(z); return q;
}
static Query *q_parse0(const WCHAR *t,const QOpt *o,const QMacro *m,int nm){ fold_init(); Query *q=mem_zalloc(sizeof *q); q->max=-1; q->o=*o; int f=F_WILD; if(o->mcase) f|=F_CASE; if(o->mword) f|=F_WW; if(o->mpath) f|=F_PATH; if(o->mdia) f|=F_DIA; if(o->mpre) f|=F_PRE; if(o->msuf) f|=F_SUF; if(o->npunc) f|=F_NP; if(o->nspace) f|=F_NW; if(o->wild_whole) f|=F_WWHOLE; const WCHAR *z=t; ws(&z);
  if(o->regex){ f|=F_REGEX; QN *n=nn(q,N_TERM); n->flags=f; WCHAR *c=wdup(t); plain(q,n,c,FALSE); mem_free(c); q->root=n; return q; } if(!*z) return q; PS s={z,0,q,m,nm}; q->root=expr(&s,f,0); while(*s.p){ /* sobras como '>' solto no nivel 0 sao termo comum; '|' inicial cria termo vazio */ const WCHAR *b=s.p; QN *n=nn(q,N_AND); n->a=q->root; if(*s.p=='|'){ s.p++; n->op=N_OR; } n->b=expr(&s,f,0); q->root=n; if(s.p==b) break; } return q; }
extern Query *col_q; static void cv_livra(struct CVT *t); static void fc_free(struct FCod *c);
void q_free(Query *q){
  if(col_q==q) col_q=0; if(q){ cv_livra(q->cv); for(QN *n=q->all;n;n=n->next) fc_free(n->fc); }
  if(!q) return; for(QN *n=q->all;n;){ QN *x=n->next; mem_free(n->txt); rx_free(n->rx); for(int i=0;i<n->nlist;i++) mem_free(n->list[i]); mem_free(n->list); mem_free(n->dv); mem_free(n); n=x; } mem_free(q); }
int q_fsz; int q_idx=3; /* o que o indice guarda: 1 tamanho, 2 modificacao, 4 criacao, 8 acesso, 16 atributos */
int q_max(Query *q){ return q->max; }
/* ---- arquivos: conteudo, imagens e metadados ---- */
static int memcmp4(const u8 *a,const char *b){ for(int i=0;i<4;i++) if(a[i]!=(u8)b[i]) return 1; return 0; }
/* orientacao gravada na foto (0x112): de 5 a 8 a imagem aparece deitada, com largura e altura trocadas */
static int exif_gira(const u8 *b,int t,int z){ if(t+16>z) return 0; BOOL be=b[t]=='M';
  #define G2(o) (be?b[o]<<8|b[(o)+1]:b[o]|b[(o)+1]<<8)
  #define G4(o) (be?(u32)G2(o)<<16|G2((o)+2):(u32)G2((o)+2)<<16|G2(o))
  u32 d=G4(t+4); if(d>(u32)(z-t-16)) return 0; int e=t+(int)d,k=G2(e); for(int i=0;i<k&&e+14+i*12<z;i++) if(G2(e+2+i*12)==0x112) return G2(e+10+i*12); return 0; }
static BOOL img_info(const WCHAR *fn,u32 *w,u32 *h,u32 *bpp){ HANDLE f=CreateFileW(fn,GENERIC_READ,7,0,OPEN_EXISTING,0,0); if(f==INVALID_HANDLE_VALUE) return FALSE; u8 *b=mem_zalloc(65536+16); DWORD n=0; ReadFile(f,b,65536,&n,0); BOOL r=FALSE; *w=*h=*bpp=0;
  if(n>32&&b[0]==0x89&&b[1]=='P'){ *w=b[16]<<24|b[17]<<16|b[18]<<8|b[19]; *h=b[20]<<24|b[21]<<16|b[22]<<8|b[23]; int c=b[25]; *bpp=b[24]*(c==2?3:c==4?2:c==6?4:1); r=TRUE; } else if(n>10&&b[0]=='G'&&b[1]=='I'&&b[2]=='F'){ *w=b[6]|b[7]<<8; *h=b[8]|b[9]<<8; *bpp=(b[10]&7)+1; r=TRUE; }
  else if(n>30&&b[0]=='B'&&b[1]=='M'){ *w=*(u32*)(b+18); int q=*(int*)(b+22); *h=q<0?-q:q; *bpp=*(u16*)(b+28); r=TRUE; }
  else if(n>4&&b[0]==0xff&&b[1]==0xd8){ LARGE_INTEGER o; o.QuadPart=2; for(int k=0,gira=0;k<200;k++){ u8 m[10]; if(!SetFilePointerEx(f,o,0,0)||!ReadFile(f,m,10,&n,0)||n<10||m[0]!=0xff) break; if(m[1]==0xe1&&!gira&&!memcmp4(m+4,"Exif")) gira=exif_gira(b,(int)o.QuadPart+10,65536); if(m[1]>=0xc0&&m[1]<=0xcf&&m[1]!=0xc4&&m[1]!=0xc8&&m[1]!=0xcc){ *h=m[5]<<8|m[6]; *w=m[7]<<8|m[8]; *bpp=m[4]*m[9]; if(gira>4&&gira<9){ u32 z=*w; *w=*h; *h=z; } r=TRUE; break; } o.QuadPart+=2+(m[2]<<8|m[3]); } } CloseHandle(f); mem_free(b); return r; }
/* tipos de arquivo sem leitor de propriedades no Windows nem sao abertos (titulo, artista, faixa...) */
static BOOL sem_leitor(const WCHAR *fn){ static HRESULT (WINAPI *lk)(PCWSTR,CLSID*); static int c; static struct { WCHAR e[16]; BOOL nao; } m[64]; static int nm; if(!c){ c=1; HMODULE h=LoadLibraryW(L"propsys.dll"); if(h) lk=(void*)GetProcAddress(h,"PSLookupPropertyHandlerCLSID"); } const WCHAR *e=0; for(const WCHAR *p=fn;*p;p++) if(*p=='.') e=p; else if(*p=='\\') e=0; if(!lk||!e||wlen(e)>15) return FALSE; for(int i=0;i<nm;i++) if(!wcmpi_ascii(m[i].e,e)) return m[i].nao; CLSID g; BOOL n=FAILED(lk(e,&g)); if(nm<64){ lstrcpyW(m[nm].e,e); m[nm++].nao=n; } return n; }
static WCHAR *media(const WCHAR *fn,int sub,u32 *num){ if(sem_leitor(fn)) return 0; static const struct { GUID g; DWORD p; } K[]={ {{0xF29F85E0,0x4FF9,0x1068,{0xAB,0x91,0x08,0x00,0x2B,0x27,0xB3,0xD9}},2},{{0x56A3372E,0xCE9C,0x11D2,{0x9F,0x0E,0x00,0x60,0x97,0xC6,0x86,0xF6}},2},{{0x56A3372E,0xCE9C,0x11D2,{0x9F,0x0E,0x00,0x60,0x97,0xC6,0x86,0xF6}},4},{{0xF29F85E0,0x4FF9,0x1068,{0xAB,0x91,0x08,0x00,0x2B,0x27,0xB3,0xD9}},6},{{0x56A3372E,0xCE9C,0x11D2,{0x9F,0x0E,0x00,0x60,0x97,0xC6,0x86,0xF6}},11},{{0x56A3372E,0xCE9C,0x11D2,{0x9F,0x0E,0x00,0x60,0x97,0xC6,0x86,0xF6}},7} };
  IShellItem2 *it=0; WCHAR *r=0; if(FAILED(SHCreateItemFromParsingName(fn,0,&IID_IShellItem2,(void**)&it))) return 0; const PROPERTYKEY *k=(const PROPERTYKEY*)&K[sub]; if(sub==5){ ULONG v=0; if(SUCCEEDED(it->lpVtbl->GetUInt32(it,k,&v))){ *num=v; r=wdup(L""); } } else { LPWSTR z=0; if(SUCCEEDED(it->lpVtbl->GetString(it,k,&z))&&z){ r=wdup(z); CoTaskMemFree(z); } } it->lpVtbl->Release(it); return r; }
/* content: = FUN_004985e0: IFilter do Windows; sem filtro registrado, bytes do arquivo como UTF-8 (FUN_00497400) */
static BOOL hit(QN *n,const WCHAR *w,int L){
  if(n->flags&F_REGEX){ if(!n->rx) n->rx=rx_new15(n->txt,n->len,(n->flags&F_CASE)!=0); return n->rx&&rx_find(n->rx,w,L,0,0,0); }
  return find_from(w,L,n->txt,n->len,n->flags,0)>=0; }
static IStream *fstream(const WCHAR *fn){ HANDLE f=CreateFileW(fn,GENERIC_READ,7,0,OPEN_EXISTING,0,0); if(f==INVALID_HANDLE_VALUE) return 0; LARGE_INTEGER z; IStream *s=0; if(GetFileSizeEx(f,&z)){ if(!z.QuadPart) CreateStreamOnHGlobal(0,TRUE,&s); else if(z.QuadPart<0x80000000ll){ HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,(SIZE_T)z.QuadPart); if(g){ DWORD r=0; void *p=GlobalLock(g); BOOL ok=p&&ReadFile(f,p,z.LowPart,&r,0)&&r==z.LowPart; GlobalUnlock(g); if(!ok||FAILED(CreateStreamOnHGlobal(g,TRUE,&s))){ GlobalFree(g); s=0; } } } } CloseHandle(f); return s; }
/* 140176640: o carregador recebe so a extensao; sem filtro registrado, PDF e Office tem um fixo */
static IFilter *fix_filter(const WCHAR *e){ static const CLSID PDF={0x6c337b26,0x3e38,0x4f98,{0x81,0x3b,0xfb,0xa1,0x8b,0xab,0x64,0xf5}},OFF={0xf07f3920,0x7b8c,0x11cf,{0x9b,0xe8,0,0xaa,0,0x4b,0x99,0x86}}; static const WCHAR *const X[]={L".pdf",L".doc",L".docx",L".xls",L".xlsx"}; IFilter *f=0; for(int i=0;i<5;i++) if(!wcmpi_ascii(e,X[i])){ if(FAILED(CoCreateInstance(i?&OFF:&PDF,0,CLSCTX_INPROC_SERVER,&IID_IFilter,(void**)&f))) f=0; break; } return f; }
static const WCHAR *fext(const WCHAR *fn){ const WCHAR *e=fn+wlen(fn),*p=e; while(p>fn&&p[-1]!='\\'&&p[-1]!='/') if(*--p=='.') return p; return e; }
#define FNAME fext(fn)
#define FALTA fix_filter(fext(fn))
static int by_filter(const WCHAR *fn,QN *n,WBuf *ot){ /* -1: sem filtro */ typedef HRESULT (WINAPI *LF)(PCWSTR,IUnknown*,void**); static LF lf; static int tried; if(!tried){ tried=1; HMODULE m=LoadLibraryW(L"query.dll"); if(m) lf=(LF)(void*)GetProcAddress(m,"LoadIFilter"); }
  IFilter *f=0; if(!lf||FAILED(lf(FNAME,0,(void**)&f))||!f){ f=FALTA; if(!f) return -1; } int r=0; IStream *s=fstream(fn); IPersistStream *ps=0; if(s){ typedef struct IWS { struct { HRESULT (WINAPI *q)(struct IWS*,REFIID,void**); ULONG (WINAPI *a)(struct IWS*); ULONG (WINAPI *r)(struct IWS*); HRESULT (WINAPI *Init)(struct IWS*,IStream*,DWORD); } *v; } IWS; static const GUID WS={0xb824b49d,0x22ac,0x4161,{0xac,0x8a,0x99,0x16,0xe8,0xfa,0x3f,0x7f}}; IWS *iw=0; if(SUCCEEDED(f->lpVtbl->QueryInterface(f,&IID_IPersistStream,(void**)&ps))||(ps=0,SUCCEEDED(f->lpVtbl->QueryInterface(f,&WS,(void**)&iw)))){ ULONG fl=0; if(SUCCEEDED(ps?ps->lpVtbl->Load(ps,s):iw->v->Init(iw,s,0))&&SUCCEEDED(f->lpVtbl->Init(f,0,0,0,&fl))){ WBuf b={0}; WCHAR *t=mem_alloc(0x10000+2); STAT_CHUNK c; BOOL ja=FALSE; ULONG ult=0; while(SUCCEEDED(f->lpVtbl->GetChunk(f,&c))){ { if(ja&&ult==c.idChunk) break; ja=TRUE; ult=c.idChunk; if(!(c.flags&CHUNK_TEXT)) continue; } BOOL br=c.breakType!=CHUNK_NO_BREAK&&b.n; for(;;){ ULONG k=0x8000; HRESULT h=f->lpVtbl->GetText(f,&k,t); if(FAILED(h)) break; if(k){ if(br) wb_chr(&b,' '); br=FALSE; wb_add(&b,t,(int)k); } if(h==0x41709) break; } } r=ot?1:(n->len||b.n)&&hit(n,b.p?b.p:L"",b.n); mem_free(t); if(ot) *ot=b; else wb_free(&b); } if(ps) ps->lpVtbl->Release(ps); else iw->v->r(iw); } s->lpVtbl->Release(s); } f->lpVtbl->Release(f); return r; }
static void tx_mb(UINT cp,const char *p,int n,WBuf *o){ int L=n?MultiByteToWideChar(cp,0,p,n,0,0):0; if(L<=0) return; WCHAR *w=mem_alloc(L*2+2); MultiByteToWideChar(cp,0,p,n,w,L); wb_add(o,w,L); mem_free(w); }
static void tx_16(const u8 *b,u32 z,int be,WBuf *o){ int L=z/2; WCHAR *w=mem_alloc(L*2+2); for(int i=0;i<L;i++) w[i]=be?b[2*i]<<8|b[2*i+1]:b[2*i]|b[2*i+1]<<8; wb_add(o,w,L); mem_free(w); }
#include "cont15.h"
static BOOL content(const WCHAR *fn,QN *n){ int m=n->sub; if(m==6) n->flags|=F_CASE|F_DIA; if(!m){
  WBuf t={0}; int r=ct_texto(fn,&t); if(r>0) r=(n->len||t.n)&&hit(n,t.p?t.p:L"",t.n); wb_free(&t);
  if(r>=0) return r; m=4; } u32 z; u8 *b=file_read(fn,&z); if(!b) return FALSE; WCHAR *w=0; int L=0; if(!n->len){ mem_free(b); return m>7?z>2:(m==2||m==3)?z>1:z>0; }
  if(m==7){ BOOL r=FALSE; for(u64 i=0;i+n->len<=(u64)z*2&&!r;i++){ int k=0; for(;k<n->len;k++){ u64 c=i+k; int h=b[c>>1]>>(c&1?0:4)&15; WCHAR w=(WCHAR)(h<10?'0'+h:'a'+h-10); if(w!=(n->txt[k]>='A'&&n->txt[k]<='F'?n->txt[k]+32:n->txt[k])) break; } r=k==n->len; } mem_free(b); return r; }
  if(m>7){ if(!z){ mem_free(b); return FALSE; } z--; for(u32 i=0;i<z;i++) b[i]=b[i+1]; m-=6; }
  if(m==2||m==3){ L=z/2; w=mem_alloc((L+1)*2); for(int i=0;i<L;i++){ u8 x=b[2*i],y=b[2*i+1]; w[i]=m==2?x|y<<8:y|x<<8; } } else { UINT cp=m==4?CP_UTF8:m>4?28591:CP_ACP; L=z?MultiByteToWideChar(cp,0,(char*)b,z,0,0):0; w=mem_alloc((L+1)*2); if(L) MultiByteToWideChar(cp,0,(char*)b,z,w,L); } BOOL r=hit(n,w,L); if(!n->sub&&!r){ WBuf t={0}; for(int e=-1;e<4&&!r;e++){ t.n=0; if(e<0) tx_mb(CP_ACP,(char*)b,z,&t); else if(z) tx_16(b+(e&1),z-(e&1),e>>1,&t); r=t.n&&hit(n,t.p,t.n); } wb_free(&t); } else if(m==5&&!r) for(int e=0;e<2&&!r;e++){ L=z/2; for(int i=0;i<L;i++) w[i]=e?b[2*i]<<8|b[2*i+1]:b[2*i]|b[2*i+1]<<8; r=hit(n,w,L); } mem_free(w); mem_free(b); return r; }
static BOOL eqf(const WCHAR *a,int an,const WCHAR *b,int bn,int f){ if(an!=bn) return FALSE; for(int i=0;i<an;i++) if(ff(a[i],f)!=ff(b[i],f)) return FALSE; return TRUE; }
/* ---- duplicados e filhos ---- */
static int gd; static int namepart(const Item *i){ if(!i->folder) for(int k=i->len-1;k>0;k--) if(i->name[k]=='.') return k; return i->len; }
static int dcmp(const void *a,const void *b){  /* 1.4: arquivos e pastas formam grupos separados */ const Item *x=a,*y=b;
  if(gd>=0x100){ int m=gd; for(int i=0;i<8;i++) if(m&(1<<i)){ gd=i; int c=dcmp(a,b); gd=m; if(c) return c; } return 0; } if(gd==7){ const WCHAR *p=item_ext(x),*q=item_ext(y); return lstrcmpiW(p,q); }
  if(!x->folder!=!y->folder) return x->folder?1:-1; switch(gd){ case 1: return x->size<y->size?-1:x->size>y->size; case 2: return x->dc<y->dc?-1:x->dc>y->dc; case 3: return x->dm<y->dm?-1:x->dm>y->dm; case 4: return x->da<y->da?-1:x->da>y->da; case 5: return x->attr<y->attr?-1:x->attr>y->attr;
    case 6: { int m=namepart(x),n=namepart(y); int i=0,j=0; for(;;i++,j++){ { while(i<m&&fold_mark[x->name[i]]==0x36f) i++; while(j<n&&fold_mark[y->name[j]]==0x36f) j++; } if(i>=m||j>=n) break; int d=fold_all[x->name[i]]-fold_all[y->name[j]]; if(d) return d; } return (m-i)-(n-j); } default: return cmp_names(x->name,y->name); } }
static int pcmpv(const void *a,const void *b){ return a<b?-1:a>b; }
static BOOL inv(QN *n,Item *i){ int a=0,b=n->nd-1; while(a<=b){ int m=(a+b)/2; if(n->dv[m]==i) return TRUE; if(n->dv[m]<i) a=m+1; else b=m-1; } return FALSE; }
#include "prop15.h"
#include "fun15b.h"
#include "fnum15.h"
#include "ftex15.h"
#include "forma15.h"
/* formato novo da janela Renomear: $number:, $count:, $propriedade: e as funcoes <nome:...>; o que nao existe fica como esta */
WCHAR *q_ren(const WCHAR *t,Item *i,int num,int cnt){ WBuf b={0}; wb_str(&b,L""); for(const WCHAR *p=t;*p;){ if(*p=='$'){ const WCHAR *q=p+1,*z; int c; if(lit(&q,"number:")){ wb_fmt(&b,L"%d",num); p=q; continue; } q=p+1; if(lit(&q,"count:")){ wb_fmt(&b,L"%d",cnt); p=q; continue; }
    q=p+1; if(i&&lit(&q,"sz:")){ if(!i->folder&&i->hs!=2) wb_fmt(&b,L"%I64u",i->size); p=q; continue; } q=p+1; if(i&&!dig(p[1])&&!lit(&q,"path-and-name:")&&(z=fc_prop(p,&c))){ if(i->folder&&c==S_SIZE){ p=z; continue; } WCHAR *s=wndup(p,(int)(z-p)); FCod *f=fc_nova(s); FV v; ZeroMemory(&v,sizeof v); fc_exec(f,i,&v); fv_para_txt(&v); wb_add(&b,v.s,v.n); fv_free(&v); fc_free(f); mem_free(s); p=z; continue; } } wb_chr(&b,*p++); }
  WCHAR *r=pm_formula(b.p,0,0); wb_free(&b); return r; }
int q_semsin(const WCHAR *s,int n,WCHAR *o){ return semsin(s,n,o,0); }
void q_prepare(Query *q,Db *d){
  for(QN *n=q->all;n;n=n->next) if(n->op==N_TERM&&n->kind==K_PROP&&pr_stat(n->sub)){ st_make(d); break; }
  for(QN *n=q->all;n;n=n->next){ n->seen=0; if(n->op!=N_TERM) continue;
    pdb=d; prep15(n,d);
    if(n->kind==K_DUPE){ BOOL ix=1; int fo=1,c=d->files.n+(fo?d->folders.n:0); Item **v=mem_alloc((c+1)*sizeof *v); int k=0; if(ix) for(int i=0;i<d->files.n;i++) if(!d->files.v[i]->dead) v[k++]=d->files.v[i]; if(fo) for(int i=0;i<d->folders.n;i++) if(!d->folders.v[i]->dead) v[k++]=d->folders.v[i]; gd=n->sub; ptr_sort((void**)v,k,dcmp); int o=0; for(int i=0;i<k;){ int j=i+1; while(j<k&&!dcmp(v[i],v[j])) j++; if(j-i>1) while(i<j) v[o++]=v[i++]; i=j; } ptr_sort((void**)v,o,pcmpv); mem_free(n->dv); n->dv=v; n->nd=o; }
    else if(n->kind==K_CHILD){ Vec p={0}; for(int k=0;k<2;k++){ Vec *s=k?&d->folders:&d->files; for(int i=0;i<s->n;i++){ Item *x=s->v[i]; if(!x->dead&&x->parent&&text_match(n->a,x->name,x->len)) vec_add(&p,x->parent); } } ptr_sort((void**)p.v,p.n,pcmpv); int o=0; for(int i=0;i<p.n;i++) if(!o||p.v[o-1]!=p.v[i]) p.v[o++]=p.v[i]; mem_free(n->dv); n->dv=p.v; n->nd=o; } } }
#define IN(v) ((u64)(v)>=n->lo&&(u64)(v)<=n->hi)
static BOOL tm(QN *n,Item *i){ int f=n->flags; if((f&F_FILE)&&i->folder) return FALSE; if((f&F_FOLDER)&&!i->folder) return FALSE; BOOL r=FALSE; WBuf b={0};
  if(n->kind==K_ATRIB){ fx_atrib(n,i); return TRUE; } if(n->kind==K_COLF) return fx_filtro(n,i);

  if((f&F_LOC)&&n->kind<=K_REGEX&&!i->parent) return FALSE; if((f&F_STEM)&&n->kind==K_ALL&&!stem15(i)) return FALSE;
  switch(n->kind){ case K_ALL: return TRUE; case K_NONE: return FALSE;
    case K_TEXT: case K_WILD: case K_REGEX:
      if(f&F_STEM) { int k=stem_ini(i); return text_match(n,i->name+k,stem15(i)-k); } if(f&F_LOC){ if(!i->parent) return FALSE; item_full(i->parent,&b); r=text_match(n,b.p,b.n); break; }
      if(f&(F_PATH|F_PW)){ item_full(i,&b); r=text_match(n,b.p,b.n); break; } return text_match(n,i->name,i->len);
    case K_SIZE: if(!i->folder&&i->hs==2) return n->lo==~0ull; return (!i->folder||(i->hs==1))&&IN(i->size); case K_DATE: { u64 v=n->sub==0?i->dm:n->sub==1?i->dc:n->sub==2?i->da:n->sub==3?i->dr:i->rc; if(!v) v=~0ull; return IN(v); }
    case K_CHAR: { const WCHAR *s=i->name; int L=i->len; if(f&F_PATH){ L=item_full(i,&b); s=b.p; } for(int j=0;j<L&&!r;j++){ u32 c=s[j]; if(c>=0xd800&&c<0xdc00&&j+1<L&&s[j+1]>=0xdc00&&s[j+1]<0xe000) c=0x10000+((c-0xd800)<<10)+(s[++j]-0xdc00); r=IN(c); } break; }
    case K_LEN: if(n->sub){ r=IN(stem15(i)-(stem_ini(i))); break; } if(f&F_PATH){ r=IN(item_full(i,&b)); break; } return IN(i->len); case K_RUNS: return IN(i->runs); case K_PARENTS: { int c=0; for(Item *p=i->parent;p;p=p->parent) c++; return IN(c); }
    case K_CCOUNT: return i->folder&&IN(i->nfold+i->nfile); case K_CFILES: return i->folder&&IN(i->nfile); case K_CFOLD: return i->folder&&IN(i->nfold); case K_EMPTY: return i->folder&&!i->nfold&&!i->nfile; case K_ROOT: return !i->parent;
    case K_EXT: { if(i->folder) return FALSE;
      if((f&F_ESC)&&(f&(F_STEM|F_LOC))){ /* stem:ext: e location:ext: olham a extensao daquela parte */ WBuf t={0}; if(f&F_STEM) wb_add(&t,i->name,stem15(i)); else item_path(i,&t); int a=t.n; while(a>0&&t.p[a-1]!='.'&&t.p[a-1]!='\\') a--; BOOL r=FALSE; if(a>0&&t.p[a-1]=='.') for(int k=0;k<n->nlist&&!r;k++) r=eqf(t.p+a,t.n-a,n->list[k],wlen(n->list[k]),f)||wild_match(n->list[k],wlen(n->list[k]),t.p+a,t.n-a,(f&F_CASE)!=0,(f&F_DIA)!=0); wb_free(&t); return r; }
      const WCHAR *e=item_ext(i); int L=wlen(e); for(int k=0;k<n->nlist;k++){ const WCHAR *x=n->list[k]; int xl=wlen(x),dt=0; for(int j=0;j<xl;j++) dt|=x[j]=='.';  if(dt&&*x=='.') x++,xl--; if(dt&&i->len>xl&&i->name[i->len-xl-1]=='.'&&eqf(i->name+i->len-xl,xl,x,xl,f)) return TRUE; } for(int k=0;k<n->nlist;k++) if(eqf(e,L,n->list[k],wlen(n->list[k]),f)||(wild_match(n->list[k],wlen(n->list[k]),e,L,(f&F_CASE)!=0,(f&F_DIA)!=0))) return TRUE; return FALSE; }
    case K_ATTR: return (i->attr&(u32)n->lo)==(u32)n->lo; case K_TYPE: { WCHAR t[80]; type_name(i,t,80); return text_match(n->a,t,wlen(t)); }
    case K_INFOLDER: if(!i->parent){ if(!n->len) return !n->len; int k=stem_ini(i); return k<i->len&&eqf(i->name,k-1,n->txt,n->len,f); } item_full(i->parent,&b); { int L=b.n; if(L&&b.p[L-1]=='\\') L--; r=eqf(b.p,L,n->txt,n->len,f); } break;
    case K_SHELL: item_full(i,&b); r=b.n>n->len&&b.p[n->len]=='\\'&&eqf(b.p,n->len,n->txt,n->len,f); break;
    case K_DUPE: case K_CHILD: return inv(n,i); case K_START: ; return i->len>=n->len&&eqf(i->name,n->len,n->txt,n->len,f); case K_END: ; return i->len>=n->len&&eqf(i->name+i->len-n->len,n->len,n->txt,n->len,f);
    case K_COUNT: return TRUE; case K_FLIST: for(int k=0;k<n->nlist&&!r;k++){ WCHAR *t=n->list[k]; int bs=0; for(WCHAR *z=t;*z;z++) bs|=*z=='\\'; if(n->sub==1){ int L=wlen(t); if(L&&t[L-1]=='\\') L--; b.n=0; item_full(i,&b); r=L&&b.n>=L&&(b.n==L||b.p[L]=='\\')&&eqf(b.p,L,t,L,f); } else if(bs){ b.n=0; item_full(i,&b); r=eqf(b.p,b.n,t,wlen(t),f); } else r=eqf(i->name,i->len,t,wlen(t),f); } break;
    case K_FLISTNAME: return i->flist&&text_match(n->a,i->flist,wlen(i->flist)); case K_FSI: return IN(0);
    case K_FRN: { if(!n->lo) return FALSE; item_full(i,&b); HANDLE h=CreateFileW(b.p,0,7,0,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,0); if(h!=INVALID_HANDLE_VALUE){ BY_HANDLE_FILE_INFORMATION z; if(GetFileInformationByHandle(h,&z)) r=(((u64)z.nFileIndexHigh<<32)|z.nFileIndexLow)==n->lo; CloseHandle(h); } break; }
    case K_CONTENT: if(!i->folder){ item_full(i,&b); r=content(b.p,n); } break;
    case K_IMG: case K_BITS: case K_ORIENT: if(!i->folder){ u32 w,h,p; item_full(i,&b); if(img_info(b.p,&w,&h,&p)) r=n->kind==K_BITS?IN(p):n->kind==K_ORIENT?(n->sub==1?w>h:n->sub==2?h>w:FALSE):IN(w)&&h>=n->lo2&&h<=n->hi2; } break;

    case K_PROP: return pr_match(n,i); case K_REL: case K_ANC: case K_AATTR: case K_PDEP: case K_DPART: case K_HEXN: case K_EXIST: case K_CVAL: case K_DUP15: case K_SIG: case K_LEAF: return tm15(n,i);
    case K_MEDIA: case K_TRACK: if(!i->folder){ u32 v=0; item_full(i,&b); WCHAR *t=media(b.p,n->kind==K_TRACK?5:n->sub,&v); if(t){ r=n->kind==K_TRACK?IN(v):text_match(n->a,t,wlen(t)); mem_free(t); } } break; }
  wb_free(&b); return r; }
static BOOL ev(QN *n,Item *i){ switch(n->op){ case N_AND: return ev(n->a,i)&&ev(n->b,i); case N_OR: return ev(n->a,i)||ev(n->b,i); case N_NOT: return !ev(n->a,i); }
  if(n->kind==K_REGEX){ BOOL r=tm(n,i); cv_rx|=r; return r; }
  return tm(n,i); }
/* so termos que nao leem o disco nem guardam estado entre itens */
BOOL q_puro(const Query *q){ if(!q) return TRUE;
  if(q->atr) return FALSE;
  for(QN *n=q->all;n;n=n->next) if(n->op==N_TERM) switch(n->kind){ case K_ALL: case K_NONE: case K_TEXT: case K_WILD: case K_REGEX: case K_SIZE: case K_DATE: case K_LEN: case K_PARENTS: case K_RUNS: case K_CCOUNT: case K_CFILES: case K_CFOLD: case K_EXT: case K_ATTR: case K_INFOLDER: case K_CHILD: case K_ROOT: case K_EMPTY: case K_DUPE: case K_START: case K_END: case K_COUNT: case K_FLIST: case K_FLISTNAME: case K_SHELL: case K_CHAR: break; default: return FALSE; } return TRUE; }
/* termos que so olham nome, tamanho e tipo do proprio item: bastam os dados de Leve */
/* precisa abrir arquivos para responder */
BOOL q_lenta(const Query *q){
  if(q) for(QN *n=q->all;n;n=n->next) if(n->op==N_TERM) switch(n->kind){ case K_CONTENT: case K_IMG: case K_BITS: case K_ORIENT: case K_MEDIA: case K_TRACK: case K_SIG: return TRUE; case K_PROP: if(n->hi2||!(PRS[n->sub].g<P_ALLOC||(PRS[n->sub].g>=P_FH&&PRS[n->sub].g<P_FH+32))) return TRUE; }
  return FALSE; }
BOOL q_leve(const Query *q){ if(!q) return TRUE; for(QN *n=q->all;n;n=n->next) if(n->op==N_TERM){ if(n->flags&(F_LOC|F_PATH|F_PW)) return FALSE; switch(n->kind){ case K_ALL: case K_NONE: case K_TEXT: case K_WILD: case K_REGEX: case K_SIZE: case K_EXT: case K_LEN: case K_CHAR: case K_START: case K_END: case K_COUNT: break; default: return FALSE; } } return TRUE; }
BOOL q_match(Query *q,Item *i,Db *d){ (void)d;
  if(q->atr){ if(i->dead||i->imp) return FALSE; cv_entra(i); cv_rx=FALSE; BOOL r=ev(q->root,i); if(r) cv_guarda(q); cv_entra(0); return r; }
  return !i->dead&&!i->imp&&(!q->root||ev(q->root,i)); }
static void hl(QN *n,const WCHAR *t,int L,BOOL path,u8 *m){ if(n->op==N_NOT) return; if(n->op!=N_TERM){ hl(n->a,t,L,path,m); hl(n->b,t,L,path,m); return; } if(path&&!(n->flags&F_PATH)) return; if(n->flags&F_WC) return;
  if(!(n->flags&(F_DIA|F_REGEX))&&temsin(t,L)){ WCHAR *o=mem_alloc((L+1)*2); int *mp=mem_alloc((L+1)*sizeof(int)); u8 *z=mem_zalloc(L+1); int k=semsin(t,L,o,mp); mp[k]=L; hl(n,o,k,path,z); for(int i=0;i<k;i++) if(z[i]) for(int j=mp[i];j<mp[i+1];j++) m[j]=1; mem_free(o); mem_free(mp); mem_free(z); return; }
  if(n->kind==K_PROP&&!path&&pr_ext(n->sub)){ int s=L; while(s>0&&t[s-1]!='.') s--; if(s) hl(n->a,t+s,L-s,FALSE,m+s); return; }
  if(n->kind==K_EXT&&!path){ int s=L; while(s>0&&t[s-1]!='.') s--; if(!s) return; for(int z=0;z<2*n->nlist;z++){ const WCHAR *x=n->list[z%n->nlist]; int xl=wlen(x),f=n->flags,dt=0; for(int j=0;j<xl;j++) dt|=x[j]=='.'; if(dt!=(z<n->nlist)) continue; /* primeiro as compostas, como tar.gz */ if(dt){ if(*x=='.') x++,xl--; if(xl&&L>xl&&t[L-xl-1]=='.'&&eqf(t+L-xl,xl,x,xl,f)){ for(int j=L-xl-(n->nlist>1);j<L;j++) m[j]=1; return; } continue; } if(eqf(t+s,L-s,x,xl,f)){ for(int j=n->nlist>1?s-1:s;j<L;j++) m[j]=1; return; } if(wild_match(x,xl,t+s,L-s,(f&F_CASE)!=0,(f&F_DIA)!=0)){ int i=s; for(int p=0;p<xl;){ if(x[p]=='*'||x[p]=='?'){ i+=x[p]=='?'; p++; continue; } int e=p; while(e<xl&&x[e]!='*'&&x[e]!='?') e++; int h=find_from(t,L,x+p,e-p,f&~F_WW,i); if(h<0) break; for(int j=0;j<e-p;j++) m[h+j]=1; i=h+e-p; p=e; } return; } } return; }
  if(n->kind==K_TEXT) for(int i=0;(i=find_from(t,L,n->txt,n->len,n->flags,i))>=0;i+=n->len) for(int j=0;j<n->len;j++) m[i+j]=1; else if(n->kind==K_REGEX){ int b,e,s=0; while(s<=L&&rx_find(n->rx,t,L,s,&b,&e)){ for(int j=b;j<e;j++) m[j]=1; s=e>b?e:b+1; } }
  else if(n->kind==K_WILD){ int i=0; for(int p=0;p<n->len;){ if(n->txt[p]=='*'||n->txt[p]=='?'){ p++; continue; } int e=p; while(e<n->len&&n->txt[e]!='*'&&n->txt[e]!='?') e++; int k=find_from(t,L,n->txt+p,e-p,n->flags&~F_WW,i); if(k<0) break; for(int j=0;j<e-p;j++) m[k+j]=1; i=k+e-p; p=e; } }
  else if(n->kind==K_START&&!path) for(int j=0;j<n->len&&j<L;j++) m[j]=1; else if(n->kind==K_END&&!path) for(int j=L-n->len<0?0:L-n->len;j<L;j++) m[j]=1; }
int q_highlight(Query *q,const WCHAR *t,int L,BOOL path,u8 *m){ ZeroMemory(m,L); if(q&&q->root) hl(q->root,t,L,path,m); int c=0; for(int i=0;i<L;i++) c+=m[i]; return c; }
