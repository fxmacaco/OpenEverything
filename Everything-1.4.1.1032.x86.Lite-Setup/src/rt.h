/* Runtime minimo: sem CRT estatica, so API do Windows + msvcrt.dll. */
#ifndef RT_H
#define RT_H
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <windows.h>
#include <stddef.h>
#include <stdarg.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64; typedef long long i64;
void *mem_alloc(size_t n); void *mem_zalloc(size_t n); void *mem_realloc(void *p, size_t n); void mem_free(void *p);
int  wlen(const WCHAR *s); WCHAR *wdup(const WCHAR *s); WCHAR *wndup(const WCHAR *s, int n);
void wcpyn(WCHAR *d, const WCHAR *s, int cap);
int  wcmpi_ascii(const WCHAR *a, const WCHAR *b); int wncmpi_ascii(const WCHAR *a, const WCHAR *b, int n);
int  cmpia(const char *a, const char *b);
WCHAR *utf8_to_w(const char *s, int n); char *w_to_utf8(const WCHAR *s, int n, int *outn);
/* construtor de texto UTF-16 */
typedef struct { WCHAR *p; int n, cap; } WBuf;
void wb_add(WBuf *b, const WCHAR *s, int n); void wb_str(WBuf *b, const WCHAR *s); void wb_chr(WBuf *b, WCHAR c);
void wb_fmt(WBuf *b, const WCHAR *f, ...); void wb_free(WBuf *b); void wb_u64(WBuf *b, u64 v); void wb_commas(WBuf *b, u64 v);
/* %s=WCHAR* %S=WCHAR* %d %u %I64u %02d %04d %x %08x %c %% */
WCHAR *wfmt(const WCHAR *f, ...); void wb_vfmt(WBuf *b, const WCHAR *f, va_list a);
WCHAR *file_read_text_utf8(const WCHAR *fn); u8 *file_read(const WCHAR *fn, u32 *n); BOOL file_write_utf8(const WCHAR *fn, const WCHAR *s, int n, BOOL bom); extern BOOL appdata_dirs; void dir_of_file(const WCHAR *f);
int bz2_decompress(const u8 *in, u32 inlen, u8 **out, u32 *outlen); /* 0 = ok */
typedef int (*cmpfn)(const void *a, const void *b);
void ptr_sort(void **a, int n, cmpfn f); /* estavel (merge) */
typedef void (*ParFn)(void *u,int k,int nk); void par_run(ParFn f,void *u,int nk); void ptr_sort_par(void **a,int n,cmpfn f); /* mesma ordem de ptr_sort; f nao pode guardar estado */
#endif
