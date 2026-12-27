/* Index snapshots and journal for the Everything Server plug-in: the 22 functions of the table that only it uses.
   Everything here runs on the program's thread; the plug-in reads files (snapshots) from its own thread. */
typedef struct { u8 *p; up n,c; } Blob;
static u8 *z_need(Blob *b,up k){ if(b->n+k>b->c){ up c=b->c?b->c*2:65536; while(c<b->n+k) c*=2; u8 *q=mem_alloc(c); if(b->n) CopyMemory(q,b->p,b->n); mem_free(b->p); b->p=q; b->c=c; } u8 *r=b->p+b->n; b->n+=k; return r; }
static void z_byte(Blob *b,int v){ *z_need(b,1)=(u8)v; }
static void z_raw(Blob *b,const void *s,up n){ if(n) CopyMemory(z_need(b,n),s,n); }
static void z_be(Blob *b,u64 v,int n){ u8 *p=z_need(b,n); while(n--){ p[n]=(u8)v; v>>=8; } }
/* number: the count of leading ones of the first byte is the count of bytes that follow; each length starts where the shorter one ends */
static void z_num(Blob *b,u64 v){ static const u8 P[8]={0,0x80,0xc0,0xe0,0xf0,0xf8,0xfc,0xfe}; for(int k=0;k<8;k++){ u64 lim=1ull<<(7*(k+1)); if(v<lim){ z_be(b,v|(u64)P[k]<<(8*k),k+1); return; } v-=lim; } z_byte(b,0xff); z_be(b,v,8); }
static void z_num32(Blob *b,u32 v){ if(v<0x10204080u) z_num(b,v); else { z_byte(b,0xf0); z_be(b,v-0x10204080u,4); } }
static void z_date(Blob *b,u64 v){ if(v<0xff00000000000000ull) z_be(b,v,8); else z_byte(b,0xff); }
static void z_len(Blob *b,up n){ if(n<255) z_byte(b,(int)n); else { z_byte(b,0xff); z_num(b,n-255); } }
static void z_str(Blob *b,const char *s,up n){ z_len(b,n); z_raw(b,s,n); }

/* ---- path remapping: "include only" folders of a user and the name under which they are served ---- */
typedef struct Rmp { struct Rmp *next; char *path,*mount; up n,m; } Rmp; typedef struct { Rmp *l; } RList; typedef struct { int n; Rmp *v[1]; } RArr;
static RList *r_new(void){ return mem_zalloc(sizeof(RList)); }
static void r_free(RList *l){ for(Rmp *r=l->l;r;){ Rmp *x=r->next; mem_free(r->path); mem_free(r->mount); mem_free(r); r=x; } mem_free(l); }
static up sem_barra(const char *s,up n){ while(n&&(s[n-1]=='\\'||s[n-1]=='/')) n--; return n; }
static char *s_low(const char *s,up n,up *k){ WCHAR *w=utf8_to_w(s,(int)n); for(WCHAR *p=w;*p;p++) *p=(WCHAR)lo(*p); int q; char *r=w_to_utf8(w,wlen(w),&q); mem_free(w); *k=q; return r; }
/* the deepest folder comes first, so that it wins */
static void r_add(RList *l,const char *p,up n,const char *m,up k){ Rmp *r=mem_zalloc(sizeof *r); r->path=s_low(p,sem_barra(p,n),&r->n); r->m=sem_barra(m,k); r->mount=s_dupn(m,r->m); Rmp **q=&l->l; int c=1; while(*q&&(c=s_cmp((*q)->path,r->path))>0) q=&(*q)->next; if(*q&&!c){ Rmp *x=*q; r->next=x->next; *q=r; mem_free(x->path); mem_free(x->mount); mem_free(x); } else { r->next=*q; *q=r; } }
static RArr *r_arr(RList *l){ int n=0; for(Rmp *r=l->l;r;r=r->next) n++; if(!n) return 0; RArr *a=mem_alloc(sizeof *a+n*sizeof(Rmp*)); a->n=0; for(Rmp *r=l->l;r;r=r->next){ Rmp *x=mem_zalloc(sizeof *x); x->n=r->n; x->m=r->m; x->path=s_dupn(r->path,r->n); x->mount=s_dupn(r->mount,r->m); a->v[a->n++]=x; } d_printf("remap count %zu\n",(up)a->n); for(int i=0;i<a->n;i++) d_printf("remap: %s => %s\n",a->v[i]->path,a->v[i]->mount); return a; }
static void r_afree(RArr *a){ if(!a) return; for(int i=0;i<a->n;i++){ mem_free(a->v[i]->path); mem_free(a->v[i]->mount); mem_free(a->v[i]); } mem_free(a); }
static u64 fnv(u64 h,const char *s,up n){ while(n--) h=(h^(u8)*s++)*0x100000001b3ull; return h; }
static u64 r_hash(RArr *a){ u64 h=0xcbf29ce484222325ull; for(int i=0;i<a->n;i++) h=fnv(fnv(h,a->v[i]->path,a->v[i]->n),a->v[i]->mount,a->v[i]->m); return h; }
static BOOL r_map(RArr *a,const char *s,up n,U8B *o){ up k; char *t=s_low(s,n,&k); BOOL ok=FALSE; for(int i=0;i<a->n&&!ok;i++){ Rmp *r=a->v[i]; if(k<r->n||(k>r->n&&t[r->n]!='\\'&&t[r->n]!='/')) continue; up j=0; while(j<r->n&&t[j]==r->path[j]) j++; if(j<r->n) continue; ok=TRUE; if(!r->m) u_setn(o,s,n); else { up c=0; const char *p=s,*q=t; while((up)(q-t)<r->n){ cp(&q,t+k); cp(&p,s+n); } c=p-s; u_setn(o,r->mount,r->m); u_catn(o,s+c,n-c); } } mem_free(t); return ok; }

