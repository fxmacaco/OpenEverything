# Everything 1.5.0.1424b x64 Documentation

Guides and reference for the installer package of 1.5.0.1424b Beta x64, rebuilt in this folder. The other packages have their own documents.

## Using it

| Guide | What It Covers |
|---|---|
| **[Setup & Quick Start](setup-and-quickstart.md)** | Installing, running next to an existing Everything, where the files go, removing |
| **[Search](search.md)** | Operators, functions, sizes, dates, regex, formulas and preprocessor |
| **[Command Line](command-line.md)** | Every switch that works, and commands typed in the search box |
| **[Configuration](configuration.md)** | Settings file, lists, instances, debug log |
| **[Plug-ins & IPC](plug-ins-and-ipc.md)** | Loading plug-ins, the HTTP, ETP/FTP and Everything Server plug-ins, window messages, the pipe used by `es.exe` |
| **[Troubleshooting](troubleshooting.md)** | Common problems and their fixes |

## How it works

| Guide | What It Covers |
|---|---|
| **[Architecture](architecture.md)** | Start sequence, threads, modules, what each source file does |
| **[Index & Database](index-and-database.md)** | Folder scan, NTFS reading, live changes, service protocol, `Everything.db` format |
| **[Installer](installer.md)** | Setup program, silent options, files and registry keys |
| **[Build](build.md)** | Toolchain, flags, import lists, reproducible output |

## How close it is

| Guide | What It Covers |
|---|---|
| **[Verification](verification.md)** | How it was compared with the original, results, running the tests |
| **[Known Differences](known-differences.md)** | What does not match the original and what was not tested |
| **[Reverse Engineering Notes](reverse-engineering.md)** | How the behaviour and the tables were recovered |

## Reference

These pages are extracted from the source tables.

| Page | Contents |
|---|---|
| **[Search names](reference/search-names.md)** | Every function, modifier, formula and preprocessor name |
| **[Settings](reference/settings.md)** | 3,661 keys with default |
| **[Switches without effect](reference/switches-without-effect.md)** | Original switch names that are accepted but do nothing |
