/* The server: one thread for the network, and the program's own thread for everything that touches the index.

   A connection starts with a plain header and an encrypted login; from there on both directions are one AES-256 stream each.
   Requests:  1 = snapshot of the index   2 = changes since a point of the journal   4 = licence state   anything else = refused */
#include "host.h"

enum { MSG_BUF = 0x110, CHUNK = 0x10000, LOGIN_SIZE = 0x118 };
enum { REQ_SNAPSHOT = 1, REQ_JOURNAL = 2, REQ_LICENCE = 4 };
enum { REPLY_OK = 0, REPLY_NO_JOURNAL = 2, REPLY_BAD_REQUEST = 3 };
enum { ST_HEADER, ST_LOGIN, ST_REQUEST, ST_REQUEST_REST, ST_REPLY, ST_SNAPSHOT, ST_JOURNAL };
enum { Q_READY, Q_INDEX, Q_JOURNAL, Q_JOURNAL_WAIT, Q_COUNT };

typedef struct { DWORD size, type; u64 remap_id, journal_id, item; } request;
typedef struct client {
	struct client *next, *prev;             /* all the clients */
	struct client *qnext[Q_COUNT];
	int queued[Q_COUNT];
	SOCKET socket;
	int state, failed, pending;             /* pending: network operations in progress */
	user *who;
	HCRYPTKEY send_key, recv_key;
	WSAOVERLAPPED recv_o, send_o;
	char *recv_at, *send_at;
	DWORD recv_left, send_left;
	BYTE in[LOGIN_SIZE + 8], out[32];
	BYTE *chunk;                            /* snapshot and journal data */
	snapshot *snap;
	void *snap_file, *journal;
	uintptr_t snap_left;
	u64 want_remap, want_journal, want_item;
} client;
typedef struct listener { struct listener *next; SOCKET socket; WSAEVENT event; } listener;

static struct server {
	CRITICAL_SECTION lock;                  /* the queues */
	client *first[Q_COUNT], *last[Q_COUNT];
	client *clients;                        /* network thread only */
	listener *listeners;
	void *thread, *db, *notification;
	volatile LONG quit;
	WSAEVENT wake;
	HCRYPTPROV crypt;
	char *bindings;
	int port;
	user_list users;
	user *cache_first, *cache_last;         /* program thread only: users with a snapshot, oldest first */
	volatile LONG snapshots;
} *srv;

static const BYTE SALT[32] = { 0x87, 0x2f, 0xf5, 0x44, 0x06, 0xca, 0x06, 0x55, 0x0f, 0x55, 0x58, 0x14, 0xa2, 0x35, 0x3b, 0xe5,
	0xa2, 0xda, 0xe6, 0x90, 0x9c, 0x32, 0xbd, 0xfa, 0x3a, 0xf4, 0xe3, 0xc6, 0x83, 0x30, 0x9d, 0xd8 };

static void WINAPI index_event(void *unused);
static void WINAPI journal_event(void *unused);

/* ---- queues ---- */
static int queue_add(int q, client *c)
{
	int was_empty = 0;

	EnterCriticalSection(&srv->lock);
	if (!c->queued[q])
	{
		was_empty = !srv->first[q];
		c->queued[q] = 1;
		c->qnext[q] = 0;
		if (was_empty) srv->first[q] = c; else srv->last[q]->qnext[q] = c;
		srv->last[q] = c;
	}
	LeaveCriticalSection(&srv->lock);
	return was_empty;
}

static client *queue_take(int q)
{
	EnterCriticalSection(&srv->lock);
	client *c = srv->first[q];
	if (c) { srv->first[q] = c->qnext[q]; c->queued[q] = 0; }
	LeaveCriticalSection(&srv->lock);
	return c;
}

static void queue_remove(int q, client *c)
{
	EnterCriticalSection(&srv->lock);
	if (c->queued[q])
	{
		client *before = 0;
		for (client *i = srv->first[q]; i != c; i = i->qnext[q]) before = i;
		if (before) before->qnext[q] = c->qnext[q]; else srv->first[q] = c->qnext[q];
		if (srv->last[q] == c) srv->last[q] = before;
		c->queued[q] = 0;
	}
	LeaveCriticalSection(&srv->lock);
}

