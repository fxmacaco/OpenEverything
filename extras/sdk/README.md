# Everything SDK

**The official library for programs that want to search with Everything, built with GCC from the source published by voidtools.** It works with 1.4 and 1.5, through window messages.

## Build

Requires a 64-bit GCC from [WinLibs](https://winlibs.com/) in `PATH` and Python 3. The folder uses nothing from the others.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/Everything64.dll` | 38,912 | `6ce27fbbee9fd3630bb123ed7810e392312b6529ad51daa63264da93f5d2ae3e` |

The hashes are for GCC 16.2.0. Another GCC gives different bytes.

## Structure

```text
sdk/
├── build.py
├── source/
│   ├── src/        # the library
│   ├── include/    # Everything.h, for programs that use it
│   ├── ipc/        # everything_ipc.h, the messages without the library
│   ├── example/    # C, C++, C# and Visual Basic
│   └── vs/         # Visual Studio projects of the examples
└── compat/         # one export missing in the published list
```

## Use

```c
#include "Everything.h"

Everything_SetSearchW(L"ext:pdf");
Everything_QueryW(TRUE);
for (DWORD i = 0; i < Everything_GetNumResults(); i++)
    wprintf(L"%s\n", Everything_GetResultFileNameW(i));
```

The library asks the default instance, so start Everything without `-instance`. The documents are in the [SDK page of voidtools](https://www.voidtools.com/support/everything/sdk/).

## Changes to the Official Source

None in `source/`. The official DLL also exports `Everything_MSIExitAndStopService`, which the published `Everything64.def` does not list. `compat/Everything64.extra.def` adds it, and the 89 names and numbers are then equal.

Left out: the compiled files of the download (`dll`, `lib`, and the `bin` and `obj` folders of the examples).

## Verification

In the Windows Sandbox, the official DLL and this one were called in the same way with the original program and with the rebuilt one, in 1.4 and 1.5. Only the access date of the files differed, and it also differs between two runs of the original.

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything-SDK.zip` | 238,231 | `f5716d9513cce6b462b5170a0a2e7e081e191d9bcac6774f5decc061497df443` |

## License & Legal

The license is at the top of [`Everything.c`](source/src/Everything.c). The build script and the file in `compat/` are of this project, under the [MIT License](../../LICENSE). This is not an official build. It is not signed, and it is not endorsed by voidtools.
