/* IPC publica (Everything SDK): WM_USER e WM_COPYDATA QUERY/QUERY2. A edicao Lite nao a possui. */
#include "net.h"
void cmdline_remote(const WCHAR *s);
#define CD_CMDLINE 0x45525231 /* repasse interno da linha de comando para a instancia ja aberta */
#pragma pack(push,1)
typedef struct { u32 hwnd,msg,flags,off,max; } Q1; typedef struct { u32 hwnd,msg,flags,off,max,req,sort; } Q2;
#pragma pack(pop)
typedef struct { u8 *p; u32 n,cap; } B; static u32 rs(B *b,u32 k){ if(b->n+k>b->cap){ b->cap=(b->n+k)*2; b->p=mem_realloc(b->p,b->cap); } ZeroMemory(b->p+b->n,k); u32 o=b->n; b->n+=k; return o; }
static u32 puts_(B *b,const WCHAR *s,int n,BOOL w,BOOL len){ u32 o=b->n; if(w){ u32 k=rs(b,(len?4:0)+(n+1)*2); if(len){ *(u32*)(b->p+k)=n; k+=4; } CopyMemory(b->p+k,s,n*2); } else { int m=WideCharToMultiByte(CP_ACP,0,s,n,0,0,0,0); u32 k=rs(b,(len?4:0)+m+1); if(len){ *(u32*)(b->p+k)=m; k+=4; } WideCharToMultiByte(CP_ACP,0,s,n,(char*)b->p+k,m,0,0); } return o; }
/* text with the matches between asterisks; an asterisk of the name itself is doubled */
static void star(B *b,const WCHAR *s,int n,const u8 *m,BOOL w){ WBuf o={0}; wb_str(&o,L""); for(int j=0;j<n;j++){ if(m[j]!=(j?m[j-1]:0)) wb_chr(&o,'*'); wb_chr(&o,s[j]); if(s[j]=='*') wb_chr(&o,'*'); } if(n&&m[n-1]) wb_chr(&o,'*'); puts_(b,o.p,o.n,w,TRUE); wb_free(&o); }
static void starmask(Query *q,Item *x,const WCHAR *s,int n,BOOL path,u8 *m,int tot){ q_highlight(q,s,n,path,m); }
static BOOL query(HWND h,COPYDATASTRUCT *c,BOOL w,BOOL two){ u32 hs=two?sizeof(Q2):sizeof(Q1); if(c->cbData<hs+(w?2:1)) return FALSE; const Q1 *q=c->lpData; const Q2 *q2=c->lpData; const u8 *t=(u8*)c->lpData+hs; int n=(int)(c->cbData-hs)/(w?2:1); WCHAR *s; if(w){ s=wndup((WCHAR*)t,n); } else { int m=MultiByteToWideChar(CP_ACP,0,(char*)t,n,0,0); s=mem_zalloc((m+1)*2); MultiByteToWideChar(CP_ACP,0,(char*)t,n,s,m); }
  QOpt o={0}; qopt_defaults(&o); o.mcase=(q->flags&1)!=0; o.mword=(q->flags&2)!=0; o.mpath=(q->flags&4)!=0; o.regex=(q->flags&8)!=0; o.mdia=(q->flags&16)!=0; static const u8 SM[]={S_NAME,S_PATH,S_SIZE,S_EXT,S_TYPE,S_DC,S_DM,S_ATTR,S_FLIST,S_RUNS,S_RC,S_DA,S_DR}; int so=S_NAME,as=1; if(two&&q2->sort>=1&&q2->sort<=26){ so=SM[(q2->sort-1)/2]; as=(q2->sort-1)%2==0; } Results r={0}; Query *hq=0;
q_fora(TRUE);
  search_ask
  (s,&o,0,so,as,&db,&r,two&&(q2->req&0xe000)?&hq:0); q_fora(FALSE); mem_free(s); int nf=0; for(int i=0;i<r.n;i++) nf+=r.v[i]->folder; u32 num=q->off<(u32)r.n?r.n-q->off:0; if(num>q->max) num=q->max; B b={0}; WBuf p={0};
  if(!two){ rs(&b,28+num*12); u32 vf=0,vn=0; for(u32 i=0;i<num;i++){ Item *x=r.v[q->off+i]; if(x->folder) vf++; else vn++; u32 a=puts_(&b,x->name,x->len,w,FALSE); p.n=0; item_path(x,&p); u32 e=puts_(&b,p.p?p.p:L"",p.n,w,FALSE); u32 *I=(u32*)(b.p+28+i*12); I[0]=(x->folder?1:0)|(x->root?2:0); I[1]=a; I[2]=e; } u32 *H=(u32*)b.p; H[0]=nf; H[1]=r.n-nf; H[2]=r.n; H[3]=vf; H[4]=vn; H[5]=num; H[6]=q->off; }
  else { u32 rq=q2->req&0xffff; rs(&b,20+num*8); for(u32 i=0;i<num;i++){ Item *x=r.v[q->off+i]; u32 at=b.n; p.n=0; item_full(x,&p); WBuf d={0}; item_path(x,&d); int k=hist_find(rhist,nrhist,p.p?p.p:L""); if(rq&1) puts_(&b,x->name,x->len,w,TRUE); if(rq&2) puts_(&b,d.p?d.p:L"",d.n,w,TRUE); if(rq&4) puts_(&b,p.p?p.p:L"",p.n,w,TRUE); if(rq&8){ const WCHAR *e=item_ext(x); puts_(&b,e?e:L"",e?wlen(e):0,w,TRUE); }
#define V8(m,v) if(rq&m){ u64 z=v; u32 o_=rs(&b,8); CopyMemory(b.p+o_,&z,8); }
#define V4(m,v) if(rq&m){ u32 z=v; u32 o_=rs(&b,4); CopyMemory(b.p+o_,&z,4); }
      V8(0x10,x->folder&&!iv[I_index_folder_size]?(u64)-1:x->size) V8(0x20,x->dc) V8(0x40,x->dm) V8(0x80,x->da) V4(0x100,x->attr) if(rq&0x200) puts_(&b,x->flist?x->flist:L"",x->flist?wlen(x->flist):0,w,TRUE); V4(0x400,k>=0?rhist[k].count:0) V8(0x800,k>=0?rhist[k].date:(u64)-1) V8(0x1000,x->rc?x->rc:(u64)-1) if(rq&0xe000){ u8 *m=mem_zalloc(p.n+x->len+2),*z=mem_zalloc(p.n+x->len+2); if(rq&0x2000){ starmask(hq,x,x->name,x->len,FALSE,m,r.n); star(&b,x->name,x->len,m,w); } if(rq&0x4000){ ZeroMemory(m,d.n+1); if(d.n) starmask(hq,x,d.p,d.n,TRUE,m,r.n); star(&b,d.p?d.p:L"",d.n,m,w); }
        if(rq&0x8000){ ZeroMemory(m,p.n+1); starmask(hq,x,p.p,p.n,TRUE,m,r.n); starmask(hq,x,x->name,x->len,FALSE,z,r.n); for(int j=1;j<=x->len&&j<=p.n;j++) m[p.n-j]|=z[x->len-j]; star(&b,p.p,p.n,m,w); } mem_free(m); mem_free(z); } wb_free(&d); u32 *I=(u32*)(b.p+20+i*8); I[0]=(x->folder?1:0)|(x->root?2:0); I[1]=at; } u32 *H=(u32*)b.p; H[0]=r.n; H[1]=num; H[2]=q->off; H[3]=rq; H[4]=q2->sort>=1&&q2->sort<=26?q2->sort:1; }
  COPYDATASTRUCT o2={q->msg,b.n,b.p}; SendMessageW((HWND)(ULONG_PTR)q->hwnd,WM_COPYDATA,(WPARAM)h,(LPARAM)&o2); mem_free(b.p); wb_free(&p); mem_free(r.v); if(hq) q_free(hq); return TRUE; }
