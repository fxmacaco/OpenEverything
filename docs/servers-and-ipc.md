# Servers & IPC Guide

How other programs and other computers reach the index.

| Interface | `1.4-x86` | `1.4-x86-lite` | `1.5-x64` |
|---|---|---|---|
| Window messages (Everything SDK) | yes | no | yes |
| HTTP server | yes | no | no |
| ETP/FTP server | yes | no | no |

In the original 1.5 the servers are plug-ins, which this project does not load.

## 1. HTTP Server

Turn it on in **Options > HTTP Server**. The default port is 80. The code is in `src/net.c`.

> [!WARNING]
> The server shows every indexed name, and lets files be downloaded, to anyone who can reach the port. Set a user name and password, restrict the address in `http_server_bindings`, and turn off `http_server_allow_file_download` if you only need the list. The traffic is not encrypted.

| Address | Answer |
|---|---|
| `/` | The search page, or `http_server_default_page` if it is set |
| `/?s=TEXT` | Results |
| `/C:/folder` | Contents of an indexed folder |
| `/C:/folder/file.ext` | The file, if downloads are on. A `Range` request returns part of it |

| Parameter | Short | Effect |
|---|---|---|
| `search` | `s`, `q` | The search |
| `offset` | `o` | First result |
| `count` | `c`, `n` | How many results. Default: `http_server_items_per_page`, 32 |
| `json` | `j` | `1` answers in JSON. Without `count`, all results |
| `case` | `i` | Match case |
| `wholeword` | `w` | Whole words |
| `path` | `p` | Match the path |
| `regex` | `r` | Regular expression |
| `diacritics` | `m` | Match accents |
| `sort` | | `name`, `path`, `size` or `date_modified` |
| `ascending` | | `0` for descending |
| `path_column`, `size_column`, `date_modified_column` | | Include the column |

```powershell
Invoke-RestMethod "http://127.0.0.1/?s=ext:pdf&json=1&count=10&path_column=1"
```

Only `GET` and `HEAD` are accepted. A path outside the index answers 404. The pages come from the original program and can be replaced by a folder in `http_server_home`.

## 2. ETP/FTP Server

An FTP server that also answers searches. Default port: 21. It accepts these commands:

| Group | Commands |
|---|---|
| Session | `USER`, `PASS`, `QUIT`, `NOOP`, `SYST`, `FEAT`, `OPTS`, `TYPE`, `MODE`, `STRU` |
| Folders | `PWD`, `XPWD`, `CWD`, `CDUP`, `LIST`, `NLST`, `MLSD`, `MLST` |
| Files | `RETR`, `REST`, `SIZE`, `MDTM`, `ABOR` |
| Connection | `PASV`, `EPSV`, `PORT` |
| Search | `EVERYTHING` |

Files can only be read. There is no upload, rename or delete.

A search is a sequence of `EVERYTHING` lines, such as `EVERYTHING SEARCH text`, `EVERYTHING SORT ...` and `EVERYTHING PATH_COLUMN 1`, ended by `EVERYTHING QUERY`.

## 3. ETP Client

**Tools > Connect to ETP Server**, or `-connect`, shows the index of another computer in the window. It works against this server and is written in `src/etpcli.c` with asynchronous sockets, on the interface thread.

## 4. Window Messages (Everything SDK)

Programs written for the Everything SDK send messages to the window class `EVERYTHING_TASKBAR_NOTIFICATION`, or `EVERYTHING_TASKBAR_NOTIFICATION_(NAME)` for an instance. The code is in `src/ipc.c`.

### Searches: `WM_COPYDATA`

| `dwData` | Meaning |
|---|---|
| 1, 2 | `QUERY`, ANSI and Unicode |
| 17, 18 | `QUERY2`, with choice of columns and sort |
| 19, 20 | Read the run count of a file |
| 21, 22 | Set the run count |
| 23, 24 | Add one to the run count |

The answer comes back in another `WM_COPYDATA`, to the window named in the request.

### State: `WM_USER`

| `wParam` | Answer |
|---|---|
| 0 to 3 | Version: 1.4.1.1032 or 1.5.0.1424 |
| 4 | Closes the program |
| 5 | Platform: 1 for x86, 2 for x64 |
| 401, 402 | Index ready, index being built |
| 403, 404 | Running as administrator, settings per user |
| 405, 406 | Rebuilds the index, reads the folders again |
| 407, 408, 409 | Saves the index, saves the run history, clears the run history |
| 410, 411 | Whether a sort is fast, whether a property is indexed |

A program running with fewer rights than Everything cannot send it these messages. Windows blocks them.
