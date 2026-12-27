/* The options page: users on the left list, the folders of the selected user on the second list, and their two dialogs. */
#include "host.h"

enum { C_ENABLE = 1000, C_BIND_TEXT, C_BIND, C_PORT_TEXT, C_PORT, C_USERS_TEXT, C_USERS, C_USER_ADD, C_USER_REMOVE, C_GROUP, C_PASSWORD_TEXT, C_PASSWORD,
	C_INCLUDE_TEXT, C_INCLUDE, C_INCLUDE_ADD, C_INCLUDE_EDIT, C_INCLUDE_REMOVE, C_NAME, C_PATH, C_MOUNT, C_LICENCE, C_LICENCE_DATE, C_LICENCE_BUTTON,
	C_NAME_TEXT, C_PATH_TEXT, C_MOUNT_TEXT };
enum { T_OK = 4, T_CANCEL = 0xac, T_TITLE = 0x960, T_ENABLE = 0xe80, T_ENABLE_TIP, T_BIND, T_BIND_TIP, T_PORT, T_PORT_TIP, T_USERS, T_USERS_TIP, T_USER_ADD, T_USER_ADD_TIP,
	T_USER_REMOVE, T_USER_REMOVE_TIP, T_GROUP, T_PASSWORD, T_PASSWORD_TIP, T_INCLUDE, T_INCLUDE_TIP, T_INCLUDE_ADD, T_INCLUDE_ADD_TIP, T_INCLUDE_EDIT, T_INCLUDE_EDIT_TIP,
	T_INCLUDE_REMOVE, T_INCLUDE_REMOVE_TIP, T_JOURNAL, T_JOURNAL_TEXT, T_JOURNAL_SIZE, T_JOURNAL_SIZE_TEXT, T_VOLUMES, T_VOLUMES_TEXT, T_FAILED, T_EMPTY_NAME, T_PATH_MOUNT,
	T_UNLICENSED, T_REGISTER = 0xea4, T_REGISTER_TIP, T_CHANGE, T_RENEW, T_ADD_USER, T_EDIT_USER, T_NAME, T_NAME_TIP, T_ADD_INCLUDE, T_EDIT_INCLUDE, T_PATH, T_PATH_TIP,
	T_MOUNT, T_MOUNT_TIP };
enum { APPLY_BUTTON = 0x3e9, JOURNAL_MIN = 32 * 1024 * 1024, BUTTON_WIDE = 51, MARGIN = 12 };
#define T localization_get_string
#define BUY_URL "https://www.voidtools.com/everything/server/buy/"

typedef struct { user_list users; int loading; } page;
typedef struct { page *p; HWND options, window, dialog, tooltip; user *u; include *i; } dialog;

/* ---- helpers ---- */
static void changed(const page *p, HWND options)
{
	if (!p->loading) os_enable_or_disable_dlg_item(options, APPLY_BUTTON, 1);
}

static void *selected(HWND w, int list)
{
	int i = os_get_listbox_cur_sel(w, list);
	return i < 0 ? 0 : os_get_listbox_data(w, list, i);
}

static char *text_of(HWND w, int id, char *old)
{
	utf8_buf b;

	utf8_buf_init(&b);
	os_get_dlg_text(w, id, &b);
	old = utf8_string_realloc_utf8_string(old, b.buf);
	utf8_buf_kill(&b);
	return old;
}

static int widest(HWND w, int wide, int a, int b, int c)
{
	int t[3] = { a, b, c };
	for (int i = 0; i < 3; i++) if (t[i]) wide = os_expand_dialog_text_logical_wide_no_prefix(w, T(t[i]), wide);
	return wide;
}

static void enable_controls(HWND w)
{
	int on = IsDlgButtonChecked(w, C_ENABLE) == 1, u = on && os_get_listbox_cur_sel(w, C_USERS) >= 0, i = u && os_get_listbox_cur_sel(w, C_INCLUDE) >= 0;

	for (int id = C_BIND_TEXT; id <= C_USER_ADD; id++) os_enable_or_disable_dlg_item(w, id, on);
	for (int id = C_USER_REMOVE; id <= C_INCLUDE_ADD; id++) os_enable_or_disable_dlg_item(w, id, u);
	os_enable_or_disable_dlg_item(w, C_INCLUDE_EDIT, i);
	os_enable_or_disable_dlg_item(w, C_INCLUDE_REMOVE, i);
}

