# Language Pack

**The texts of `Everything.lng` in plain text, and the tool that makes the file again.** There are 51 languages, with 3,776 texts each.

## Structure

```text
language-pack/
├── lng.py          # text files to .lng, and back
└── strings/        # one file per language, such as 14-1040.txt
```

The name of each file is the position in the pack and the Windows number of the language. 1040 is Italian, for example.

## Use

```powershell
python lng.py build                                   # strings/ to Everything.lng
python lng.py unpack Everything.lng D:\texts          # any Everything.lng to text files
```

Put `Everything.lng` beside `Everything.exe`. This pack has the texts of 1.5, and also works in 1.4, which uses the first texts.

## Format of the Text Files

- UTF-8. The first line has the number, the name, the right-to-left flag and a header number of the language.
- Each other line is one text, in the order of the numbers of the program. Line 2 is text 0.
- Backslash, line feed, carriage return and tab are written as `\\`, `\n`, `\r` and `\t`. A byte that is not valid UTF-8 is `\xNN`.
- A line with only `\0` is a text without translation. The program then uses English.

## Verification

`lng.py build` gives the official file again, byte by byte: 1,497,630 bytes. The same was checked with the files of 1.4.1.1032 and 1.5.0.1424b, by unpacking and building them again.

## Origin

| File | Bytes | SHA-256 |
|---|---:|---|
| `Everything.lng.zip` | 1,496,820 | `b29589c69480acca1a0fb187fd49ac1d033e09ed02ac77ba96b9b39a0f73eca8` |

## License & Legal

The translations are by voidtools and its users. `lng.py` is of this project, under the [MIT License](../../LICENSE).
