/* Idiomas: ingles embutido + Everything.lng (indice bz2 seguido de um bloco bz2 por idioma). */
#include "app.h"
int lang_id=0x409; static WCHAR **cur; typedef struct { u16 id; u32 off,size; WCHAR *name; } L; static L *ls; static int nl; static u8 *raw; static u32 rawn,base;
static WCHAR **enw; static u32 rd4(const u8 *p){ return p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24; }
static int bcmp_l(const void *a,const void *b){ return lstrcmpW(((L*)a)->name,((L*)b)->name); }
void lang_init(void){ enw=mem_alloc(NSTR*sizeof(WCHAR*)); for(int i=0;i<NSTR;i++) enw[i]=utf8_to_w(EN[i],-1); WCHAR *fn=wfmt(L"%s\\Everything.lng",exe_dir); raw=file_read(fn,&rawn); mem_free(fn); if(!raw||rawn<8) return; u32 z=rd4(raw); if(z>rawn-8) return; u8 *ix; u32 n; if(bz2_decompress(raw+8,z,&ix,&n)) return; base=8+z; u8 *p=ix+4,*e=ix+n; nl=(int)rd4(ix); if(nl<0||nl>1000){ nl=0; mem_free(ix); return; } ls=mem_zalloc(nl*sizeof(L)); int k=0; for(;k<nl&&p+11<=e;k++){ ls[k].id=p[0]|p[1]<<8; ls[k].off=rd4(p+2); ls[k].size=rd4(p+6); int len=p[10]; p+=11; if(p+len>e) break; ls[k].name=utf8_to_w((char*)p,len?len-1:0); p+=len; } nl=k; mem_free(ix); void **pp=mem_alloc((nl+1)*sizeof(void*)); for(int i=0;i<nl;i++) pp[i]=&ls[i]; (void)pp; (void)bcmp_l; mem_free(pp); }
int lang_count(void){ return nl; } int lang_get(int i,const WCHAR **nm){ if(i<0||i>=nl) return 0; if(nm)*nm=ls[i].name; return ls[i].id; }
BOOL lang_set(int id){ if(cur){ for(int i=0;i<NSTR;i++) mem_free(cur[i]); mem_free(cur); cur=0; } lang_id=0x409; if(id==0x409) return TRUE; int k=-1; for(int i=0;i<nl;i++) if(ls[i].id==id) k=i; if(k<0){ int u=GetUserDefaultUILanguage(); for(int i=0;i<nl;i++) if(ls[i].id==u) k=i; } if(k<0||base+ls[k].off+ls[k].size>rawn) return FALSE; u8 *b; u32 n; if(bz2_decompress(raw+base+ls[k].off,ls[k].size,&b,&n)) return FALSE;
  cur=mem_zalloc(NSTR*sizeof(WCHAR*)); u8 *p=b+8,*e=b+n; for(int i=0;i<NSTR&&p+4<=e;i++){ u32 len=rd4(p); p+=4; if(p+len>e) break; if(len>1) cur[i]=utf8_to_w((char*)p,len-1); p+=len; } mem_free(b); lang_id=ls[k].id; return TRUE; }
const WCHAR *Traw(int i){ if(i<0||i>=NSTR) return L""; return cur&&cur[i]?cur[i]:enw[i]; }
#if EV_VER==15
#include "falta15.h"
BOOL falta(int i){ for(int k=0;k<(int)(sizeof FALTA15/2);k++) if(FALTA15[k]==i) return TRUE; return FALSE; }
/* ids que a 1.5 renumerou: texto equivalente na tabela nova */
const WCHAR *T(int i){ static const short M[][2]={{171,2407},{173,1965},{200,2894},{218,566},{535,1975},{557,2390},{661,956},{663,2686},{665,958},{667,959},{669,443},{673,961},{931,2358},{933,2359},{934,2360},{935,2361},{936,2362},{1014,1970},{1570,2965}}; if(i>=171&&i<=1570) for(int k=0;k<19;k++) if(M[k][0]==i) return Traw(M[k][1]); return Traw(i); }
#else
BOOL falta(int i){ (void)i; return FALSE; }
const WCHAR *T(int i){ return Traw(i); }
#endif
