#ifndef SERVICO_H
#define SERVICO_H
#include "app.h"
typedef struct { u64 frn,parent,size,dm,dc,da; u32 attr; } NtfsRec;
typedef void (*NtfsCb)(void *u,const NtfsRec *r,const WCHAR *name,int n);
int ntfs_walk(HANDLE h,NtfsCb cb,void *u,volatile LONG *cancel); void ntfs_info(HANDLE h,u64 frn,void *out40);
BOOL vol_ioctl(HANDLE h,DWORD c,void *i,u32 n,void *o,u32 m,u32 *got); BOOL vol_read(HANDLE h,u64 off,void *b,u32 n); BOOL usn_query(HANDLE h,void *o56,BOOL mk);
void svc_main(WCHAR *pipe,WCHAR *sd); WCHAR *svc_name(void); BOOL svc_start(BOOL ui); BOOL svc_stop(BOOL ui); BOOL svc_uninstall(BOOL ui); BOOL svc_install(BOOL ui,const WCHAR *pipe,const WCHAR *sd);
void svc_client(int op,BOOL ui); void svc_client_main(void (*run)(void)); void svc_client_fim(void);
typedef struct Svc Svc; Svc *svc_connect(const WCHAR *pipe,DWORD wait); void svc_close(Svc *s); void svc_cancel(Svc *s); BOOL svc_call(Svc *s,u32 c,const void *d,u32 n,void *o,u32 m,u32 *got); u32 svc_event(Svc *s,u32 *ix);
#endif
