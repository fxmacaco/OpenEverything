# Known Differences

What does not match the original program. The list comes from the comparisons described in [Verification](verification.md). A feature that nobody compared may also differ.

## 1. General

| Area | Original | Here |
|---|---|---|
| Executable and package | Built by voidtools | Own code compiled with GCC, so the bytes differ |
| Digital signature | Signed | Not signed |
| `Everything.db` | Own format | Another format. Neither reads the other |
| Memory with 200,000 items | 21.7 MB | 42.2 MB |
| Internal switches, such as `-monitor-pause` | Have effect | [Accepted, no effect](reference/switches-without-effect.md) |
| Check for updates on startup | Available | The option is stored, no check is made. **Help > Check for Updates** opens the voidtools download page |
| **Monitor changes** of an `.efu` list | Available | The option is stored, but the list is read again only at the next start or rebuild |
| Item of an `.efu` list without a size | Empty column | Shows 0 KB |
| Thumbnails | | 69 different pixels on the test screen |
| Junction that leads back to a parent folder | Followed until the path is too long | Stops at the repetition. This is deliberate |
| Position of the first window saved by a command-line switch | Chosen by Windows | Another position |
| Setup engine | NSIS | Own program with the same pages. The **Installing** page passes faster |
| Repeated lines in an `.efu` list | One of them stays, with no fixed rule | Always the last one |
| Folder moved to another folder while the program is open | Empty in the index until the next full read | Its contents stay visible |

## 2. Not Tested

| Area | Reason |
|---|---|
| ReFS on a real volume | None was available |
| Look of controls under the mouse and pressed | Not compared |
| Undo and redo of file operations | They use the undo history of Windows |
| Applying the volume and network pages of the options | Not run |
| Display scaling of 125% and 150% | Not run |
| Indexes with millions of files | The largest had 200,000 items |
| Windows versions other than 11 | Not run |
