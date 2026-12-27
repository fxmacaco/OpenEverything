# Everything 1.4.1.1032 x86, Installer

**One of the five packages of [Open Everything](../README.md). This folder has its own source, its own build script and its own documents, and uses nothing from the other folders.**

Everything is the voidtools program that finds files by name as you type. This is a reconstruction of `Everything-1.4.1.1032.x86-Setup.exe` in plain C, written from the analysis of the original executables: index, search parser, regex engine, NTFS reader, service, HTTP and ETP/FTP servers, windows and installer.

- **Original:** `Everything-1.4.1.1032.x86-Setup.exe` (`1,901,912` bytes, SHA-256 `781a31b440045219752a1bb40fbd204b1d96964d4bf56af01b18e3d549b037aa`)
- **Built here:** `OpenEverything-1.4.1.1032.x86-Setup.exe` (`1,663,488` bytes)
- **Source:** 40 files in `src/`, about 5,300 lines, many of them tables taken from the original program
- **No runtime and no libraries:** GCC and Python are enough to build. The program imports only DLLs that come with Windows
- **Not identical:** the differences that are known are listed in [Known Differences](docs/known-differences.md)

> [!WARNING]
> The program uses the same names as the original: window classes, service, settings file and registry keys. Do not install it over a copy of Everything you use. Run it from its own folder with `-instance`, as shown in [Run](#run).

## Structure

```text
Everything-1.4.1.1032.x86-Setup/
├── build.py                # builds everything in this folder
├── src/                    # C source of the program
├── resources/              # icons, manifest, version data, Everything.lng
├── imports/                # names of the Windows functions used, one list per DLL
├── installer/              # setup and uninstall program
├── tests/                  # test programs and side-by-side comparisons
├── licenses/               # license of the original program
└── docs/                   # guides and reference
```

## Build

Requires [WinLibs](https://winlibs.com/) GCC (`gcc`, `ld`, `dlltool`, `windres`) in `PATH` and Python 3.

```powershell
python build.py                # the program and its installer
python build.py --exe-only     # only Everything.exe
```

Output is placed in `build/`:
- `Everything.exe` and `Everything.lng`
- `OpenEverything-1.4.1.1032.x86-Setup.exe`
- `Uninstall.exe`

Two builds of the same source give the same bytes. Details in [Build](docs/build.md).

## Run

```powershell
.\build\Everything.exe -instance OPEN -config "$PWD\build\open.ini"
```

`-instance` keeps it apart from any Everything already running, and `-config` keeps its files in one place.

## Documentation

| Guide | What It Covers |
|---|---|
| **[Setup & Quick Start](docs/setup-and-quickstart.md)** | Installing, running next to an existing Everything, where the files go, removing |
| **[Search](docs/search.md)** | Operators, functions, sizes, dates, regex |
| **[Command Line](docs/command-line.md)** | Every switch that works, and commands typed in the search box |
| **[Configuration](docs/configuration.md)** | Settings file, lists, instances, debug log |
| **[Servers & IPC](docs/servers-and-ipc.md)** | HTTP server, ETP/FTP server and client, the window-message interface |
| **[Troubleshooting](docs/troubleshooting.md)** | Common problems and their fixes |
| **[Architecture](docs/architecture.md)** | Start sequence, threads, modules, what each source file does |
| **[Index & Database](docs/index-and-database.md)** | Folder scan, NTFS reading, live changes, service protocol, `Everything.db` format |
| **[Installer](docs/installer.md)** | Setup program, silent options, files and registry keys |
| **[Build](docs/build.md)** | Toolchain, flags, import lists, reproducible output |
| **[Verification](docs/verification.md)** | How it was compared with the original, results, running the tests |
| **[Known Differences](docs/known-differences.md)** | What does not match the original and what was not tested |
| **[Reverse Engineering Notes](docs/reverse-engineering.md)** | How the behaviour and the tables were recovered |
| **[Search names](docs/reference/search-names.md)** | Every function and modifier name |
| **[Settings](docs/reference/settings.md)** | 397 keys with type and default |
| **[Switches without effect](docs/reference/switches-without-effect.md)** | Original switch names that are accepted but do nothing |

## Works With

These are in [`extras/`](../extras/README.md), each with its own build script:

| Extra | Use with this program |
|---|---|
| [ES](../extras/es/README.md) | Searches from the command line |
| [SDK](../extras/sdk/README.md) | Library for other programs |
| [Offline Help](../extras/offline-help/README.md) | The help pages as `Everything.chm` |

The HTTP and ETP/FTP servers are inside this version, so the plug-ins do not apply.

## Credits

- **fxmacaco:** reconstruction.
- **[voidtools](https://www.voidtools.com/) (David Carpenter):** the original Everything, its design, texts, translations and icons.

## License & Legal

Licensed under the [MIT License](LICENSE). Icons, images, manifests, version data, texts and `Everything.lng` come from the original program, which voidtools also distributes under the [MIT License](licenses/voidtools-everything.txt).

This is an independent reconstruction. It is not affiliated with, endorsed or signed by voidtools. The programs built here still carry the original version data, so Windows shows "voidtools" as the company, but they have no digital signature.
