# Known Differences

What does not match the original program. The list comes from the comparisons described in [Verification](verification.md). A feature that nobody compared may also differ.

## 1. General

| Area | Original | Here |
|---|---|---|
| Executable and package | Built by voidtools | Own code compiled with GCC, so the bytes differ |
| Digital signature | Signed | Not signed |
| `Everything.db` | Own format | Another format. Neither reads the other |
| Memory with 200,000 items | 26.1 MB | 48.7 MB |
| Internal switches, such as `-add-volume` and `-create-usn-journal` | Have effect | [Accepted, no effect](reference/switches-without-effect.md) |
| `-choose-language` | | The keyboard focus is on another control |
| A lone `" "` after `-s TEXT` | | Another text in the search box |
| Check for updates on startup | Available | The option is stored, no check is made. **Help > Check for Updates** opens the voidtools download page |
| Thumbnails | | 50 different pixels on the test screen |
| Junction that leads back to a parent folder | Followed until the path is too long | Stops at the repetition. This is deliberate |
| Position of the first window saved by a command-line switch | Chosen by Windows | Another position |

## 2. Not Implemented

| Area | Note |
|---|---|
| `EVERYTHING_PREVIEW_HANDLER` and `content_ifilter_*` | |
| Filter columns and tooltips in the header | |
| `invert-layout:` | Accepted, does not change the layout |
| Windows verbs in the context menu of the folder tree, and dropping files on a folder | |
| Toolbar menu, help for the function under the cursor | |
| Pausing the property index | Only the status bar text changes |
| `-setup-plug-in` and its wizard | The DLL is copied by hand, see [Plug-ins & IPC](plug-ins-and-ipc.md) |
| 1,914 of 3,661 settings | Kept in the file, not read |
| Nine texts of 1.4 that 1.5 does not have | Still in the executable, not shown |

## 3. Different Behaviour

### Searches

The numbers are the results of the same search over the same 475 items.

| Search | Original | Here |
|---|---:|---:|
| `filter:audio\|size:>100` | 0 | 1 |
| `filter:audio\|folder:` | 16 | 1 |
| `size:>100\|size:<5\|filter:image` | 53 | 457 |
| `size:>100\|!filter:image` | 40 | 0 |
| `wfn:filter:audio` | 0 | 1 |
| `size:<>=1kb` | 340 | 418 |
| `isfolder:<>1` | 1 | 15 |
| `len:<formatdatetime:5>` | 0 | 2 |

`filter:` joined to other terms with `|` gives a result that depends on the order of the terms in the original. Here the order counts in another way. `filter:` alone, or inside `< >`, gives the same results.

| Area | Original | Here |
|---|---|---|
| Heavy regular expressions on names of 100 letters or more | Sometimes gives up and hides the item | Continues and shows it |
| Columns written by the preprocessor with regex on | Use the expanded text | Use the typed text |
| `ftp://` lines in a `.txt` list | Read as addresses | Read as names |
| Column formula with a loose `<`, such as `column0:=1<2` | Calculated | Read as text. 2 of 1,724 formulas |
| `randomize:` | | Another order, both are drawn at random |
| Ties in `sort:random` and `sort:run-count` | Keep the order of the previous list | May be in another order |
| Some file properties: title of Ogg, header of 7z with LZMA, streams of AVI, `date-deleted`, `network-index-host` | | Empty, or filled where the original is empty |

### Windows

| Area | Original | Here |
|---|---|---|
| Status bar and title formats | | Rare cases differ |
| Complete word | Enter without a choice keeps the list open | Enter closes the list |
| Commands on the item under the mouse, with the pointer outside the list | Use the focused row | Do nothing |
| `folders_sidebar_*` in sessions, `group_match_case=0`, tolerance in date comparisons | Follow the setting | Ignored or different |
| Indexing progress in the status bar | | Only some of the messages |

### Rename window

| Area | Original | Here |
|---|---|---|
| New format `a%b%` | `a32%` | Another text |
| Fractions and dates inside a formula, such as `<n:1/2>` and `<n:2026-01-02>` | `0,5` and `2023` | `0` |

293 formats were compared, and 4 differ, all of these two kinds.

### Other programs

| Area | Original | Here |
|---|---|---|
| Window message that asks for a fast sort with number 0 | The program closes | Answers 0 |
| Index journal | | The identifier and the numbers are of each run, so they never match. A file that is created and written at once may get one more "File Modify" line |
| Everything Server plug-in | Checks a licence key | The rebuilt one checks no key and always shows "Unlicensed". voidtools sells the licence, so this project has no way around it |

### Drawing

| Area | Difference |
|---|---|
| Preview pane and right-to-left mode | 102 to 4,959 pixels per screen |
| Icon edges, with alternate row colour or under the mouse | 3 to 217 pixels per screen |
| Complete word window | 1 pixel wider, its tooltip 4 pixels wider |
| Search header icons | Up to 2 pixels |

## 4. Not Tested

| Area | Reason |
|---|---|
| ReFS on a real volume | None was available |
| Look of controls under the mouse and pressed | Not compared |
| Undo and redo of file operations | They use the undo history of Windows |
| Applying the volume pages of the options | Not run |
| Display scaling of 125% and 150% | Not run |
| Indexes with millions of files | The largest had 200,000 items |
| Windows versions other than 11 | Not run |
| Keys Del, Ctrl+C, Ctrl+X, Ctrl+V and dragging in the folder tree | Written, never exercised: they use the Recycle Bin, the clipboard and the mouse |
| Preprocessor functions `shell`, `clipboard`, `getenv` and `include` | Never run in the tests |
| `taskbar_notification_title_format` | Not measured |
| Switches that add volumes or change the USN journal | They act on real disks |