static void ready(client *c)
{
	queue_add(Q_READY, c);
	os_winsock_WSASetEvent(srv->wake);
}

/* ---- snapshots, shared between the clients of a user ---- */
static void snapshot_release(snapshot *s)
{
	if (InterlockedDecrement(&s->refs)) return;
	db_snapshot_destroy(s->data);
	mem_free(s);
	InterlockedDecrement(&srv->snapshots);
	EnterCriticalSection(&srv->lock);
	if (srv->first[Q_INDEX]) event_post(index_event, 0);     /* somebody may be waiting for this place */
	LeaveCriticalSection(&srv->lock);
}

void cache_drop(user *u)
{
	if (!u->cache) return;
	if (u->cache_prev) u->cache_prev->cache_next = u->cache_next; else srv->cache_first = u->cache_next;
	if (u->cache_next) u->cache_next->cache_prev = u->cache_prev; else srv->cache_last = u->cache_prev;
	u->cache_next = u->cache_prev = 0;
	if (u->cache_timer) timer_destroy(u->cache_timer);
	u->cache_timer = 0;
	snapshot *s = u->cache;
	u->cache = 0;
	snapshot_release(s);
}

static void WINAPI cache_expired(void *u) { cache_drop(u); }

/* ---- encryption ---- */
static int crypt_key(const char *password, DWORD len, HCRYPTKEY *key)
{
	HCRYPTHASH hash;
	int ok = 0;

	if (!CryptCreateHash(srv->crypt, CALG_SHA_256, 0, 0, &hash)) return 0;
	if (CryptHashData(hash, SALT, sizeof SALT, 0) && CryptHashData(hash, (const BYTE *)password, len, 0))
		ok = CryptDeriveKey(srv->crypt, CALG_AES_256, hash, 0, key);
	CryptDestroyHash(hash);
	return ok;
}

/* pads with zeros to 16 bytes and makes it the next thing to send */
static void send_set(client *c, BYTE *data, DWORD size)
{
	DWORD full = (size + 15) & ~15u, n = full;

	os_zero_memory(data + size, full - size);
	if (!CryptEncrypt(c->send_key, 0, FALSE, 0, data, &n, full) || n != full)
		debug_fatal2(__FILE__, __LINE__, __func__, "CryptEncrypt %u", GetLastError());
	c->send_at = (char *)data;
	c->send_left = full;
}

static int decrypt(client *c, BYTE *data, DWORD size)
{
	DWORD n = size;
	return CryptDecrypt(c->recv_key, 0, FALSE, 0, data, &n) && n == size;
}

static void reply(client *c, DWORD type, const void *data, DWORD size)
{
	DWORD head[2] = { 8 + size, type };

	os_copy_memory(c->out, head, 8);
	if (size) os_copy_memory(c->out + 8, data, size);
	send_set(c, c->out, 8 + size);
	c->state = ST_REPLY;
}

/* ---- clients ---- */
static void client_release_data(client *c)
{
	if (c->snap_file) db_snapshot_file_close(c->snap_file);
	if (c->snap) snapshot_release(c->snap);
	c->snap_file = 0;
	c->snap = 0;
	mem_free(c->chunk);
	c->chunk = 0;
}

static void client_destroy(client *c)
{
	for (int q = 0; q < Q_COUNT; q++) queue_remove(q, c);
	os_winsock_closesocket(c->socket);
	while (c->pending) SleepEx(INFINITE, TRUE);      /* the completion routines still use the client */
	queue_remove(Q_READY, c);
	client_release_data(c);
	if (c->journal) db_journal_file_close(c->journal);
	if (c->send_key) CryptDestroyKey(c->send_key);
	if (c->recv_key) CryptDestroyKey(c->recv_key);
	if (c->prev) c->prev->next = c->next; else srv->clients = c->next;
	if (c->next) c->next->prev = c->prev;
	mem_free(c);
}

