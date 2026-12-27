# Architecture Guide

How the program is put together: what happens at start, which threads exist, and what each file in `src/` does.

The code keeps the names and comments it was written with, in Portuguese. Function addresses in the comments, such as `FUN_0044e5a0` or `14018ff40`, point to the matching routine in the original executables.

## 1. What Is in This Folder

`src/` has only the code of this version. There are no switches to choose another one. The installer package of this version is built from the same source, copied in its own folder, so the two programs are the same byte for byte, as in the originals.

A few names remain from the time when the versions shared one tree: `EV_VER` in `src/app.h`, and functions ending in `14` or `15`.

The program does not link the C runtime library of the compiler. `src/rt.c` has the entry helpers, memory, strings and the 64-bit arithmetic x86 needs. A few functions come from `msvcrt.dll`, which is part of Windows.

## 2. Start Sequence

`entry()` calls `corre()`, both in `src/main.c`:

1. Reads the command line.
2. Runs `-create-file-list` and ends, if it was asked for.
3. Runs installation and uninstallation, if asked for.
4. Runs as a service with `-svc`.
5. Finds the settings file and loads the language.
6. Applies the installation switches and ends, if there are any.
7. Shows the help window and ends, for `-?` or an unknown switch.
8. Creates the mutex `EVERYTHING_MUTEX`. If it exists, sends the command line to the running program and ends.
9. Loads bookmarks, filters and histories, and creates the tray icon and the hotkeys.
10. Loads the index from disk or starts building it.
11. Starts the HTTP and ETP servers, if they are on.
12. Runs the message loop. At the end, saves the index, the histories and the settings.

## 3. Threads

| Thread | Work |
|---|---|
| Interface | Windows, searches started by typing, IPC, ETP client |
| Index | Builds the index from volumes, folders and lists |
| Watchers | Wait for changes in folders and in the USN journal |
| Search | Up to 11, or the number of processors less one. Split a search or a sort in blocks |
| Servers | Accept HTTP and ETP connections. The search itself runs on the interface thread |

The index is changed only on the interface thread, so windows never see a half-made list.

## 4. From a Key to the List

```text
key typed
  └─ text.c   options of the window, filter macro
      └─ query.c   text → tree of terms
          ├─ regex.c   expressions
          └─ db.c     items checked in parallel blocks, then sorted
              └─ ui.c    list drawn, only the visible rows
```

## 5. Source Files

### Core

| File | Role |
|---|---|
| `rt.c`, `rt.h` | Minimal runtime: memory, strings, text buffers, UTF-8, 64-bit arithmetic |
| `app.h` | Declarations shared by every file |
| `db.c`, `db.h` | Items, character folding, ordering, folder sizes, folder scan |
| `query.c` | Search parser and evaluator |
| `regex.c` | Regular expressions |
| `index.c` | Building, saving and loading the index, live changes |
| `servico.c`, `servico.h` | NTFS reader, USN journal, service and its pipe |
| `bz2.c` | bzip2 decompressor |
| `main.c` | Command line, start and end |

### Settings, texts and system

| File | Role |
|---|---|
| `ini.c` | `Everything.ini` and the CSV lists |
| `lang.c` | Built-in English and `Everything.lng` |
| `registro.c` | Debug log and console |
| `assoc.c` | Folder menu, shortcuts, `ES:` protocol, `.efu` association, start with Windows |
| `install.c` | `-install` and `-uninstall` |
| `wizard.h` | Declarations only, the wizard is of 1.5 |

### Windows

| File | Role |
|---|---|
| `ui.c` | Main window, list, menus, tray, hotkeys |
| `text.c` | Column text, search execution, export |
| `options.c` | Options, 18 pages |
| `dialogs.c`, `dialogos.c`, `dlg.h` | About, help, filters, bookmarks and other dialogs |
| `busca.c` | Advanced search and search history |
| `editor.c` | File list editor |
| `renomear.c` | Multi-file rename, advanced move and copy, and the presets of the rename window |
| `comandos.c` | Commands typed in the search box |

### Network

| File | Role |
|---|---|
| `net.c`, `net.h` | HTTP and ETP/FTP servers |
| `etpcli.c`, `etpcli.h` | ETP client |
| `ipc.c` | Window messages of the Everything SDK |

### Shared with 1.5

| File | Role |
|---|---|
| `sint15.h` | Names used by the parser, most of them for 1.5 |

### Tables taken from the original

| File | Contents |
|---|---|
| `en14.c` | English texts |
| `tab14.c`, `tab.h` | Settings, commands, shortcut keys |
| `dicas.h` | Tooltips of the options |
| `dobra14.h` | Character folding and sort weights |
| `ent15.h` | Names of the HTML characters accepted in the search |
