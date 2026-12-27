# Plug-ins & IPC Guide

How this version is extended, and how other programs and other computers reach the index.

| Interface | Where it is |
|---|---|
| Plug-ins | `src/plug15.c`, `src/plugop15.h`, `src/plugsrv15.h` |
| Pipe, used by `es.exe` 1.1 and by SDK 3 | `src/ipc3.c` |
| Window messages (Everything SDK 2) | `src/ipc.c` |
| ETP client | `src/etpcli.c` |

## 1. Loading a Plug-in

A plug-in is a DLL in the `Plugins` folder beside `Everything.exe`. If that folder does not exist, `Everything 1.5a\Plugins` inside Program Files is used, as in the original.

A DLL is loaded only if one of these is true:

- It is signed with one of the two voidtools certificates that the original accepts.
- Its name is in the list of the administrator: the value `AllowedPlugins` of `HKLM\Software\voidtools\Everything`, or the policy `plugins_allowed_list` of `HKLM\Software\Policies\voidtools\Everything`. Names are separated by `;`.

> [!IMPORTANT]
> The plug-ins built in `extras/` are not signed, so they need the second way. A plug-in runs inside the program, with its rights. Allow only the ones you built or trust.

### Step 1 — Build and copy

```powershell
python ..\extras\http-server\build.py
New-Item -ItemType Directory -Force build\Plugins
Copy-Item ..\extras\http-server\build\http_server64.dll build\Plugins
```

### Step 2 — Allow it, as administrator

```powershell
.\build\Everything.exe -add-allowed-plugins http_server64.dll
```

`-remove-allowed-plugins` takes it off the list. Both write to `HKLM\Software\voidtools\Everything`, the same key an installed original reads.

### Step 3 — Start the program and open **Tools > Options > Plug-ins**

The page lists each DLL and turns it on or off. Each plug-in adds its own page to the tree.

Settings of the plug-ins are in `Plugins.ini`, in the folder of `Everything.ini`, with one section per DLL. `allow_plugins=0` in the settings turns all of them off.

## 2. The Three Plug-ins

| Plug-in | Default port | Source |
|---|---:|---|
| [HTTP Server](../../extras/http-server/README.md) 1.0.5.6 | 80 | Official, MIT |
| [ETP/FTP Server](../../extras/etp-server/README.md) 1.0.2.5 | 21 | Official, MIT |
| [Everything Server](../../extras/everything-server/README.md), after 1.0.4.5 | 14630 | Written for this project |

> [!WARNING]
> HTTP and ETP/FTP send everything without encryption, and show every indexed name to anyone who can reach the port. Set a user name and a password, and restrict the address with `bindings`.

## 3. What a Plug-in Sees

The DLL exports `everything_plugin_proc(message, data)`. The first message brings a function that returns other functions by name. There are 234 names, in groups: text buffers, UTF-8 strings, files, settings, threads and timers, network, index and searches, windows and controls. The table is at the end of `src/plug15.c`.

| Message | Meaning |
|---:|---|
| 1 | Start: brings the function that finds the others. 0 refuses to load |
| 3, 6 | Name and version, for the list of plug-ins |
| 8 | Start working, with the settings read from `Plugins.ini` |
| 9, 11, 10 | Stop, uninstall and unload. Sent only when the plug-in is removed |
| 12 | Add pages to the options |
| 19 | Write the settings |

The searches of a plug-in run on the interface thread and answer with an event.

## 4. ETP Client

**Tools > Connect to ETP Server**, or `-connect`, shows the index of another computer in the window. It is written in `src/etpcli.c` with asynchronous sockets, on the interface thread.

## 5. The Pipe

Name: `\\.\PIPE\Everything IPC`, with ` (NAME)` for an instance. It answers programs of the same Windows session. The policy `ipc_pipe_server_allow_any_session` allows the others. The settings `ipc` and `ipc_pipe` turn it off.

Each message is `{u32 code, u32 size}` followed by the data. A long answer comes in parts of up to 65,528 bytes: code 100 means that there is more, and 200 is the last one. Codes from 400 are errors.

| Command | Action |
|---:|---|
| 0 to 5 | Version of the pipe and of the program, platform |
| 6, 9 to 13, 25 to 27 | Find a property by name, and what is known about it |
| 7, 22, 23 | Search, read results, sort again |
| 8 | Whether the index is loaded |
| 14, 24 | Whether the results changed, wait for a change |
| 15 to 17 | Read, set and add to the run count |
| 18 to 21 | Folder size, attributes and files of a folder, from the index |
| 28, 29 | Read the index journal |

[`es.exe`](../../extras/es/README.md) is the simplest way to use it:

```powershell
..\extras\es\build\es.exe -instance OPEN ext:pdf -sort size -n 10
```

## 6. Window Messages

Programs written for the Everything SDK send messages to the window class `EVERYTHING_TASKBAR_NOTIFICATION`, or `EVERYTHING_TASKBAR_NOTIFICATION_(NAME)` for an instance.

### Searches: `WM_COPYDATA`

| `dwData` | Meaning |
|---|---|
| 1, 2 | `QUERY`, ANSI and Unicode |
| 17, 18 | `QUERY2`, with choice of columns and sort |
| 19, 20 | Read the run count of a file |
| 21, 22 | Set the run count |
| 23, 24 | Add one to the run count |

The answer comes back in another `WM_COPYDATA`, to the window named in the request.

### State: `WM_USER`

| `wParam` | Answer |
|---|---|
| 0 to 3 | Version: 1.5.0.1424 |
| 4 | Closes the program |
| 5 | Platform: 2, for x64 |
| 100 to 105 | Remove a shortcut or an association |
| 200 to 205 | Create it |
| 300 to 306 | Whether it exists |
| 401, 402 | Index ready, index being built |
| 403, 404 | Running as administrator, settings per user |
| 405, 406 | Rebuilds the index, reads the folders again |
| 407, 408, 409 | Saves the index, saves the run history, clears the run history |
| 410, 411 | Whether a sort is fast, whether a property is indexed |

> [!WARNING]
> The codes 100 to 105, 200 to 205 and 4 act at once, without asking. Do not send them to try them.

A program running with fewer rights than Everything cannot send it these messages. Windows blocks them.
