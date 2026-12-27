# Offline Help

**The help of Everything as web pages and as one file, `Everything.chm`, with the script that builds it.**

## Structure

```text
offline-help/
├── build.py        # chm/ to Everything.chm, without HTML Help Workshop
├── search.py       # the index of words behind the Search tab
├── tables/         # settings of the word splitter, taken from the official .chm
├── chm/            # pages, contents and index taken from the official .chm
└── html/           # the web version of the help
```

Both have 113 pages and 37 images.

## Build

Requires Python 3.

```powershell
python build.py
```

| Output | Bytes | SHA-256 |
|---|---:|---|
| `build/Everything.chm` | 1,962,430 | `c6a335352fe8d96ee24ad43da50837beb67fb7870a452ad4d16cc461da302336` |

## Use

Open `build/Everything.chm`, or any page of `html/`. In 1.5, **Help** opens `Everything.chm` when the file is beside `Everything.exe`, and the voidtools site otherwise.

## Known Differences

| Area | Official file | Here |
|---|---|---|
| Size | 1,225,540 bytes, compressed | 1,962,430 bytes, not compressed |
| Index of words | 53,164 positions | 53,180 positions, 52,609 of them equal. Four single letters more, no word less |

## Verification

The Windows help program unpacked the file built here, and the 153 files inside were equal to the ones in `chm/`. It opened with the same window, contents, index and pages.

The **Search** tab was compared by typing 17 searches in both files: words, phrases, `*`, `AND`, `OR`, `NOT`, `NEAR` and a word that does not exist. The lists of topics were equal in all of them.

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything.chm.zip` | 1,211,970 | `61c36362409ca714c1c7c5dde024ba1949f54e375d49c06d7ece79e239af511b` |
| `Everything.html.zip` | 1,494,642 | `c3776ae6633f44437d13e3dbcff39d285fdfaee8fe8e199909109a4743dbea33` |

## License & Legal

The pages are by voidtools. `build.py` and `search.py` are of this project, under the [MIT License](../../LICENSE).
