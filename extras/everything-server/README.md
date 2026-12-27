# Everything Server Plug-in

**A reconstruction of the Everything Server plug-in 1.0.4.5.** The original keeps the index of other computers equal to the one of this computer: a client logs in, receives a copy of the index, and then only the changes. voidtools does not publish its source, so this one was written from the analysis of the DLL.

## Build

Requires a 64-bit GCC and `windres` from [WinLibs](https://winlibs.com/) in `PATH` and Python 3. The folder uses nothing from the others.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/everything_server64.dll` | 48,128 | `4fe03caa47e598c95023f1dd87fb3c7f81afb4ffcc8730ec48570dc6b4120d1a` |

The hashes are for GCC 16.2.0. Another GCC gives different bytes.

## Structure

```text
everything-server/
├── build.py
├── src/
│   ├── everything_server.c   # entry point and settings
│   ├── server.c              # connections, encryption, copy of the index, changes
│   ├── accounts.c            # users and the folders each one sees
│   ├── page.c                # options page and its dialogs
│   └── host.h                # functions asked from the program
└── res/                      # version data
```

1,558 lines of C.

## Use

It loads only if an administrator allows it, because it is not signed. The steps are in [Plug-ins & IPC](../../Everything-1.5.0.1424b.x64/docs/plug-ins-and-ipc.md#1-loading-a-plug-in). The default port is 14630.

Users, passwords and the folders of each user are in **Tools > Options > Everything Server**. The program asks to turn the index journal on, because the changes come from it.

## Protocol

| Step | Contents |
|---|---|
| 1 | The client sends a plain header and an encrypted login |
| 2 | Both directions become one AES-256 stream each |
| 3 | Request 1: a copy of the index. The copy is kept for 60 seconds, for other clients. Up to 8 copies |
| 4 | Request 2: the changes since a point of the journal |
| 5 | Request 4: state of the licence |

## Known Differences

| Area | Original | Here |
|---|---|---|
| Licence | Checks a key bought from voidtools | Checks no key and always answers "Unlicensed". voidtools sells the licence, so this project has no way around it |
| Bytes and signature | Signed by voidtools | Compiled with GCC, not signed |

## Verification

`tests/test_plugins.py` and `tests/test_plugin_options.py`, in the folders of 1.5, compare it with the official DLL: login, copy of the index, changes, folders per user, the options page, its dialogs and what **Apply** writes. No difference was found, apart from the licence. The client used in the tests was written for this project (`tests/server_client.py`).

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything.Server-1.0.4.5.x64.zip` | 51,569 | `9cefce6fcb238b8ef4df64cec803bfb26f04a774122a17921a774de0c4b5e419` |

## License & Legal

The code in this folder is of this project, under the [MIT License](../../LICENSE).

> [!IMPORTANT]
> Everything Server is a commercial product of voidtools, and its download has no license file. This folder is an independent study of how it works. Ask voidtools before publishing it or using it at work. This is not an official build. It is not signed, and it is not endorsed by voidtools.