static void done(client *c, DWORD error, DWORD bytes, char **at, DWORD *left)
{
	c->pending--;
	if (error || !bytes) { debug_error_printf("Everything Server: client %zu disconnected %u\n", (size_t)c->socket, error); c->failed = 1; }
	else { *at += bytes; *left -= bytes; }
	ready(c);
}
static void CALLBACK recv_done(DWORD error, DWORD bytes, WSAOVERLAPPED *o, DWORD flags)
{
	(void)flags;
	client *c = CONTAINING_RECORD(o, client, recv_o);
	done(c, error, bytes, &c->recv_at, &c->recv_left);
}
static void CALLBACK send_done(DWORD error, DWORD bytes, WSAOVERLAPPED *o, DWORD flags)
{
	(void)flags;
	client *c = CONTAINING_RECORD(o, client, send_o);
	done(c, error, bytes, &c->send_at, &c->send_left);
}

/* starts one network operation; its completion routine puts the client back in the queue */
static int start_io(client *c, int sending)
{
	WSABUF b = { sending ? c->send_left : c->recv_left, sending ? c->send_at : c->recv_at };
	WSAOVERLAPPED *o = sending ? &c->send_o : &c->recv_o;
	DWORD n, flags = 0;

	os_zero_memory(o, sizeof *o);
	int r = sending ? os_winsock_WSASend(c->socket, &b, 1, &n, 0, o, send_done) : os_winsock_WSARecv(c->socket, &b, 1, &n, &flags, o, recv_done);
	if (r && os_winsock_WSAGetLastError() != WSA_IO_PENDING) return 0;
	c->pending++;
	return 1;
}

static void receive(client *c, int state, void *at, DWORD size)
{
	c->state = state;
	c->recv_at = at;
	c->recv_left = size;
}

static int login(client *c)
{
	/* the login is encrypted with the password of the account, so every account is tried */
	for (user *u = srv->users.first; u; u = u->next)
	{
		BYTE plain[MSG_BUF];
		HCRYPTKEY key;
		DWORD n = MSG_BUF;

		if (!crypt_key(u->password, (DWORD)u->password_len, &key)) return 0;
		os_copy_memory(plain, c->in, MSG_BUF);
		if (CryptDecrypt(key, 0, FALSE, 0, plain, &n) && n == MSG_BUF)
		{
			DWORD len = *(DWORD *)plain;
			if (len <= MSG_BUF - 4 && !utf8_string_compare_nocase_n_n((char *)plain + 4, len, u->name, u->name_len))
			{
				c->who = u;
				c->recv_key = key;
				if (!crypt_key(u->password, (DWORD)u->password_len, &c->send_key)) return 0;
				reply(c, REPLY_OK, 0, 0);
				return 1;
			}
		}
		CryptDestroyKey(key);
	}
	return 0;
}

static int request_run(client *c)
{
	request r;

	os_copy_memory(&r, c->in, sizeof r);
	switch (r.type)
	{
		case REQ_SNAPSHOT:
			if (r.size != 8) return 0;
			c->state = ST_SNAPSHOT;
			c->send_left = 0;
			if (queue_add(Q_INDEX, c)) event_post(index_event, 0);
			return 1;

		case REQ_JOURNAL:
			if (r.size != sizeof r) return 0;
			c->state = ST_JOURNAL;
			c->send_left = 0;
			c->want_remap = r.remap_id;
			c->want_journal = r.journal_id;
			c->want_item = r.item;
			if (queue_add(Q_JOURNAL, c)) event_post(journal_event, 0);
			return 1;

		case REQ_LICENCE:
		{
			DWORD licensed = 0;
			if (r.size != 8) return 0;
			reply(c, REPLY_OK, &licensed, 4);
			return 1;
		}
	}
	reply(c, REPLY_BAD_REQUEST, 0, 0);
	return 1;
}

/* the next piece of the snapshot */
static void snapshot_chunk(client *c)
{
	uintptr_t n = db_snapshot_file_read(c->snap_file, c->chunk + 8, CHUNK - 8);

	c->snap_left -= n;
	((DWORD *)c->chunk)[0] = (DWORD)n + 8;
	((DWORD *)c->chunk)[1] = c->snap_left != 0;
	send_set(c, c->chunk, (DWORD)n + 8);
}

