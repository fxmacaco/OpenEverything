#ifndef ETPCLI_H
#define ETPCLI_H
#include "app.h"
BOOL etp_open(Win *w,const WCHAR *conn,int link); void etp_free(Etp *e); void etp_ask(Win *w,BOOL page); WCHAR *etp_conn(Etp *e); int etp_link(Etp *e); const WCHAR *etp_host(Etp *e); WCHAR *etp_status(Etp *e);
BOOL etp_have(Etp *e,int off,int cnt); void etp_local(Win *w); void etp_rows(Win *w,int *off,int *cnt); void etp_show(Win *w,Item **v,int n,BOOL page); BOOL etp_connect(Win *w,const WCHAR *conn,int link);
#endif
