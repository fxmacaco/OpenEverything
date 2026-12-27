# Search Reference

Every function and modifier name the search box accepts, extracted from `src/query.c`. What they mean and how they combine is in [Search](../search.md).

## 1. Functions

84 names.

### Size and count

| | | | | | |
|---|---|---|---|---|---|
| `size:` | `len:` | `parents:` | `depth:` | `runcount:` | `childcount:` |
| `childfilecount:` | `childfoldercount:` | `stemlen:` | `count:` |  |  |

### Dates

| | | | | | |
|---|---|---|---|---|---|
| `datemodified:` | `dm:` | `datecreated:` | `dc:` | `dateaccessed:` | `da:` |
| `daterun:` | `dr:` | `recentchange:` | `rc:` |  |  |

### Name, type and attributes

| | | | | | |
|---|---|---|---|---|---|
| `ext:` | `attributes:` | `attribute:` | `attrib:` | `type:` | `extension:` |
| `char:` | `startwith:` | `endwith:` |  |  |  |

### Place

| | | | | | |
|---|---|---|---|---|---|
| `infolder:` | `parent:` | `nosubfolders:` | `child:` | `filelistfilename:` | `filelist:` |
| `fsi:` | `frn:` | `shell:` | `root:` | `empty:` |  |

### Contents (reads the file)

| | | | | | |
|---|---|---|---|---|---|
| `content:` | `ansicontent:` | `contenta:` | `wcharcontent:` | `unicodecontent:` | `contentw:` |
| `utf16content:` | `utf16lecontent:` | `utf16becontent:` | `utf8content:` |  |  |

### Images and media (reads the file)

| | | | | | |
|---|---|---|---|---|---|
| `width:` | `wide:` | `height:` | `high:` | `dimensions:` | `dimension:` |
| `bitdepth:` | `orientation:` | `title:` | `artist:` | `album:` | `comment:` |
| `genre:` | `track:` |  |  |  |  |

### Duplicates

| | | | | | |
|---|---|---|---|---|---|
| `dupe:` | `sizedupe:` | `dupesize:` | `datecreateddupe:` | `dcdupe:` | `dupedc:` |
| `datemodifieddupe:` | `dmdupe:` | `dupedm:` | `dateaccesseddupe:` | `dadupe:` | `dupeda:` |
| `attributesdupe:` | `attribdupe:` | `dupeattrib:` | `namepartdupe:` | `dupenamepart:` | `attributedupe:` |
| `namedupe:` | `dupename:` |  |  |  |  |

## 2. Modifiers

33 names. A modifier changes the term that follows it, as in `case:Report` or `file:notes`.

| | | | | | |
|---|---|---|---|---|---|
| `wholefilename:` | `wfn:` | `exact:` | `nowholefilename:` | `nowfn:` | `noexact:` |
| `file:` | `files:` | `nofolders:` | `folders:` | `folder:` | `nofiles:` |
| `nofileonly:` | `nofolderonly:` | `path:` | `nopath:` | `case:` | `nocase:` |
| `regex:` | `noregex:` | `diacritics:` | `nodiacritics:` | `wholeword:` | `ww:` |
| `wholewords:` | `nowholeword:` | `noww:` | `nowholewords:` | `utf8:` | `noascii:` |
| `ascii:` | `wildcards:` | `nowildcards:` |  |  |  |
