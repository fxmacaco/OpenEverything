# Configuration Guide

Where the settings live, how they are read and written, and the lists stored beside them. The code is in `src/ini.c`.

## 1. Which File Is Used

1. With `-config FILE`, that file.
2. Otherwise `Everything.ini` next to the program, or `Everything-NAME.ini` with `-instance NAME`.
3. If that file has `app_data=1`, it is only a pointer. The settings are in `%APPDATA%\Everything`.

If the program cannot write to its folder when it closes, it offers to move the settings to `%APPDATA%`.

> [!IMPORTANT]
> Close the program before editing the file. It is rewritten on exit.

The file is written to a `.tmp` and then renamed, so a failure does not leave half a file. In 1.5 the first save of each run keeps the previous version as `Everything.backup.ini`, except with `-config`.

## 2. Settings Most Worth Knowing

| Key | Default | Effect |
|---|---|---|
| `auto_include_fixed_volumes` | `1` | New fixed NTFS volumes enter the index |
| `folders` | empty | Folders to index, between quotes and separated by commas |
| `filelists` | empty | File lists to index |
| `exclude_folders`, `exclude_files`, `include_only_files` | empty | What is left out |
| `run_in_background` | `1` | Stays in the notification area when the window closes |
| `allow_literal_operators` | `0` | Reads `AND`, `OR` and `NOT` as operators |
| `match_whole_filename_when_using_wildcards` | `1` | `*` and `?` patterns cover the whole name |
| `db_location` | empty | Folder of the index |
| `language` | `0` | Language number. `0` follows Windows |

Every key is listed in the references: [1.4](reference/settings-1.4.md) (397 keys) and [1.5](reference/settings-1.5.md) (3,661 keys). 1.5 writes all of them, but about 1,000 are named in the reconstructed code. The others are kept as they were.

A value can be read and changed without opening the file: type `/name` or `/name=value` in the search box.

## 3. Lists

| File | Contents |
|---|---|
| `Filters.csv` | Name, search, options and macro of each filter |
| `Bookmarks.csv` | Saved searches |
| `Search History.csv` | Searches made, if the history is on |
| `Run History.csv` | Files opened and how many times |
| `Omit Results.csv` | Hidden results (1.5) |
| `Session.json` | Tabs and windows (1.5) |

They are UTF-8 text with a header line. 1.5 keeps `.backup.csv` copies of filters, bookmarks and histories.

## 4. File Lists (`.efu`)

An `.efu` file is a CSV that stands for a disk that is not connected:

```csv
Filename,Size,Date Modified,Date Created,Attributes
"X:\photos\beach.jpg",245760,133500000000000000,,32
```

Dates are Windows `FILETIME` numbers. Only `Filename` is required. The editor is in **Tools > File List Editor**.

## 5. Languages

English is inside the program. The other languages come from `Everything.lng`, the original file: 1,033,107 bytes in 1.4 and 1,391,818 in 1.5. Each language is a separate bzip2 block, and only the chosen one is unpacked.

## 6. Debug Log

`-debug-log`, or `debug_log=1`, writes `%TEMP%\Everything Debug Log.txt`. The service writes `Everything Service Debug Log.txt`.