/* ---- snapshot: every folder and file with the data that is indexed ---- */
typedef struct { Blob b; u64 id,next,hash; } SnapF;
typedef struct { SnapF *s; up at; } SnapR;
typedef struct { Item **k; int *v; u32 m; } PosMap;
static u32 ph(const Item *i){ up v=(up)i>>4; return (u32)(v^(v>>17))*2654435761u; }
static int *p_at(PosMap *p,Item *i){ u32 h=ph(i)>>1&p->m; while(p->k[h]&&p->k[h]!=i) h=(h+1)&p->m; p->k[h]=i; return p->v+h; }
static Item **ordem(Vec *v,int *n){ Item **a=mem_alloc((v->n+1)*sizeof *a); int k=0; for(int i=0;i<v->n;i++){ Item *x=v->v[i]; if(!x->dead) a[k++]=x; } if(k>1) db_sort(a,k,S_NAME,TRUE); *n=k; return a; }
static void z_name(Blob *b,const char *s,up n,char **pp,up *pn){ up m=n<*pn?n:*pn,k=0; while(k<m&&s[k]==(*pp)[k]) k++; z_len(b,n-k); z_len(b,*pn-k); z_raw(b,s+k,n-k); mem_free(*pp); *pp=s_dupn(s,n); *pn=n; }
static SnapF *s_new(Db *d,RArr *a){ (void)d; LONGLONG t0=dbg_now(); SnapF *s=mem_zalloc(sizeof *s); s->id=jor_criado(); s->next=jor_prox(); s->hash=a?r_hash(a):0; int nf,na; Item **F=ordem(&db.folders,&nf),**A=ordem(&db.files,&na); Rmp **rm=mem_zalloc((nf+1)*sizeof *rm); PosMap m; m.m=1024; while(m.m<(u32)nf*2+2) m.m*=2; m.k=mem_zalloc(m.m*sizeof *m.k); m.v=mem_alloc(m.m*sizeof *m.v); m.m--; int c=0,ca=0;
  /* position of each folder that goes in; -1 for the others */
  for(int i=0;i<nf;i++) *p_at(&m,F[i])=a?-2:c++;
  if(a){ for(int k=0;k<a->n;k++){ Item *x=b_find(a->v[k]->path); if(x&&x->folder) for(int i=0;i<nf;i++) if(F[i]==x){ rm[i]=a->v[k]; *p_at(&m,x)=-3; break; } } for(int i=0;i<nf;i++){ Item *x=F[i]; while(x&&*p_at(&m,x)!=-3) x=x->parent; F[i]->mark=x!=0; } for(int i=0;i<nf;i++) *p_at(&m,F[i])=F[i]->mark?c++:-1; }
  for(int i=0;i<na;i++) if(!a||(A[i]->parent&&*p_at(&m,A[i]->parent)>=0)) ca++; d_printf("folder found count %zu, file found count %zu\n",(up)c,(up)ca);
  Blob *b=&s->b; z_be(b,s->hash,8); z_be(b,s->id,8); z_num(b,s->next); z_num(b,c); z_num(b,ca); char *pv=s_dup(""); up pn=0;
  for(int i=0;i<nf;i++){ Item *x=F[i]; if(*p_at(&m,x)<0) continue; int n; char *u; if(rm[i]){ if(rm[i]->m){ u=s_dupn(rm[i]->mount,rm[i]->m); n=(int)rm[i]->m; } else { WBuf w={0}; item_full(x,&w); if(w.n>1&&w.p[w.n-1]=='\\') w.n--; u=w_to_utf8(w.p,w.n,&n); wb_free(&w); } } else u=w_to_utf8(x->name,x->len,&n); if(n&&!x->parent&&!rm[i]&&u[n-1]=='\\') n--;
    int k=!rm[i]&&x->parent?*p_at(&m,x->parent):-1; z_num(b,k<0?c:k); z_name(b,u,n,&pv,&pn); mem_free(u); Fd f; fd_(x,&f); z_date(b,f.dc); z_date(b,f.dm); z_num32(b,iv[I_index_attributes]?(f.attr|16)+1:1); }
  mem_free(pv); pv=s_dup(""); pn=0;
  for(int i=0;i<na;i++){ Item *x=A[i]; int k=x->parent?*p_at(&m,x->parent):-1; if(a&&k<0) continue; int n; char *u=w_to_utf8(x->name,x->len,&n); z_num(b,k<0?c:k); z_name(b,u,n,&pv,&pn); mem_free(u); Fd f; fd_(x,&f); z_num(b,f.size+1); z_date(b,f.dc); z_date(b,f.dm); z_num32(b,iv[I_index_attributes]?f.attr+1:1); }
  mem_free(pv); mem_free(F); mem_free(A); mem_free(rm); mem_free(m.k); mem_free(m.v); d_printf("snapshot size %zu\n",b->n); dbg(0,L"got snapshot in %s seconds\n",dbg_sec(t0)); return s; }
