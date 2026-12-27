# Build Guide

## 1. Prerequisites

| Tool | Version used | For |
|---|---|---|
| [WinLibs](https://winlibs.com/) MinGW-w64, x86_64, UCRT, POSIX threads, SEH | GCC 16.2.0, binutils 2.47 | `gcc`, `ld`, `dlltool`, `windres`, `nm` |
| Python | 3.13 | `build.py`. Any recent Python 3 should work, not verified |
| `pefile` | 2024.8.26 | Only for `--gen-imports`, `tests/test_static.py` and `tests/test_installer.py` |
| `numpy`, `pillow` | | Only for some tests |

The `bin` folder of WinLibs must be in `PATH`. The 64-bit package is enough: the program is compiled with `-m32` and links neither `libgcc` nor the C library.

## 2. Commands

Run them in this folder.

```powershell
python build.py                    # everything
python build.py --exe-only         # only Everything.exe
python build.py --tests            # also the test programs
python build.py --out D:\out       # another output folder
```

| Option | Effect |
|---|---|
| `--exe-only` | Skips the installer |
| `--tests` | Also builds `core.exe` and `modules.exe`, used by `tests/` |
| `--gen-imports` | Writes the import lists again from the DLLs of this computer |
| `--out DIR` | Output folder. Default: `build` |

## 3. Outputs

| File in `build/` | Bytes | SHA-256 |
|---|---:|---|
| `Everything.exe` | 778,752 | `9ccc55cade799d21ceff9c67c4282a85dc6e45366f88d5de0f26a11fa7d785af` |
| `Uninstall.exe` | 158,208 | `188d432b60e793b8c109de9ea4b4ccd46284663344575e300e28b61eff16c645` |
| `OpenEverything-1.4.1.1032.x86-Setup.exe` | 1,659,392 | `7935d771842e0738e7b2e908e068dab835cbc71c70804f6eceb8dda5d07c8ec0` |

`Everything.lng` is copied from `resources/`. These hashes are for the tool versions above. Another GCC gives different bytes.

The portable ZIP package of this version gives the same `Everything.exe`.

## 4. How the Build Works

1. **Compile.** Each `.c` in `src/` is compiled by itself, several at a time.
2. **Import libraries.** `dlltool` turns each `.def` file of `imports/` into a small library. The lists name only the functions the program uses.
3. **Resources.** `windres` compiles `resources/app.rc`: icons, images, manifest and version data.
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
| `-m32 -march=i686 -mpreferred-stack-boundary=2 -mincoming-stack-boundary=2` | 32-bit program |

The linker sets `--nxcompat` and `--dynamicbase`, and repeats the system version fields of the original header.

## 5. Reproducible Output

The linker writes no timestamp (`--no-insert-timestamp`), and nothing from the computer enters the output. Builds in different folders gave the same hashes.

To check:

```powershell
Get-FileHash build\*.exe | Format-Table Hash, Path
```

## 6. Adding a Windows Function

If a change calls a function that is not in the import lists, the link fails with `undefined reference`. Run the build once with `--gen-imports`, then commit the changed `.def` files.

Keep functions that do not exist in older versions of Windows out of the lists. The code looks them up with `GetProcAddress`.
