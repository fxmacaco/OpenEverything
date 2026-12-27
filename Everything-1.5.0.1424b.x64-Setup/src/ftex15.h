#pragma once
/* Funcoes de texto, caminho e regex da 1.5, comuns ao pre-processador (1401d7b30) e as formulas de coluna (14018ff40).
   Depende de fval15.h e das conversoes de fnum15.h. O original trabalha em UTF-8; aqui o texto e' UTF-16 e so vira bytes onde o resultado depende disso.
   ft_form=0: pre-processador (find/regexfind sem resultado dao 0); ft_form=1: formula (dao vazio). */
#include "tabtex15.h"
static int ft_form;
static BOOL ft_ws(u32 c){ return c==' '||(c>=9&&c<=13&&c!=12)||c==0xa0||c==0x1680||(c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000; } /* 1403582f0 */
static BOOL ft_punct(u32 c){ int a=0,b=(int)(sizeof PUNC/sizeof *PUNC)-1; while(a<=b){ int m=(a+b)/2; if(c<PUNC[m][0]) b=m-1; else if(c>PUNC[m][1]) a=m+1; else return TRUE; } return FALSE; }
static WCHAR *ft_s(FV *a,int na,int k,int *n){ static WCHAR vz[1]; if(k>=na||!a[k].t){ *n=0; vz[0]=0; return vz; } fv_para_txt(&a[k]); if(!a[k].s||a[k].t!=3){ *n=0; vz[0]=0; return vz; } *n=a[k].n; return a[k].s; }
static i64 ft_i(FV *a,int na,int k,i64 def){ if(k>=na||!a[k].t||(a[k].t==3&&!a[k].n)) return def; FV v={0}; if(a[k].t==3) fv_txt(&v,a[k].s,a[k].n); else v=a[k]; fv_para_int(&v); i64 r=v.t==1?v.i:def; fv_free(&v); return r; }
static int ft_i32(i64 v){ return v<-0x80000000ll?(int)0x80000000:v>0x7fffffff?0x7fffffff:(int)v; } /* 1401f7d20 */
/* UTF-8 com substituto solto em 3 bytes, como o original guarda */
static u8 *ft_u8(const WCHAR *s,int n,int *on){ u8 *o=mem_alloc(n*3+1),*d=o; for(int i=0;i<n;i++){ u32 c=s[i]; if(c>=0xd800&&c<0xdc00&&i+1<n&&s[i+1]>=0xdc00&&s[i+1]<0xe000) c=0x10000+((c-0xd800)<<10)+(s[++i]-0xdc00); if(c<0x80) *d++=(u8)c; else if(c<0x800){ *d++=(u8)(0xc0|c>>6); *d++=(u8)(0x80|(c&0x3f)); } else if(c<0x10000){ *d++=(u8)(0xe0|c>>12); *d++=(u8)(0x80|(c>>6&0x3f)); *d++=(u8)(0x80|(c&0x3f)); } else { *d++=(u8)(0xf0|c>>18); *d++=(u8)(0x80|(c>>12&0x3f)); *d++=(u8)(0x80|(c>>6&0x3f)); *d++=(u8)(0x80|(c&0x3f)); } } *d=0; *on=(int)(d-o); return o; }
static void ft_cp(WBuf *b,u32 c){ if(c>0xffff){ c&=0x1fffff; if(c>0xffff){ wb_chr(b,(WCHAR)(((c-0x10000)>>10)+0xd800)); c=((c-0x10000)&0x3ff)+0xdc00; } } wb_chr(b,(WCHAR)c); }
static u32 ft_prox(const WCHAR *s,int n,int *i){ u32 c=s[(*i)++]; if(c>=0xd800&&c<0xdc00&&*i<n&&s[*i]>=0xdc00&&s[*i]<0xe000) c=0x10000+((c-0xd800)<<10)+(s[(*i)++]-0xdc00); return c; }
static BOOL ft_tem(const WCHAR *s,int n,u32 c){ for(int i=0;i<n;) if(ft_prox(s,n,&i)==c) return TRUE; return FALSE; }
/* ---- caminhos ---- */
#define FT_SEP(c) ((c)=='\\'||(c)=='/')
static int ft_raiz(const WCHAR *s){ /* 14036be30: tamanho da raiz; 0 = relativo */ int i; if(s[0]&&s[1]==':') return 2; if(s[0]=='\\'&&s[1]=='\\'){ i=2; if(s[i]){ while(!FT_SEP(s[i])) if(!s[++i]) return i; i++; while(s[i]&&!FT_SEP(s[i])) i++; } return i; } if(s[0]=='/'){ i=1; while(s[i]&&!FT_SEP(s[i])) i++; return i; }
  for(i=0;;i++){ WCHAR c=s[i]; if(!c) return 0; if(c==':') break; if(!((c|32)>='a'&&(c|32)<='z'&&c<0x80)&&c!='+'&&c!='-'&&c!='.') return 0; } i++; if(s[i]=='/'&&s[i+1]=='/') i+=2; while(s[i]&&s[i]!='/') i++; return i; }
static WCHAR ft_barra(const WCHAR *s){ /* 14036c1b0 */ if(*s=='/') return '/'; for(;*s;s++){ if(FT_SEP(*s)) return '\\'; if(*s==':') return (s[1]=='/'&&s[2]=='/')||(s[1]=='\\'&&s[2]=='\\')?'/':'\\'; } return '\\'; }
static int ft_lim1(const WCHAR *s,int n){ /* 14037b990: inicio do nome nao passa daqui */ if(!n) return 0; if(FT_SEP(*s)){ int i=1; while(i<n&&FT_SEP(s[i])) i++; return i; } for(int i=0;i<n;i++){ if(n-i>2&&s[i]==':'&&s[i+1]=='/'&&s[i+2]=='/') return i+3; if(s[i]=='/') return 0; } return 0; }
static int ft_lim2(const WCHAR *s){ /* 14037b930 */ if(FT_SEP(*s)){ int i=1; while(FT_SEP(s[i])) i++; return i; } for(int i=0;s[i];i++){ if(s[i]==':'){ if(s[i+1]=='/'&&s[i+2]=='/') return i+3; } else if(s[i]=='/') return 0; } return 0; }
static void ft_nome(const WCHAR *s,int n,int *b,int *l){ /* 140364fb0 */ if(n&&FT_SEP(s[n-1])) n--; int m=ft_lim1(s,n),i=n; for(;;i--){ if(i<=m){ *b=0; break; } if(FT_SEP(s[i-1])){ *b=i; break; } } *l=n-*b; }
static void ft_ext(const WCHAR *s,int n,int *b,int *l){ /* 140365120: com o ponto */ *b=n; for(int i=n;i>0;){ i--; if(s[i]=='.'){ *b=i; break; } if(FT_SEP(s[i])) break; } *l=n-*b; }
static void ft_stem(const WCHAR *s,int n,int *b,int *l){ /* 140365030 */ if(n&&FT_SEP(s[n-1])) n--; int i=n,e=n,k; *b=0; while(i>0){ i--; if(s[i]=='.'){ e=i; for(k=i;k>0;){ k--; if(FT_SEP(s[k])){ *b=k+1; break; } } break; } if(FT_SEP(s[i])){ *b=i+1; break; } } *l=e-*b; }
static int ft_pasta(const WCHAR *s,int n){ /* 14037dfb0: tamanho da parte do caminho */ if(n&&FT_SEP(s[n-1])) n--; int m=ft_lim2(s); while(n>m){ n--; if(FT_SEP(s[n])) return n; } return 0; }
static void ft_canon(WCHAR *s,int *n){ /* 14035d430 */ WCHAR *ini=s,*d=s,*p,*e,sep=0; if((s[0]=='\\'&&s[1]=='\\'&&s[2]=='.'&&s[3]=='\\')||(s[0]=='/'&&s[1]=='/'&&s[2]=='.'&&s[3]=='/')) d+=4; p=d; for(;;){ WCHAR nx=0; e=p; while(*e&&!FT_SEP(*e)) e++; nx=*e; int k=0; while(p+k<e&&p[k]=='.') k++; if(k&&p+k==e){ for(k--;k>0;k--){ while(d>ini&&!FT_SEP(d[-1])) d--; if(d>ini) d--; else nx=0; } } else { if(sep) *d++=sep; for(;p<e;) *d++=*p++; }
    if(!*e){ *d=0; *n=(int)(d-ini); return; } p=e+1; sep=nx; } }
/* ---- regex ---- */
static Regex *ft_rx(FV *a,int na,int k,BOOL cs){ int n; WCHAR *p=ft_s(a,na,k,&n); return rx_new15(p,n,cs); }
static i64 ft_rfind(FV *a,int na,int kp,int kt,i64 st,BOOL cs){ int n; WCHAR *t=ft_s(a,na,kt,&n); if(st<1) return 0; Regex *r=ft_rx(a,na,kp,cs); if(!r) return 0; int o=st-1>n?n:(int)(st-1),c[20]; i64 v=rx_em(r,t+o,n-o,0,c)?o+c[0]+1:0; rx_free(r); return v; }
/* ---- printf ---- */
static u64 ft_hex(const WCHAR *s){ u64 v=0; for(s+=2;;s++){ int h=*s>='0'&&*s<='9'?*s-'0':(*s|32)>='a'&&(*s|32)<='f'&&*s<0x80?(*s|32)-'a'+10:-1; if(h<0) return v; v=v*16+h; } }
static i64 ft_pi(const WCHAR *s){ /* 140367e20 */ if(*s=='0'&&(s[1]|32)=='x') return (i64)ft_hex(s); BOOL g=*s=='-'; if(g) s++; u64 v=0; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; return g?-(i64)v:(i64)v; }
static i64 ft_pm(const WCHAR *s){ /* 140367eb0: milionesimos */ BOOL g=*s=='-'; if(g) s++; u64 v=0; int k=0; while(*s>='0'&&*s<='9') v=v*10+*s++-'0'; if(*s=='.') for(s++;k<6&&*s>='0'&&*s<='9';k++) v=v*10+*s++-'0'; for(;k<6;k++) v*=10; return g?-(i64)v:(i64)v; }
static void ft_num(WBuf *o,u64 v,int base,BOOL mai,BOOL neg,u64 w,WCHAR pad,const WCHAR *resto,int nr){ WCHAR t[72]; int k=0; do{ int d=(int)(v%base); t[k++]=(WCHAR)(d<10?'0'+d:(mai?'A':'a')+d-10); v/=base; }while(v); u64 L=k+nr+(neg&&pad=='0'); if(neg&&pad=='0') wb_chr(o,'-'); for(;L<w;L++) wb_chr(o,pad); if(neg&&pad!='0') wb_chr(o,'-'); while(k) wb_chr(o,t[--k]); wb_add(o,resto,nr); }
static void ft_printf(FV *a,int na,WBuf *o){ int n,q=1,m; WCHAR *p=ft_s(a,na,0,&n); while(*p){ if(*p=='%'){ p++; if(!*p) break; u64 pr=6,w=0; WCHAR pad=*p=='0'?'0':' '; while(*p>='0'&&*p<='9'){ if(w<100000) w=w*10+*p-'0'; p++; } if(w>0xffff) w=0xffff; if(*p=='.'){ pr=0; p++; while(*p>='0'&&*p<='9'){ if(pr<100000) pr=pr*10+*p-'0'; p++; } if(pr>0xffff) pr=0xffff; } if(!*p) break;
      switch(*p){ case '%': wb_chr(o,'%'); break; case 'c': case 'C': { WCHAR *s=ft_s(a,na,q++,&m); u32 v=(u32)ft_pi(s); if(*p=='c') wb_chr(o,(WCHAR)(v&0xff)); else wb_chr(o,(WCHAR)v); break; }
        case 'x': case 'X': { i64 v=ft_pi(ft_s(a,na,q++,&m)); ft_num(o,(u64)v,16,*p=='X',FALSE,w,pad,0,0); break; }
        case 'd': { i64 v=ft_pi(ft_s(a,na,q++,&m)); ft_num(o,v<0?-(u64)v:(u64)v,10,0,v<0,w,pad,0,0); break; }
        case 'f': { i64 v=ft_pm(ft_s(a,na,q++,&m)); BOOL g=v<0; u64 u=g?-(u64)v:(u64)v,fr=u%1000000; WCHAR z[8]; z[0]='.'; for(int k=6;k;k--){ z[k]=(WCHAR)('0'+fr%10); fr/=10; } WBuf d={0}; if(pr) wb_add(&d,z,1+(pr<6?(int)pr:6)); ft_num(o,u/1000000,10,0,g,w,pad,d.p?d.p:L"",d.n); wb_free(&d); break; }
        case 's': { WCHAR *s=ft_s(a,na,q++,&m); wb_add(o,s,m); break; } } p++; }
    else if(*p=='\\'){ u32 c; const WCHAR *z=esc15(++p,&c); if(z){ ft_cp(o,c); p=(WCHAR*)z; } } else wb_chr(o,*p++); } }
/* ---- tabela ---- */
#define FT_LISTA X(left) X(right) X(mid) X(substr) X(substring) X(len) X(strlen) X(utf8len) X(upper) X(uppercase) X(strupr) X(lower) X(lowercase) X(strlwr) X(proper) X(titlecase) X(trim) X(ltrim) X(rtrim) X(lpad) X(rpad) X(repeat) X(rept) X(find) X(search) X(instr) X(replace) X(stuff) X(substitute) X(textbefore) X(textafter) X(textjoin) X(concat) X(concatenate) X(char) X(unichar) X(code) X(unicode) X(clean) X(printf) X(strcmp) X(stricmp) X(strncmp) X(strnicmp) X(exact) X(element) X(elementcount) X(linecount) X(wordcount) X(paragraphcount) X(charactercount) X(stringcount) X(encodebase64) X(decodebase64) X(hex) X(convertcodepage) X(pinyin) X(removediacritics) X(removepunctuation) X(removequotes) X(unquote) X(quote) X(string) \
  X(regexcount) X(regexescape) X(regexextract) X(regexfind) X(regexinstr) X(regexmatch) X(regexreplace) X(regexsearch) X(regexunescape) X(basename) X(filename) X(stem) X(extension) X(pathpart) X(rootname) X(rootpath) X(rootdirectory) X(relativepath) X(hasbasename) X(hasfilename) X(hasstem) X(hasextension) X(hasparentpath) X(hasrootname) X(hasrootpath) X(hasrootdirectory) X(hasrelativepath) X(removebasename) X(removefilename) X(removeextension) X(replacebasename) X(replacefilename) X(replaceextension) X(isabsolute) X(isrelative) X(pathcombine) X(pathcanonicalize) X(makepreferred) X(addtrailingpathseparator) X(removetrailingpathseparator)
#define X(n) T_##n,
enum { FT_LISTA T_FIM };
#undef X
#define X(n) #n,
static const char *const FT_N[]={ FT_LISTA 0 };
#undef X
static BOOL ft_igual(const WCHAR *a,int na,const WCHAR *b,int nb,BOOL ci){ if(na<nb) return FALSE; for(int i=0;i<nb;i++) if(ci?fold_case[a[i]]!=fold_case[b[i]]:a[i]!=b[i]) return FALSE; return TRUE; }
static int ft_cmp(const WCHAR *a,int na,const WCHAR *b,int nb,i64 lim,BOOL ci){ /* 140370e50 (bytes) e 140369370 (dobra) */ int i=0,j=0,x,y; if(ci){ for(i64 k=0;k<lim;k++){ if(j>=nb) return i<na; x=i<na?(int)ft_prox(a,na,&i):(i++,0); y=(int)ft_prox(b,nb,&j); if(x<0x10000) x=fold_case[x]; if(y<0x10000) y=fold_case[y]; if(x!=y) return x-y; } return 0; }
  u8 *p=ft_u8(a,na,&x),*q=ft_u8(b,nb,&y); int r=0; for(i64 k=0;k<lim;k++){ if(p[i]!=q[i]){ r=(int)p[i]-q[i]; break; } if(!p[i]) break; i++; } mem_free(p); mem_free(q); return r; }
static BOOL ft_func(const char *nome,FV *a,int na,FV *r){ int f=0,n,m,b,l; while(FT_N[f]&&lstrcmpA(FT_N[f],nome)) f++; if(!FT_N[f]) return FALSE; fold_init(); WBuf o={0}; WCHAR *s=0,*t; if(f!=T_char&&f!=T_unichar){ s=ft_s(a,na,0,&n); } else n=0;
  switch(f){
  case T_left: { i64 x=ft_i(a,na,1,1); if(x>0) wb_add(&o,s,x<n?(int)x:n); break; }
  case T_right: { i64 x=ft_i(a,na,1,1); if(x>0){ m=x<n?(int)x:n; wb_add(&o,s+n-m,m); } break; }
  case T_mid: case T_substr: case T_substring: { i64 x=ft_i(a,na,1,0),y=ft_i(a,na,2,f==T_mid?0:0x7fffffffffffffffll); if(x>0&&y>0&&x-1<n){ m=(int)(x-1); wb_add(&o,s+m,y<n-m?(int)y:n-m); } break; }
  case T_len: case T_strlen: fv_int(r,n); return TRUE;
  case T_utf8len: mem_free(ft_u8(s,n,&m)); fv_int(r,m); return TRUE;
  case T_upper: case T_uppercase: case T_strupr: for(int i=0;i<n;i++) wb_chr(&o,(WCHAR)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)s[i])); break;
  case T_lower: case T_lowercase: case T_strlwr: for(int i=0;i<n;i++) wb_chr(&o,fold_case[s[i]]); break;
  case T_proper: case T_titlecase: { BOOL ini=TRUE; for(int i=0;i<n;i++){ WCHAR c=s[i]; if(!ini&&c=='\'') ; else if(ft_punct(c)||ft_ws(c)) ini=TRUE; else if(ini){ c=(WCHAR)(ULONG_PTR)CharUpperW((LPWSTR)(ULONG_PTR)c); ini=FALSE; } else c=(WCHAR)(ULONG_PTR)CharLowerW((LPWSTR)(ULONG_PTR)c); wb_chr(&o,c); } break; }
  case T_trim: case T_ltrim: case T_rtrim: { t=ft_s(a,na,1,&m); int i=0; if(f!=T_rtrim) while(i<n){ int k=i; u32 c=ft_prox(s,n,&k); if(m?!ft_tem(t,m,c):!ft_ws(c)) break; i=k; } if(f!=T_ltrim) while(n>i){ int k=n-1; if(k>i&&s[k]>=0xdc00&&s[k]<0xe000&&s[k-1]>=0xd800&&s[k-1]<0xdc00) k--; int z=k; u32 c=ft_prox(s,n,&z); if(m?!ft_tem(t,m,c):!ft_ws(c)) break; n=k; } wb_add(&o,s+i,n-i); break; }
  case T_lpad: case T_rpad: { i64 w=ft_i(a,na,1,1); t=ft_s(a,na,2,&m); if(!m){ t=(WCHAR*)L" "; m=1; } if(w<0) w=0; if(w>0x800000) w=0x800000; if(f==T_rpad||w<=n) wb_add(&o,s,n); if(w>n){ for(int i=0;i<w-n;i++) wb_chr(&o,t[i%m]); if(f==T_lpad) wb_add(&o,s,n); } break; }
  case T_repeat: case T_rept: { i64 k=ft_i(a,na,1,0); mem_free(ft_u8(s,n,&m)); if(k>0&&m&&k<=0x800000/m) while(k--) wb_add(&o,s,n); break; }
  case T_find: case T_search: case T_instr: { t=s; m=n; if(f!=T_instr) s=ft_s(a,na,1,&n); else t=ft_s(a,na,1,&m); i64 st=ft_i(a,na,2,1),v=0; if(st>0){ int i=st-1>n?n:(int)(st-1); if(!m) v=i+1; else for(;i+m<=n;i++) if(ft_igual(s+i,n-i,t,m,f==T_search)){ v=i+1; break; } } if(!v&&ft_form) break; fv_int(r,v); return TRUE; }
  case T_replace: case T_stuff: { i64 x=ft_i(a,na,1,0),y=ft_i(a,na,2,0); t=ft_s(a,na,3,&m); if(x>0&&y>=0){ int i=x-1>n?n:(int)(x-1),e=y>n-i?n:i+(int)y; wb_add(&o,s,i); wb_add(&o,t,m); wb_add(&o,s+e,n-e); } break; }
  case T_substitute: { t=ft_s(a,na,1,&m); int k=0,nl; i64 q=ft_i(a,na,3,0),c=0; WCHAR *z=mem_alloc((m+1)*2); CopyMemory(z,t,m*2); z[m]=0; t=ft_s(a,na,2,&nl); if(!m) wb_add(&o,s,n); else while(k<n){ if(ft_igual(s+k,n-k,z,m,FALSE)&&(c++,!q||c==q)){ wb_add(&o,t,nl); k+=m; } else wb_chr(&o,s[k++]); } mem_free(z); break; }
  case T_textbefore: case T_textafter: { t=ft_s(a,na,1,&m); int q=(int)ft_i(a,na,2,1),ci=(int)ft_i(a,na,3,0)!=0,fim=(int)ft_i(a,na,4,0)!=0,p=-1; if(q>0){ for(int i=0;i<n;i++) if(ft_igual(s+i,n-i,t,m,ci)&&!--q){ p=i; break; } } else if(q<0) for(int i=n;i>=0;i--) if(ft_igual(s+i,n-i,t,m,ci)&&!++q){ p=i; break; }
    if(p>=0){ if(f==T_textbefore) wb_add(&o,s,p); else wb_add(&o,s+p+m,n-p-m); } else if(fim){ if(f==T_textbefore) wb_add(&o,s,n); } else { t=ft_s(a,na,5,&m); wb_add(&o,t,m); } break; }
  case T_textjoin: { i64 ig=ft_i(a,na,1,0); BOOL pri=TRUE; for(int k=2;k<na||k==2;k++){ t=ft_s(a,na,k,&m); if(ig&&!m) continue; if(!pri) wb_add(&o,s,n); pri=FALSE; wb_add(&o,t,m); } break; }
  case T_concat: case T_concatenate: for(int k=0;k<na;k++){ t=ft_s(a,na,k,&m); wb_add(&o,t,m); } break;
  case T_char: case T_unichar: for(int k=0;k<na||!k;k++) ft_cp(&o,(u32)ft_i32(ft_i(a,na,k,0))); break;
  case T_code: case T_unicode: if(!n) break; m=0; fv_int(r,ft_prox(s,n,&m)); return TRUE;
  case T_clean: for(int i=0;i<n;i++) if(s[i]>0x1f) wb_chr(&o,s[i]); break;
  case T_printf: ft_printf(a,na,&o); break;
  case T_strcmp: case T_stricmp: t=ft_s(a,na,1,&m); fv_int(r,ft_cmp(s,n,t,m,0x7fffffffffffffffll,f==T_stricmp)); return TRUE;
  case T_strncmp: case T_strnicmp: { t=ft_s(a,na,1,&m); i64 k=ft_i(a,na,2,0); fv_int(r,k>0?ft_cmp(s,n,t,m,k,f==T_strnicmp):0); return TRUE; }
  case T_exact: t=ft_s(a,na,1,&m); fv_int(r,n==m&&ft_igual(s,n,t,m,FALSE)); return TRUE;
  case T_element: case T_elementcount: { t=ft_s(a,na,1,&m); i64 q=f==T_element?ft_i(a,na,2,0):-1,k=1; BOOL as=FALSE; for(int i=0;i<n;){ int j=i; u32 c=ft_prox(s,n,&j); if(c=='"') as=!as; else if(!as&&ft_tem(t,m,c)){ k++; as=FALSE; } else if(k==q) wb_add(&o,s+i,j-i); i=j; } if(f==T_element) break; fv_int(r,k); return TRUE; }
  case T_linecount: { int k=0; for(int i=0;i<n;k++) while(i<n){ WCHAR c=s[i++]; if(c=='\n') break; if(c=='\r'&&i<n&&s[i]=='\n'){ i++; break; } } fv_int(r,k); return TRUE; }
  case T_wordcount: { int k=0; for(int i=0;i<n;k++){ while(i<n&&!ft_ws(s[i++])); while(i<n&&ft_ws(s[i])) i++; } fv_int(r,k); return TRUE; }
  case T_paragraphcount: { int k=0; for(int i=0;i<n;){ int j=i; u32 c=ft_prox(s,n,&j); i=j; if(ft_ws(c)) continue; while(i<n){ c=s[i++]; if(c=='\n') break; if(c=='\r'&&i<n&&s[i]=='\n'){ i++; break; } } k++; } fv_int(r,k); return TRUE; }
  case T_charactercount: { int k=0; for(int i=0;i<n;k++) ft_prox(s,n,&i); fv_int(r,k); return TRUE; }
  case T_stringcount: { t=ft_s(a,na,1,&m); int k=0; if(!m) k=n+1; else for(int i=0;i+m<=n;) if(ft_igual(s+i,n-i,t,m,FALSE)){ k++; i+=m; } else i++; fv_int(r,k); return TRUE; }
  case T_encodebase64: { static const char B[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; u8 *u=ft_u8(s,n,&m); for(int i=0;i<m;i+=3){ u32 v=u[i]<<16|(i+1<m?u[i+1]<<8:0)|(i+2<m?u[i+2]:0); wb_chr(&o,B[v>>18]); wb_chr(&o,B[v>>12&63]); wb_chr(&o,i+1<m?B[v>>6&63]:'='); wb_chr(&o,i+2<m?B[v&63]:'='); } mem_free(u); break; }
  case T_decodebase64: { u8 *u=ft_u8(s,n,&m); int k=0,nb=0; u32 ac=0; for(int i=0;i<m;i++){ u8 c=u[i]; u32 v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'||c=='-'?62:c=='/'||c=='_'?63:0; ac=ac<<6|v; nb+=6; if(nb>7){ nb-=8; if(c!='=') u[k++]=(u8)(ac>>nb); } } WCHAR *w=utf8_to_w((char*)u,k); if(k&&!*w) wb_chr(&o,0xfffd); /* sequencia impossivel: um caractere que nao casa com nada */ wb_str(&o,w); mem_free(w); mem_free(u); break; }
  case T_hex: { u8 *u=ft_u8(s,n,&m); for(int i=0;i<m;i++){ wb_chr(&o,"0123456789ABCDEF"[u[i]>>4]); wb_chr(&o,"0123456789ABCDEF"[u[i]&15]); } mem_free(u); break; }
  case T_convertcodepage: { UINT p1=(UINT)ft_i(a,na,1,0),p2=(UINT)ft_i(a,na,2,0); int k=WideCharToMultiByte(p1,0,s,-1,0,0,0,0); if(!k) break; char *c=mem_alloc(k); if(WideCharToMultiByte(p1,0,s,-1,c,k,0,0)){ int z=MultiByteToWideChar(p2,0,c,-1,0,0); if(z){ WCHAR *w=mem_alloc(z*2); if(MultiByteToWideChar(p2,0,c,-1,w,z)) wb_str(&o,w); mem_free(w); } } mem_free(c); break; }
  case T_pinyin: for(int i=0;i<n;i++){ WCHAR c=fold_all[s[i]]; const char *z=c>=0x4e00&&c<=0x4e00+0x51a5?PINS[PINY[c-0x4e00]]:""; if(!*z) wb_chr(&o,c); else while(*z) wb_chr(&o,*z++); } break;
  case T_removediacritics: for(int i=0;i<n;i++){ WCHAR c=s[i]<0x80?s[i]:fold_mark[s[i]]; if(s[i]>=0x80&&c==0xfb03) wb_str(&o,L"ffi"); else if(s[i]>=0x80&&c==0xfb04) wb_str(&o,L"ffl"); else if(s[i]>=0x80&&c>=0x300&&c<0x36f){ const char *z=EXPC+(c-0x300)*2; wb_chr(&o,(u8)z[0]); wb_chr(&o,(u8)z[1]); } else if(!(s[i]>=0x80&&c==0x36f)) wb_chr(&o,c); } break;
  case T_removepunctuation: for(int i=0;i<n;i++) if(!ft_punct(s[i])) wb_chr(&o,s[i]); break;
  case T_removequotes: case T_unquote: for(int i=0;i<n;i++) if(s[i]!='"') wb_chr(&o,s[i]); break;
  case T_string: wb_chr(&o,'"'); for(int i=0;i<n;i++) if(s[i]!='"') wb_chr(&o,s[i]); wb_chr(&o,'"'); break;
  case T_quote: wb_chr(&o,'"'); for(int i=0;i<n;i++) if(s[i]=='"') wb_str(&o,L"&quot:"); else wb_chr(&o,s[i]); wb_chr(&o,'"'); break;
  case T_regexescape: for(int i=0;i<n;i++){ for(const char *z="$()*+-.?[\\]^{|}";*z;z++) if(s[i]==(WCHAR)*z){ wb_chr(&o,'\\'); break; } wb_chr(&o,s[i]); } break;
  case T_regexunescape: for(int i=0;i<n;i++){ if(s[i]=='\\'&&i+1<n) i++; wb_chr(&o,s[i]); } break;
  case T_regexfind: case T_regexsearch: case T_regexinstr: { BOOL inv=f==T_regexinstr; i64 v=ft_rfind(a,na,inv,!inv,ft_i(a,na,2,1),f!=T_regexsearch); if(!v&&ft_form) break; fv_int(r,v); return TRUE; }
  case T_regexmatch: { Regex *x=ft_rx(a,na,1,TRUE); int c[20]; m=x&&rx_em(x,s,n,0,c); rx_free(x); fv_int(r,m); return TRUE; }
  case T_regexcount: { Regex *x=ft_rx(a,na,1,TRUE); int c[20],k=0; if(x){ for(m=0;m<=n;){ if(!rx_em(x,s,n,m,c)) break; if(m<c[1]) m=c[1]; else { if(n<=m) break; ft_prox(s,n,&m); } k++; } rx_free(x); } fv_int(r,k); return TRUE; }
  case T_regexextract: { Regex *x=ft_rx(a,na,1,TRUE); int c[20]; BOOL g=FALSE; if(x&&rx_em(x,s,n,0,c)){ for(int k=1;k<10;k++) if(c[k*2]>=0&&c[k*2+1]>=0){ wb_add(&o,s+c[k*2],c[k*2+1]-c[k*2]); g=TRUE; } if(!g) wb_add(&o,s+c[0],c[1]-c[0]); } rx_free(x); break; }
  case T_regexreplace: { Regex *x=ft_rx(a,na,1,TRUE); t=ft_s(a,na,2,&m); int c[20],p=0; if(!x) break; while(p<n&&rx_em(x,s,n,p,c)&&c[1]>p){ wb_add(&o,s+p,c[0]-p); for(WCHAR *z=t;*z;){ if((*z=='$'||*z=='\\')&&z[1]>='0'&&z[1]<='9'){ b=c[(z[1]-'0')*2]; l=c[(z[1]-'0')*2+1]; if(b>=p&&l>p) wb_add(&o,s+b,l-b); z+=2; } else if(*z=='\\'){ if(!z[1]) break; wb_chr(&o,z[1]); z+=2; } else wb_chr(&o,*z++); } p=c[1]; } wb_add(&o,s+p,n-p); rx_free(x); break; }
  case T_basename: case T_filename: ft_nome(s,n,&b,&l); wb_add(&o,s+b,l); break;
  case T_stem: ft_stem(s,n,&b,&l); wb_add(&o,s+b,l); break;
  case T_extension: ft_ext(s,n,&b,&l); wb_add(&o,s+b,l); break;
  case T_pathpart: wb_add(&o,s,ft_pasta(s,n)); break;
  case T_hasbasename: case T_hasfilename: ft_nome(s,n,&b,&l); fv_int(r,l!=0); return TRUE;
  case T_hasstem: ft_stem(s,n,&b,&l); fv_int(r,l!=0); return TRUE;
  case T_hasextension: ft_ext(s,n,&b,&l); fv_int(r,l!=0); return TRUE;
  case T_hasparentpath: fv_int(r,ft_pasta(s,n)!=0); return TRUE;
  case T_rootname: wb_add(&o,s,ft_raiz(s)); break;
  case T_rootpath: m=ft_raiz(s); wb_add(&o,s,m); if(m&&!FT_SEP(s[m-1])) wb_chr(&o,ft_barra(o.p)); break;
  case T_rootdirectory: if(ft_raiz(s)) wb_chr(&o,ft_barra(s)); break;
  case T_relativepath: m=ft_raiz(s); if(FT_SEP(s[m])) m++; wb_add(&o,s+m,n-m); break;
  case T_hasrootname: case T_hasrootpath: case T_hasrootdirectory: case T_isabsolute: fv_int(r,ft_raiz(s)!=0); return TRUE;
  case T_isrelative: fv_int(r,ft_raiz(s)==0); return TRUE;
  case T_hasrelativepath: m=ft_raiz(s); if(FT_SEP(s[m])) m++; fv_int(r,m<n); return TRUE;
  case T_removebasename: case T_removefilename: ft_nome(s,n,&b,&l); wb_add(&o,s,b); break;
  case T_removeextension: ft_ext(s,n,&b,&l); wb_add(&o,s,b); break;
  case T_replacebasename: case T_replacefilename: ft_nome(s,n,&b,&l); wb_add(&o,s,b); t=ft_s(a,na,1,&m); wb_add(&o,t,m); break;
  case T_replaceextension: ft_ext(s,n,&b,&l); wb_add(&o,s,b); t=ft_s(a,na,1,&m); wb_add(&o,t,m); break;
  case T_pathcombine: t=ft_s(a,na,1,&m); if(!n){ wb_add(&o,t,m); break; } wb_add(&o,s,n); if(!m) break; if(FT_SEP(*t)){ t++; m--; } if(!FT_SEP(s[n-1])) wb_chr(&o,ft_barra(s)); wb_add(&o,t,m); break;
  case T_pathcanonicalize: ft_canon(s,&n); wb_add(&o,s,n); break;
  case T_makepreferred: { WCHAR c=ft_barra(s); for(int i=0;i<n;i++) wb_chr(&o,FT_SEP(s[i])?c:s[i]); break; }
  case T_addtrailingpathseparator: wb_add(&o,s,n); if(n&&!FT_SEP(s[n-1])) wb_chr(&o,ft_barra(s)); break;
  case T_removetrailingpathseparator: wb_add(&o,s,n&&FT_SEP(s[n-1])?n-1:n); break;
  } fv_wb(r,&o); return TRUE; }
