/* Everything Server: lets other computers use the index of this one. Entry point and settings of the plug-in. */
#include "host.h"

#define X(type, name, args) type (WINAPI *name) args;
HOST_FUNCTIONS(X)
#undef X

int cfg_enabled, cfg_port = 14630, cfg_cache_timeout = 60000, cfg_max_snapshots = 8;
char *cfg_bindings, *cfg_organization, *cfg_key;
user_list cfg_users;

int host_init(void *(WINAPI *get)(const char *name))
{
#define X(type, name, args) if ((*(void **)&name = get(#name)) == 0) return 0;
	HOST_FUNCTIONS(X)
#undef X
	if (version_get_build() >= 1408) return 1;
	MessageBoxA(0, "The Everything Server plugin requires Everything 1.5.0.1408a or later", "Everything Server", MB_ICONERROR);
	return 0;
}

static void load(void *settings)
{
	static const char *const KEY[4] = { "users", "password", "include_only_path", "include_only_mount" };
	char *list[4];

	cfg_enabled = plugin_get_setting_int(settings, "enabled", cfg_enabled);
	cfg_port = plugin_get_setting_int(settings, "port", cfg_port);
	cfg_bindings = plugin_get_setting_string(settings, "bindings", cfg_bindings);
	cfg_cache_timeout = plugin_get_setting_int(settings, "index_snapshot_cache_timeout", cfg_cache_timeout);
	cfg_max_snapshots = plugin_get_setting_int(settings, "index_snapshot_max_count", cfg_max_snapshots);
	for (int i = 0; i < 4; i++) list[i] = plugin_get_setting_string(settings, KEY[i], 0);
	users_parse(&cfg_users, list[0], list[1], list[2], list[3]);
	for (int i = 0; i < 4; i++) mem_free(list[i]);
	cfg_organization = plugin_get_setting_string(settings, "organization", cfg_organization);
	cfg_key = plugin_get_setting_string(settings, "key", cfg_key);
}

static void save(void *stream)
{
	plugin_set_setting_int(stream, "enabled", cfg_enabled);
	plugin_set_setting_int(stream, "port", cfg_port);
	plugin_set_setting_string(stream, "bindings", cfg_bindings);
	plugin_set_setting_int(stream, "index_snapshot_cache_timeout", cfg_cache_timeout);
	plugin_set_setting_int(stream, "index_snapshot_max_count", cfg_max_snapshots);
	users_save(stream, &cfg_users);
	plugin_set_setting_string(stream, "organization", cfg_organization);
	plugin_set_setting_string(stream, "key", cfg_key);
}

__declspec(dllexport) void *WINAPI everything_plugin_proc(DWORD msg, void *data)
{
	switch (msg)
	{
		case PM_INIT:
			if (!host_init(data)) return 0;
			cfg_bindings = utf8_string_alloc_utf8_string("");
			cfg_organization = utf8_string_alloc_utf8_string("");
			cfg_key = utf8_string_alloc_utf8_string("");
			break;
		case PM_GET_PLUGIN_VERSION: break;
		case PM_GET_NAME: return (void *)localization_get_string(0x960);
		case PM_GET_DESCRIPTION: return (void *)localization_get_string(0x961);
		case PM_GET_AUTHOR: return "voidtools";
		case PM_GET_VERSION: return "1.0.4.5";
		case PM_GET_LINK: return (void *)localization_get_string(0x962);
		case PM_START: load(data); server_apply(0); break;
		case PM_STOP: server_stop(); break;
		case PM_KILL:
			users_clear(&cfg_users);
			mem_free(cfg_key);
			mem_free(cfg_organization);
			mem_free(cfg_bindings);
			break;
		case PM_ADD_OPTIONS_PAGES: page_add(data); break;
		case PM_LOAD_OPTIONS_PAGE: page_load(data); break;
		case PM_SAVE_OPTIONS_PAGE: page_save(data); break;
		case PM_GET_OPTIONS_PAGE_MINMAX: ((minmax_page *)data)->wide = 200; ((minmax_page *)data)->high = 416; break;
		case PM_SIZE_OPTIONS_PAGE: page_size(((size_page *)data)->page); break;
		case PM_OPTIONS_PAGE_PROC: page_message(data); break;
		case PM_KILL_OPTIONS_PAGE: page_kill(data); break;
		case PM_SAVE_SETTINGS: save(data); break;
		default: return 0;
	}
	return (void *)1;
}
