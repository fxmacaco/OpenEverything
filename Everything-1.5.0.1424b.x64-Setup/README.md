# Everything 1.5.0.1424b Beta x64, Installer

**One of the five packages of [Open Everything](../README.md). This folder has its own source, its own build script and its own documents, and uses nothing from the other folders.**

Everything is the voidtools program that finds files by name as you type. This is a reconstruction of `Everything-1.5.0.1424b.x64-Setup.exe` in plain C, written from the analysis of the original executables: index, search parser, regex engine, NTFS reader, service, plug-in host, windows and installer.

- **Original:** `Everything-1.5.0.1424b.x64-Setup.exe` (`3,071,656` bytes, SHA-256 `ca2b380da56fbbe4a52332ec451a5c88c36d98c795be01f6f43730bb6db86652`)
- **Built here:** `OpenEverything-1.5.0.1424b.x64-Setup.exe` (`2,422,784` bytes)
- **Source:** 99 files in `src/`, about 22,400 lines, many of them tables taken from the original program
- **No runtime and no libraries:** GCC and Python are enough to build. The program imports only DLLs that come with Windows
- **Not identical:** the differences that are known are listed in [Known Differences](docs/known-differences.md)

> [!WARNING]
> The program uses the same names as the original: window classes, service, settings file and registry keys. Do not install it over a copy of Everything you use. Run it from its own folder with `-instance`, as shown in [Run](#run).

## Structure

```text
Everything-1.5.0.1424b.x64-Setup/
├── build.py                # builds everything in this folder
├── src/                    # C source of the program
├── resources/              # icons, manifest, version data, Everything.lng
├── imports/                # names of the Windows functions used, one list per DLL
├── installer/              # setup program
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
- `OpenEverything-1.5.0.1424b.x64-Setup.exe`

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
| **[Search](docs/search.md)** | Operators, functions, sizes, dates, regex, formulas and preprocessor |
| **[Command Line](docs/command-line.md)** | Every switch that works, and commands typed in the search box |
| **[Configuration](docs/configuration.md)** | Settings file, lists, instances, debug log |
| **[Plug-ins & IPC](docs/plug-ins-and-ipc.md)** | Loading plug-ins, the HTTP, ETP/FTP and Everything Server plug-ins, window messages, the pipe used by `es.exe` |
| **[Troubleshooting](docs/troubleshooting.md)** | Common problems and their fixes |
| **[Architecture](docs/architecture.md)** | Start sequence, threads, modules, what each source file does |
| **[Index & Database](docs/index-and-database.md)** | Folder scan, NTFS reading, live changes, service protocol, `Everything.db` format |
| **[Installer](docs/installer.md)** | Setup program, silent options, files and registry keys |
| **[Build](docs/build.md)** | Toolchain, flags, import lists, reproducible output |
| **[Verification](docs/verification.md)** | How it was compared with the original, results, running the tests |
| **[Known Differences](docs/known-differences.md)** | What does not match the original and what was not tested |
| **[Reverse Engineering Notes](docs/reverse-engineering.md)** | How the behaviour and the tables were recovered |
| **[Search names](docs/reference/search-names.md)** | Every function, modifier, formula and preprocessor name |
| **[Settings](docs/reference/settings.md)** | 3,661 keys with default |
| **[Switches without effect](docs/reference/switches-without-effect.md)** | Original switch names that are accepted but do nothing |

## Works With

These are in [`extras/`](../extras/README.md), each with its own build script:

| Extra | Use with this program |
|---|---|
| [HTTP Server](../extras/http-server/README.md), [ETP/FTP Server](../extras/etp-server/README.md), [Everything Server](../extras/everything-server/README.md) | Plug-ins. See [Plug-ins & IPC](docs/plug-ins-and-ipc.md) |
| [ES](../extras/es/README.md) | Searches from the command line |
| [SDK](../extras/sdk/README.md) | Library for other programs |
| [Offline Help](../extras/offline-help/README.md) | `Everything.chm`, opened by **Help** when it is beside the program |

## Credits

- **fxmacaco:** reconstruction.
- **[voidtools](https://www.voidtools.com/) (David Carpenter):** the original Everything, its design, texts, translations and icons.

## License & Legal

Licensed under the [MIT License](LICENSE). Icons, images, manifests, version data, texts and `Everything.lng` come from the original program, which voidtools also distributes under the [MIT License](licenses/voidtools-everything.txt).

This is an independent reconstruction. It is not affiliated with, endorsed or signed by voidtools. The programs built here still carry the original version data, so Windows shows "voidtools" as the company, but they have no digital signature.
