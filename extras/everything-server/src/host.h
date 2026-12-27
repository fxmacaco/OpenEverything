/* Functions that Everything gives to the plug-in: asked by name when the plug-in is loaded. */
#ifndef HOST_H
#define HOST_H
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wincrypt.h>
#include <stdarg.h>
#include <stdint.h>

typedef unsigned long long u64;
typedef struct { char *buf; uintptr_t len, size; char stack[MAX_PATH]; } utf8_buf;     /* everything_plugin_utf8_buf_t */

/* messages of everything_plugin_proc */
enum { PM_INIT = 1, PM_GET_PLUGIN_VERSION, PM_GET_NAME, PM_GET_DESCRIPTION, PM_GET_AUTHOR, PM_GET_VERSION, PM_GET_LINK, PM_START, PM_STOP, PM_KILL, PM_UNINSTALL,
	PM_ADD_OPTIONS_PAGES, PM_LOAD_OPTIONS_PAGE, PM_SAVE_OPTIONS_PAGE, PM_GET_OPTIONS_PAGE_MINMAX, PM_SIZE_OPTIONS_PAGE, PM_OPTIONS_PAGE_PROC, PM_KILL_OPTIONS_PAGE, PM_SAVE_SETTINGS };
typedef struct { void *user; HWND page, tooltip; } load_page;
typedef struct { void *user; HWND page; int keep_apply; } save_page;
typedef struct { void *user; HWND page; int wide, high; } minmax_page;
typedef struct { void *user; HWND page; } size_page;
typedef struct { void *user; HWND options, page; int msg; WPARAM wp; LPARAM lp; LRESULT result; int handled; } page_proc;

