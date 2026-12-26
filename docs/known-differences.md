# Known Differences

What does not match the original programs. The list comes from the comparisons described in [Verification](verification.md). A feature that nobody compared may also differ.

## 1. All Editions

| Area | Original | Here |
|---|---|---|
| Executable and packages | Built by voidtools | Own code compiled with GCC, so the bytes differ |
| Digital signature | Signed | Not signed |
| `Everything.db` | Own format | Another format. Neither reads the other |
| Memory with 200,000 items | 22 to 26 MB | 42 to 49 MB |
| Internal switches, such as `-add-column`, `-dark-theme` and `-monitor-pause` | Have effect | [Accepted, no effect](reference/switches-without-effect.md) |
| Check for updates on startup | Available | The option is stored, no check is made. **Help > Check for Updates** opens the voidtools download page |
| **Monitor changes** of an `.efu` list | Available | The option is stored, but the list is read again only at the next start or rebuild |
| Item of an `.efu` list without a size | Empty column | Shows 0 KB |
| Thumbnails | | 69 different pixels in 1.4 and 50 in 1.5 on the test screen |
| Junction that leads back to a parent folder | Followed until the path is too long | Stops at the repetition. This is deliberate |
| Position of the first window saved by a command-line switch | Chosen by Windows | Another position |
| Setup engine | NSIS in 1.4 | Own program with the same pages. The **Installing** page passes faster |

## 2. Only 1.4

| Area | Original | Here |
|---|---|---|
| Repeated lines in an `.efu` list | One of them stays, with no fixed rule | Always the last one |
| Folder moved to another folder while the program is open | Empty in the index until the next full read | Its contents stay visible |

## 3. Only 1.5

### Not implemented

| Area | Note |
|---|---|
| Plug-ins | None is loaded. This includes the HTTP and ETP servers |
| `EVERYTHING_PREVIEW_HANDLER` and `content_ifilter_*` | |
| `invert-layout:`, filter columns and tooltips in the header | |
| Windows verbs in the context menu of the folder tree, and dropping files on a folder | |
| Toolbar menu, help for the function under the cursor | |
| Pausing the property index | Only the status bar text changes |
| About 2,600 settings | Kept in the file, not read |
| Nine texts of 1.4 that 1.5 does not have | Still in the executable, not shown |

### Different behaviour

| Area | Original | Here |
|---|---|---|
| Searches that read files (`content:`, `orientation:` and similar) | Run in the background, with `Querying...` | Hold the window until they end. The final results were equal in the 8 cases measured |
| Heavy regular expressions on names of 100 letters or more | Sometimes gives up and hides the item | Continues and shows it |
| Preprocessor: `getsetting`, `bookmark`, `getproperty`, `getsize`, `getdate…`, `getattributes` | Return a value | Empty |
| Preprocessor: `%variable%` inside brackets | Expanded | Not expanded |
| Preprocessor with regex on, and `sort:` or columns written by it | Use the expanded text | Use the typed text |
| Column formula with a loose `<`, such as `column0:=1<2` | Calculated | Read as text. 2 of 1,724 formulas |
| `nocase:hex:42` | 3 results | 19 results with the same data |
| `folder:!file:x`, `name:len:2`, `name:doc:ab` | | Different results |
| `name-part:casa`, `content:abacaxi;banana`, `aspectratio:>1` | | Different results |
| `dupe:<term` and `distinct:<term`, with the sign right after the colon | The term is ignored | The term is searched |
| `æ` and `ae`, `ß` and `ss` | | Compared in another way |
| `randomize:`, and `sizedupe:` on folders | | Another order |
| Some file properties: title of Ogg, header of 7z with LZMA, streams of AVI, `date-deleted`, `network-index-host` | | Empty, or filled where the original is empty |
| Status bar and title formats | | Rare cases differ |
| Complete word | Enter without a choice keeps the list open | Enter closes the list |
| Commands on the item under the mouse, with the pointer outside the list | Use the focused row | Do nothing |
| `folders_sidebar_*` in sessions, `group_match_case=0`, tolerance in date comparisons | Follow the setting | Ignored or different |

### Drawing

| Area | Difference |
|---|---|
| Preview pane and right-to-left mode | 102 to 4,959 pixels per screen |
| Icon edges, with alternate row colour or under the mouse | 3 to 217 pixels per screen |
| Column widths in full screen | 109 and 355 instead of 256 and 256 |
| Complete word window | 1 pixel wider, its tooltip 4 pixels wider |
| Search header icons | Up to 2 pixels |
| Indexing progress in the status bar | Only some of the messages |

## 4. Not Tested

| Area | Reason |
|---|---|
| ReFS on a real volume | None was available |
| Look of controls under the mouse and pressed | Not compared |
| Undo and redo of file operations | They use the undo history of Windows |
| Applying the volume and network pages of the options | Not run |
| Display scaling of 125% and 150% | Not run |
| Indexes with millions of files | The largest had 200,000 items |
| Windows versions other than 11 | Not run |
| Keys Del, Ctrl+C, Ctrl+X, Ctrl+V and dragging in the 1.5 folder tree | Written, never exercised: they use the Recycle Bin, the clipboard and the mouse |
| Preprocessor functions `shell`, `clipboard`, `getenv` and `include` | Never run in the tests |
| `taskbar_notification_title_format` | Not measured |
