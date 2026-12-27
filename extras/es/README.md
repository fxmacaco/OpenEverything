# ES 1.1.1.40

**The official command line interface of Everything, built with GCC from the source published by voidtools.** It asks a running Everything and writes the results in the console.

## Build

Requires a 64-bit GCC and `windres` from [WinLibs](https://winlibs.com/) in `PATH` and Python 3. The folder uses nothing from the others.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/es.exe` | 187,392 | `53de226a0f7d29e7e57d55642a3335f2cff3fcd4146210368d3dd514ba71aabf` |

The hashes are for GCC 16.2.0. Another GCC gives different bytes.

## Use

```powershell
.\build\es.exe -instance OPEN ext:pdf -sort size -n 10
```

Everything must be running, with the same instance name. Without `-instance` it asks the default one. Every option is in the [official README](source/README.md).

| Program | How ES talks to it |
|---|---|
| Everything 1.5 | Named pipe |
| Everything 1.4 | Window messages |
| Everything 1.4 Lite | It does not answer |

## Changes to the Official Source

| File | Change |
|---|---|
| `Everything3.h`, `es.c`, `es.h`, `utf8_buf.c` | Constants ended in `UI64` and `I64`, which only Visual Studio knows. Now `ULL` and `LL` |
| `debug.h` | Declaration of `debug_fatal2` made equal to the function |
| `es.c`, `es.h` | Two declarations added before their first use |
| `compat/afxres.h` | Added. The resource file asks for this header of Visual Studio |

The line endings are LF here, and CRLF in the official file.

## Verification

`tests/test_es.py`, in the folders of 1.5, runs each command three times: the official `es.exe` with the original program, the official one with the rebuilt program, and this one with the original program. The results are in [Verification](../../Everything-1.5.0.1424b.x64/docs/verification.md#3-side-by-side-results).

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `ES-1.1.1.40.src.zip` | 193,952 | `cd7282883b8ac24f55323ebf78a0bfbda08f1cb7826a41f7c0e4f5d7ae66f1d1` |
| `ES-1.1.1.40.x64.zip` | 119,132 | `a4e0f429c03f7b768cf777ad25a55c10c1b82ff06d5cae4ac52925b7b19b16ec` |

## License & Legal

Official source by voidtools, under the [MIT License](source/LICENSE). The build script and the files in `compat/` are of this project, under the [MIT License](../../LICENSE). This is not an official build. It is not signed, and it is not endorsed by voidtools.