static void s_del(SnapF *s){ if(s){ mem_free(s->b.p); mem_free(s); } }
static up s_size(SnapF *s){ return s->b.n; }
static int s_old(SnapF *s,Db *d,RArr *a){ (void)d; return s->id!=jor_criado()||jor_prim()>s->next||s->hash!=(a?r_hash(a):0); }
static SnapR *s_fopen(SnapF *s){ SnapR *r=mem_alloc(sizeof *r); r->s=s; r->at=0; return r; }
static up s_read(SnapR *r,void *b,up n){ up k=r->s->b.n-r->at; if(k>n) k=n; CopyMemory(b,r->s->b.p+r->at,k); r->at+=k; return k; }

/* ---- journal: the changes after a snapshot ---- */
typedef struct { u64 id,at; RArr *a; up part; } JFile;
static void parte8(const WCHAR *f,U8B *p,U8B *n){ int k=wlen(f),e=k; if(e&&f[e-1]=='\\') e--; k=e; while(k&&f[k-1]!='\\') k--; u_w(p,f,k?k-1:0); u_w(n,f+k,e-k); }
static void z_fd(Blob *b,Jorn15 *j){ if(j->act>4) z_num(b,j->size+1); z_date(b,j->dc); z_date(b,j->dm); z_num32(b,j->attr+1); }
static void j_rec(Blob *b,Jorn15 *j,RArr *a){ int act=j->act+1; U8B p,n,q,m; u_init(&p); u_init(&n); u_init(&q); u_init(&m); parte8(j->a,&p,&n); if(j->b) parte8(j->b,&q,&m); u64 pd=j->pd; BOOL mv=act==4||act==9,x=TRUE,y=TRUE,um=FALSE;
  if(a){ if(p.len) x=r_map(a,p.buf,p.len,&p); else x=r_map(a,n.buf,n.len,&n); if(mv){ if(q.len) y=r_map(a,q.buf,q.len,&q); else y=r_map(a,m.buf,m.len,&m); if(!x&&y){ act=act==4?1:6; pd=j->nd; um=TRUE; } else if(x&&!y) act=act==4?2:7; else if(!x) act=0; } else if(!x) act=0; }
  z_byte(b,act); if(act){ U8B *P=um?&q:&p,*N=um?&m:&n; z_date(b,pd); z_date(b,j->date); z_str(b,P->buf,P->len); z_str(b,N->buf,N->len); if(act!=2&&act!=7) z_fd(b,j); if(act==4||act==9){ z_date(b,j->nd); z_str(b,q.buf,q.len); } if(act==3||act==4||act==8||act==9) z_str(b,m.buf,m.len); } u_kill(&p); u_kill(&n); u_kill(&q); u_kill(&m); }