static void show_includes(HWND w, const user *u, int select)
{
	int n = 0;

	os_set_dlg_redraw(w, C_INCLUDE, 0);
	os_clear_listbox(w, C_INCLUDE);
	if (u)
	{
		utf8_buf b;

		utf8_buf_init(&b);
		for (include *i = u->includes.first; i; i = i->next, n++)
		{
			if (*i->mount) localization_substitute2(T_PATH_MOUNT, "PATH", i->path, "MOUNT", i->mount, &b);
			os_add_listbox_string_and_data(w, C_INCLUDE, *i->mount ? b.buf : i->path, i);
		}
		utf8_buf_kill(&b);
		if (n) os_set_listbox_cur_sel(w, C_INCLUDE, select < n ? select : n - 1);
	}
	os_set_dlg_redraw(w, C_INCLUDE, 1);
	enable_controls(w);
}

static void show_user(page *p, HWND w)
{
	user *u = selected(w, C_USERS);

	p->loading++;
	os_set_dlg_text(w, C_PASSWORD, u ? u->password : "");
	show_includes(w, u, 0);
	p->loading--;
}

static void show_users(page *p, HWND w, int select)
{
	int n = 0;

	os_set_dlg_redraw(w, C_USERS, 0);
	os_clear_listbox(w, C_USERS);
	for (user *u = p->users.first; u; u = u->next, n++) os_add_listbox_string_and_data(w, C_USERS, u->name_len ? u->name : T(T_EMPTY_NAME), u);
	if (n) os_set_listbox_cur_sel(w, C_USERS, select < n ? select : n - 1);
	os_set_dlg_redraw(w, C_USERS, 1);
	show_user(p, w);
}

/* ---- the two dialogs ---- */
static void dialog_start(dialog *d, HWND h, int high)
{
	d->dialog = h;
	os_set_window_user_data(h, d);
	os_center_dialog(GetParent(h), h, 384, high);
	if (config_get_int_value("tooltips")) d->tooltip = os_create_tooltip();
}

static void dialog_buttons(HWND h, int y)
{
	os_create_button(h, IDOK, WS_GROUP, T(T_OK));
	os_set_dlg_rect(h, IDOK, 216, y, 75, 23);
	os_set_default_button(h, IDOK);
	os_create_button(h, IDCANCEL, 0, T(T_CANCEL));
	os_set_dlg_rect(h, IDCANCEL, 297, y, 75, 23);
}

static void dialog_edit(dialog *d, int label, int id, int y, DWORD style, int text, int tip, const char *value)
{
	os_create_static(d->dialog, label, style, T(text));
	os_set_dlg_rect(d->dialog, label, MARGIN, y, 360, 15);
	os_create_edit(d->dialog, id, WS_GROUP, value);
	os_set_dlg_rect(d->dialog, id, MARGIN, y + 18, 360, 21);
	os_force_ltr_edit(d->dialog, id);
	if (d->tooltip) os_add_tooltip(d->tooltip, d->dialog, id, T(tip));
}

static INT_PTR CALLBACK user_dialog(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	dialog *d = os_get_window_user_data(h);

	if (msg == WM_INITDIALOG)
	{
		d = (dialog *)lp;
		dialog_start(d, h, 98);
		dialog_edit(d, C_NAME_TEXT, C_NAME, 12, 0x2000c, T_NAME, T_NAME_TIP, d->u ? d->u->name : "");
		dialog_buttons(h, 63);
		return TRUE;
	}
	if (msg != WM_COMMAND) return FALSE;
	if (LOWORD(wp) == IDOK)
	{
		utf8_buf name, password, paths, mounts;

		utf8_buf_init(&name);
		utf8_buf_init(&password);
		utf8_buf_init(&paths);
		utf8_buf_init(&mounts);
		os_get_dlg_text(h, C_NAME, &name);
		if (d->u)
		{
			utf8_buf_cat_utf8_string(&password, d->u->password);
			include_text(&d->u->includes, &paths, &mounts);
			user_remove(&d->p->users, d->u);
		}
		show_users(d->p, d->window, user_set(&d->p->users, name.buf, password.buf, paths.buf, mounts.buf, 0));
		changed(d->p, d->options);
		utf8_buf_kill(&mounts);
		utf8_buf_kill(&paths);
		utf8_buf_kill(&password);
		utf8_buf_kill(&name);
		EndDialog(h, 1);
	}
	else if (LOWORD(wp) == IDCANCEL) EndDialog(h, 0);
	return FALSE;
}