#define HOST_FUNCTIONS(X) \
	X(void *, mem_alloc, (uintptr_t size)) \
	X(void *, mem_calloc, (uintptr_t size)) \
	X(void, mem_free, (void *p)) \
	X(void, os_zero_memory, (void *p, uintptr_t size)) \
	X(void, os_copy_memory, (void *d, const void *s, uintptr_t size)) \
	X(void, debug_printf, (const char *format, ...)) \
	X(void, debug_error_printf, (const char *format, ...)) \
	X(void, debug_fatal2, (const char *file, int line, const char *function, const char *format, ...)) \
	X(void, utf8_buf_init, (utf8_buf *b)) \
	X(void, utf8_buf_kill, (utf8_buf *b)) \
	X(void, utf8_buf_empty, (utf8_buf *b)) \
	X(void, utf8_buf_printf, (utf8_buf *b, const char *format, ...)) \
	X(void, utf8_buf_vprintf, (utf8_buf *b, const char *format, va_list args)) \
	X(void, utf8_buf_cat_utf8_string, (utf8_buf *b, const char *s)) \
	X(void, utf8_buf_cat_c_list_utf8_string, (utf8_buf *b, const char *s)) \
	X(const char *, utf8_string_parse_c_item, (const char *s, utf8_buf *item)) \
	X(char *, utf8_string_alloc_utf8_string, (const char *s)) \
	X(char *, utf8_string_realloc_utf8_string, (char *old, const char *s)) \
	X(uintptr_t, utf8_string_get_length_in_bytes, (const char *s)) \
	X(int, utf8_string_compare, (const char *a, const char *b)) \
	X(int, utf8_string_icompare, (const char *a, const char *b)) \
	X(int, utf8_string_compare_nocase_n_n, (const char *a, uintptr_t alen, const char *b, uintptr_t blen)) \
	X(const char *, localization_get_string, (int id)) \
	X(void, localization_substitute1, (int id, const char *name, const char *value, utf8_buf *out)) \
	X(void, localization_substitute2, (int id, const char *name, const char *value, const char *name2, const char *value2, utf8_buf *out)) \
	X(int, version_get_build, (void)) \
	X(int, config_get_int_value, (const char *name)) \
	X(int, config_set_int_value, (const char *name, int value)) \
	X(int, plugin_get_setting_int, (void *settings, const char *name, int current)) \
	X(char *, plugin_get_setting_string, (void *settings, const char *name, char *current)) \
	X(void, plugin_set_setting_int, (void *stream, const char *name, int value)) \
	X(void, plugin_set_setting_string, (void *stream, const char *name, const char *value)) \
	X(void *, timer_create, (void (*proc)(void *), void *user, DWORD ms)) \
	X(void, timer_destroy, (void *timer)) \
	X(void, event_post, (void (*proc)(void *), void *user)) \
	X(void, event_remove, (void (*proc)(void *), void *user)) \
	X(void *, os_thread_create, (DWORD (WINAPI *proc)(void *), void *user)) \
	X(void, os_thread_wait_and_close, (void *thread)) \
	X(void, network_set_tcp_nodelay, (SOCKET s)) \
	X(void, network_set_keepalive, (SOCKET s)) \
	X(int, network_set_nonblocking, (SOCKET s)) \
	X(void *, db_add_local_ref, (void)) \
	X(void, db_release, (void *db)) \
	X(int, db_would_block, (void *db)) \
	X(void, db_onready_add, (void *db, void (*proc)(void *), void *user)) \
	X(void, db_onready_remove, (void *db, void (*proc)(void *), void *user)) \
	X(void *, db_remap_list_create, (void)) \
	X(void, db_remap_list_add, (void *list, const char *path, uintptr_t path_len, const char *mount, uintptr_t mount_len)) \
	X(void, db_remap_list_destroy, (void *list)) \
	X(void *, db_remap_array_create, (void *list)) \
	X(u64, db_remap_array_get_hashcode, (void *array)) \
	X(void, db_remap_array_destroy, (void *array)) \
	X(void *, db_snapshot_create, (void *db, void *remap)) \
	X(void, db_snapshot_destroy, (void *snapshot)) \
	X(uintptr_t, db_snapshot_get_size, (void *snapshot)) \
	X(int, db_snapshot_is_out_of_date, (void *snapshot, void *db, void *remap)) \
	X(void *, db_snapshot_file_open, (void *snapshot)) \
	X(uintptr_t, db_snapshot_file_read, (void *file, void *buf, uintptr_t size)) \
	X(void, db_snapshot_file_close, (void *file)) \
	X(void *, db_journal_notification_register, (void *db, void *user, void (*proc)(void *))) \
	X(void, db_journal_notification_unregister, (void *notification)) \
	X(void *, db_journal_file_open, (void *db, void *remap, u64 journal_id, u64 item)) \
	X(int, db_journal_file_would_block, (void *file)) \
	X(int, db_journal_file_read, (void *file, void *buf, uintptr_t size, uintptr_t *read)) \
	X(void, db_journal_file_close, (void *file)) \
	X(void *, ui_options_add_plugin_page, (void *add, void *user, const char *name)) \
	X(int, ui_task_dialog_show, (HWND parent, UINT flags, const char *caption, const char *main, const char *format, ...)) \
	X(void, os_open_url, (HWND parent, const char *url)) \
	X(HWND, os_create_static, (HWND parent, int id, DWORD style, const char *text)) \
	X(HWND, os_create_button, (HWND parent, int id, DWORD style, const char *text)) \
	X(HWND, os_create_3state_checkbox, (HWND parent, int id, DWORD style, int checked, const char *text)) \
	X(HWND, os_create_edit, (HWND parent, int id, DWORD style, const char *text)) \
	X(HWND, os_create_password_edit, (HWND parent, int id, DWORD style, const char *text)) \
	X(HWND, os_create_number_edit, (HWND parent, int id, DWORD style, long long number)) \
	X(HWND, os_create_listbox, (HWND parent, int id, DWORD style)) \
	X(HWND, os_create_group_box, (HWND parent, int id, const char *text)) \
	X(HWND, os_create_tooltip, (void)) \
	X(void, os_add_tooltip, (HWND tooltip, HWND parent, int id, const char *text)) \
	X(void, os_create_blank_dialog, (HWND parent, const char *menu, const char *caption, int sizing, int modeless, DWORD ex_style, DWORD style, DLGPROC proc, void *user)) \
	X(void, os_center_dialog, (HWND over, HWND dialog, int wide, int high)) \
	X(void, os_set_default_button, (HWND dialog, int id)) \
	X(void, os_force_ltr_edit, (HWND parent, int id)) \
	X(void, os_set_window_user_data, (HWND window, void *user)) \
	X(void *, os_get_window_user_data, (HWND window)) \
	X(int, os_get_logical_wide, (void)) \
	X(int, os_get_logical_high, (void)) \
	X(int, os_expand_dialog_text_logical_wide_no_prefix, (HWND parent, const char *text, int wide)) \
	X(void, os_set_dlg_rect, (HWND parent, int id, int x, int y, int wide, int high)) \
	X(int, os_set_dlg_text, (HWND parent, int id, const char *text)) \
	X(void, os_get_dlg_text, (HWND parent, int id, utf8_buf *out)) \
	X(void, os_enable_or_disable_dlg_item, (HWND parent, int id, int enable)) \
	X(void, os_set_dlg_redraw, (HWND parent, int id, int on)) \
	X(void, os_clear_listbox, (HWND parent, int id)) \
	X(int, os_add_listbox_string_and_data, (HWND parent, int id, const char *text, void *data)) \
	X(int, os_get_listbox_cur_sel, (HWND parent, int id)) \
	X(void, os_set_listbox_cur_sel, (HWND parent, int id, int index)) \
	X(void *, os_get_listbox_data, (HWND parent, int id, int index)) \
	X(int, os_winsock_WSAStartup, (WORD version, WSADATA *data)) \
	X(int, os_winsock_WSACleanup, (void)) \
	X(int, os_winsock_WSAGetLastError, (void)) \
	X(WSAEVENT, os_winsock_WSACreateEvent, (void)) \
	X(BOOL, os_winsock_WSACloseEvent, (WSAEVENT event)) \
	X(BOOL, os_winsock_WSASetEvent, (WSAEVENT event)) \
	X(BOOL, os_winsock_WSAResetEvent, (WSAEVENT event)) \
	X(int, os_winsock_WSAEventSelect, (SOCKET s, WSAEVENT event, long events)) \
	X(int, os_winsock_WSAEnumNetworkEvents, (SOCKET s, WSAEVENT event, WSANETWORKEVENTS *events)) \
	X(DWORD, os_winsock_WSAWaitForMultipleEvents, (DWORD count, const WSAEVENT *events, BOOL all, DWORD ms, BOOL alertable)) \
	X(int, os_winsock_getaddrinfo, (const char *node, const char *service, const struct addrinfo *hints, struct addrinfo **result)) \
	X(void, os_winsock_freeaddrinfo, (struct addrinfo *info)) \
	X(SOCKET, os_winsock_socket, (int family, int type, int protocol)) \
	X(int, os_winsock_bind, (SOCKET s, const struct sockaddr *address, int len)) \
	X(int, os_winsock_listen, (SOCKET s, int backlog)) \
	X(SOCKET, os_winsock_accept, (SOCKET s, struct sockaddr *address, int *len)) \
	X(int, os_winsock_closesocket, (SOCKET s)) \
	X(int, os_winsock_WSARecv, (SOCKET s, WSABUF *bufs, DWORD count, DWORD *received, DWORD *flags, WSAOVERLAPPED *o, LPWSAOVERLAPPED_COMPLETION_ROUTINE done)) \
	X(int, os_winsock_WSASend, (SOCKET s, WSABUF *bufs, DWORD count, DWORD *sent, DWORD flags, WSAOVERLAPPED *o, LPWSAOVERLAPPED_COMPLETION_ROUTINE done))

