# ETP/FTP Server Plug-in 1.0.2.5

**The official ETP/FTP server for Everything 1.5, built with GCC from the source published by voidtools.** It is an FTP server that also answers searches, so another Everything can use this index.

## Build

Requires a 64-bit GCC and `windres` from [WinLibs](https://winlibs.com/) in `PATH` and Python 3. The folder uses nothing from the others.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/etp_server64.dll` | 55,296 | `5eebf3d389b460e2c0ebff180dd0b348efe38be05382944c4b3f8d8c507a1814` |

The hashes are for GCC 16.2.0. Another GCC gives different bytes.

## Use

It loads only if an administrator allows it, because it is not signed. The steps are in [Plug-ins & IPC](../../Everything-1.5.0.1424b.x64/docs/plug-ins-and-ipc.md#1-loading-a-plug-in). The settings are in the [official README](source/README.md).

> [!WARNING]
> Names, files, user name and password travel without encryption.

## Changes to the Official Source

| File | Change |
|---|---|
| `source/src/everything_plugin.h` | One constant ended in `ui64`, which only Visual Studio knows. Now `ULL` |
| `compat/afxres.h` | Added. The resource file asks for this header of Visual Studio |

Left out: `minicrt`, `chkstk.obj` and `x86`, compiled files used by the setup.

## Verification

`tests/test_plugins.py`, in the folders of 1.5, compares the session of an FTP client and the searches in the original program with the official DLL and in the rebuilt program with this one. The answers were equal byte by byte.

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything.ETP.Server-1.0.2.5.src.zip` | 106,847 | `058619e5f5c4b03495446a31dd94cb159ac9db389b7b7d7ebacbb12efe771812` |
| `Everything.ETP.Server-1.0.2.5.x64.zip` | 49,790 | `02ebf0ef8209e965f07cd4dac3b8a0788d3b6764d42c7b6e0e196dd66bd14ead` |

## License & Legal

Official source by voidtools, under the [MIT License](source/LICENSE). The build script and the files in `compat/` are of this project, under the [MIT License](../../LICENSE). This is not an official build. It is not signed, and it is not endorsed by voidtools.