static INT_PTR CALLBACK include_dialog(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	dialog *d = os_get_window_user_data(h);
	utf8_buf path, mount;

	if (msg == WM_INITDIALOG)
	{
		d = (dialog *)lp;
		dialog_start(d, h, 143);
		dialog_edit(d, C_PATH_TEXT, C_PATH, 12, 0x2000c, T_PATH, T_PATH_TIP, d->i ? d->i->path : "");
		dialog_edit(d, C_MOUNT_TEXT, C_MOUNT, 57, 0xc, T_MOUNT, T_MOUNT_TIP, d->i ? d->i->mount : "");
		dialog_buttons(h, 108);
	}
	else if (msg != WM_COMMAND) return FALSE;
	else if (LOWORD(wp) == IDOK)
	{
		utf8_buf_init(&path);
		utf8_buf_init(&mount);
		os_get_dlg_text(h, C_PATH, &path);
		os_get_dlg_text(h, C_MOUNT, &mount);
		if (d->i) include_remove(&d->u->includes, d->i);
		show_includes(d->window, d->u, include_set(&d->u->includes, path.buf, mount.buf, 0));
		changed(d->p, d->options);
		utf8_buf_kill(&mount);
		utf8_buf_kill(&path);
		EndDialog(h, 1);
		return FALSE;
	}
	else if (LOWORD(wp) == IDCANCEL) { EndDialog(h, 0); return FALSE; }
	else if (LOWORD(wp) != C_PATH || HIWORD(wp) != EN_CHANGE) return FALSE;

	utf8_buf_init(&path);          /* a path is needed */
	os_get_dlg_text(h, C_PATH, &path);
	os_enable_or_disable_dlg_item(h, IDOK, path.len != 0);
	utf8_buf_kill(&path);
	return msg == WM_INITDIALOG;
}

static void open_dialog(dialog d, int title, DLGPROC proc)
{
	os_create_blank_dialog(d.options, "", T(title), 0, 0, 0, 0, proc, &d);
	if (d.tooltip) DestroyWindow(d.tooltip);
}

static void edit_user(page *p, HWND options, HWND w, user *u)
{
	open_dialog((dialog){ .p = p, .options = options, .window = w, .u = u }, u ? T_EDIT_USER : T_ADD_USER, user_dialog);
}

static void edit_include(page *p, HWND options, HWND w, include *i)
{
	user *u = selected(w, C_USERS);
	if (u) open_dialog((dialog){ .p = p, .options = options, .window = w, .u = u, .i = i }, i ? T_EDIT_INCLUDE : T_ADD_INCLUDE, include_dialog);
}

static void remove_user(page *p, HWND options, HWND w)
{
	int at = os_get_listbox_cur_sel(w, C_USERS);
	user *u = selected(w, C_USERS);

	if (!u) return;
	user_remove(&p->users, u);
	show_users(p, w, at);
	changed(p, options);
}

static void remove_include(page *p, HWND options, HWND w)
{
	int at = os_get_listbox_cur_sel(w, C_INCLUDE);
	user *u = selected(w, C_USERS);
	include *i = selected(w, C_INCLUDE);

	if (!u || !i) return;
	include_remove(&u->includes, i);
	show_includes(w, u, at);
	changed(p, options);
}

/* ---- messages from Everything ---- */
void page_add(void *add)
{
	ui_options_add_plugin_page(add, mem_calloc(sizeof(page)), T(T_TITLE));
}

