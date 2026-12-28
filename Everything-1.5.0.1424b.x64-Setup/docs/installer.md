# Installer Guide

The setup program is written for this project, in `installer/`. As in the original, it is a small program that extracts the files and opens the wizard of `Everything.exe`.

> [!WARNING]
> Installing closes a running Everything, stops its service and writes over its registry keys. Use the Windows Sandbox or a virtual machine to try it.

## 1. How It Installs

| Part | Where |
|---|---|
| Wizard | Inside `Everything.exe -setup` (`src/wizard.c`) |
| Setup program | Extracts to a temporary folder and runs `Everything.exe -setup` |
| Uninstall | `Everything.exe -unsetup` |

## 2. Silent Installation

```powershell
.\OpenEverything-1.5.0.1424b.x64-Setup.exe /S /D=C:\Tools\Everything
```

| Switch | Effect |
|---|---|
| `/S` | No windows |
| `/D=FOLDER` | Destination. Must be the last switch, without quotes |

The installer needs administrator rights.

## 3. Switches of `Everything.exe`

| Switch | Effect |
|---|---|
| `-install FOLDER` | Copies the program and registers it |
| `-install-options "LIST"` | Switches run by the installed copy at the end |
| `-uninstall FOLDER` | Removes files, service, shortcuts and registry keys |
| `-uninstall-user` | Removes what belongs to the current user |
| `-setup`, `-setup-location FOLDER`, `-silent` | Setup wizard |
| `-unsetup` | Uninstall wizard |

The items that can be turned on and off one by one, such as `-install-desktop-shortcut`, are in [Command Line](command-line.md#5-system-integration).

## 4. What Is Written

### Files

`Everything.exe`, `Everything.lng`. Default folder: `Everything` inside Program Files.

### Registry

| Key | Contents |
|---|---|
| `HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\Everything` | Entry of **Installed apps** |
| `HKLM\Software\voidtools\Everything` | Installation folder |
| `HKCU\Software\voidtools\Everything` | Installation folder |
| `…\Software\Microsoft\Windows\CurrentVersion\Run` | Start with Windows, if chosen |
| `…\Software\Classes\Folder\shell` and `Directory\background\shell` | Folder menu, if chosen |
| `…\Software\Classes\ES` | `ES:` links, if chosen |
| `…\Software\Classes\.efu` and `Everything.FileList` | File lists, if chosen |

> [!NOTE]
> The entry in **Installed apps** has the name and the publisher of the original, "voidtools". The program is not signed.

### Service

Name `Everything`, automatic start, running `Everything.exe -svc`. It exists only if the service option was chosen.

### Removal

The uninstaller deletes the program, its settings, lists and index, the service, the shortcuts and the keys above. It also cleans the data folders of the other user profiles. The `Everything` folders in `%APPDATA%` and `%LOCALAPPDATA%` stay, empty, as with the original. Files it does not know are left, and so is the folder if it is not empty.

## 5. Package Format

The setup program holds its files in the resource `RCDATA` 107:

| Field | Size |
|---|---:|
| Signature `EVP1` | 4 |
| Number of files | 4 |
| For each file: length of the name, size, packed size | 12 |
| Name, then the bzip2 data | |
