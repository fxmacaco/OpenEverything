/* Expressoes regulares por retrocesso, cobrindo a sintaxe descrita em "Regex Syntax" do original. */
#include "db.h"
enum { R_CHAR,R_ANY,R_SET,R_BOL,R_EOL,R_WB,R_NWB,R_GRP,R_BACK,R_LOOK,R_NLOOK,R_ATOM,R_LB,R_NLB,R_BOS,R_EOS,R_KEEP,R_CALL,R_COND,R_FAIL,R_ACC };
#define NCAP 100
typedef struct Node { int t,min,max,lazy,cap; WCHAR c; u16 *set; int nset,neg; u8 ic; u32 cl,cln; /* cl/cln: classes da sintaxe estendida */ struct Node *next,**alt; int nalt; } Node;
struct Regex { Node **alt; int nalt; BOOL cs; int ncap; int steps; Node **all; int nall; BOOL ext; WCHAR **nom; int *ncp,nn; BOOL dup; };
typedef struct { Regex *r; const WCHAR *p,*e; int bad; int ic,dot,mul,x,ung; } P;
typedef struct { const WCHAR *s; int n; int cap[NCAP*2]; int nc,keep,prof; int steps; int nb; } M;
static void capz(Regex *r,M *m){ int k=(r->ncap+1)*2; m->nc=k<20?20:k>NCAP*2?NCAP*2:k; m->keep=-1; m->prof=0; }
typedef struct K { Node *n; int cnt; struct K *up; int start; int kind; } K; /* continuacao */
static Node *mk(P *p,int t){ Node *n=mem_zalloc(sizeof *n); n->t=t; n->min=n->max=1; n->ic=(u8)p->ic; p->r->all=mem_realloc(p->r->all,(p->r->nall+1)*sizeof(Node*)); p->r->all[p->r->nall++]=n; return n; }
static void sadd(Node *n,int a,int b){ n->set=mem_realloc(n->set,(n->nset+1)*4); n->set[n->nset*2]=(u16)a; n->set[n->nset*2+1]=(u16)b; n->nset++; }
static void cls(Node *n,WCHAR c){ switch(c){ case 'd': sadd(n,'0','9'); break; case 'w': sadd(n,'0','9'); sadd(n,'a','z'); sadd(n,'A','Z'); sadd(n,'_','_'); break; case 's': sadd(n,9,13); sadd(n,32,32); break; case 'D': sadd(n,0,'0'-1); sadd(n,'9'+1,0xffff); break; case 'W': sadd(n,0,'0'-1); sadd(n,'9'+1,'A'-1); sadd(n,'Z'+1,'_'-1); sadd(n,'`','`'); sadd(n,'z'+1,0xffff); break; case 'S': sadd(n,0,8); sadd(n,14,31); sadd(n,33,0xffff); break; } }
static int hexv(P *p,int max){ int v=0; while(max--&&p->p<p->e){ WCHAR c=*p->p; int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1; if(d<0) break; v=v*16+d; p->p++; } return v; }
static Node **alts(P *p,int *na);
#if EV_VER==15
#include "regex15.h"
#define XSP(p) if((p)->x) xsp15(p)
#else
#define XSP(p) (void)0
#endif
static Node *atom(P *p){
#if EV_VER==15
  if(p->r->ext){ Node *x=atom15(p); if(x) return x; }
#endif
  WCHAR c=*p->p++; Node *n; switch(c){
  case '.': return mk(p,R_ANY); case '^': return mk(p,R_BOL); case '$': return mk(p,R_EOL);
  case '(': n=mk(p,R_GRP); if(p->p+1<p->e&&p->p[0]=='?'){ if(p->p[1]==':') p->p+=2; else if(p->p[1]=='='){ n->t=R_LOOK; p->p+=2; } else if(p->p[1]=='!'){ n->t=R_NLOOK; p->p+=2; } else { p->bad=1; return n; } } else n->cap=++p->r->ncap;
    n->alt=alts(p,&n->nalt); if(p->p<p->e&&*p->p==')') p->p++; else p->bad=1; return n;
  case '[': n=mk(p,R_SET); if(p->p<p->e&&*p->p=='^'){ n->neg=1; p->p++; } for(int first=1;;first=0){ if(p->p>=p->e){ p->bad=1; break; } WCHAR a=*p->p++; if(a==']'&&!first) break; if(a=='\\'&&p->p<p->e){ a=*p->p++; if(a=='d'||a=='w'||a=='s'||a=='D'||a=='W'||a=='S'){ cls(n,a); continue; } if(a=='t') a=9; else if(a=='x') a=(WCHAR)hexv(p,2); }
      if(p->p+1<p->e&&p->p[0]=='-'&&p->p[1]!=']'){ p->p++; WCHAR z=*p->p++; if(z=='\\'&&p->p<p->e) z=*p->p++; if(z<a) p->bad=1; sadd(n,a,z); } else sadd(n,a,a); } return n;
  case '\\': if(p->p>=p->e){ p->bad=1; return mk(p,R_ANY); } c=*p->p++; if(c>='1'&&c<='9'){ n=mk(p,R_BACK); n->cap=c-'0'; return n; } if(c=='b') return mk(p,R_WB); if(c=='B') return mk(p,R_NWB);
    if(c=='d'||c=='w'||c=='s'||c=='D'||c=='W'||c=='S'){ n=mk(p,R_SET); cls(n,c); return n; } if(c=='t') c=9; else if(c=='x') c=(WCHAR)hexv(p,2); n=mk(p,R_CHAR); n->c=c; return n;
  case '*': case '+': case '?': p->bad=1; /* nada a repetir */ }
  n=mk(p,R_CHAR); n->c=c; return n; }