void page_kill(void *data)
{
	page *p = data;
	users_clear(&p->users);
	mem_free(p);
}

void page_load(load_page *l)
{
	page *p = l->user;
	HWND w = l->page, t = l->tooltip;

	users_copy(&p->users, &cfg_users);
	os_create_static(w, C_LICENCE, 0x2410c, T(T_UNLICENSED));
	os_create_button(w, C_LICENCE_BUTTON, WS_GROUP, T(T_REGISTER));
	os_add_tooltip(t, w, C_LICENCE_BUTTON, T(T_REGISTER_TIP));
	os_create_static(w, C_LICENCE_DATE, 0x2410c, "");
	os_create_3state_checkbox(w, C_ENABLE, WS_GROUP, !cfg_enabled ? 0 : server_running() ? 1 : 2, T(T_ENABLE));
	os_create_static(w, C_BIND_TEXT, 0x2010c, T(T_BIND));
	os_create_edit(w, C_BIND, WS_GROUP, cfg_bindings);
	os_create_static(w, C_PORT_TEXT, 0x2010c, T(T_PORT));
	os_create_number_edit(w, C_PORT, WS_GROUP, cfg_port);
	os_create_static(w, C_USERS_TEXT, 0x2010c, T(T_USERS));
	os_create_listbox(w, C_USERS, 0x20501);
	os_create_button(w, C_USER_ADD, WS_GROUP, T(T_USER_ADD));
	os_create_button(w, C_USER_REMOVE, 0, T(T_USER_REMOVE));
	os_create_group_box(w, C_GROUP, T(T_GROUP));
	os_create_static(w, C_PASSWORD_TEXT, 0x2010c, T(T_PASSWORD));
	os_create_password_edit(w, C_PASSWORD, WS_GROUP, "");
	os_create_static(w, C_INCLUDE_TEXT, 0x2010c, T(T_INCLUDE));
	os_create_listbox(w, C_INCLUDE, 0x20501);
	os_create_button(w, C_INCLUDE_ADD, WS_GROUP, T(T_INCLUDE_ADD));
	os_create_button(w, C_INCLUDE_EDIT, 0, T(T_INCLUDE_EDIT));
	os_create_button(w, C_INCLUDE_REMOVE, 0, T(T_INCLUDE_REMOVE));

	static const short TIP[][2] = { { C_ENABLE, T_ENABLE_TIP }, { C_BIND, T_BIND_TIP }, { C_PORT, T_PORT_TIP }, { C_USERS, T_USERS_TIP }, { C_USER_ADD, T_USER_ADD_TIP },
		{ C_USER_REMOVE, T_USER_REMOVE_TIP }, { C_PASSWORD, T_PASSWORD_TIP }, { C_INCLUDE, T_INCLUDE_TIP }, { C_INCLUDE_ADD, T_INCLUDE_ADD_TIP },
		{ C_INCLUDE_EDIT, T_INCLUDE_EDIT_TIP }, { C_INCLUDE_REMOVE, T_INCLUDE_REMOVE_TIP } };
	for (int i = 0; i < (int)(sizeof TIP / sizeof *TIP); i++) os_add_tooltip(t, w, TIP[i][0], T(TIP[i][1]));
	show_users(p, w, 0);
	page_size(w);
}