/* everything that was asked of the network is done: what comes next? returns 0 to drop the client */
static int client_step(client *c)
{
	if (c->failed) return 0;
	if (c->state <= ST_REQUEST_REST && c->recv_left) return start_io(c, 0);
	if (c->state > ST_REQUEST_REST && c->send_left) return start_io(c, 1);
	switch (c->state)
	{
		case ST_HEADER:
			if (*(DWORD *)c->in != LOGIN_SIZE) return 0;
			receive(c, ST_LOGIN, c->in, MSG_BUF);
			break;

		case ST_LOGIN:
			if (!login(c)) return 0;
			break;

		case ST_REQUEST:
		{
			if (!decrypt(c, c->in, 16)) return 0;
			DWORD size = *(DWORD *)c->in, full = (size + 15) & ~15u;
			if (size < 8 || size > MSG_BUF) return 0;
			if (full == 16) return request_run(c) && (c->state != ST_REPLY || client_step(c));
			receive(c, ST_REQUEST_REST, c->in + 16, full - 16);
			break;
		}

		case ST_REQUEST_REST:
			if (!decrypt(c, c->in + 16, ((*(DWORD *)c->in + 15) & ~15u) - 16)) return 0;
			if (!request_run(c)) return 0;
			if (c->state != ST_REPLY) return 1;
			break;

		case ST_SNAPSHOT:
			if (c->snap_left) { snapshot_chunk(c); break; }
			client_release_data(c);
			/* fall through */
		case ST_REPLY:
			receive(c, ST_REQUEST, c->in, 16);
			break;

		case ST_JOURNAL:
			if (queue_add(Q_JOURNAL, c)) event_post(journal_event, 0);
			return 1;
	}
	return client_step(c);
}

/* ---- on the program's thread ---- */
static void WINAPI index_event(void *unused)
{
	client *c;

	(void)unused;
	if (!srv) return;
	if (db_would_block(srv->db)) { db_onready_add(srv->db, index_event, 0); return; }
	while ((c = queue_take(Q_INDEX)) != 0)
	{
		user *u = c->who;

		if (u->cache && db_snapshot_is_out_of_date(u->cache->data, srv->db, u->remap)) cache_drop(u);
		if (!u->cache)
		{
			while (cfg_max_snapshots && srv->snapshots >= cfg_max_snapshots && srv->cache_first) cache_drop(srv->cache_first);
			if (cfg_max_snapshots && srv->snapshots >= cfg_max_snapshots) { queue_add(Q_INDEX, c); break; }     /* all in use: snapshot_release() calls again */
			u->cache = mem_alloc(sizeof *u->cache);
			u->cache->refs = 1;
			u->cache->data = db_snapshot_create(srv->db, u->remap);
			InterlockedIncrement(&srv->snapshots);
			u->cache_timer = timer_create(cache_expired, u, cfg_cache_timeout);
			u->cache_next = 0;
			u->cache_prev = srv->cache_last;
			if (srv->cache_last) srv->cache_last->cache_next = u; else srv->cache_first = u;
			srv->cache_last = u;
		}
		client_release_data(c);
		c->snap = u->cache;
		InterlockedIncrement(&c->snap->refs);
		c->snap_file = db_snapshot_file_open(c->snap->data);
		c->snap_left = db_snapshot_get_size(c->snap->data);
		c->chunk = mem_alloc(CHUNK);
		snapshot_chunk(c);
		ready(c);
	}
}

static void WINAPI journal_event(void *unused)
{
	client *c;

	(void)unused;
	if (!srv) return;
	if (db_would_block(srv->db)) { db_onready_add(srv->db, journal_event, 0); return; }
	while ((c = queue_take(Q_JOURNAL)) != 0)
	{
		uintptr_t n;

		if (!c->journal)
		{
			if (c->who->remap_id == c->want_remap) c->journal = db_journal_file_open(srv->db, c->who->remap, c->want_journal, c->want_item);
			if (!c->journal) { reply(c, REPLY_NO_JOURNAL, 0, 0); ready(c); continue; }       /* the client has to get a new snapshot */
			if (!c->chunk) c->chunk = mem_alloc(CHUNK);
		}
		if (db_journal_file_would_block(c->journal)) { queue_add(Q_JOURNAL_WAIT, c); continue; }
		if (db_journal_file_read(c->journal, c->chunk + 8, CHUNK - 8, &n))
		{
			((DWORD *)c->chunk)[0] = (DWORD)n + 8;
			((DWORD *)c->chunk)[1] = 1;
			send_set(c, c->chunk, (DWORD)n + 8);
		}
		else c->failed = 1;
		ready(c);
	}
}

