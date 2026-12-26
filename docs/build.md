# Build Guide

## 1. Prerequisites

| Tool | Version used | For |
|---|---|---|
| [WinLibs](https://winlibs.com/) MinGW-w64, x86_64, UCRT, POSIX threads, SEH | GCC 16.2.0, binutils 2.47 | `gcc`, `ld`, `dlltool`, `windres`, `nm` |
| Python | 3.13 | `build.py`. Any recent Python 3 should work, not verified |
| `pefile` | 2024.8.26 | Only for `--gen-imports` and `tests/test_static.py` |
| `numpy`, `pillow` | | Only for some tests |

The `bin` folder of WinLibs must be in `PATH`. The 64-bit package is enough: the x86 editions are compiled with `-m32` and link neither `libgcc` nor the C library.

## 2. Commands

```powershell
python build.py                               # the five packages
python build.py 1.4-x86                       # the installer and the ZIP of 1.4
python build.py 1.4-x86 1.5-x64 --exe-only    # only Everything.exe
python build.py --tests                       # also the test programs
python build.py --out D:\out                  # another output folder
```

| Option | Effect |
|---|---|
| `--exe-only` | Skips the setup and ZIP packages |
| `--tests` | Also builds `core.exe` and `modules.exe`, used by `tests/` |
| `--visible-list` | Lite only: a test build whose list answers to other processes |
| `--gen-imports` | Writes the import lists again from the DLLs of this computer |
| `--out DIR` | Output folder. Default: `build` |

A full build with the test programs took 2 min 24 s on the development computer.

## 3. Outputs

```text
build/
├── 1.4-x86/            # Everything.exe, Everything.lng, Uninstall.exe
├── 1.4-x86-lite/       # the same
├── 1.5-x64/            # Everything.exe, Everything.lng
└── packages/           # setups and ZIPs
```

| File | Bytes | SHA-256 |
|---|---:|---|
| `1.4-x86/Everything.exe` | 781,824 | `b92d6646ef37b0dd06bb7bb28a28b0c7677a4f49b257411371d3786d6ec5ee8b` |
| `1.4-x86-lite/Everything.exe` | 715,264 | `8fe9600331bc8dd6a18fda31d7020a5ad43c6ac0aa6a8840f8b40769fb68d6e2` |
| `1.5-x64/Everything.exe` | 2,057,216 | `084dc016d300d0500a53eac45c250e336624af99d916565be499913efc52c745` |
| `OpenEverything-1.4.1.1032.x86-Setup.exe` | 1,660,416 | `76c563f67527acdee84c4c152b0a7ac932a4d4f17d0355d131f60f16730a227c` |
| `OpenEverything-1.4.1.1032.x86.zip` | 1,380,157 | `c63833dd1815e9edd5ba9bf1861497e62e8dcd7273afdd80df43770345b669df` |
| `OpenEverything-1.4.1.1032.x86.Lite-Setup.exe` | 1,630,208 | `9f84479b930052b753056a1a1ecb1f1a178377123439330c8a0c7c8d08998c2c` |
| `OpenEverything-1.5.0.1424b.x64-Setup.exe` | 2,324,992 | `6d0a388c908932d78fc67ffd71f08605c349c9caacb4bfd626dac72614457de5` |
| `OpenEverything-1.5.0.1424b.x64.zip` | 2,297,747 | `99dfa6cff071b965bd4491a44998ac4b49e108643f00b6da0a475d0e0355d86d` |

These hashes are for the tool versions above. Another GCC gives different bytes.

## 4. How the Build Works

1. **Compile.** Each `.c` in `src/` is compiled with `EV_VER` set to 14 or 15, and `LITE` for the Lite edition. `wizard.c` is left out of 1.4.
2. **Import libraries.** `dlltool` turns each `.def` file of `editions/<edition>/imports/` into a small library. The lists name only the functions the program uses.
3. **Resources.** `windres` compiles `editions/<edition>/app.rc`: icons, images, manifest and version data.
4. **Link.** `ld` is called directly. The entry point is `entry` in `src/main.c`.
5. **Package.** The setup is a small program with the files packed in bzip2 inside it. See [Installer](installer.md#5-package-format).

### Compiler flags

| Flags | Reason |
|---|---|
| `-std=gnu11 -O2` | Language and optimisation |
| `-fno-builtin -fno-tree-loop-distribute-patterns` | Stops GCC from inserting calls to `memcpy` and `memset`, which are not linked |
| `-fno-stack-protector -mno-stack-arg-probe` | These need support code from `libgcc` |
| `-fno-ident -fno-asynchronous-unwind-tables` | Smaller, stable output |
| `-w` | Warnings are off |
| `-m32 -march=i686 -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2` | x86 only |

The linker sets `--nxcompat` and `--dynamicbase`, and repeats the system version fields of the original header.

## 5. Reproducible Output

The linker writes no timestamp (`--no-insert-timestamp`), the files in the ZIP have a fixed date, and nothing from the computer enters the output. Two clean builds in different folders gave the same hashes.

To check:

```powershell
Get-FileHash build\*\Everything.exe, build\packages\* | Format-Table Hash, Path
```

## 6. Adding a Windows Function

If a change calls a function that is not in the import lists, the link fails with `undefined reference`. Run the build once with `--gen-imports`, then commit the changed `.def` files.

Keep functions that do not exist in older versions of Windows out of the lists. The code looks them up with `GetProcAddress`.
