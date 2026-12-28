# Verification Guide

How this package was compared with the original program, what came out, and how to run the tests.

> [!IMPORTANT]
> It is not identical to the original. The compiled bytes, the signature and the index format always differ. The rest is listed in [Known Differences](known-differences.md).

## 1. The Original

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything-1.5.0.1424b.x64-Setup.exe` | 3,071,656 | `ca2b380da56fbbe4a52332ec451a5c88c36d98c795be01f6f43730bb6db86652` |
| `Everything.exe` inside it | 5,146,280 | `4c994da9c376ce264fb4f0b8a46d76abad3ce160d0cb8aa85883867ebc725fd4` |

The installer and the ZIP of this version carry the same `Everything.exe`. They are not in this repository.

## 2. Method

- **Side by side.** The original and the reconstruction ran at the same time, each with its own instance name and settings, over the same synthetic files. A script typed the same searches, opened the same menus and compared the lists, the texts and the screenshots pixel by pixel.
- **Independent checker.** `tests/test_core.py` computes each expected search result in Python, from the rules, without using the C code. Where the checker and the original disagreed, the answer measured in the original was taken (`tests/original_measured.json`).
- **Two data sets.** Set A was used during development. Set B was kept apart to catch fixes that only work for A.
- **Windows Sandbox.** Installing, uninstalling, the service and a real NTFS volume were compared in a disposable Windows, with both programs in the same session.
- **Planted errors.** `tests/negative_control.py` puts mistakes in a copy of the source and checks that the tests catch them.
- **A language made for the test.** Each text of a synthetic `Everything.lng` is its own number, so the windows of both programs show which text each control uses.

## 3. Side-by-Side Results

These comparisons were made during the work, with successive builds. The tests of section 6 were run again with the source of this folder.

| Comparison | Result |
|---|---|
| Searches, data sets A and B | 152 and 152 equal |
| Sort orders | 51 equal |
| More searches: functions, formulas, preprocessor, lists of paths | 725 equal. The ones that differ are in [Known Differences](known-differences.md#searches) |
| Rename, copy and move windows: controls, texts and menus | 181 lines equal |
| New names written by the rename window | 293 formats, 4 different |
| Switches that are not in the help window | 210 command lines. `-preview`, `-choose-language` and a search that ends in `" "` differ |
| Sort orders with 75,000 items and many ties | 192 equal |
| Sort orders while files change | 96 equal |
| Options windows | 880 equal |
| Menus | No different line |
| Unusual `.efu` lists | 18 equal, 6 different |
| Folder sizes while files change | 13 equal |
| Highlighted text in the list | 40 equal, 22 different |
| Column formulas | 1,722 of 1,724 equal |
| Search preprocessor | 507 of 508 equal |
| Advanced regular expressions | 117 equal, 3 different |
| Window commands | 672 steps, 6 different |
| Names after `sort:` | 1,537 names tried. Only `random`, and the ties of `run-count`, gave another order |
| Screenshots, 11 screens | 8 equal, 3 with 6, 6 and 50 different pixels |
| Default settings file | 3,663 lines, all equal |
| Text of each control, with the synthetic language | 22 option pages and 25 dialogs equal, except four lists put together in another way, with the same text |
| Raw window messages, `QUERY2` | 357 answers equal |
| `es.exe`, official and built here | 1,181 checks, all equal. In one run the original took too long to answer one of them, and it was repeated |
| HTTP, ETP/FTP and Everything Server plug-ins, official and built here | 158 checks, all equal |
| Options with plug-ins: pages, dialogs and what **Apply** writes | 104 lines compared, all equal |

### In the Windows Sandbox

| Comparison | Result |
|---|---|
| Silent installation: files, registry and the order of its values, shortcuts, associations | Only the size shown in **Installed apps** differs |
| Pages of the installer and of the removal, control by control | 8 pages, equal except the free space needed: 7 MB in the original, 4 MB here |
| Installation in another folder with `/D=`, and again on top with the program open | Same |
| Uninstallation: what is removed and what stays | Same. The two data folders in `AppData` stay, empty |
| Effect of each installation switch | Same in 44 combinations |
| Service: name, account, start type, removal | Same |
| Unknown switch and `-?`: windows, files and what is left after closing | Same |
| Position and size of the first window with no settings | Same: centred in the work area |
| Settings saved after sessions with and without a window, in sequence | 3,708 lines, all equal |
| When `Everything.db` is written: first index, `-reindex`, `-rescan-all`, `-update`, exit | Same: only by `-update` and on exit |
| NTFS volume read by the service | Same list of files |
| Files created, renamed, moved, changed and deleted, with the program open or closed | Same |
| Plug-in switches and the administrator's list | 26 steps, all equal |
| Index journal read with `es.exe` | 34 checks. 2 to 15 differ between runs, because of the moment in which each program sees a new file |
| Everything SDK, official library and the one built here | Equal, except the access date, which also changes between two runs of the original |

## 4. Performance

Measured in the Windows Sandbox before the folders were separated: 200,000 synthetic items, alternating runs, medians. The search time goes from typing to the list being drawn.

| Measure | Original | Here |
|---|---:|---:|
| Opening, ms | 434 | 368 |
| Memory, MB | 26.1 | 48.7 |
| Processor time, ms | 2,008 | 1,367 |
| Search `casa`, ms | 14.3 | 10.1 |
| Search `ext:pdf`, ms | 14.9 | 10.2 |
| Search `regex:"^foto 1\d+5\."`, ms | 16.7 | 14.0 |
| Search `zzz`, no result, ms | 7.8 | 6.3 |
| Search `casa\|nota`, ms | 14.9 | 10.6 |
| Search `size:>5mb`, ms | 14.1 | 9.3 |

- **NTFS volume with about 9,000 items:** indexing took 123 to 135 ms against 169 to 183 ms in the original.
These numbers come from one computer. No test was made with millions of files.

## 5. Tests in This Folder

| Test | Needs | What it checks |
|---|---|---|
| `test_core.py A\|B` | | Searches and sorting against the Python checker, no window |
| `test_modules.py` | | Language file, NTFS reader on a synthetic image, index file, no window |
| `test_installer.py` | opens windows, `pefile` | Setup package, wizard pages, then cancels |
| `test_app.py A\|B` | opens windows | The complete program: searches, options, IPC |
| `test_monitor.py` | opens windows | List against disk while files change |
| `test_static.py` | the original, `pefile` | Resources and texts against the original file |
| `test_es.py` | the original, `es.exe`, opens windows | Every command of `es.exe` against both programs |
| `test_plugins.py` | the original, the plug-in DLLs, a build with `--trust-plugins`, opens windows | Answers of the plug-ins, byte by byte |
| `test_plugin_options.py` | the original, the plug-in DLLs, a build with `--trust-plugins`, opens windows | Option pages and dialogs of the plug-ins |
| `perf_side_by_side.py` | the original, opens windows | Time and memory of both |
| `negative_control.py` | | Planted errors are caught |

```powershell
python build.py --tests
python tests/test_core.py A
```

The messages of the older tests are in Portuguese, and the last line gives the number of cases and of differences. Results are saved in `build/results/`. The original is given with `--original FILE` or with the variable `EVERYTHING_ORIGINAL`.

> [!NOTE]
> The tests that open windows use their own instance and temporary folders, and do not touch an Everything already open. They do not install anything or read real volumes.

## 6. Results With This Source

| Test | Cases | Different |
|---|---:|---:|
| `test_core.py A` | 127 | 1 |
| `test_core.py B` | 127 | 1 |
| `test_modules.py` | 72 | 0 |
| `test_static.py` | 7 | 1 |
| `test_app.py A` | 49 | 0 |
| `test_monitor.py` | 69 | 0 |
| `test_installer.py` | 7 | 0 |
| `test_es.py` | 1,181 | 0 |
| `test_plugins.py` | 158 | 0 |
| `test_plugin_options.py` | 104 | 0 |

The differences are known. In `test_core.py` it is `dm:lastyear`: the Python checker expects one file more than the original and the reconstruction return. In `test_static.py` it is nine texts of 1.4 that are not in the original 1.5. The tests were left as they are.