/* something was added to the journal */
static void WINAPI journal_changed(void *unused)
{
	client *c;

	(void)unused;
	while ((c = queue_take(Q_JOURNAL_WAIT)) != 0)
		if (queue_add(Q_JOURNAL, c)) event_post(journal_event, 0);
}

/* ---- network thread ---- */
static void accept_clients(listener *l)
{
	WSANETWORKEVENTS e;
	SOCKET s;

	if (os_winsock_WSAEnumNetworkEvents(l->socket, l->event, &e) || !(e.lNetworkEvents & FD_ACCEPT)) return;
	while ((s = os_winsock_accept(l->socket, 0, 0)) != INVALID_SOCKET)
	{
		client *c = mem_calloc(sizeof *c);

		os_winsock_WSAEventSelect(s, 0, 0);
		network_set_keepalive(s);
		network_set_tcp_nodelay(s);
		network_set_nonblocking(s);
		c->socket = s;
		c->next = srv->clients;
		if (c->next) c->next->prev = c;
		srv->clients = c;
		debug_printf("Everything Server: client %zu connected\n", (size_t)s);
		receive(c, ST_HEADER, c->in, 8);
		if (!client_step(c)) client_destroy(c);
	}
}

static DWORD WINAPI network_thread(void *unused)
{
	WSAEVENT events[WSA_MAXIMUM_WAIT_EVENTS];
	DWORD count = 0;

	(void)unused;
	events[count++] = srv->wake;
	for (listener *l = srv->listeners; l && count < WSA_MAXIMUM_WAIT_EVENTS; l = l->next) events[count++] = l->event;
	while (!srv->quit)
	{
		client *c;

		os_winsock_WSAResetEvent(srv->wake);
		while (!srv->quit && (c = queue_take(Q_READY)) != 0)
			if (!client_step(c)) client_destroy(c);
		if (srv->quit) break;

		DWORD r = os_winsock_WSAWaitForMultipleEvents(count, events, FALSE, INFINITE, TRUE);
		if (r != WAIT_IO_COMPLETION && r > WSA_WAIT_EVENT_0 && r < WSA_WAIT_EVENT_0 + count)
			for (listener *l = srv->listeners; l; l = l->next) accept_clients(l);
	}
	while (srv->clients) client_destroy(srv->clients);
	return 0;
}

/* ---- start and stop ---- */
static void fail(utf8_buf *error, const char *format, ...)
{
	va_list a;

	va_start(a, format);
	utf8_buf_vprintf(error, format, a);
	va_end(a);
	debug_error_printf("%s", error->buf);
}

static void listen_on(utf8_buf *error, const char *address)
{
	struct addrinfo want = { .ai_flags = AI_PASSIVE, .ai_socktype = SOCK_STREAM, .ai_protocol = IPPROTO_TCP }, *all = 0;
	utf8_buf port;

	utf8_buf_init(&port);
	utf8_buf_printf(&port, "%d", srv->port);
	int r = os_winsock_getaddrinfo(address, port.buf, &want, &all);
	utf8_buf_kill(&port);
	if (r) return;
	for (struct addrinfo *a = all; a; a = a->ai_next)
	{
		if (a->ai_family != AF_INET && a->ai_family != AF_INET6) continue;
		debug_printf("bind to family %d, protocol %d, socktype %d\n", a->ai_family, a->ai_protocol, a->ai_socktype);

		SOCKET s = os_winsock_socket(a->ai_family, a->ai_socktype, a->ai_protocol);
		if (s == INVALID_SOCKET) { fail(error, "socket failed %d\n", os_winsock_WSAGetLastError()); continue; }

		WSAEVENT e = os_winsock_WSACreateEvent();
		if (!e) fail(error, "failed to create wsaevent %d\n", os_winsock_WSAGetLastError());
		else if (os_winsock_WSAEventSelect(s, e, FD_ACCEPT | FD_CLOSE)) fail(error, "failed to set nonblocking mode\n");
		else if (os_winsock_bind(s, a->ai_addr, (int)a->ai_addrlen)) fail(error, "bind failed %d\n", os_winsock_WSAGetLastError());
		else if (os_winsock_listen(s, SOMAXCONN)) fail(error, "listen failed %d\n", os_winsock_WSAGetLastError());
		else
		{
			listener *l = mem_alloc(sizeof *l), **end = &srv->listeners;
			l->next = 0;
			l->socket = s;
			l->event = e;
			while (*end) end = &(*end)->next;
			*end = l;
			continue;
		}
		if (e) os_winsock_WSACloseEvent(e);
		os_winsock_closesocket(s);
	}
	os_winsock_freeaddrinfo(all);
}

