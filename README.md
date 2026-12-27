<h1 align="center">Open Everything</h1>

<p align="center">
  <img src="https://img.shields.io/badge/C-GNU11-3f3f46?style=for-the-badge&logo=c&logoColor=ffffff&labelColor=09090b" alt="C GNU11" />
  <img src="https://img.shields.io/badge/GCC-16.2_WinLibs-52525b?style=for-the-badge&logo=gnu&logoColor=ffffff&labelColor=09090b" alt="GCC 16.2 WinLibs" />
  <img src="https://img.shields.io/badge/Python-3.13-3f3f46?style=for-the-badge&logo=python&logoColor=ffffff&labelColor=09090b" alt="Python 3.13" />
  <a href="LICENSE">
    <img src="https://img.shields.io/badge/License-MIT-18181b?style=for-the-badge&labelColor=09090b" alt="MIT License" />
  </a>
</p>

<p align="center">
  <img src="assets/fx.webp" alt="fx" height="150" />
</p>

**Open Everything: the voidtools Everything file search, but open source.**

Everything is a Windows program that finds files by name as you type. This repository is a reconstruction of five of its Windows packages, in plain C, written from the analysis of the original executables. It has its own index, search parser, regex engine, NTFS reader, service, servers, windows and installers.

- **Five packages, five folders:** each one has its own source, its own build script and its own documents. None uses anything from the others.
- **The extras too:** plug-ins, command line interface, SDK, languages, help and image viewer, in [`extras/`](extras/README.md).
- **No runtime and no libraries:** GCC and Python are enough to build. The programs import only DLLs that come with Windows.
- **Checked against the originals while both were running:** searches, sorting, menus, options, screens, installers, plug-ins and the service. Each folder has its own `docs/verification.md`.
- **Not identical.** What is known to differ is in the `docs/known-differences.md` of each folder.

> [!WARNING]
> The programs use the same names as the originals: window classes, service, settings file and registry keys. Do not install them over a copy of Everything you use. Run them from their own folder with `-instance`, as shown in [Build and Run](#build-and-run).

## The Five Packages

| # | Original | Folder | Builds | Documents |
|---|---|---|---|---|
| 1 | Everything 1.4.1.1032 x86, Installer | **[Everything-1.4.1.1032.x86-Setup](Everything-1.4.1.1032.x86-Setup/README.md)** | `OpenEverything-1.4.1.1032.x86-Setup.exe` | [docs](Everything-1.4.1.1032.x86-Setup/docs/README.md) |
| 2 | Everything 1.4.1.1032 x86, Portable ZIP | **[Everything-1.4.1.1032.x86](Everything-1.4.1.1032.x86/README.md)** | `OpenEverything-1.4.1.1032.x86.zip` | [docs](Everything-1.4.1.1032.x86/docs/README.md) |
| 3 | Everything 1.4.1.1032 x86, Lite Installer | **[Everything-1.4.1.1032.x86.Lite-Setup](Everything-1.4.1.1032.x86.Lite-Setup/README.md)** | `OpenEverything-1.4.1.1032.x86.Lite-Setup.exe` | [docs](Everything-1.4.1.1032.x86.Lite-Setup/docs/README.md) |
| 4 | Everything 1.5.0.1424b Beta, Installer 64-bit | **[Everything-1.5.0.1424b.x64-Setup](Everything-1.5.0.1424b.x64-Setup/README.md)** | `OpenEverything-1.5.0.1424b.x64-Setup.exe` | [docs](Everything-1.5.0.1424b.x64-Setup/docs/README.md) |
| 5 | Everything 1.5.0.1424b Beta, Portable ZIP 64-bit | **[Everything-1.5.0.1424b.x64](Everything-1.5.0.1424b.x64/README.md)** | `OpenEverything-1.5.0.1424b.x64.zip` | [docs](Everything-1.5.0.1424b.x64/docs/README.md) |

In the originals, the installer and the ZIP of the same version carry the same `Everything.exe`, byte for byte. It is the same here: folders 1 and 2 give the same program, and so do 4 and 5.

| | 1.4 (folders 1 and 2) | 1.4 Lite (folder 3) | 1.5 (folders 4 and 5) |
|---|---|---|---|
| Platform | 32-bit | 32-bit | 64-bit |
| Answers to other programs (SDK, ES) | yes | no | yes |
| HTTP and ETP/FTP servers | inside the program | no | plug-ins |
| Tabs, column formulas, preprocessor, dark theme | no | no | yes |

## Structure

```text
OpenEverything/
├── Everything-1.4.1.1032.x86-Setup/        # package 1: build.py, src, installer, tests, docs
├── Everything-1.4.1.1032.x86/              # package 2
├── Everything-1.4.1.1032.x86.Lite-Setup/   # package 3
├── Everything-1.5.0.1424b.x64-Setup/       # package 4
├── Everything-1.5.0.1424b.x64/             # package 5
├── extras/
│   ├── http-server/                        # plug-in for 1.5
│   ├── etp-server/                         # plug-in for 1.5
│   ├── everything-server/                  # plug-in for 1.5
│   ├── es/                                 # command line interface
│   ├── sdk/                                # library for other programs
│   ├── language-pack/                      # texts of 51 languages
│   ├── offline-help/                       # help pages and Everything.chm
│   └── void-image-viewer/                  # image viewer
└── assets/                                 # README image
```

## Build and Run

Requires [WinLibs](https://winlibs.com/) GCC (`gcc`, `ld`, `dlltool`, `windres`) in `PATH` and Python 3. Enter the folder of the package you want:

```powershell
cd Everything-1.5.0.1424b.x64
python build.py
.\build\Everything.exe -instance OPEN -config "$PWD\build\open.ini"
```

`-instance` keeps it apart from any Everything already running, and `-config` keeps its files in one place. The output of each folder is in its own `build/`.

## Credits

- **fxmacaco:** reconstruction.
- **[voidtools](https://www.voidtools.com/) (David Carpenter):** the original Everything, its design, texts, translations and icons, and the official source of the plug-ins, ES, SDK and void Image Viewer.

## License & Legal

Licensed under the [MIT License](LICENSE). Icons, images, manifests, version data, texts and `Everything.lng` come from the original programs, which voidtools also distributes under the MIT License. The official source in `extras/` keeps the license that came with it.

This is an independent reconstruction. It is not affiliated with, endorsed or signed by voidtools. The programs built here still carry the original version data, so Windows shows "voidtools" as the company, but they have no digital signature.