void page_size(HWND w)
{
	RECT r;

	GetClientRect(w, &r);
	int full = (r.right - r.left) * 96 / os_get_logical_wide(), high = (r.bottom - r.top) * 96 / os_get_logical_high(), wide = full - 2 * MARGIN;
	int label = widest(w, 0, T_BIND, T_PORT, 0) + 6, b = widest(w, BUTTON_WIDE, T_REGISTER, T_CHANGE, T_RENEW) + 24;

	os_set_dlg_rect(w, C_LICENCE, MARGIN, 12, wide - b - 6, 15);
	os_set_dlg_rect(w, C_LICENCE_BUTTON, MARGIN + wide - b, 12, b, 23);
	os_set_dlg_rect(w, C_LICENCE_DATE, MARGIN, 30, wide - b - 6, 15);
	os_set_dlg_rect(w, C_ENABLE, MARGIN, 62, wide, 15);
	os_set_dlg_rect(w, C_BIND_TEXT, MARGIN, 86, label, 15);
	os_set_dlg_rect(w, C_BIND, MARGIN + label, 83, wide - label, 21);
	os_set_dlg_rect(w, C_PORT_TEXT, MARGIN, 113, label, 15);
	os_set_dlg_rect(w, C_PORT, MARGIN + label, 110, 75, 21);
	os_set_dlg_rect(w, C_USERS_TEXT, MARGIN, 140, label, 15);

	b = widest(w, BUTTON_WIDE, T_USER_ADD, T_USER_REMOVE, 0) + 24;
	int half = (high - 254) / 2, rest = high - 24 - half;
	os_set_dlg_rect(w, C_USERS, MARGIN, 158, wide - b - 6, half);
	os_set_dlg_rect(w, C_USER_ADD, MARGIN + wide - b, 158, b, 23);
	os_set_dlg_rect(w, C_USER_REMOVE, MARGIN + wide - b, 187, b, 23);
	os_set_dlg_rect(w, C_GROUP, MARGIN, half + 164, wide, rest - 152);

	int in = full - 48;
	label = widest(w, 0, T_PASSWORD, 0, 0) + 6;
	b = widest(w, BUTTON_WIDE, T_INCLUDE_ADD, T_INCLUDE_EDIT, T_INCLUDE_REMOVE) + 24;
	os_set_dlg_rect(w, C_PASSWORD_TEXT, 24, half + 185, label, 15);
	os_set_dlg_rect(w, C_PASSWORD, 24 + label, half + 182, in - label, 21);
	os_set_dlg_rect(w, C_INCLUDE_TEXT, 24, half + 212, in, 15);
	os_set_dlg_rect(w, C_INCLUDE, 24, half + 230, in - b - 6, rest - 230);
	os_set_dlg_rect(w, C_INCLUDE_ADD, 24 + in - b, half + 230, b, 23);
	os_set_dlg_rect(w, C_INCLUDE_EDIT, 24 + in - b, half + 259, b, 23);
	os_set_dlg_rect(w, C_INCLUDE_REMOVE, 24 + in - b, half + 288, b, 23);
}

/* the questions that come up when the server is turned on; 0 = cancelled */
static int ask_before_enable(HWND w)
{
	static const char *const VOLUMES[] = { "auto_include_fixed_ntfs_volumes", "auto_include_removable_ntfs_volumes", "auto_move_ntfs_volumes", "auto_include_fixed_refs_volumes",
		"auto_include_removable_refs_volumes", "auto_move_refs_volumes", "auto_include_fixed_fat_volumes", "auto_include_removable_fat_volumes", "auto_move_fat_volumes",
		"auto_include_remote_volumes" };
	const int count = sizeof VOLUMES / sizeof *VOLUMES;
	int r, any = 0;

	if (!config_get_int_value("journal"))
	{
		r = ui_task_dialog_show(w, MB_YESNOCANCEL | MB_ICONQUESTION, T(T_TITLE), T(T_JOURNAL), "%s", T(T_JOURNAL_TEXT));
		if (r == IDYES) config_set_int_value("journal", 1);
		else if (r == IDCANCEL) return 0;
	}
	if (config_get_int_value("journal_max_size") < JOURNAL_MIN)
	{
		utf8_buf size, main, text;

		utf8_buf_init(&size);
		utf8_buf_init(&main);
		utf8_buf_init(&text);
		utf8_buf_printf(&size, "%u", JOURNAL_MIN / 1048576);
		localization_substitute1(T_JOURNAL_SIZE, "SIZE_IN_MB", size.buf, &main);
		localization_substitute1(T_JOURNAL_SIZE_TEXT, "SIZE_IN_MB", size.buf, &text);
		r = ui_task_dialog_show(w, MB_YESNOCANCEL | MB_ICONQUESTION, T(T_TITLE), main.buf, "%s", text.buf);
		utf8_buf_kill(&text);
		utf8_buf_kill(&main);
		utf8_buf_kill(&size);
		if (r == IDYES) config_set_int_value("journal_max_size", JOURNAL_MIN);
		else if (r == IDCANCEL) return 0;
	}
	for (int i = 0; i < count; i++) any |= config_get_int_value(VOLUMES[i]);
	if (any)
	{
		r = ui_task_dialog_show(w, MB_YESNOCANCEL | MB_ICONQUESTION, T(T_TITLE), T(T_VOLUMES), "%s", T(T_VOLUMES_TEXT));
		if (r == IDYES) for (int i = 0; i < count; i++) config_set_int_value(VOLUMES[i], 0);
		else if (r == IDCANCEL) return 0;
	}
	return 1;
}