static Node *seq(P *p){ Node *h=0,**t=&h; for(;;){ XSP(p); if(!(p->p<p->e&&*p->p!='|'&&*p->p!=')'&&!p->bad)) break; Node *n=atom(p); if(p->bad) break; XSP(p); if(p->p<p->e){ const WCHAR *sv=p->p; WCHAR c=*p->p; int q=1; if(c=='*'){ n->min=0; n->max=-1; p->p++; } else if(c=='+'){ n->max=-1; p->p++; } else if(c=='?'){ n->min=0; p->p++; }
        else if(c=='{'){ int a=0,b,d=0; p->p++; while(p->p<p->e&&*p->p>='0'&&*p->p<='9'){ a=a*10+*p->p++-'0'; d=1; } b=a; if(p->p<p->e&&*p->p==','){ p->p++; b=-1; if(p->p<p->e&&*p->p>='0'&&*p->p<='9'){ b=0; while(p->p<p->e&&*p->p>='0'&&*p->p<='9') b=b*10+*p->p++-'0'; } } if(d&&p->p<p->e&&*p->p=='}'){ p->p++; n->min=a; n->max=b; } else { p->p=sv; q=0; n=n; *t=n; t=&n->next; Node *l=mk(p,R_CHAR); l->c='{'; p->p++; *t=l; t=&l->next; continue; } }
        else q=0; if(q&&p->p<p->e&&*p->p=='?'){ n->lazy=1; p->p++; }
#if EV_VER==15
        if(q&&p->r->ext) n=quant15(p,n);
#endif
        } *t=n; t=&n->next; } return h; }
