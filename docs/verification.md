# Verification Guide

How the reconstruction was compared with the original programs, what came out, and how to run the tests.

> [!IMPORTANT]
> No package is identical to the original. The compiled bytes, the signature and the index format always differ. The rest is listed in [Known Differences](known-differences.md).

## 1. The Originals

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything-1.4.1.1032.x86-Setup.exe` | 1,901,912 | `781a31b440045219752a1bb40fbd204b1d96964d4bf56af01b18e3d549b037aa` |
| `Everything-1.4.1.1032.x86.Lite-Setup.exe` | 1,868,456 | `2be35982b507db7ead1557a3162920f0dfe0083f6dc6129ee3dd39cd7f010044` |
| `Everything-1.4.1.1032.x86.zip` | 1,772,830 | `156db5beb747d69470518a7b9b55af11efc4d3285ddb7cc013c0cc13ced5f237` |
| `Everything-1.5.0.1424b.x64-Setup.exe` | 3,071,656 | `ca2b380da56fbbe4a52332ec451a5c88c36d98c795be01f6f43730bb6db86652` |
| `Everything-1.5.0.1424b.x64.zip` | 3,595,416 | `f8e5d907305fc1aff288ad4d722548f36a1ef8c3389933b1fbc935dba7083084` |

`Everything.exe` inside them. The installer and the ZIP of the same version carry the same file:

| Packages | Bytes | SHA-256 |
|---|---:|---|
| 1.4 Installer and ZIP | 1,785,000 | `d38f48dd60de6b10f9a132718ccbfddc171a7a7d1cc88ef2e4ce73c0c43dcd5f` |
| 1.4 Lite Installer | 1,699,496 | `0d52220c71e87f2c12e08746fb09bb27c5ec34ff5a35e92f5e946bc2390ecb02` |
| 1.5 Installer and ZIP | 5,146,280 | `4c994da9c376ce264fb4f0b8a46d76abad3ce160d0cb8aa85883867ebc725fd4` |

They are not in this repository.

## 2. Method

- **Side by side.** The original and the reconstruction ran at the same time, each with its own instance name and settings, over the same synthetic files. A script typed the same searches, opened the same menus and compared the lists, the texts and the screenshots pixel by pixel.
- **Independent checker.** `tests/test_core.py` computes each expected search result in Python, from the rules, without using the C code. Where the checker and the original disagreed, the answer measured in the original was taken (`tests/original_measured.json`).
- **Two data sets.** Set A was used during development. Set B was kept apart to catch fixes that only work for A.
- **Windows Sandbox.** Installing, uninstalling, the service and a real NTFS volume were compared in a disposable Windows, with both programs in the same session.
- **Planted errors.** `tests/negative_control.py` puts mistakes in a copy of the source and checks that the tests catch them.

## 3. Results by Package

| Package | Checks | Run | Identical bytes | Same behaviour | Different | Blocked | Not tested |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1.4 Setup | 536 | 531 | 65 | 449 | 17 | 1 | 4 |
| 1.4 Lite Setup | 474 | 469 | 65 | 390 | 14 | 1 | 4 |
| 1.4 ZIP | 520 | 515 | 67 | 432 | 16 | 1 | 4 |
| 1.5 Setup | 538 | 533 | 56 | 421 | 56 | 1 | 4 |
| 1.5 ZIP | 521 | 516 | 58 | 403 | 55 | 1 | 4 |

The blocked check is a real ReFS volume, which was not available. One difference may count twice: in the list of features and in the comparison that showed it.

## 4. Side-by-Side Results

| Comparison | 1.4 | 1.5 |
|---|---|---|
| Searches, data set A | 152 equal | 152 equal |
| Searches, data set B | 152 equal | 152 equal |
| Sort orders | 51 equal | 51 equal |
| Sort orders with 75,000 items and many ties | 192 equal | 192 equal |
| Sort orders while files change | 96 equal | 96 equal |
| Options windows | 480 equal | 880 equal |
| Menus | 109 equal | no different line |
| Unusual `.efu` lists | 15 equal, 9 different | 18 equal, 6 different |
| Folder sizes while files change | 9 equal, 4 different | 13 equal |
| Highlighted text in the list | | 40 equal, 22 different |
| Column formulas | | 1,722 of 1,724 equal |
| Search preprocessor | | 507 of 508 equal |
| Advanced regular expressions | | 117 equal, 3 different |
| Window commands | | 672 steps, 6 different |
| Screenshots, 11 screens | 10 equal, 1 with 69 different pixels | 8 equal, 3 with 6, 6 and 50 different pixels |

Lite was compared in searches (152 equal), sort orders (51), options (480), menus (109) and the same 11 screens, with the same result as 1.4.

### In the Windows Sandbox

| Comparison | Result |
|---|---|
| Silent installation: files, registry, shortcuts, associations | Same in 1.4 and Lite. In 1.5 only the size shown in **Installed apps** differs |
| Uninstallation: what is removed and what stays | Same |
| Effect of each installation switch | Same in 32 combinations (1.4) and 44 (1.5) |
| Service: name, account, start type, removal | Same |
| NTFS volume read by the service | Same list of files |
| Files created, renamed, moved, changed and deleted, with the program open or closed | Same |

## 5. Performance

Last measurement, in the Windows Sandbox: 200,000 synthetic items, alternating runs, medians. The search time goes from typing to the list being drawn.

| Measure | 1.4 original | 1.4 here | 1.5 original | 1.5 here |
|---|---:|---:|---:|---:|
| Opening, ms | 378 | 293 | 434 | 368 |
| Memory, MB | 21.7 | 42.2 | 26.1 | 48.7 |
| Processor time, ms | 1,641 | 1,094 | 2,008 | 1,367 |
| Search `casa`, ms | 13.3 | 10.3 | 14.3 | 10.1 |
| Search `ext:pdf`, ms | 13.3 | 10.6 | 14.9 | 10.2 |
| Search `regex:"^foto 1\d+5\."`, ms | 14.8 | 14.2 | 16.7 | 14.0 |
| Search `zzz`, no result, ms | 6.8 | 5.9 | 7.8 | 6.3 |
| Search `casa\|nota`, ms | 15.2 | 11.5 | 14.9 | 10.6 |
| Search `size:>5mb`, ms | 12.7 | 10.7 | 14.1 | 9.3 |

- **NTFS volume with about 9,000 items:** indexing took 107 to 174 ms against 186 to 346 ms in 1.4, and 123 to 135 ms against 169 to 183 ms in 1.5.
- **Processor use per search:** in an earlier measurement, 1.4 and Lite spent more processor cycles than the original in 8 of 12 searches, because the work is split between cores. The wall-clock time was still lower.

These numbers come from one computer. No test was made with millions of files.

## 6. Running the Tests

```powershell
python build.py --tests
python tests/test_core.py A --edition 1.4-x86
```

Every test accepts `--edition` (default `1.5-x64`). The messages are in Portuguese, and the last line gives the number of cases and of differences. Results are saved in `build/results/<edition>/`.

| Test | Needs | What it checks |
|---|---|---|
| `test_core.py A\|B` | | Searches and sorting against the Python checker, no window |
| `test_modules.py` | | Language file, NTFS reader on a synthetic image, index file, no window |
| `test_installer.py --zip` | | Contents of the ZIP, no window |
| `test_installer.py` | opens windows | Setup package, wizard pages, then cancels |
| `test_app.py A\|B` | opens windows | The complete program: searches, options, IPC, servers |
| `test_monitor.py` | opens windows | List against disk while files change |
| `test_static.py` | the original, `pefile` | Resources and texts against the original file |
| `perf_side_by_side.py` | the original, opens windows | Time and memory of both |
| `negative_control.py` | | Planted errors are caught |

The original is given with `--original FILE` or with the variable `EVERYTHING_ORIGINAL`.

> [!NOTE]
> The tests that open windows use their own instance and temporary folders, and do not touch an Everything already open. They do not install anything or read real volumes.

### Expected output

With the source as published:

| Test | `1.4-x86` | `1.4-x86-lite` | `1.5-x64` |
|---|---|---|---|
| `test_core.py A` | 127 cases, 0 different | 127, 0 | 127, 1 |
| `test_core.py B` | 127, 0 | 127, 0 | 127, 1 |
| `test_modules.py` | 71, 0 | 71, 0 | 72, 0 |
| `test_static.py` | 16, 0 | 16, 0 | 7, 1 |
| `test_app.py A` | 64, 0 | not run in this layout | 49, 0 |
| `test_monitor.py` | 53, 0 | not run | not run in this layout |
| `test_installer.py` | 6, 0 | not run in this layout | 7, 0 |
| `test_installer.py --zip` | 4, 0 | no ZIP | 4, 0 |

The differences in 1.5 are known. In `test_core.py` it is `dm:lastyear`: the Python checker expects one file more than the original and the reconstruction return. In `test_static.py` it is nine texts of 1.4 that are not in the original 1.5. The tests were left as they are.
