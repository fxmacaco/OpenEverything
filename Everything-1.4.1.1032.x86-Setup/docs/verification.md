# Verification Guide

How this package was compared with the original program, what came out, and how to run the tests.

> [!IMPORTANT]
> It is not identical to the original. The compiled bytes, the signature and the index format always differ. The rest is listed in [Known Differences](known-differences.md).

## 1. The Original

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything-1.4.1.1032.x86-Setup.exe` | 1,901,912 | `781a31b440045219752a1bb40fbd204b1d96964d4bf56af01b18e3d549b037aa` |
| `Everything.exe` inside it | 1,785,000 | `d38f48dd60de6b10f9a132718ccbfddc171a7a7d1cc88ef2e4ce73c0c43dcd5f` |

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
| Switches that are not in the help window | 27 command lines, 2 different |
| Sort orders with 75,000 items and many ties | 192 equal |
| Sort orders while files change | 96 equal |
| Options windows | 480 equal |
| Menus | 109 equal |
| Unusual `.efu` lists | 15 equal, 9 different |
| Folder sizes while files change | 9 equal, 4 different |
| Screenshots, 11 screens | 10 equal, 1 with 69 different pixels |
| Default settings file | 740 lines, all equal |
| Text of each control, with the synthetic language | 20 of 20 option pages equal |
| Raw window messages, `QUERY2` | 357 answers equal |

### In the Windows Sandbox

| Comparison | Result |
|---|---|
| Silent installation: files, registry and the order of its values, shortcuts, associations | Same |
| Pages of the installer and of the removal, control by control | 9 pages, all equal |
| Installation in another folder with `/D=`, and again on top with the program open | Same |
| Uninstallation: what is removed and what stays | Same |
| Effect of each installation switch | Same in 32 combinations |
| Service: name, account, start type, removal | Same |
| Unknown switch and `-?`: windows, files and what is left after closing | Same |
| Position and size of the first window with no settings | Same rule: Windows chooses |
| Settings saved after sessions with and without a window, in sequence | 741 lines, equal except the position of the window |
| When `Everything.db` is written: first index, `-reindex`, `-rescan-all`, `-update`, exit | Same: only by `-update` and on exit |
| NTFS volume read by the service | Same list of files |
| Files created, renamed, moved, changed and deleted, with the program open or closed | Same |
| Everything SDK, official library and the one built here | Equal, except the access date, which also changes between two runs of the original |

## 4. Performance

Measured in the Windows Sandbox before the folders were separated: 200,000 synthetic items, alternating runs, medians. The search time goes from typing to the list being drawn.

| Measure | Original | Here |
|---|---:|---:|
| Opening, ms | 378 | 293 |
| Memory, MB | 21.7 | 42.2 |
| Processor time, ms | 1,641 | 1,094 |
| Search `casa`, ms | 13.3 | 10.3 |
| Search `ext:pdf`, ms | 13.3 | 10.6 |
| Search `regex:"^foto 1\d+5\."`, ms | 14.8 | 14.2 |
| Search `zzz`, no result, ms | 6.8 | 5.9 |
| Search `casa\|nota`, ms | 15.2 | 11.5 |
| Search `size:>5mb`, ms | 12.7 | 10.7 |

- **NTFS volume with about 9,000 items:** indexing took 107 to 174 ms against 186 to 346 ms in the original.
- **Processor use per search:** in an earlier measurement, it spent more processor cycles than the original in 8 of 12 searches, because the work is split between cores. The wall-clock time was still lower.

These numbers come from one computer. No test was made with millions of files.

## 5. Tests in This Folder

| Test | Needs | What it checks |
|---|---|---|
| `test_core.py A\|B` | | Searches and sorting against the Python checker, no window |
| `test_modules.py` | | Language file, NTFS reader on a synthetic image, index file, no window |
| `test_installer.py` | opens windows, `pefile` | Setup package, wizard pages, then cancels |
| `test_app.py A\|B` | opens windows | The complete program: searches, options, IPC, servers |
| `test_monitor.py` | opens windows | List against disk while files change |
| `test_static.py` | the original, `pefile` | Resources and texts against the original file |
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
| `test_core.py A` | 127 | 0 |
| `test_core.py B` | 127 | 0 |
| `test_modules.py` | 71 | 0 |
| `test_static.py` | 16 | 0 |
| `test_app.py A` | 64 | 0 |
| `test_monitor.py` | 69 | 0 |
| `test_installer.py` | 6 | 0 |