#define X(type, name, args) extern type (WINAPI *name) args;
HOST_FUNCTIONS(X)
#undef X
int host_init(void *(WINAPI *get)(const char *name));

/* accounts.c: users, each with the folders that it may see */
typedef struct include { struct include *next, *prev; char *path, *mount; } include;
typedef struct { include *first, *last; } include_list;
typedef struct snapshot { volatile LONG refs; void *data; } snapshot;
typedef struct user { struct user *next, *prev; char *name, *password; uintptr_t name_len, password_len; include_list includes;
	/* only in the running server */
	void *remap; u64 remap_id; snapshot *cache; void *cache_timer; struct user *cache_next, *cache_prev; } user;
typedef struct { user *first, *last; } user_list;
int include_set(include_list *l, const char *path, const char *mount, int replace);
void include_remove(include_list *l, include *i);
void include_clear(include_list *l);
void include_parse(include_list *l, const char *paths, const char *mounts);
void include_text(const include_list *l, utf8_buf *paths, utf8_buf *mounts);
int user_set(user_list *l, const char *name, const char *password, const char *paths, const char *mounts, int replace);
void user_remove(user_list *l, user *u);
void users_clear(user_list *l);
void users_copy(user_list *to, const user_list *from);
int users_equal(const user_list *a, const user_list *b);
void users_parse(user_list *l, const char *names, const char *passwords, const char *paths, const char *mounts);
void users_save(void *stream, const user_list *l);

/* server.c */
extern int cfg_enabled, cfg_port, cfg_cache_timeout, cfg_max_snapshots;
extern char *cfg_bindings, *cfg_organization, *cfg_key;
extern user_list cfg_users;
int server_running(void);
int server_apply(utf8_buf *error);
void server_stop(void);
void cache_drop(user *u);

/* page.c */
void page_add(void *add);
void page_load(load_page *p);
void page_save(save_page *p);
void page_size(HWND page);
void page_message(page_proc *p);
void page_kill(void *data);
#endif
