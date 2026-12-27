# Setup & Quick Start Guide

> **Important:** this program answers to the same names as the original Everything. If you already use Everything, follow section 1 and do not install.

The repository contains no binaries. Run `python build.py` first, as explained in [Build](build.md).

## 1. Trying It Without Installing, Next to an Existing Everything

### Step 1 — Copy the program to a new folder

Copy `Everything.exe` and `Everything.lng` from `build/` to a folder that no other Everything uses.

> [!WARNING]
> `Everything.db` has a different format from the original. If both programs share a folder, this one cannot read the original index and replaces the file when it closes.

### Step 2 — Start with its own instance name

```powershell
.\Everything.exe -instance OPEN -config "$PWD\open.ini"
```

- `-instance OPEN` gives the window classes and the mutex their own names, so a running Everything is not touched.
- `-config` puts the settings, lists and index in the folder of that file.

### Step 3 — Choose what to index

By default the program includes the fixed NTFS volumes. Reading a volume directly needs administrator rights or the service. Without them the volume is skipped, and the list stays empty.

To index only some folders without administrator rights, open **Tools > Options > Indexes > Folders** and add them.

## 2. Installing

> [!WARNING]
> The setup closes a running Everything, stops its service and writes to the same registry keys and shortcuts. Test it first in the Windows Sandbox or in a virtual machine.

Run `build/OpenEverything-1.5.0.1424b.x64-Setup.exe` and follow the pages. The choices are the ones of the original: language, folder, where settings are stored, how volumes are read (service, administrator or neither), shortcuts and associations. For unattended installs see [Installer](installer.md#2-silent-installation).

The program has no digital signature. SmartScreen may warn before running it.

## 3. Where the Files Go

| File | Settings in the program folder | Settings per user (`app_data=1`) |
|---|---|---|
| `Everything.ini` | program folder | `%APPDATA%\Everything` |
| `Filters.csv`, `Bookmarks.csv`, `Search History.csv`, `Run History.csv` | program folder | `%APPDATA%\Everything` |
| `Session.json`, `Omit Results.csv`, `Plugins.ini` | program folder | `%APPDATA%\Everything` |
| `Everything.db` | program folder | `%LOCALAPPDATA%\Everything` |

With `-config FILE`, all of them go to the folder of `FILE`. With `-instance NAME`, the instance name is added to the file names, as in `Everything-NAME.ini`.

## 4. Removing

Use **Settings > Apps**, or run `Everything.exe -unsetup` from the installation folder.

The uninstaller removes the index of every user profile on the computer, as the original does.
