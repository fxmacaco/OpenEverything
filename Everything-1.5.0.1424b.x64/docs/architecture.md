# Architecture Guide

How the program is put together: what happens at start, which threads exist, and what each file in `src/` does.

The code keeps the names and comments it was written with, in Portuguese. Function addresses in the comments, such as `FUN_0044e5a0` or `14018ff40`, point to the matching routine in the original executables.

## 1. What Is in This Folder

`src/` has only the code of this version. There are no switches to choose another one. Files ending in `15` hold what 1.4 does not have. The installer package of this version is built from the same source, copied in its own folder, so the two programs are the same byte for byte, as in the originals.

A few names remain from the time when the versions shared one tree: `EV_VER` in `src/app.h`, and functions ending in `14` or `15`.

The program does not link the C runtime library of the compiler. `src/rt.c` has the entry helpers, memory, strings and the 64-bit arithmetic x86 needs. A few functions come from `msvcrt.dll`, which is part of Windows.

## 2. Start Sequence

`entry()` calls `corre()`, both in `src/main.c`:

1. Reads the command line.
2. Runs `-create-file-list` and ends, if it was asked for.
3. Runs the setup wizard, installation and uninstallation, if asked for.
4. Runs as a service with `-svc`.
5. Finds the settings file and loads the language.
6. Applies the installation switches and ends, if there are any.
7. Shows the help window and ends, for `-?` or an unknown switch.
8. Creates the mutex `EVERYTHING_MUTEX`. If it exists, sends the command line to the running program and ends.
9. Loads bookmarks, filters and histories, and creates the tray icon and the hotkeys.
10. Loads the index from disk or starts building it.
11. Starts the plug-ins and the IPC pipe.
12. Runs the message loop. At the end, saves the index, the histories and the settings.

## 3. Threads

| Thread | Work |
|---|---|
| Interface | Windows, searches started by typing, IPC, ETP client |
| Index | Builds the index from volumes, folders and lists |
| Watchers | Wait for changes in folders and in the USN journal |
| Search | Up to 11, or the number of processors less one. Split a search or a sort in blocks |
| Plug-ins | One thread for the network of all plug-ins. What touches the index runs on the interface thread |
| IPC pipe | Reads and writes the pipe. The commands run on the interface thread |

The index is changed only on the interface thread, so windows never see a half-made list.

## 4. From a Key to the List

```text
key typed
  └─ text.c   options of the window, filter macro
      └─ query.c   text → tree of terms
          ├─ regex.c / regex15.h   expressions
          ├─ prop15.h, cont15.h    values read from the file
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
| `query.c`, `nomes15.h` | Search parser and evaluator |
| `regex.c`, `regex15.h` | Regular expressions, and their extended syntax |
| `index.c` | Building, saving and loading the index, live changes |
| `servico.c`, `servico.h` | NTFS reader, USN journal, service and its pipe |
| `bz2.c` | bzip2 decompressor |
| `main.c`, `sw15.h` | Command line, start and end |

### Settings, texts and system

| File | Role |
|---|---|
| `ini.c` | `Everything.ini` and the CSV lists |
| `lang.c` | Built-in English and `Everything.lng` |
| `registro.c` | Debug log and console |
| `assoc.c` | Folder menu, shortcuts, `ES:` protocol, `.efu` association, start with Windows |
| `install.c` | `-install` and `-uninstall`, `-setup` and `-unsetup` |
| `wizard.c`, `wizard.h` | Setup wizard |

### Windows

| File | Role |
|---|---|
| `ui.c` | Main window, list, menus, tray, hotkeys |
| `text.c` | Column text, search execution, export |
| `options.c`, `op15.h` | Options, 22 pages |
| `dialogs.c`, `dialogos.c`, `dlg.h`, `dlg15.h` | About, help, filters, bookmarks and other dialogs |
| `busca.c`, `adv15.h` | Advanced search and search history |
| `editor.c` | File list editor |
| `renomear.c`, `ren15.h` | Multi-file rename, advanced move and copy, and the presets of the rename window |
| `comandos.c` | Commands typed in the search box |

### Network

| File | Role |
|---|---|
| `net.h` | Declarations shared with the ETP client |
| `etpcli.c`, `etpcli.h` | ETP client |
| `ipc.c` | Window messages of the Everything SDK |
| `ipc3.c` | The pipe used by `es.exe` 1.1 and by SDK 3 |

### What 1.4 does not have

| File | Role |
|---|---|
| `abas15.h`, `sessao15.h`, `nav15.h` | Tabs, sessions, back and forward |
| `barras15.h`, `tema15.h`, `menuescuro15.h` | Owned menus and bars, light and dark theme |
| `menus15.h`, `ctx15.h`, `cab15.h`, `cmd15.h` | Menus, context menus, header menu, commands |
| `plug15.c`, `plug15.h` | Loads the plug-ins and gives them the 234 functions of the original |
| `plugop15.h`, `plugsrv15.h` | Options page of the plug-ins, index copy sent by Everything Server |
| `paineis15.h` | Folders, filters and bookmarks sidebars, find bar |
| `palavra15.h`, `salto15.h`, `selec15.h` | Complete word, jump to, find and select |
| `prop15.h`, `pxfmt15.h`, `cont15.h` | Property values, their text, file contents |
| `fun15.h`, `fun15b.h`, `novos15.h`, `modvis15.h`, `vista15.h` | Search functions of 1.5, new results, terms that change the window |
| `forma15.h`, `fnum15.h`, `ftex15.h`, `fval15.h`, `colt15.h` | Column formulas |
| `sint15.h` | Terms and functions added to the parser |
| `premac15.h`, `formato15.h` | Search preprocessor, title and status bar formats |
| `omissao15.h`, `orgcol15.h`, `tempo15.h`, `info15.h` | Omit results, organize columns, set file time, information windows |

### Tables taken from the original

| File | Contents |
|---|---|
| `en15.c` | English texts |
| `tab14.c`, `tab15.c`, `tab.h`, `tecl15.h` | Settings, commands, shortcut keys |
| `op15t.h`, `estica15.h`, `dica15t.h`, `adv15t.h` | Layout, resizing and tooltips of the dialogs |
| `dicas.h` | Tooltips of the options |
| `dobra15.h`, `pesos15.h`, `tabtex15.h` | Character folding and sort weights |
| `cw15t.h`, `funp15.h` | Names of the search functions |
| `ent15.h` | Names of the HTML characters accepted in the search |
| `prop15t.h`, `propx15.h`, `alin15.h` | Properties, their types and alignment |
| `falta15.h` | Texts that 1.5 leaves empty |
