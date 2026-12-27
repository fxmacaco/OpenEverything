# void Image Viewer 1.0.0.15

**The official image viewer of voidtools, built with GCC from the published source.** It opens BMP, GIF, ICO, JPEG, PNG, TIFF and WEBP. It does not depend on Everything.

## Build

Requires a 64-bit GCC and `windres` from [WinLibs](https://winlibs.com/) in `PATH` and Python 3. The folder uses nothing from the others.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/voidImageViewer.exe` | 584,704 | `2efeb88d2be28ccd1c5b4873309d31ced756c80ba17751f7ca9aed3dd3f7827d` |

The hashes are for GCC 16.2.0. Another GCC gives different bytes.

## Use

```powershell
.\build\voidImageViewer.exe "C:\Pictures\photo.jpg"
```

The options are in the [official README](source/README.md). To open images from the result list with it, make it the Windows program for those files.

## Changes to the Official Source

| File | Change |
|---|---|
| `source/src/os.c` | GCC has no `__try` and `__except`. The block runs without that protection |
| `source/src/viv.c` | One declaration added before its first use |
| `source/src/viv.h` | One constant ended in `UI64`, now `ULL` |
| `compat/afxres.h` | Added. The resource file asks for this header of Visual Studio |
| `compat/voidImageViewer.manifest.rc` | Added. Puts the manifest in the program, as the Visual Studio project does |

Of `libwebp/`, only the part that reads images is here.

## Verification

In the Windows Sandbox, the official program and this one opened the same images and ran the same commands. The windows were compared pixel by pixel in 21 cases, with no difference.

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `voidImageViewer-1.0.0.15.src.zip` | 4,365,188 | `7c7268654c828bdfbd884438f2538efd5a938492952128bd89abe60f3b62ed46` |
| `voidImageViewer-1.0.0.15.x64.en-US.zip` | 190,776 | `bbffe4f9b292c264a3e7655727b57c692af4e69848d68d7ff05e3eb887967d80` |

## License & Legal

Official source by voidtools, under the [license of the project](source/LICENSE).

> [!NOTE]
> `source/src/crt.c` has a GPL header, while the license file of the project is the MIT one. This difference is of the official source.

`source/libwebp/` is by Google, under its own [license](source/libwebp/COPYING). This is not an official build. It is not signed, and it is not endorsed by voidtools.
