/* IPC publica (Everything SDK): WM_USER e WM_COPYDATA QUERY/QUERY2. A edicao Lite nao a possui. */
#include "net.h"
void cmdline_remote(const WCHAR *s);
#define CD_CMDLINE 0x45525231 /* repasse interno da linha de comando para a instancia ja aberta */
LRESULT ipc_message(HWND h,UINT m,WPARAM a,LPARAM b,BOOL *done){ if(m==WM_COPYDATA){ COPYDATASTRUCT *c=(void*)b; *done=TRUE; if(c->dwData==CD_CMDLINE){ WCHAR *s=wndup(c->lpData,c->cbData/2); cmdline_remote(s); mem_free(s); return TRUE; }
    return 0; }
#ifndef NONET
  if(m==WM_NET){ net_message((int)a,(void*)b); *done=TRUE; return 0; }
#endif
  if(m==WM_USER){ *done=TRUE; switch(a){
    case 0: return 1; case 1: return 4; case 2: return 1; case 3: return 1032;
    case 4: PostMessageW(h,WM_CLOSE,0,0); return 1; case 5: return sizeof(void*)==8?2:1;
   } return 0; }
  return 0; }