static Node **alts(P *p,int *na){ Node **a=0; int n=0; for(;;){ a=mem_realloc(a,(n+1)*sizeof(Node*)); a[n++]=seq(p); if(p->p<p->e&&*p->p=='|'&&!p->bad){ p->p++; continue; } break; } *na=n; return a; }
static int word(WCHAR c){ return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'; }
static int eq(int ic,WCHAR a,WCHAR b){ return a==b||(ic&&fold_win[a]==fold_win[b]); }
static int inset(Regex *r,Node *n,WCHAR c){ int hit=0; WCHAR l=c,u=c; (void)r; if(n->ic){ l=fold_win[c]; u=(WCHAR)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)c); } for(int i=0;i<n->nset&&!hit;i++){ u16 a=n->set[2*i],b=n->set[2*i+1]; hit=(c>=a&&c<=b)||(l>=a&&l<=b)||(u>=a&&u<=b); }
#if EV_VER==15
  if(!hit&&(n->cl||n->cln)) hit=cla15(n->cl,c)||ncla15(n->cln,c);
#endif
  return hit^n->neg; }
/* k->kind 0: continuar em n; 1: fim de iteracao do grupo n; 2: sucesso */
static int run(Regex *r,M *m,Node *n,int i,K *k);
static int cont(Regex *r,M *m,int i,K *k); static int rep(Regex *r,M *m,Node *n,int cnt,int i,K *k);
static int grp(Regex *r,M *m,Node *n,int cnt,int i,K *k){ K kk={n,cnt,k,i,1}; int gc=n->cap<NCAP?n->cap:0,s0=m->cap[gc*2],s1=m->cap[gc*2+1]; for(int a=0;a<n->nalt;a++){ int e=run(r,m,n->alt[a],i,&kk); if(e>=0) return e; m->cap[gc*2]=s0; m->cap[gc*2+1]=s1; } return -1; }
static int rep(Regex *r,M *m,Node *n,int cnt,int i,K *k){ int e; if(cnt<n->min) return grp(r,m,n,cnt,i,k); K c={n->next,0,k,0,0}; if(n->lazy){ if((e=cont(r,m,i,&c))>=0) return e; if(n->max<0||cnt<n->max) return grp(r,m,n,cnt,i,k); return -1; } if((n->max<0||cnt<n->max)&&(e=grp(r,m,n,cnt,i,k))>=0) return e; return cont(r,m,i,&c); }
static int cont(Regex *r,M *m,int i,K *k){ if(k->kind==2) return i; if(k->kind==3) return i==k->start?i:-1; if(k->kind==0) return run(r,m,k->n,i,k->up); Node *n=k->n; if(n->cap&&n->cap<NCAP){ m->cap[n->cap*2]=k->start; m->cap[n->cap*2+1]=i; } if(i==k->start&&k->cnt+1>=n->min){ K c={n->next,0,k->up,0,0}; return cont(r,m,i,&c); } return rep(r,m,n,k->cnt+1,i,k->up); }
static int one(Regex *r,M *m,Node *n,int i){ if(i>=m->n) return 0; WCHAR c=m->s[i];
#if EV_VER==15
  if(r->ext&&n->t!=R_CHAR){ if(c>=0xd800&&c<0xdc00&&i+1<m->n&&m->s[i+1]>=0xdc00&&m->s[i+1]<0xe000) return n->t==R_ANY||n->neg||n->cln?2:0; if(n->t==R_ANY) return n->neg||c!='\n'; }
#endif
  return n->t==R_CHAR?eq(n->ic,c,n->c):n->t==R_ANY?1:inset(r,n,c); }
