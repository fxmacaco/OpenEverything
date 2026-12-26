# Setup & Quick Start Guide

> **Important:** this program answers to the same names as the original Everything. If you already use Everything, follow section 2 and do not install.

## 1. Which Package to Use

| Package in `build/packages/` | Use it for |
|---|---|
| `OpenEverything-1.5.0.1424b.x64.zip` | Trying it without installing anything |
| `OpenEverything-1.5.0.1424b.x64-Setup.exe` | Installing 1.5 on a 64-bit Windows |
| `OpenEverything-1.4.1.1032.x86.zip` | Portable 1.4, a 32-bit program |
| `OpenEverything-1.4.1.1032.x86-Setup.exe` | Installing 1.4 |
| `OpenEverything-1.4.1.1032.x86.Lite-Setup.exe` | 1.4 without IPC, HTTP and ETP servers |

The packages are created by `python build.py`. The repository contains no binaries.

## 2. Portable Use, Next to an Existing Everything

### Step 1 — Extract to a new folder

Use a folder that no other Everything uses.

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

## 3. Installing

> [!WARNING]
> The setup closes a running Everything, stops its service and writes to the same registry keys and shortcuts. Test it first in the Windows Sandbox or in a virtual machine.

Run the setup and follow the pages. The choices are the ones of the original: language, folder, where settings are stored, how volumes are read (service, administrator or neither), shortcuts and associations. For unattended installs see [Installer](installer.md#2-silent-installation).

The programs have no digital signature. SmartScreen may warn before running them.

## 4. Where the Files Go

| File | Settings in the program folder | Settings per user (`app_data=1`) |
|---|---|---|
| `Everything.ini` | program folder | `%APPDATA%\Everything` |
| `Filters.csv`, `Bookmarks.csv`, `Search History.csv`, `Run History.csv` | program folder | `%APPDATA%\Everything` |
| `Session.json`, `Omit Results.csv` (1.5) | program folder | `%APPDATA%\Everything` |
| `Everything.db` | program folder | `%LOCALAPPDATA%\Everything` |

With `-config FILE`, all of them go to the folder of `FILE`. With `-instance NAME`, the instance name is added to the file names, as in `Everything-NAME.ini`.

## 5. Uninstalling

- **Portable:** close the program and delete its folder.
- **Installed:** use **Settings > Apps**, or run `Uninstall.exe` (1.4) or `Everything.exe -unsetup` (1.5) from the installation folder.

The uninstaller removes the index of every user profile on the computer, as the original does.
