# Open Everything Documentation

Guides and reference for the reconstruction of five voidtools Everything packages: 1.4.1.1032 x86 (Installer, Portable ZIP, Lite Installer) and 1.5.0.1424b Beta x64 (Installer, Portable ZIP).

## Using it

| Guide | What It Covers |
|---|---|
| **[Setup & Quick Start](setup-and-quickstart.md)** | Portable use, installing, where the files go, uninstalling |
| **[Search](search.md)** | Operators, functions, sizes, dates, regex, 1.5 formulas and preprocessor |
| **[Command Line](command-line.md)** | Every switch that works, and commands typed in the search box |
| **[Configuration](configuration.md)** | Settings file, lists, instances, debug log |
| **[Servers & IPC](servers-and-ipc.md)** | HTTP server, ETP/FTP server and client, the window-message interface |
| **[Troubleshooting](troubleshooting.md)** | Common problems and their fixes |

## How it works

| Guide | What It Covers |
|---|---|
| **[Architecture](architecture.md)** | Start sequence, threads, modules, what each source file does |
| **[Index & Database](index-and-database.md)** | Folder scan, NTFS reading, live changes, service protocol, `Everything.db` format |
| **[Installer](installer.md)** | Setup packages, silent options, files and registry keys |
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
| **[Settings: 1.4](reference/settings-1.4.md)** | 397 keys with type and default |
| **[Settings: 1.5](reference/settings-1.5.md)** | 3,661 keys with default |
| **[Switches without effect](reference/switches-without-effect.md)** | Original switch names that are accepted but do nothing |
