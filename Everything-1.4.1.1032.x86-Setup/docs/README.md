# Everything 1.4.1.1032 x86 Documentation

Guides and reference for the installer package of 1.4.1.1032 x86, rebuilt in this folder. The other packages have their own documents.

## Using it

| Guide | What It Covers |
|---|---|
| **[Setup & Quick Start](setup-and-quickstart.md)** | Installing, running next to an existing Everything, where the files go, removing |
| **[Search](search.md)** | Operators, functions, sizes, dates, regex |
| **[Command Line](command-line.md)** | Every switch that works, and commands typed in the search box |
| **[Configuration](configuration.md)** | Settings file, lists, instances, debug log |
| **[Servers & IPC](servers-and-ipc.md)** | HTTP server, ETP/FTP server and client, the window-message interface |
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
| **[Search names](reference/search-names.md)** | Every function and modifier name |
| **[Settings](reference/settings.md)** | 397 keys with type and default |
| **[Switches without effect](reference/switches-without-effect.md)** | Original switch names that are accepted but do nothing |