void page_save(save_page *s)
{
	page *p = s->user;
	HWND w = s->page;
	UINT check = IsDlgButtonChecked(w, C_ENABLE);
	utf8_buf error;

	if (check == 2) return;                 /* enabled but not running, and the user did not touch it */
	utf8_buf_init(&error);
	if (!cfg_enabled && check && !ask_before_enable(w)) { check = 0; s->keep_apply = 1; }
	cfg_enabled = check == 1;
	cfg_bindings = text_of(w, C_BIND, cfg_bindings);
	cfg_port = GetDlgItemInt(w, C_PORT, 0, FALSE);
	users_copy(&cfg_users, &p->users);
	if (!server_apply(&error))
	{
		ui_task_dialog_show(w, MB_ICONERROR, T(T_TITLE), T(T_FAILED), "%s", error.buf);
		s->keep_apply = 1;
	}
	utf8_buf_kill(&error);
}

static void command(page *p, HWND options, HWND w, int id, int code)
{
	switch (id)
	{
		case C_ENABLE: enable_controls(w); changed(p, options); break;
		case C_BIND: case C_PORT: if (code == EN_CHANGE) changed(p, options); break;
		case C_USERS:
			if (code == LBN_DBLCLK && selected(w, C_USERS)) edit_user(p, options, w, selected(w, C_USERS));
			else if (code == LBN_SELCHANGE) show_user(p, w);
			break;
		case C_USER_ADD: edit_user(p, options, w, 0); break;
		case C_USER_REMOVE: remove_user(p, options, w); break;
		case C_PASSWORD:
			if (code == EN_CHANGE)
			{
				user *u = selected(w, C_USERS);
				if (u) { u->password = text_of(w, C_PASSWORD, u->password); u->password_len = utf8_string_get_length_in_bytes(u->password); }
				changed(p, options);
			}
			break;
		case C_INCLUDE:
			if (code == LBN_DBLCLK) edit_include(p, options, w, selected(w, C_INCLUDE));
			else if (code == LBN_SELCHANGE) enable_controls(w);
			break;
		case C_INCLUDE_ADD: edit_include(p, options, w, 0); break;
		case C_INCLUDE_EDIT: edit_include(p, options, w, selected(w, C_INCLUDE)); break;
		case C_INCLUDE_REMOVE: remove_include(p, options, w); break;
		case C_LICENCE_BUTTON: os_open_url(options, BUY_URL); break;
	}
}

void page_message(page_proc *m)
{
	page *p = m->user;
	HWND w = m->page;

	if (m->msg == WM_COMMAND) command(p, m->options, w, LOWORD(m->wp), HIWORD(m->wp));
	else if (m->msg == WM_VKEYTOITEM)
	{
		int list = GetDlgCtrlID((HWND)m->lp), key = LOWORD(m->wp);

		m->handled = 1;
		m->result = -2;                     /* -2 = done here, -1 = the list handles the key */
		if (list == C_USERS && key == VK_DELETE) remove_user(p, m->options, w);
		else if (list == C_USERS && key == VK_F2) { if (selected(w, C_USERS)) edit_user(p, m->options, w, selected(w, C_USERS)); }
		else if (list == C_INCLUDE && key == VK_DELETE) remove_include(p, m->options, w);
		else if (list == C_INCLUDE && key == VK_F2) edit_include(p, m->options, w, selected(w, C_INCLUDE));
		else m->result = -1;
	}
}
