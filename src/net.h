#ifndef NET_H
#define NET_H
#include "app.h"
typedef struct { WCHAR *s,*fs; int cs,ww,pa,di,rx,he,fc,fd,fp,fr,fw,off,cnt,sort,asc,c[7]; } EtpQ;
typedef struct NetReq { char *req; u8 *out; int n; HANDLE f; u64 fl,rs,rl; int range,mode,kind; const WCHAR *path; EtpQ *q; } NetReq;
void net_message(int k,NetReq *r); void http_handle(NetReq *r);
#endif
