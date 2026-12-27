# Search Guide

How the search box is read. The rules follow the original version. Differences are in [Known Differences](known-differences.md), and every accepted name is in [Search Names](reference/search-names.md). The parser and the evaluator are in `src/query.c`.

## 1. Operators

| Typed | Meaning |
|---|---|
| `a b` | both terms |
| `a \| b` | either term |
| `!a` | not this term |
| `<a \| b> c` | grouping |
| `"a b"` | the exact text, spaces included |
| `*` and `?` | any text, any single character. With a wildcard the pattern must match the whole name, unless `match_whole_filename_when_using_wildcards=0` |

The settings `allow_literal_operators` and `allow_round_bracket_parenthesis`, both off by default, add the words `AND`, `OR`, `NOT` and the use of `( )` for grouping.

`OR` binds tighter than `AND`: `a b|c` means `a` and either `b` or `c`. With `operator_precedence=1` it is the other way round.

## 2. Modifiers and Functions

A **modifier** changes how the next term is compared: `case:Report`, `path:src`, `file:notes`, `regex:^a.*t$`, `wholeword:car`.

A **function** compares a property: `size:>1mb`, `ext:jpg;png`, `dm:today`.

| Group | Examples |
|---|---|
| Type of item | `file:`, `folder:`, `root:`, `empty:` |
| Matching | `case:`, `wholeword:`, `wholefilename:`, `path:`, `diacritics:`, `regex:`, `wildcards:` |
| Name | `ext:`, `startwith:`, `endwith:`, `len:`, `char:` |
| Place | `infolder:`, `parent:`, `child:`, `parents:`, `filelist:`, `shell:` |
| Counts | `childcount:`, `childfilecount:`, `childfoldercount:`, `runcount:`, `count:` |
| Contents | `content:`, `utf8content:`, `utf16content:`, `ansicontent:` |
| Media | `width:`, `height:`, `dimensions:`, `bitdepth:`, `orientation:`, `title:`, `artist:`, `album:`, `genre:`, `track:` |
| Duplicates | `dupe:`, `sizedupe:`, `dmdupe:`, `dcdupe:`, `attribdupe:`, `namepartdupe:` |

> [!NOTE]
> Contents, images and media are not indexed. These functions open each candidate file, so combine them with a cheaper term, as in `ext:txt content:invoice`.

## 3. Comparisons and Ranges

Functions that take a value accept `>`, `>=`, `<`, `<=`, `=` and a range written with `..` or `-`, as in `size:1mb..5mb`.

## 4. Sizes

Units are powers of 1,024: `kb`, `mb`, `gb`, `tb`, `pb`, `eb`.

| Word | Bytes |
|---|---|
| `empty` | 0 |
| `tiny` | 1 to 10,240 |
| `small` | 10,241 to 102,400 |
| `medium` | 102,401 to 1,048,576 |
| `large` | 1,048,577 to 16,777,216 |
| `huge` | 16,777,217 to 134,217,728 |
| `gigantic` | more than 134,217,728 |
| `unknown` | items without a known size |

A value with a unit is the exact byte count. In 1.4 it is a range of 1,024 bytes.

## 5. Dates

| Form | Examples |
|---|---|
| Words | `today`, `yesterday`, `tomorrow`, `unknown` |
| Relative periods | `thisweek`, `lastmonth`, `prevyear`, `nextweek`, `last2hours`, `past30days` |
| Month or weekday | `january`, `jan`, `monday`, `mon` |
| ISO | `2026`, `2026-12`, `2026-12-26`, `2026-12-26T14:30:05` |
| Compact | `202612`, `20261226`, `20261226T1430` |
| Local | `26/12/2026`, in the day and month order of the Windows settings |

Also `ytd` and `mtd`, singular units (`last1hour`) and the word `previous`. `lastmonth` counts back from this moment, while `prevmonth` is the previous calendar month.

## 6. Accents and Case

- Without `case:`, letters are folded by tables extracted from the original, not by Windows. `ø` matches `o`, `ł` matches `l`, `①` matches `1`.
- Without `diacritics:`, accents are ignored: `relatorio` finds `relatório`.
- Combining accents stored apart from their letter are ignored too, in the typed text and in the names.

## 7. Regular Expressions

`regex:` turns the rest of the term into an expression, and the **Regex** option applies it to the whole search box. The engine is `src/regex.c`, a backtracking matcher written for this project. It is not PCRE.

It knows `. [] ^ $ | () * + ? {n,m}`, lazy forms, `\d \w \s \b`, back-references, look-ahead, look-behind and atomic groups, and also `\K`, named groups, `\g`, recursion, conditionals, `(?|…)`, `(?x)`, `(?U)`, `(?J)` and up to 99 groups.

A match gives up after 2,000,000 steps, and the item is not shown.

## 8. Filters and Macros

`Filters.csv` stores the filters. Each one may have a macro name usable in the search box: with the default filters, `audio: live` finds sound files with `live` in the name. Alternative names also work, such as `photos:` for `image:` and `docs:` for `doc:`.

## 9. What 1.4 Does Not Have

### Column formulas

`column0:=` to `columnF:=` fill a column with the result of an expression. There are 220 functions for text, paths, numbers, dates, bits, hashes and regex.

```text
ext:jpg column0:=$size:*2 sort:column0
```

### Preprocessor

Text such as `[name:arguments]` is replaced before the search is read. There are 237 functions, plus `define`, `ifdef` and `include`.

### View terms

Some terms change the window instead of filtering: `columns:`, `add-columns:`, `view:details`, `preview:`, `sort:`, `folders-first:`, `on-top:`. The previous state returns when the term is removed.

### Search history in time

`no-new-results:`, `new-results-only:` and `requery:` control how the list follows changes made after the search.

## 10. Sorting

Sorts can be chosen in the header, in **View > Sort by**, with `sort:` in the search box, or with `-sort`. The index keeps each sorted order until a file changes, so repeating a search does not sort again. Names are compared with weight tables extracted from the original, because the Windows comparison gives another order.

`sort:` accepts any property name, and also wins over the order asked by another program, such as `es.exe -sort size`. A name it does not know is read by its first letter: `n` is the name, `p` or `l` the path, `s` the size and `d` the date modified. Any other leaves the order as it was.
