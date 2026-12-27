# Command Line Guide

`Everything.exe [file list | folder | search] [-switches]`

Switches start with `-`, `--` or `/`. Case does not matter, and neither do hyphens inside a name: `-newwindow` and `-new-window` are the same. The parser is `parse()` in `src/main.c`.

If the program is already open with the same instance name, the command line is passed to it and the new process ends.

> [!IMPORTANT]
> The first unknown switch stops the reading. What came before it is applied, what comes after is ignored, only the help window opens, and the exit code is 1. Nothing is indexed or saved.

An argument without `-` is an `.efu` or `.txt` file list, an existing file or folder, or else a search.

## 1. Searching

| Switch | Effect |
|---|---|
| `-s TEXT`, `-search TEXT` | Sets the search |
| `-p PATH`, `-path PATH` | Searches inside a folder and its subfolders |
| `-parent PATH` | Shows only the direct contents of a folder |
| `-parentpath PATH` | The same, for the folder that contains `PATH` |
| `-filename NAME` | Searches for the exact text |
| `-name-part FILE` | Searches for the name of a file without folder and extension |
| `-filter NAME`, `-bookmark NAME` | Applies a filter or a bookmark |
| `-sort NAME` | `Name`, `Path`, `Size`, `Extension`, `Type`, `Date Modified`, `Date Created`, `Attributes`, `File List Filename`, `Run Count`, `Date Recently Changed`, `Date Accessed` or `Date Run` |
| `-sort-ascending`, `-sort-descending` | Direction |
| `-case`, `-matchpath`, `-regex`, `-wholeword` (`-ww`), `-diacritics` | Turns a search option on. With `no` in front, turns it off |
| `-rename FILES`, `-copyto FILES`, `-moveto FILES` | Opens the rename, copy or move window for the files that follow, and ends |
| `-select FILE` | Selects a result |
| `-url es:TEXT` | Opens a search from an `ES:` link |

## 2. Window

| Switch | Effect |
|---|---|
| `-newwindow`, `-nonewwindow` | Uses a new window or the open one |
| `-toggle-window` | Closes the window if it is in front, shows it otherwise |
| `-startup` | Starts in the background |
| `-close`, `-quit` (`-exit`) | Closes the window, or ends the program |
| `-ontop`, `-noontop` | Always on top |
| `-maximized`, `-minimized`, `-fullscreen` | Window state, each with a `no` form |
| `-details`, `-thumbnails`, `-thumbnail-size N` | View |

## 3. Index and Files

| Switch | Effect |
|---|---|
| `-config FILE` | Settings file. Lists and index go to its folder |
| `-db FILE` | Index file |
| `-instance NAME` | Runs apart from other instances |
| `-first-instance` | Ends if the instance is already running |
| `-reindex` | Rebuilds the index |
| `-rescan-all` | Reads the folders again |
| `-update` | Saves the index |
| `-nodb` | Neither loads nor saves the index |
| `-read-only` | Does not change the index |
| `-filelist FILE`, `-edit FILE` | Opens a file list, or its editor |
| `-create-file-list FILE FOLDER` | Writes a file list and ends, without a window |
| `-create-file-list-exclude-files LIST` | Skips files, by patterns separated by `;` |
| `-create-file-list-exclude-folders LIST` | Skips folders |
| `-create-file-list-include-only-files LIST` | Only files that match |

Example:

```powershell
.\Everything.exe -create-file-list "D:\music.efu" "D:\Music" -create-file-list-include-only-files "*.mp3;*.flac"
```

## 4. Network

| Switch | Effect |
|---|---|
| `-connect USER:PASSWORD@HOST:PORT` | Opens the index of an ETP server |
| `-drive-links`, `-server-share-links`, `-admin-server-share-links`, `-ftp-links` | How its files are opened |

> [!WARNING]
> A password on the command line is visible to other programs on the computer. ETP sends it without encryption.

## 5. System Integration

These switches change Windows and then the program ends. Those that need administrator rights ask for elevation.

| Switch | Effect |
|---|---|
| `-install-service`, `-uninstall-service`, `-start-service`, `-stop-service` | The service that reads NTFS volumes |
| `-install-service-pipe-name NAME`, `-install-service-security-descriptor SDDL` | Its pipe |
| `-service-pipe-name NAME` | The pipe the program connects to |
| `-install-client-service`, `-uninstall-client-service`, `-start-client-service`, `-stop-client-service` | Runs the program itself as a service |
| `-app-data`, `-no-app-data` | Settings per user, or in the program folder |
| `-enable-run-as-admin`, `-disable-run-as-admin` | Always start as administrator |
| `-choose-volumes`, `-no-choose-volumes` | Whether volumes are included automatically |
| `-enable-update-notification`, `-disable-update-notification` | Stores the setting. No check is made, see [Known Differences](known-differences.md) |
| `-language ID` | Interface language |
| `-install-ITEM`, `-uninstall-ITEM` | `folder-context-menu`, `start-menu-shortcuts`, `desktop-shortcut`, `quick-launch-shortcut`, `url-protocol`, `efu-association`, `run-on-system-startup` |

The switches used by the setup program are in [Installer](installer.md#3-switches-of-everythingexe).

## 6. Diagnosis

| Switch | Effect |
|---|---|
| `-debug`, `-console` | Opens a console with the log |
| `-debug-log` | Writes `%TEMP%\Everything Debug Log.txt` |
| `-verbose`, `-noverbose` | More or less detail |
| `-?`, `-h`, `-help` | Help window, exit code 0 |

## 7. Switches That Are Not in the Help Window

| Switch | Effect |
|---|---|
| `-focus-top-result`, `-focus-results`, `-focus-last-run-result`, `-focus-most-run-result` | Selects the first result and moves the focus to the list |
| `-focus-bottom-result` | The same with the last result |
| `-monitor-pause`, `-monitor-resume` | Stops and resumes following changes on disk |
| `-choose-language` | Opens only the options, on the **General** page |

## 8. Names Without Effect

The original has switches that are not in its help window. Most of them work here too, such as `-focus-top-result` and `-monitor-pause`. 9 of 124 names are accepted but do nothing, among them `-create-usn-journal`. The full list is in [Switches Without Effect](reference/switches-without-effect.md).

The help window shows the original text, so it also describes some of these names.

## 9. Commands Typed in the Search Box

Type the command and press Enter. The code is in `src/comandos.c`. The prefix `/` can be changed with `search_command_prefix`.

| Typed | Effect |
|---|---|
| `/rebuild`, `/reindex` | Rebuilds the index |
| `/update` | Reads the folders again |
| `/monitor_pause`, `/monitor_resume` | Pauses or resumes live changes |
| `/config_save FILE`, `/config_load FILE` | Saves or loads the settings |
| `/debug`, `/debug_log`, `/verbose` | Diagnosis |
| `/restart`, `/quit`, `/close`, `/closeall`, `/help` | Program and windows |
| `/command ID` | Runs a menu command by number |
| `/name` | Shows a setting |
| `/name=value` | Changes a setting |
| `about:`, `about:config`, `about:license`, `about:home`, `about:options` | Opens a window or the settings file |