#if EV_VER==15
/* (?R), (?1), (?&nome): roda o grupo de novo, sem voltar atras nele depois, e devolve os grupos como estavam (PCRE 8) */
static __attribute__((noinline)) int chama(Regex *r,M *m,int cap,int i){ if(m->prof>=200){ m->steps=2000001; return -1; } Node **a=r->alt; int na=r->nalt; if(cap){ int k=0; while(k<r->nall&&!(r->all[k]->t==R_GRP&&r->all[k]->cap==cap)) k++; if(k==r->nall) return -1; a=r->all[k]->alt; na=r->all[k]->nalt; } int *g=mem_alloc(m->nc*sizeof *g); CopyMemory(g,m->cap,m->nc*sizeof *g); m->prof++; K z={0,0,0,0,2}; int e=-1; for(int q=0;q<na&&e<0;q++) e=run(r,m,a[q],i,&z); m->prof--; CopyMemory(m->cap,g,m->nc*sizeof *g); mem_free(g); return e; }
#endif
static int run(Regex *r,M *m,Node *n,int i,K *k){ for(;;){ if(++m->steps>2000000) return -1; if(!n) return cont(r,m,i,k); switch(n->t){
    case R_BOL: if((i||m->nb)&&!(n->cl&&i&&m->s[i-1]=='\n')) return -1; break; case R_EOL: if(i!=m->n&&!(r->ext&&m->s[i]=='\n'&&(i==m->n-1||n->cl))) return -1; break;
#if EV_VER==15
    case R_KEEP: { int o=m->keep; m->keep=i; int e=run(r,m,n->next,i,k); if(e<0) m->keep=o; return e; }
    case R_FAIL: return -1; case R_ACC: return i;
    case R_CALL: { int e=chama(r,m,n->cap,i); if(e<0) return -1; i=e; break; }
    case R_COND: { int s; if(n->cl==1) s=n->cap<NCAP&&m->cap[n->cap*2+1]>=0; else if(n->cl==3) s=m->prof>0; else if(n->cl==4) s=0; else { K z={0,0,0,0,2}; s=run(r,m,n->alt[2],i,&z)>=0; } K c={n->next,0,k,0,0}; return run(r,m,n->alt[s?0:1],i,&c); }
    case R_BOS: if(i) return -1; break; case R_EOS: if(i!=m->n) return -1; break;
    case R_ATOM: { K z={0,0,0,0,2}; int e=-1; for(int a=0;a<n->nalt&&e<0;a++) e=run(r,m,n->alt[a],i,&z); if(e<0) return -1; i=e; break; }
    case R_LB: case R_NLB: { int ok=0; for(int j=i;j>=0&&!ok;j--){ K z={0,0,0,i,3}; for(int a=0;a<n->nalt&&!ok;a++) ok=run(r,m,n->alt[a],j,&z)>=0; } if(ok!=(n->t==R_LB)) return -1; break; }
#endif
    case R_WB: case R_NWB: { 
#if EV_VER==15
      int w=r->ext?(i>0&&cla15(2,m->s[i-1]))!=(i<m->n&&cla15(2,m->s[i])):(i>0&&word(m->s[i-1]))!=(i<m->n&&word(m->s[i]));
#else
      int w=(i>0&&word(m->s[i-1]))!=(i<m->n&&word(m->s[i]));
#endif
      if(w!=(n->t==R_WB)) return -1; break; }
    case R_LOOK: case R_NLOOK: { K z={0,0,0,0,2}; int ok=0; for(int a=0;a<n->nalt&&!ok;a++) ok=run(r,m,n->alt[a],i,&z)>=0; if(ok!=(n->t==R_LOOK)) return -1; break; }
    case R_BACK: { int a=m->cap[n->cap*2],b=m->cap[n->cap*2+1]; if(a<0) return -1; for(int c=0;c<n->min||(c==0&&n->max!=0&&n->min==1);c++) for(int j=a;j<b;j++){ if(i>=m->n||!eq(n->ic,m->s[i],m->s[j])) return -1; i++; } break; }
    case R_GRP: return rep(r,m,n,0,i,k);
    default: { int w; if(n->min==1&&n->max==1){ if(!(w=one(r,m,n,i))) return -1; i+=w; break; } int c=0; while(c<n->min){ if(!(w=one(r,m,n,i))) return -1; i+=w; c++; }
      if(n->lazy){ for(;;){ int e=run(r,m,n->next,i,k); if(e>=0) return e; if((n->max>=0&&c>=n->max)||!(w=one(r,m,n,i))) return -1; i+=w; c++; } }
      int b=i; while((n->max<0||c<n->max)&&(w=one(r,m,n,i))){ i+=w; c++; } for(;i>=b;i--){ if(r->ext&&i>b&&i<m->n&&m->s[i]>=0xdc00&&m->s[i]<0xe000&&m->s[i-1]>=0xd800&&m->s[i-1]<0xdc00) continue; int e=run(r,m,n->next,i,k); if(e>=0) return e; } return -1; } }
  n=n->next; } }
