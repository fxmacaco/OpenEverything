/* User accounts and their "include only" folders. Both lists are kept in order of name, without repeated names. */
#include "host.h"

#define LINK(l, node, before, after) do { \
	(node)->prev = (before); (node)->next = (after); \
	if (before) (before)->next = (node); else (l)->first = (node); \
	if (after) (after)->prev = (node); else (l)->last = (node); } while (0)
#define UNLINK(l, node) do { \
	if ((node)->prev) (node)->prev->next = (node)->next; else (l)->first = (node)->next; \
	if ((node)->next) (node)->next->prev = (node)->prev; else (l)->last = (node)->prev; } while (0)

/* returns the position in the list; an existing path keeps its mount unless replace is set */
int include_set(include_list *l, const char *path, const char *mount, int replace)
{
	int at = 0;
	include *i = l->first, *before = 0;

	for (; i; before = i, i = i->next, at++)
	{
		int c = utf8_string_icompare(i->path, path);

		if (!c)
		{
			i->path = utf8_string_realloc_utf8_string(i->path, path);
			if (replace) i->mount = utf8_string_realloc_utf8_string(i->mount, mount);
			return at;
		}
		if (c > 0) break;
	}

	include *n = mem_calloc(sizeof *n);
	n->path = utf8_string_alloc_utf8_string(path);
	n->mount = utf8_string_alloc_utf8_string(mount);
	LINK(l, n, before, i);
	return at;
}

void include_remove(include_list *l, include *i)
{
	UNLINK(l, i);
	mem_free(i->mount);
	mem_free(i->path);
	mem_free(i);
}

void include_clear(include_list *l)
{
	while (l->first) include_remove(l, l->first);
}

void include_parse(include_list *l, const char *paths, const char *mounts)
{
	utf8_buf path, mount;

	include_clear(l);
	if (!paths) return;
	utf8_buf_init(&path);
	utf8_buf_init(&mount);
	while ((paths = utf8_string_parse_c_item(paths, &path)) != 0)
	{
		mounts = utf8_string_parse_c_item(mounts, &mount);
		if (path.len) include_set(l, path.buf, mount.buf, 1);
	}
	utf8_buf_kill(&mount);
	utf8_buf_kill(&path);
}

void include_text(const include_list *l, utf8_buf *paths, utf8_buf *mounts)
{
	utf8_buf_empty(paths);
	utf8_buf_empty(mounts);
	for (const include *i = l->first; i; i = i->next)
	{
		if (i != l->first) { utf8_buf_cat_utf8_string(paths, ";"); utf8_buf_cat_utf8_string(mounts, ";"); }
		utf8_buf_cat_c_list_utf8_string(paths, i->path);
		utf8_buf_cat_c_list_utf8_string(mounts, i->mount);
	}
}

int user_set(user_list *l, const char *name, const char *password, const char *paths, const char *mounts, int replace)
{
	int at = 0;
	user *u = l->first, *before = 0;

	for (; u; before = u, u = u->next, at++)
	{
		int c = utf8_string_icompare(u->name, name);

		if (!c)
		{
			u->name = utf8_string_realloc_utf8_string(u->name, name);
			u->name_len = utf8_string_get_length_in_bytes(name);
			if (!replace) return at;
			break;
		}
		if (c > 0) { user *n = mem_calloc(sizeof *n); LINK(l, n, before, u); u = n; break; }
	}
	if (!u) { u = mem_calloc(sizeof *u); LINK(l, u, before, (user *)0); }
	if (!u->name) { u->name = utf8_string_alloc_utf8_string(name); u->name_len = utf8_string_get_length_in_bytes(name); }
	u->password = utf8_string_realloc_utf8_string(u->password, password);
	u->password_len = utf8_string_get_length_in_bytes(password);
	include_parse(&u->includes, paths, mounts);
	return at;
}

void user_remove(user_list *l, user *u)
{
	UNLINK(l, u);
	cache_drop(u);
	if (u->remap) db_remap_array_destroy(u->remap);
	include_clear(&u->includes);
	mem_free(u->name);
	mem_free(u->password);
	mem_free(u);
}

void users_clear(user_list *l)
{
	while (l->first) user_remove(l, l->first);
}

void users_copy(user_list *to, const user_list *from)
{
	utf8_buf paths, mounts;

	utf8_buf_init(&paths);
	utf8_buf_init(&mounts);
	users_clear(to);
	for (const user *u = from->first; u; u = u->next)
	{
		include_text(&u->includes, &paths, &mounts);
		user_set(to, u->name, u->password, paths.buf, mounts.buf, 1);
	}
	utf8_buf_kill(&mounts);
	utf8_buf_kill(&paths);
}

int users_equal(const user_list *a, const user_list *b)
{
	const user *u = a->first, *v = b->first;

	for (; u && v; u = u->next, v = v->next)
	{
		const include *i = u->includes.first, *j = v->includes.first;

		if (utf8_string_compare(u->name, v->name) || utf8_string_compare(u->password, v->password)) return 0;
		for (; i && j; i = i->next, j = j->next)
			if (utf8_string_compare(i->path, j->path) || utf8_string_compare(i->mount, j->mount)) return 0;
		if (i || j) return 0;
	}
	return !u && !v;
}

void users_parse(user_list *l, const char *names, const char *passwords, const char *paths, const char *mounts)
{
	utf8_buf b[4];

	users_clear(l);
	if (!names) return;
	for (int i = 0; i < 4; i++) utf8_buf_init(&b[i]);
	while ((names = utf8_string_parse_c_item(names, &b[0])) != 0)
	{
		passwords = utf8_string_parse_c_item(passwords, &b[1]);
		paths = utf8_string_parse_c_item(paths, &b[2]);
		mounts = utf8_string_parse_c_item(mounts, &b[3]);
		user_set(l, b[0].buf, b[1].buf, b[2].buf, b[3].buf, 1);
	}
	for (int i = 0; i < 4; i++) utf8_buf_kill(&b[i]);
}

/* four parallel lists; the folders of one user are a list inside the item of that user */
void users_save(void *stream, const user_list *l)
{
	static const char *const KEY[4] = { "users", "password", "include_only_path", "include_only_mount" };
	utf8_buf out, part[2];

	utf8_buf_init(&out);
	utf8_buf_init(&part[0]);
	utf8_buf_init(&part[1]);
	for (int k = 0; k < 4; k++)
	{
		utf8_buf_empty(&out);
		for (const user *u = l->first; u; u = u->next)
		{
			if (u != l->first) utf8_buf_cat_utf8_string(&out, ";");
			if (k > 1) include_text(&u->includes, &part[0], &part[1]);
			if (!k && !u->name_len) utf8_buf_cat_utf8_string(&out, "\"\"");
			else utf8_buf_cat_c_list_utf8_string(&out, k == 0 ? u->name : k == 1 ? u->password : part[k - 2].buf);
		}
		plugin_set_setting_string(stream, KEY[k], out.buf);
	}
	utf8_buf_kill(&part[1]);
	utf8_buf_kill(&part[0]);
	utf8_buf_kill(&out);
}