static JFile *j_open(Db *d,RArr *a,u64 id,u64 at){ (void)d; if(!x15("journal")||id!=jor_criado()||at<jor_prim()||at>jor_prox()) return 0; JFile *f=mem_zalloc(sizeof *f); f->id=id; f->at=at; f->a=a; return f; }
static int j_block(JFile *f){ return f->at>=jor_prox(); }
static int j_read(JFile *f,void *o,up n,up *r){ if(f->id!=jor_criado()||f->at<jor_prim()||f->at>=jor_prox()) return 0; up k=0; Blob b={0}; while(k<n&&f->at<jor_prox()){ b.n=0; j_rec(&b,&jor15[f->at-jor_prim()],f->a); up z=b.n-f->part; if(z>n-k){ z=n-k; CopyMemory((u8*)o+k,b.p+f->part,z); f->part+=z; k+=z; break; } CopyMemory((u8*)o+k,b.p+f->part,z); k+=z; f->part=0; f->at++; } mem_free(b.p); *r=k; return 1; }
/* callbacks: at most one round per second, always on the program's thread */
typedef struct Avi { struct Avi *next; int dead; void *u; void (*f)(void*); } Avi; static Avi *avis,*prontos; static PTim *atim; static int apend;
static void a_gira(void *x); static void a_tempo(void *x){ (void)x; tm_del(atim); atim=0; if(apend) a_gira(0); }
static void a_gira(void *x){ (void)x; if(atim){ apend=1; return; } for(Avi *a=avis,*n;a;a=n){ n=a->next; a->f(a->u); } apend=0; atim=tm_new(a_tempo,0,1000); }
static void a_mudou(void){ if(avis) v_post(a_gira,0); }
static Avi *a_reg(Db *d,void *u,void (*f)(void*)){ (void)d; Avi *a=mem_zalloc(sizeof *a),**q=&avis; a->u=u; a->f=f; while(*q) q=&(*q)->next; *q=a; jor_aviso=a_mudou; return a; }
static void a_unreg(Avi *a){ for(Avi **q=&avis;*q;q=&(*q)->next) if(*q==a){ *q=a->next; mem_free(a); break; } }
static int b_block(Db *d){ (void)d; return indexing!=0; }
static void a_pronto(void){ Avi *a=prontos; prontos=0; while(a){ Avi *n=a->next; a->f(a->u); mem_free(a); a=n; } }
static void a_quando(Db *d,void (*f)(void*),void *u){ (void)d; Avi **q=&prontos; for(;*q;q=&(*q)->next) if((*q)->f==f&&(*q)->u==u) return; Avi *a=mem_zalloc(sizeof *a); a->f=f; a->u=u; *q=a; idx_pronto=a_pronto; }
static void a_tira(Db *d,void (*f)(void*),void *u){ (void)d; for(Avi **q=&prontos;*q;){ Avi *a=*q; if(a->f==f&&a->u==u){ *q=a->next; mem_free(a); } else q=&a->next; } }
#define SRV15 F("db_journal_file_close",mem_free),F("db_journal_file_open",j_open),F("db_journal_file_read",j_read),F("db_journal_file_would_block",j_block),F("db_journal_notification_register",a_reg),F("db_journal_notification_unregister",a_unreg),F("db_onready_add",a_quando),F("db_onready_remove",a_tira),F("db_remap_array_create",r_arr),F("db_remap_array_destroy",r_afree),F("db_remap_array_get_hashcode",r_hash),F("db_remap_list_add",r_add),F("db_remap_list_create",r_new),F("db_remap_list_destroy",r_free),F("db_snapshot_create",s_new),F("db_snapshot_destroy",s_del),F("db_snapshot_file_close",mem_free),F("db_snapshot_file_open",s_fopen),F("db_snapshot_file_read",s_read),F("db_snapshot_get_size",s_size),F("db_snapshot_is_out_of_date",s_old),F("db_would_block",b_block),