Regex *rx_new(const WCHAR *p,int n,BOOL cs){ Regex *r=mem_zalloc(sizeof *r); r->cs=cs; P s={.r=r,.p=p,.e=p+n,.ic=!cs}; r->alt=alts(&s,&r->nalt); if(s.bad||s.p<s.e){ rx_free(r); return 0; } return r; }
void rx_free(Regex *r){ if(!r) return; for(int i=0;i<r->nall;i++){ mem_free(r->all[i]->set); mem_free(r->all[i]->alt); mem_free(r->all[i]); } mem_free(r->all); mem_free(r->alt); while(r->nn) mem_free(r->nom[--r->nn]); mem_free(r->nom); mem_free(r->ncp); mem_free(r); }
BOOL rx_find(Regex *r,const WCHAR *s,int n,int st,int *b,int *e){ M m; m.s=s; m.n=n; m.steps=0; m.nb=0; capz(r,&m); K z={0,0,0,0,2}; for(int i=st;i<=n;i++) for(int a=0;a<r->nalt;a++){ for(int j=0;j<m.nc;j++) m.cap[j]=-1; int x=run(r,&m,r->alt[a],i,&z); if(x>=0){ if(b)*b=m.keep>=0&&m.keep<=x?m.keep:i; if(e)*e=x; return TRUE; } } return FALSE; }
BOOL rx_exec(Regex *r,const WCHAR *s,int n,BOOL nb,int *c){ M m; m.s=s; m.n=n; m.steps=0; m.nb=nb; capz(r,&m); K z={0,0,0,0,2}; for(int i=0;i<=n;i++) for(int a=0;a<r->nalt;a++){ for(int j=0;j<m.nc;j++) m.cap[j]=-1; int x=run(r,&m,r->alt[a],i,&z); if(x>=0){ for(int j=2;j<20;j++) c[j]=m.cap[j]; c[0]=m.keep>=0&&m.keep<=x?m.keep:i; c[1]=x; return TRUE; } } return FALSE; }
#if EV_VER==15
/* PCRE com UTF8|UCP (0x440), como nas funcoes regex* do original; rx_em procura a partir de st e devolve os grupos */
Regex *rx_new15(const WCHAR *p,int n,BOOL cs){ Regex *r=mem_zalloc(sizeof *r); r->cs=cs; r->ext=TRUE; P s={.r=r,.p=p,.e=p+n,.ic=!cs}; r->alt=alts(&s,&r->nalt); if(s.bad||s.p<s.e||!liga15(r)){ rx_free(r); return 0; } return r; }
BOOL rx_em(Regex *r,const WCHAR *s,int n,int st,int *c){ M m; m.s=s; m.n=n; m.steps=0; m.nb=0; capz(r,&m); K z={0,0,0,0,2}; for(int i=st;i<=n;i++){ if(i>st&&i<n&&s[i]>=0xdc00&&s[i]<0xe000&&s[i-1]>=0xd800&&s[i-1]<0xdc00) continue; for(int a=0;a<r->nalt;a++){ for(int j=0;j<m.nc;j++) m.cap[j]=-1; int x=run(r,&m,r->alt[a],i,&z); if(x>=0){ for(int j=2;j<20;j++) c[j]=m.cap[j]; c[0]=m.keep>=0&&m.keep<=x?m.keep:i; c[1]=x; return TRUE; } } } return FALSE; }
#endif
