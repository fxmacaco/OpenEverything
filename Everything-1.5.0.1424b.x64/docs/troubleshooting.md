# Troubleshooting Guide

## 1. Using the Program

| Symptom | Cause & Fix |
|---|---|
| The list is empty after the first start | The volumes were not read: that needs administrator rights or the service. Add folders in **Tools > Options > Indexes > Folders**, run it once as administrator, or install the service |
| The program closes at once and another Everything comes to the front | One is already running with the same instance name. Start with `-instance NAME` |
| Only the help window appears | The command line has an unknown switch. See [Command Line](command-line.md) |
| The index is built again every time | The index file came from the original, or cannot be written. Use another folder |
| `Everything.db` of the original was replaced | Both programs shared a folder. The original builds its index again at the next start |
| Changes to `Everything.ini` disappear | The program was open and wrote the file on exit. Close it before editing |
| A search with `content:` stops the window for a while | The files are read during the search. Put a cheaper term first, such as `ext:txt` |
| You need to see what the index is doing | Start with `-debug-log`. It writes `%TEMP%\Everything Debug Log.txt` |
| Windows warns about an unknown publisher | The programs are not signed |
| A program made for the Everything SDK finds nothing | It looks for the default instance. Run without `-instance` |
| A program made for the SDK is ignored | Everything runs as administrator and the other program does not |
| The HTTP server does not start | The port is in use, often port 80. Change it in **Options > HTTP Server** |
| A plug-in built here does not load | It has no voidtools signature. An administrator must allow it. See [Plug-ins & IPC](plug-ins-and-ipc.md#1-loading-a-plug-in) |
| `es.exe` does not find the program | It looks for the default instance. Use `es.exe -instance NAME` |

## 2. Building

| Error | Cause & Fix |
|---|---|
| `[WinError 2]` when `build.py` starts | `gcc` is not in `PATH`. Add the `bin` folder of WinLibs |
| `undefined reference to …` | The code uses a Windows function that is not in the import lists. Run once with `--gen-imports` |
| `undefined reference to memcpy` or `__chkstk` | A compiler flag was changed. See [Build](build.md#compiler-flags) |
| `no import found for: …` | `--gen-imports` did not find the function in any known DLL. Add the DLL to `DLLS` in `build.py` |
| `cannot open output file … Permission denied` | The program is running from `build/`. Close it |
| The hashes differ from the ones in the guide | Another version of GCC or binutils |

## 3. Tests

| Symptom | Cause & Fix |
|---|---|
| The test refuses to run because the program is old | The source is newer than the executable. Run `python build.py --tests` |
| `test_static.py` asks for the original | Pass `--original FILE` or set `EVERYTHING_ORIGINAL` |
| `da:today` differs | Windows is updating the access dates while the test reads the files |
| A menu test fails now and then | The mouse was used during the test and closed the menu. Run it again |
