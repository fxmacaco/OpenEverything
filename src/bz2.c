/* Descompressor bzip2 (formato publico; implementacao propria, so leitura). */
#include "rt.h"
typedef struct { const u8 *p; u32 n,pos,buf; int bits,err; } BR;
static u32 gb(BR *b,int n){ u32 v=0; while(n){ if(!b->bits){ if(b->pos>=b->n){ b->err=1; return 0; } b->buf=b->p[b->pos++]; b->bits=8; } int t=n<b->bits?n:b->bits; v=(v<<t)|((b->buf>>(b->bits-t))&((1u<<t)-1)); b->bits-=t; n-=t; } return v; }
static u32 crct[256]; static void crci(void){ if(crct[1]) return; for(u32 i=0;i<256;i++){ u32 c=i<<24; for(int k=0;k<8;k++) c=c&0x80000000u?(c<<1)^0x04c11db7:c<<1; crct[i]=c; } }
typedef struct { int limit[22],base[22],perm[258],minl,maxl; } Huff;
int bz2_decompress(const u8 *in,u32 inlen,u8 **out,u32 *outlen){
  BR br={in,inlen,0,0,0,0},*b=&br; u8 *o=0; u32 on=0,oc=0; int rc=-1; u32 *tt=0; crci();
  if(gb(b,24)!=0x425a68) return -1; int lvl=gb(b,8)-'0'; if(lvl<1||lvl>9) return -1; int max=lvl*100000; tt=mem_alloc(max*4); u8 *sel=mem_alloc(18002); Huff *H=mem_alloc(6*sizeof(Huff)); u32 comb=0;
  for(;;){ u32 m1=gb(b,24),m2=gb(b,24); if(b->err) goto end;
    if(m1==0x177245&&m2==0x385090){ u32 c=gb(b,32); rc=b->err||c!=comb?-2:0; goto end; }
    if(m1!=0x314159||m2!=0x265359) goto end;
    u32 want=gb(b,32); if(gb(b,1)) goto end; int orig=gb(b,24); u8 seq[256]; int nu=0; u32 u=gb(b,16); for(int i=0;i<16;i++) if(u&(0x8000>>i)){ u32 k=gb(b,16); for(int j=0;j<16;j++) if(k&(0x8000>>j)) seq[nu++]=i*16+j; }
    if(!nu) goto end; int alpha=nu+2,ng=gb(b,3),ns=gb(b,15); if(ng<2||ng>6||!ns) goto end; u8 mt[6]; for(int i=0;i<ng;i++) mt[i]=i;
    for(int i=0;i<ns;i++){ int j=0; while(gb(b,1)) if(++j>=ng) goto end; u8 t=mt[j]; for(;j;j--) mt[j]=mt[j-1]; mt[0]=t; if(i<18002) sel[i]=t; } if(ns>18002) ns=18002;
    for(int g=0;g<ng;g++){ u8 len[258]; int l=gb(b,5); for(int i=0;i<alpha;i++){ for(;;){ if(l<1||l>20||b->err) goto end; if(!gb(b,1)) break; l+=gb(b,1)?-1:1; } len[i]=l; }
      Huff *h=H+g; int cnt[22]={0},k=0; h->minl=32; h->maxl=0; for(int i=0;i<alpha;i++){ if(len[i]<h->minl) h->minl=len[i]; if(len[i]>h->maxl) h->maxl=len[i]; cnt[len[i]]++; } for(int L=h->minl;L<=h->maxl;L++) for(int i=0;i<alpha;i++) if(len[i]==L) h->perm[k++]=i;
      int code=0,idx=0; for(int L=h->minl;L<=h->maxl;L++){ h->base[L]=code-idx; code+=cnt[L]; idx+=cnt[L]; h->limit[L]=code-1; code<<=1; } }
    u8 mtf[256]; for(int i=0;i<nu;i++) mtf[i]=i; int freq[256]={0},n=0,run=0,rb=1,gi=0,left=0; Huff *h=0;
    for(;;){ if(!left){ if(gi>=ns) goto end; h=H+sel[gi++]; left=50; } left--; int L=h->minl,c=gb(b,L); while(L<=h->maxl&&c>h->limit[L]){ c=(c<<1)|gb(b,1); L++; } if(L>h->maxl||b->err) goto end; int ix=c-h->base[L]; if(ix<0||ix>=alpha) goto end; int s=h->perm[ix];
      if(s<2){ if(rb>max) goto end; run+=rb<<s; rb<<=1; continue; } if(run){ if(n+run>max) goto end; u8 v=seq[mtf[0]]; freq[v]+=run; while(run--) tt[n++]=v; run=0; } rb=1; if(s==alpha-1) break;
      int j=s-1; u8 t=mtf[j]; for(;j;j--) mtf[j]=mtf[j-1]; mtf[0]=t; if(n>=max) goto end; freq[seq[t]]++; tt[n++]=seq[t]; }
    if(orig>=n) goto end; int sum=0,cf[256]; for(int i=0;i<256;i++){ cf[i]=sum; sum+=freq[i]; } for(int i=0;i<n;i++) tt[cf[tt[i]&255]++]|=(u32)i<<8;
    u32 crc=0xffffffff,pos=tt[orig]>>8; int rep=0,last=-1; for(int i=0;i<n;i++){ u32 e=tt[pos]; u8 c=e&255; pos=e>>8; int k=1; if(rep==4){ k=c; rep=0; c=(u8)last; last=-1; } else { if(c==last) rep++; else { rep=1; last=c; } }
      if(on+k>oc){ oc=(on+k)*2+4096; o=mem_realloc(o,oc); } while(k--){ o[on++]=c; crc=(crc<<8)^crct[(crc>>24)^c]; } }
    crc=~crc; if(crc!=want){ rc=-3; goto end; } comb=((comb<<1)|(comb>>31))^crc; }
end: mem_free(tt); mem_free(sel); mem_free(H); if(rc){ mem_free(o); return rc; } *out=o; *outlen=on; return 0; }
