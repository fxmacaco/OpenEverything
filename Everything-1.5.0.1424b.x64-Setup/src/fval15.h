#pragma once
/* valor das formulas de coluna e do pre-processador da pesquisa (14018dcc0 em diante): t 0 nulo, 1 inteiro, 2 real, 3 texto.
   s e' sempre uma copia propria (mem_alloc), terminada em zero; n = tamanho em WCHAR */
typedef struct { u8 t; i64 i; double d; WCHAR *s; int n; } FV;
static void fv_free(FV *v){ if(v->t==3) mem_free(v->s); ZeroMemory(v,sizeof *v); }
static void fv_nulo(FV *v){ fv_free(v); }
static void fv_int(FV *v,i64 i){ fv_free(v); v->t=1; v->i=i; }
static void fv_real(FV *v,double d){ fv_free(v); v->t=2; v->d=d; }
static void fv_txt(FV *v,const WCHAR *s,int n){ WCHAR *z=mem_alloc((n+1)*2); CopyMemory(z,s,n*2); z[n]=0; fv_free(v); v->t=3; v->s=z; v->n=n; }
static void fv_wb(FV *v,WBuf *b){ fv_txt(v,b->p?b->p:L"",b->n); wb_free(b); } /* passa o buffer para o valor */
/* fval15.h e fnum15.h: motor de formulas (numeros, datas, bits, hash, formatos, logica). ftex15.h: textos, caminhos e regex.
   Devolvem FALSE quando o nome nao e' delas. Os argumentos chegam ja avaliados; quem chama libera a[] e r. */
static BOOL fn_func(const char *nome,FV *a,int na,FV *r);
static BOOL ft_func(const char *nome,FV *a,int na,FV *r);
/* conversoes: texto (14018e650), inteiro (14018e780), real (14018e720), numero sem perder o tipo (14018e910) */
static void fv_para_txt(FV *v); static void fv_para_int(FV *v); static void fv_para_real(FV *v); static void fv_para_num(FV *v);
