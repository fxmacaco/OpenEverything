# HTTP Server Plug-in 1.0.5.6

**The official HTTP server for Everything 1.5, built with GCC from the source published by voidtools.** It shows the index as a web page, or as JSON.

## Build

Requires a 64-bit GCC and `windres` from [WinLibs](https://winlibs.com/) in `PATH` and Python 3. The folder uses nothing from the others.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/http_server64.dll` | 70,144 | `6bc63af29e88ce9c7c5ba5c12e976d991d90cb99a435c3c7c8be827e3a5469b4` |

The hashes are for GCC 16.2.0. Another GCC gives different bytes.

## Use

It loads only if an administrator allows it, because it is not signed. The steps are in [Plug-ins & IPC](../../Everything-1.5.0.1424b.x64/docs/plug-ins-and-ipc.md#1-loading-a-plug-in). The settings and the address parameters are in the [official README](source/README.md).

> [!WARNING]
> The server shows every indexed name, and lets files be downloaded, to anyone who can reach the port. The traffic is not encrypted.

## Changes to the Official Source

| File | Change |
|---|---|
| `source/src/everything_plugin.h` | One constant ended in `ui64`, which only Visual Studio knows. Now `ULL` |
| `source/res/setup.rc` | Path of `version.h` corrected. Used only by the official setup |
| `compat/afxres.h` | Added. The resource file asks for this header of Visual Studio |

Left out: `minicrt`, `chkstk.obj` and `x86`, compiled files used by the setup.

## Verification

`tests/test_plugins.py`, in the folders of 1.5, asks the same questions to the original program with the official DLL and to the rebuilt program with this one. The answers were equal byte by byte.

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything.HTTP.Server-1.0.5.6.src.zip` | 118,366 | `c9acc4604c1cb83a1b79885d0bfd57161c5351a1865cb2af858b4afdd291a855` |
| `Everything.HTTP.Server-1.0.5.6.x64.zip` | 57,040 | `e3353efb5dc43c5143820cb0f13bd875c1d77f014cea7af759cfdd30d20fc376` |

## License & Legal

Official source by voidtools, under the [MIT License](source/LICENSE). The build script and the files in `compat/` are of this project, under the [MIT License](../../LICENSE). This is not an official build. It is not signed, and it is not endorsed by voidtools.
