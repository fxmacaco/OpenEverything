# Index & Database Guide

Where the file names come from, how they stay current, and how they are stored. The code is in `src/index.c`, `src/db.c` and `src/servico.c`.

## 1. Sources

| Source | How it is read | How it is kept current |
|---|---|---|
| NTFS volume | The Master File Table, record by record | USN journal |
| ReFS volume | Folder scan | Not tested on a real volume |
| Folder | Folder scan | `ReadDirectoryChangesW`, and scheduled rescans |
| File list (`.efu`) | The file | Read again at the next start, if its date or size changed |
| ETP server | The remote program answers each search | Not indexed here |

The folder scan does not enter a junction that leads back to a folder already on the path. The original follows it until the path is too long.

Internal NTFS records, numbers 0 to 15, are not shown.

## 2. The Service

Reading a volume needs administrator rights. The service lets the program run without them: it opens the volume and hands the records over through a named pipe.

- **Pipe:** `\\.\PIPE\Everything Service`, or `\\.\PIPE\Everything Service (NAME)` for an instance.
- **Default access:** `D:(A;OICI;GRGW;;;AU)`, which lets signed-in users read and write.
- **Who is accepted:** only a program with the same path as the service itself. The policy value `service_allow_untrusted_connections` under `HKLM\Software\Policies\voidtools\Everything` turns that check off.
- **What can be opened:** only `\\.\X:` and `\\?\Volume{…}`.

Each request is `{u32 size, u32 command, data}` and each answer is `{u32 size, u32 type, data}`.

| Answer type | Meaning |
|---|---|
| 0 | Success |
| 1 | The journal has new data |
| 2 | The journal was lost |
| 5 | Windows error code |

| Command | Action |
|---|---|
| `0x00` | Ping |
| `0x01`, `0x02` | Open and close a volume |
| `0x03` | Stop |
| `0x10`, `0x11`, `0x30`, `0x31` | Query the journal |
| `0x12`, `0x32` | Read the journal |
| `0x13` | NTFS geometry |
| `0x14`, `0x15` | Walk the MFT, next block |
| `0x16` | One record |
| `0x20` to `0x26` | Journal monitors |
| `0x50` to `0x52` | Arm, remove and wake a wait |

## 3. Live Changes

A change is applied to the index and to every open list, without searching again: the changed item is checked against the current search and put in its place. Folder sizes follow at the same moment.

Measured in the Windows Sandbox on an NTFS volume: a created, renamed or deleted file appeared in 1 to 3 ms.

### The index journal

With `journal=1`, each change is also written to a list in memory, shown by **Index > Index Journal**, by `es.exe -journal` and by Everything Server. The journal gets a new identifier each time the program starts or the index is rebuilt.

## 4. `Everything.db`

> [!IMPORTANT]
> This format is not the one of the original. Neither program reads the index of the other.

All numbers are little-endian.

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | Signature `0x42524545` |
| 4 | 4 | Version, 2 |
| 8 | 4 | Number of folders |
| 12 | 4 | Number of files |
| 16 | | Folders, then files |

Each item has 60 bytes followed by its name:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | Position of the parent folder, or -1 |
| 4 | 8 | Size |
| 12 | 8 | Date modified |
| 20 | 8 | Date created |
| 28 | 8 | Date accessed |
| 36 | 8 | Date recently changed |
| 44 | 8 | NTFS file reference |
| 52 | 4 | Attributes. Bit 31 marks a folder known only from the path of a listed file |
| 56 | 2 | Length of the name |
| 58 | 2 | Length of the file list name |
| 60 | | Name and file list name, UTF-16 without terminator |

After the items there may be a block `0x31474643` with the configuration the index was built from and the next rescan time of each folder.

With the default settings the file is saved when the program closes and by `-update`. Reading the folders again does not save it. The original does the same. The file is written to `Everything.db.tmp` and then renamed. A file with another signature, another version or impossible sizes is ignored, and the index is built again.

If the index came only from folders and lists, and the configuration is the same, the saved file is used without scanning again. With volumes, the saved file is shown at once while the volumes are read again in the background, and the new index then takes its place.
