# Installer Guide

The setup program is written for this project, in `installer/`. The original uses NSIS. The one here shows the same pages, accepts the same switches and runs the same commands in the same order.

> [!WARNING]
> Installing closes a running Everything, stops its service and writes over its registry keys. Use the Windows Sandbox or a virtual machine to try it.

## 1. How It Installs

| Part | Where |
|---|---|
| Wizard | Inside the setup program (`installer/assist14.c`), in 49 languages |
| Setup program | Extracts to a temporary folder and runs `Everything.exe -install` |
| Uninstall | `Uninstall.exe` |

## 2. Silent Installation

```powershell
.\OpenEverything-1.4.1.1032.x86.Lite-Setup.exe /S /D=C:\Tools\Everything
```

| Switch | Effect |
|---|---|
| `/S` | No windows |
| `/D=FOLDER` | Destination. Must be the last switch, without quotes |
| `-install-options "LIST"` | More switches for the installed program |

The installer needs administrator rights.

## 3. Switches of `Everything.exe`

| Switch | Effect |
|---|---|
| `-install FOLDER` | Copies the program and registers it |
| `-install-options "LIST"` | Switches run by the installed copy at the end |
| `-uninstall FOLDER` | Removes files, service, shortcuts and registry keys |
| `-uninstall-user` | Removes what belongs to the current user |

The items that can be turned on and off one by one, such as `-install-desktop-shortcut`, are in [Command Line](command-line.md#5-system-integration).

## 4. What Is Written

### Files

`Everything.exe`, `Everything.lng`, `Changes.txt` and `Uninstall.exe`. Default folder: `Everything` inside Program Files.

### Registry

| Key | Contents |
|---|---|
| `HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\Everything` | Entry of **Installed apps** |
| `HKLM\Software\voidtools\Everything` | Installation folder |
| `…\Software\Microsoft\Windows\CurrentVersion\Run` | Start with Windows, if chosen |
| `…\Software\Classes\Folder\shell` and `Directory\background\shell` | Folder menu, if chosen |
| `…\Software\Classes\ES` | `ES:` links, if chosen |
| `…\Software\Classes\.efu` and `Everything.FileList` | File lists, if chosen |

> [!NOTE]
> The entry in **Installed apps** has the name and the publisher of the original, "voidtools". The program is not signed.

### Service

Name `Everything`, automatic start, running `Everything.exe -svc`. It exists only if the service option was chosen.

### Removal

The uninstaller deletes the program, its settings, lists and index, the service, the shortcuts and the keys above. It also cleans the data folders of the other user profiles. Files it does not know are left, and so is the folder if it is not empty.

## 5. Package Format

The setup program holds its files in the resource `RCDATA` 107:

| Field | Size |
|---|---:|
| Signature `EVP1` | 4 |
| Number of files | 4 |
| For each file: length of the name, size, packed size | 12 |
| Name, then the bzip2 data | |

`Uninstall.exe` is the same program without that resource. When it finds no package, it uninstalls. It copies itself to the temporary folder first, so that its own file can be deleted.

Resource 108 has the wizard texts and dialog templates (`installer/idiomas14.bin`), and 109 the side image.
