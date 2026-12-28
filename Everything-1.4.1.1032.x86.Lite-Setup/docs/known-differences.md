# Known Differences

What does not match the original program. The list comes from the comparisons described in [Verification](verification.md). A feature that nobody compared may also differ.

## 1. General

| Area | Original | Here |
|---|---|---|
| Executable and package | Built by voidtools | Own code compiled with GCC, so the bytes differ |
| Digital signature | Signed | Not signed |
| `Everything.db` | Own format | Another format. Neither reads the other |
| Memory with 200,000 items | 21.7 MB | 42.2 MB |
| Internal switches, such as `-create-usn-journal` | Have effect | [Accepted, no effect](reference/switches-without-effect.md) |
| `-path-instance`, `-version-instance` | Choose the name of the instance | Ignored |
| Check for updates on startup | Available | The option is stored, no check is made. **Help > Check for Updates** opens the voidtools download page |
| Thumbnails | | 69 different pixels on the test screen |
| Junction that leads back to a parent folder | Followed until the path is too long | Stops at the repetition. This is deliberate |
| Setup engine | NSIS | Own program with the same pages. The **Installing** page passes faster |
| After the installer closes | An empty `ns*.tmp\Everything` folder stays in `%TEMP%` | Nothing stays |
| Repeated lines in an `.efu` list | One of them stays, with no fixed rule | Always the last one |
| Folder moved to another folder while the program is open | Empty in the index until the next full read | Its contents stay visible |

## 2. Not Tested

| Area | Reason |
|---|---|
| ReFS on a real volume | None was available |
| Look of controls under the mouse and pressed | Not compared |
| Undo and redo of file operations | They use the undo history of Windows |
| Applying the volume pages of the options | Not run |
| Display scaling of 125% and 150% | Not run |
| Indexes with millions of files | The largest had 200,000 items |
| Windows versions other than 11 | Not run |
| Installation in another folder and on top, installation switches, saved settings and NTFS volume with this package | Run only with the complete 1.4 |
