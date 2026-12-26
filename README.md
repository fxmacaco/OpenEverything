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

Everything is a Windows program that finds files by name as you type. This repository is a reconstruction of five of its Windows packages, 1.4.1.1032 x86 (Installer, Portable ZIP and Lite Installer) and 1.5.0.1424b Beta x64 (Installer and Portable ZIP), in plain C, written from the analysis of the original executables. It has its own index, search parser, regex engine, NTFS reader, service, servers, windows and installers.

- **Five packages from one source tree:** three installers and two portable ZIPs, listed in [The Five Packages](#the-five-packages).
- **No runtime and no libraries:** GCC and Python are enough to build. The programs import only DLLs that come with Windows.
- **Checked against the original while both were running:** searches, sorting, menus, options, screens, installers and the service. See [Verification](docs/verification.md).
- **Faster in the final side-by-side run, with more memory:** with 200,000 items, search medians were 5.9 to 14.2 ms against 6.8 to 16.7 ms, using 42 to 49 MB against 22 to 26 MB.
- **Not identical.** 1.5 has no plug-ins, and both versions have listed differences. See [Known Differences](docs/known-differences.md).

About 22,900 lines in 94 source files, of which 14,700 are tables taken from the original programs (texts, dialogs, character folding, settings).

> [!WARNING]
> The program uses the same names as the original: window classes, service, settings file and registry keys. Do not install it over a copy of Everything you use. Run it from its own folder with `-instance`, as shown in [Run](#run).

## The Five Packages

Five original downloads were reconstructed, and each result was compared with its own original.

| # | Original | Rebuilt as |
|---|---|---|
| 1 | Everything 1.4.1.1032 x86, Installer | `OpenEverything-1.4.1.1032.x86-Setup.exe` |
| 2 | Everything 1.4.1.1032 x86, Portable ZIP | `OpenEverything-1.4.1.1032.x86.zip` |
| 3 | Everything 1.4.1.1032 x86, Lite Installer | `OpenEverything-1.4.1.1032.x86.Lite-Setup.exe` |
| 4 | Everything 1.5.0.1424b Beta, Installer 64-bit | `OpenEverything-1.5.0.1424b.x64-Setup.exe` |
| 5 | Everything 1.5.0.1424b Beta, Portable ZIP 64-bit | `OpenEverything-1.5.0.1424b.x64.zip` |

In the originals, the installer and the ZIP of the same version carry the same `Everything.exe`, byte for byte. The build does the same, so the source has one folder per program:

| Folder in `editions/` | Used by packages | IPC (SDK) | HTTP and ETP servers |
|---|---|---|---|
| `1.4-x86` | 1 and 2 | yes | yes |
| `1.4-x86-lite` | 3 | no | no |
| `1.5-x64` | 4 and 5 | yes | no, they are plug-ins in the original |

## Structure

```text
OpenEverything/
├── build.py                # builds the programs, setups and ZIPs
├── src/                    # C source shared by the five packages
├── installer/              # setup and uninstall program, 1.4 wizard
├── editions/
│   ├── 1.4-x86/            # icon, manifest, version, language file, import lists
│   ├── 1.4-x86-lite/       # only the import lists that differ
│   └── 1.5-x64/
├── tests/                  # test programs and side-by-side comparisons
├── docs/                   # guides and reference
├── assets/                 # README image
└── licenses/               # license of the original program
```

## Build

Requires [WinLibs](https://winlibs.com/) GCC (`gcc`, `ld`, `dlltool`, `windres`) in `PATH` and Python 3.

```powershell
python build.py                       # the five packages
python build.py 1.5-x64 --exe-only    # one program, no packages
```

Output is placed in `build/`:
- `<edition>/Everything.exe` and `<edition>/Everything.lng`
- `packages/`: the five packages, three installers and two ZIPs

Two builds of the same source give the same bytes. Details in [Build](docs/build.md).

## Run

```powershell
.\build\1.5-x64\Everything.exe -instance OPEN -config "$PWD\build\open.ini"
```

`-instance` keeps it apart from any Everything already running, and `-config` keeps its files in one place.

## Documentation

| Guide | What It Covers |
|---|---|
| **[Setup & Quick Start](docs/setup-and-quickstart.md)** | Portable use, installing, where the files go, uninstalling |
| **[Search](docs/search.md)** | Operators, functions, sizes, dates, regex, 1.5 formulas and preprocessor |
| **[Command Line](docs/command-line.md)** | Every switch that works, and commands typed in the search box |
| **[Configuration](docs/configuration.md)** | Settings file, lists, instances, debug log |
| **[Servers & IPC](docs/servers-and-ipc.md)** | HTTP server, ETP/FTP server and client, the window-message interface |
| **[Architecture](docs/architecture.md)** | Start sequence, threads, modules, what each source file does |
| **[Index & Database](docs/index-and-database.md)** | Folder scan, NTFS reading, live changes, service protocol, `Everything.db` format |
| **[Installer](docs/installer.md)** | Setup packages, silent options, files and registry keys |
| **[Build](docs/build.md)** | Toolchain, flags, import lists, reproducible output |
| **[Verification](docs/verification.md)** | How it was compared with the original, results, running the tests |
| **[Known Differences](docs/known-differences.md)** | What does not match the original and what was not tested |
| **[Reverse Engineering Notes](docs/reverse-engineering.md)** | How the behaviour and the tables were recovered |
| **[Troubleshooting](docs/troubleshooting.md)** | Common problems and their fixes |

## Credits

- **fxmacaco:** reconstruction.
- **[voidtools](https://www.voidtools.com/) (David Carpenter):** the original Everything, its design, texts, translations and icons.

## License & Legal

Licensed under the [MIT License](LICENSE). Icons, images, manifests, version data, texts and `Everything.lng` come from the original program, which voidtools also distributes under the [MIT License](licenses/voidtools-everything.txt).

This is an independent reconstruction. It is not affiliated with, endorsed or signed by voidtools. The programs built here still carry the original version data, so Windows shows "voidtools" as the company, but they have no digital signature.