int server_running(void) { return srv != 0; }

void server_stop(void)
{
	if (!srv) return;
	if (srv->thread)
	{
		InterlockedExchange(&srv->quit, 1);
		os_winsock_WSASetEvent(srv->wake);
		os_thread_wait_and_close(srv->thread);
	}
	while (srv->listeners)
	{
		listener *l = srv->listeners;
		srv->listeners = l->next;
		os_winsock_closesocket(l->socket);
		os_winsock_WSACloseEvent(l->event);
		mem_free(l);
	}
	db_journal_notification_unregister(srv->notification);
	users_clear(&srv->users);
	event_remove(index_event, 0);
	event_remove(journal_event, 0);
	db_onready_remove(srv->db, index_event, 0);
	db_onready_remove(srv->db, journal_event, 0);
	db_release(srv->db);
	mem_free(srv->bindings);
	os_winsock_WSACloseEvent(srv->wake);
	CryptReleaseContext(srv->crypt, 0);
	DeleteCriticalSection(&srv->lock);
	os_winsock_WSACleanup();
	mem_free(srv);
	srv = 0;
}

static int server_start(utf8_buf *error)
{
	HCRYPTPROV crypt;
	WSADATA wsa;
	WSAEVENT wake;
	int r;

	utf8_buf_empty(error);
	if (!CryptAcquireContextW(&crypt, 0, 0, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) { fail(error, "CryptAcquireContext %u\n", GetLastError()); return 0; }
	if ((r = os_winsock_WSAStartup(0x101, &wsa)) != 0) { fail(error, "WSAStartup failed %d\n", r); CryptReleaseContext(crypt, 0); return 0; }
	if ((wake = os_winsock_WSACreateEvent()) == 0)
	{
		fail(error, "WSACreateEvent failed %d\n", os_winsock_WSAGetLastError());
		os_winsock_WSACleanup();
		CryptReleaseContext(crypt, 0);
		return 0;
	}

	srv = mem_calloc(sizeof *srv);
	InitializeCriticalSection(&srv->lock);
	srv->crypt = crypt;
	srv->wake = wake;
	srv->db = db_add_local_ref();
	srv->port = cfg_port;
	srv->bindings = utf8_string_alloc_utf8_string(cfg_bindings);
	users_copy(&srv->users, &cfg_users);
	for (user *u = srv->users.first; u; u = u->next)
	{
		void *list = db_remap_list_create();
		for (include *i = u->includes.first; i; i = i->next)
			db_remap_list_add(list, i->path, utf8_string_get_length_in_bytes(i->path), i->mount, utf8_string_get_length_in_bytes(i->mount));
		u->remap = db_remap_array_create(list);
		u->remap_id = u->remap ? db_remap_array_get_hashcode(u->remap) : 0;
		db_remap_list_destroy(list);
	}
	srv->notification = db_journal_notification_register(srv->db, 0, journal_changed);

	if (!*cfg_bindings || !utf8_string_compare(cfg_bindings, "*")) listen_on(error, 0);
	else
	{
		utf8_buf item;
		const char *s = cfg_bindings;

		utf8_buf_init(&item);
		while ((s = utf8_string_parse_c_item(s, &item)) != 0) if (item.len) listen_on(error, item.buf);
		utf8_buf_kill(&item);
	}
	if (!srv->listeners) { server_stop(); return 0; }
	srv->thread = os_thread_create(network_thread, 0);
	return 1;
}

/* makes the server follow the settings; it is restarted only if something that it uses changed */
int server_apply(utf8_buf *error)
{
	utf8_buf mine;
	int ok = 1;

	utf8_buf_init(&mine);
	if (!cfg_enabled) server_stop();
	else if (!srv || srv->port != cfg_port || utf8_string_compare(srv->bindings, cfg_bindings) || !users_equal(&srv->users, &cfg_users))
	{
		server_stop();
		ok = server_start(error ? error : &mine);
	}
	utf8_buf_kill(&mine);
	return ok;
}