LRESULT ipc_message(HWND h,UINT m,WPARAM a,LPARAM b,BOOL *done){ if(m==WM_COPYDATA){ COPYDATASTRUCT *c=(void*)b; *done=TRUE; if(c->dwData==CD_CMDLINE){ WCHAR *s=wndup(c->lpData,c->cbData/2); cmdline_remote(s); mem_free(s); return TRUE; }
    if(c->dwData==1||c->dwData==2) return query(h,c,c->dwData==2,FALSE); if(c->dwData==17||c->dwData==18) return query(h,c,c->dwData==18,TRUE); if(c->dwData>=19&&c->dwData<=24){ BOOL w=!(c->dwData&1); BOOL set=c->dwData==21||c->dwData==22; u32 v=0; const u8 *t=c->lpData; int n=c->cbData; if(set){ if(n<5) return 0; v=*(u32*)t; t+=4; n-=4; } WCHAR *s=w?wndup((WCHAR*)t,n/2):0; if(!w){ int k=MultiByteToWideChar(CP_ACP,0,(char*)t,n,0,0); s=mem_zalloc((k+1)*2); MultiByteToWideChar(CP_ACP,0,(char*)t,n,s,k); } int k=hist_find(rhist,nrhist,s); LRESULT r=0; if(c->dwData<=20) r=k>=0?rhist[k].count:0; else r=runs_set(s,set?v:1,!set); if(set) r=1; mem_free(s); return r; }
    return 0; }
#ifndef NONET
  if(m==WM_NET){ net_message((int)a,(void*)b); *done=TRUE; return 0; }
#endif
  if(m==WM_USER&&!(x15("ipc")&&g15get("allow_ipc"))){ *done=TRUE; return 0; }
  if(m==WM_USER){ *done=TRUE; switch(a){
    case 0: return 1; case 1: return 5; case 2: return 0; case 3: return 1424;
    case 4: PostMessageW(h,WM_CLOSE,0,0); return 1; case 5: return sizeof(void*)==8?2:1;
    /* shortcuts and associations: 100 removes, 200 creates, 300 asks */
    case 100: case 101: case 102: case 103: case 104: case 105: case 200: case 201: case 202: case 203: case 204: case 205: case 300: case 301: case 302: case 303: case 304: case 305: case 306: { static const u8 K[]={AS_STARTMENU,AS_QUICK,AS_DESKTOP,AS_FOLDER,AS_STARTUP,AS_URL,AS_SERVICE}; int k=K[a%100]; if(a>=300) return assoc_asked(k); if(a==202) assoc_add(k,1); /* for all users */ else assoc_set(k,a>=200); return 1; }
    case 401: return !indexing; case 402: return indexing!=0; case 403: return is_admin(); case 404: return appdata!=0; case 405: index_start(TRUE); return 1; case 406: index_start(FALSE); return 1; case 407: return db_save(); case 408: hist_save(); return 1; case 409: nrhist=0; hist_save(); return 1; case 410: { static const int I[]={-1,I_fast_path_sort,I_fast_size_sort,I_fast_extension_sort,-2,I_fast_date_created_sort,I_fast_date_modified_sort,I_fast_attributes_sort,-2,-1,-1,I_fast_date_accessed_sort,-1}; if(b<1||b>26) return 0; int k=I[(b-1)/2]; return k==-1?1:k==-2?0:iv[k]; } case 411: { static const int I[]={0,I_index_size,I_index_folder_size,I_index_date_created,I_index_date_modified,I_index_date_accessed,I_index_attributes}; return b>=1&&b<=6?iv[I[b]]:0; }
   } return 0; }
  return 0; }
