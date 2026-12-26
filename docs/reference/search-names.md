# Search Reference

Every function and modifier name the search box accepts, extracted from `src/query.c` (1.4) and `src/cw15t.h` (1.5). What they mean and how they combine is in [Search](../search.md).

## 1. Functions in 1.4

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

## 2. Modifiers in 1.4

33 names. A modifier changes the term that follows it, as in `case:Report` or `file:notes`.

| | | | | | |
|---|---|---|---|---|---|
| `wholefilename:` | `wfn:` | `exact:` | `nowholefilename:` | `nowfn:` | `noexact:` |
| `file:` | `files:` | `nofolders:` | `folders:` | `folder:` | `nofiles:` |
| `nofileonly:` | `nofolderonly:` | `path:` | `nopath:` | `case:` | `nocase:` |
| `regex:` | `noregex:` | `diacritics:` | `nodiacritics:` | `wholeword:` | `ww:` |
| `wholewords:` | `nowholeword:` | `noww:` | `nowholewords:` | `utf8:` | `noascii:` |
| `ascii:` | `wildcards:` | `nowildcards:` |  |  |  |

## 3. Functions in 1.5

926 names, as offered by **Complete word**. Hyphens are optional: `date-modified:` and `datemodified:` are the same function. The parser also accepts shorter aliases, in `src/funp15.h`.

<details>
<summary>Show all functions</summary>

| | | | | |
|---|---|---|---|---|
| `7z-file-count:` | `7z-filenames:` | `35mm-focal-length:` | `a-align:` | `add-columns:` |
| `add-layout:` | `a-format:` | `a-label:` | `album:` | `album-artists:` |
| `alignment-requirement:` | `allocation-size:` | `alternate-data-stream-ansi:` | `alternate-data-stream-count:` | `alternate-data-stream-hex:` |
| `alternate-data-stream-names:` | `alternate-data-stream-text-plain:` | `alternate-data-stream-utf8:` | `alternate-data-stream-utf16:` | `alternate-data-stream-utf16be:` |
| `alternate-row-color:` | `altitude:` | `ancestor:` | `ancestor-attributes:` | `ancestor-child:` |
| `ancestor-child-file:` | `ancestor-child-folder:` | `ancestor-filelist0:` | `ancestor-filelist1:` | `ancestor-filelist2:` |
| `ancestor-filelist3:` | `ancestor-filelist4:` | `ancestor-filelist5:` | `ancestor-filelist6:` | `ancestor-filelist7:` |
| `ancestor-filelist8:` | `ancestor-filelist9:` | `ancestor-name:` | `ancestor-sibling:` | `ancestor-sibling-file:` |
| `ancestor-sibling-folder:` | `and-search:` | `ansi-content:` | `aperture:` | `archive-file-count:` |
| `archive-filenames:` | `artist:` | `ascii-content:` | `aspect-ratio:` | `attributes:` |
| `attributes-dupe:` | `audio-bitrate:` | `audio-bits-per-sample:` | `audio-channels:` | `audio-format:` |
| `audio-sample-rate:` | `audio-track-count:` | `authors:` | `author-url:` | `available-free-disk-size:` |
| `b-align:` | `basename:` | `beats-per-minute:` | `b-format:` | `binary-content:` |
| `binary-type:` | `birth-object-id:` | `birth-volume-id:` | `bit-depth:` | `bitrate:` |
| `bits-per-pixel:` | `bits-per-sample:` | `b-label:` | `bom:` | `bookmarks-sidebar:` |
| `bpm:` | `bpp:` | `brightness:` | `byte-offset-for-partition-alignment:` | `byte-offset-for-sector-alignment:` |
| `byte-order-mark:` | `c-align:` | `camera-maker:` | `camera-model:` | `camera-serial-number:` |
| `case-sensitive-dir:` | `category:` | `c-format:` | `channels:` | `character-count:` |
| `character-encoding:` | `char-range:` | `chars:` | `child:` | `child-attributes:` |
| `child-count:` | `child-count-from-disk:` | `child-date-accessed:` | `child-date-created:` | `child-date-modified:` |
| `child-date-recently-changed:` | `child-date-run:` | `child-file:` | `child-file-attributes:` | `child-file-count:` |
| `child-file-count-from-disk:` | `child-file-date-accessed:` | `child-file-date-created:` | `child-file-date-modified:` | `child-file-date-recently-changed:` |
| `child-file-date-run:` | `child-filelist:` | `child-filelist0:` | `child-filelist1:` | `child-filelist2:` |
| `child-filelist3:` | `child-filelist4:` | `child-filelist5:` | `child-filelist6:` | `child-filelist7:` |
| `child-filelist8:` | `child-filelist9:` | `child-filename:` | `child-file-run-count:` | `child-file-size:` |
| `child-folder:` | `child-folder-attributes:` | `child-folder-count:` | `child-folder-count-from-disk:` | `child-folder-date-accessed:` |
| `child-folder-date-created:` | `child-folder-date-modified:` | `child-folder-date-recently-changed:` | `child-folder-date-run:` | `child-folder-name:` |
| `child-folder-run-count:` | `child-folder-size:` | `child-name:` | `child-occurrence-count:` | `child-run-count:` |
| `child-size:` | `c-label:` | `clear-focus:` | `clear-selection:` | `cluster-size:` |
| `color-representation:` | `column-0:` | `column-0-align:` | `column-0-format:` | `column-0-label:` |
| `column-1:` | `column-1-align:` | `column-1-format:` | `column-1-label:` | `column-2:` |
| `column-2-align:` | `column-2-format:` | `column-2-label:` | `column-3:` | `column-3-align:` |
| `column-3-format:` | `column-3-label:` | `column-4:` | `column-4-align:` | `column-4-format:` |
| `column-4-label:` | `column-5:` | `column-5-align:` | `column-5-format:` | `column-5-label:` |
| `column-6:` | `column-6-align:` | `column-6-format:` | `column-6-label:` | `column-7:` |
| `column-7-align:` | `column-7-format:` | `column-7-label:` | `column-8:` | `column-8-align:` |
| `column-8-format:` | `column-8-label:` | `column-9:` | `column-9-align:` | `column-9-format:` |
| `column-9-label:` | `column-a:` | `column-a-align:` | `column-a-format:` | `column-a-label:` |
| `column-b:` | `column-b-align:` | `column-b-format:` | `column-b-label:` | `column-c:` |
| `column-c-align:` | `column-c-format:` | `column-c-label:` | `column-d:` | `column-d-align:` |
| `column-d-format:` | `column-d-label:` | `column-e:` | `column-e-align:` | `column-e-format:` |
| `column-e-label:` | `column-f:` | `column-f-align:` | `column-f-format:` | `column-f-label:` |
| `columns:` | `comment:` | `company:` | `composer:` | `compressed-bits-per-pixel:` |
| `compressed-size:` | `compression:` | `compression-chunk-shift:` | `compression-cluster-shift:` | `compression-format:` |
| `compression-ratio:` | `compression-unit-shift:` | `computer:` | `conductor:` | `connect-etp-server:` |
| `connect-etp-server-link-type:` | `container-file-count:` | `container-filenames:` | `content:` | `content-created:` |
| `content-group-description:` | `content-max-size:` | `content-max-threads:` | `content-offset:` | `content-provider:` |
| `content-range:` | `content-status:` | `content-type:` | `contrast:` | `copyright:` |
| `count:` | `crc32:` | `crc64:` | `custom-property0:` | `custom-property1:` |
| `custom-property2:` | `custom-property3:` | `custom-property4:` | `custom-property5:` | `custom-property6:` |
| `custom-property7:` | `custom-property8:` | `custom-property9:` | `d-align:` | `date-accessed:` |
| `date-accessed-date:` | `date-accessed-day:` | `date-accessed-day-of-week:` | `date-accessed-dupe:` | `date-accessed-hour:` |
| `date-accessed-month:` | `date-accessed-time:` | `date-acquired:` | `date-changed:` | `date-content-created:` |
| `date-created:` | `date-created-date:` | `date-created-day:` | `date-created-day-of-week:` | `date-created-dupe:` |
| `date-created-hour:` | `date-created-month:` | `date-created-time:` | `date-created-year:` | `date-deleted:` |
| `date-encoded:` | `date-indexed:` | `date-media-created:` | `date-modified:` | `date-modified-date:` |
| `date-modified-day:` | `date-modified-day-of-week:` | `date-modified-dupe:` | `date-modified-hour:` | `date-modified-match:` |
| `date-modified-month:` | `date-modified-time:` | `date-modified-year:` | `date-printed:` | `date-received:` |
| `date-recently-changed:` | `date-released:` | `date-run:` | `date-saved:` | `date-sent:` |
| `date-taken:` | `delete-pending:` | `depth:` | `descendant:` | `descendant-count:` |
| `descendant-file:` | `descendant-file-count:` | `descendant-filelist0:` | `descendant-filelist1:` | `descendant-filelist2:` |
| `descendant-filelist3:` | `descendant-filelist4:` | `descendant-filelist5:` | `descendant-filelist6:` | `descendant-filelist7:` |
| `descendant-filelist8:` | `descendant-filelist9:` | `descendant-folder:` | `descendant-folder-count:` | `descendant-occurrence-count:` |
| `description:` | `details:` | `d-format:` | `digital-signature-name:` | `digital-signature-timestamp:` |
| `digital-zoom:` | `dimensions:` | `director:` | `display-full-path:` | `display-name:` |
| `distinct:` | `distinct-sort:` | `d-label:` | `document-content-type:` | `domain-id:` |
| `drive-type:` | `dupe:` | `dupe-attributes:` | `dupe-count:` | `dupe-date-accessed:` |
| `dupe-date-created:` | `dupe-date-modified:` | `dupe-from:` | `dupe-max:` | `dupe-min:` |
| `dupe-name:` | `dupe-path:` | `dupe-size:` | `dupe-sort:` | `dupe-stem:` |
| `duration:` | `e-align:` | `effective-physical-bytes-per-sector-for-atomicity:` | `e-format:` | `e-label:` |
| `eml-content:` | `empty:` | `encoded-by:` | `encryption-status:` | `end-of-file:` |
| `everything:` | `exif-version:` | `exists:` | `exists-in-filelist0:` | `exists-in-filelist1:` |
| `exists-in-filelist2:` | `exists-in-filelist3:` | `exists-in-filelist4:` | `exists-in-filelist5:` | `exists-in-filelist6:` |
| `exists-in-filelist7:` | `exists-in-filelist8:` | `exists-in-filelist9:` | `exposure-bias:` | `exposure-program:` |
| `exposure-time:` | `ext:` | `extension:` | `extension-frequency:` | `extension-length:` |
| `f-align:` | `f-format:` | `file-date-modified-match:` | `file-exists:` | `file-id:` |
| `filelist:` | `filelist0:` | `filelist1:` | `filelist2:` | `filelist3:` |
| `filelist4:` | `filelist5:` | `filelist6:` | `filelist7:` | `filelist8:` |
| `filelist9:` | `filelist-full-path:` | `filelist-name:` | `file-signature:` | `file-size-match:` |
| `file-storage-info-flags:` | `file-system:` | `file-system-flags:` | `filter-bar:` | `filter-group:` |
| `filters-sidebar:` | `find-dupes:` | `first-1-byte:` | `first-1-bytes:` | `first-2-bytes:` |
| `first-4-bytes:` | `first-8-bytes:` | `first-16-bytes:` | `first-32-bytes:` | `first-64-bytes:` |
| `first-128-bytes:` | `first-256-bytes:` | `first-512-bytes:` | `first-byte:` | `f-label:` |
| `flash-energy:` | `flash-maker:` | `flash-model:` | `f-number:` | `focal-length:` |
| `folder-data-and-names-crc32:` | `folder-data-and-names-crc32-from-disk:` | `folder-data-and-names-crc64:` | `folder-data-and-names-crc64-from-disk:` | `folder-data-and-names-md5:` |
| `folder-data-and-names-md5-from-disk:` | `folder-data-and-names-sha1:` | `folder-data-and-names-sha1-from-disk:` | `folder-data-and-names-sha256:` | `folder-data-and-names-sha256-from-disk:` |
| `folder-data-and-names-sha512:` | `folder-data-and-names-sha512-from-disk:` | `folder-data-crc32:` | `folder-data-crc32-from-disk:` | `folder-data-crc64:` |
| `folder-data-crc64-from-disk:` | `folder-data-md5:` | `folder-data-md5-from-disk:` | `folder-data-sha1:` | `folder-data-sha1-from-disk:` |
| `folder-data-sha256:` | `folder-data-sha256-from-disk:` | `folder-data-sha512:` | `folder-data-sha512-from-disk:` | `folder-date-modified-match:` |
| `folder-depth:` | `folder-exists:` | `folder-names-crc32:` | `folder-names-crc32-from-disk:` | `folder-names-crc64:` |
| `folder-names-crc64-from-disk:` | `folder-names-md5:` | `folder-names-md5-from-disk:` | `folder-names-sha1:` | `folder-names-sha1-from-disk:` |
| `folder-names-sha256:` | `folder-names-sha256-from-disk:` | `folder-names-sha512:` | `folder-names-sha512-from-disk:` | `folders-first:` |
| `folders-first-ascending:` | `folders-first-descending:` | `folder-size-match:` | `folders-last:` | `folders-sidebar:` |
| `fps:` | `frame-count:` | `frame-rate:` | `free-disk-size:` | `from:` |
| `f-stop:` | `full-path:` | `full-path-length:` | `full-path-length-in-utf8-bytes:` | `full-path-list:` |
| `fullscreen-menu:` | `genre:` | `grid-lines:` | `group-colors:` | `group-description:` |
| `group-lines:` | `hardlink-count:` | `hardlink-filenames:` | `header:` | `height:` |
| `hex-content:` | `hex-number:` | `hex-number-range:` | `hidden-slide-count:` | `hide-empty-search-results:` |
| `horizontal-resolution:` | `host-url:` | `ifilter-content:` | `image-id:` | `include-filelist:` |
| `incur-seek-penalty:` | `index-file-id:` | `index-number:` | `index-parent-file-id:` | `index-type:` |
| `in-folder:` | `initial-key:` | `invert-layout:` | `is-bmp:` | `is-directory:` |
| `is-folder:` | `is-gif:` | `is-ico:` | `is-indexed-property:` | `is-jpg:` |
| `is-open:` | `iso-speed:` | `is-pcx:` | `is-png:` | `is-psd:` |
| `is-reconstructed-folder:` | `is-result-omission:` | `is-running:` | `is-temp-result-omissions:` | `is-tga:` |
| `is-tiff:` | `is-webp:` | `is-xyplorer-tag:` | `keywords:` | `kind:` |
| `language:` | `last-2-bytes:` | `last-4-bytes:` | `last-8-bytes:` | `last-16-bytes:` |
| `last-32-bytes:` | `last-64-bytes:` | `last-128-bytes:` | `last-256-bytes:` | `last-512-bytes:` |
| `last-author:` | `last-byte:` | `latitude:` | `layout:` | `leaf:` |
| `length:` | `lens-maker:` | `lens-model:` | `light-source:` | `line-count:` |
| `links-dirty:` | `local-db:` | `location:` | `location-length:` | `logical-bytes-per-sector:` |
| `long-full-path:` | `longitude:` | `long-name:` | `maker-note:` | `manager:` |
| `max-aperture:` | `max-child-depth:` | `max-component-length:` | `max-count:` | `maximum-component-length:` |
| `max-threads:` | `md5:` | `media-created:` | `menu:` | `metering-mode:` |
| `mix-sort:` | `mood:` | `name:` | `name-dupe:` | `name-filelist0:` |
| `name-filelist1:` | `name-filelist2:` | `name-filelist3:` | `name-filelist4:` | `name-filelist5:` |
| `name-filelist6:` | `name-filelist7:` | `name-filelist8:` | `name-filelist9:` | `name-frequency:` |
| `name-length:` | `name-length-in-utf8-bytes:` | `name-len-in-utf8-bytes:` | `network-index-host:` | `new-results-only:` |
| `new-search:` | `no-alternate-row-color:` | `no-background-search:` | `no-bookmarks-sidebar:` | `no-clear-focus:` |
| `no-clear-selection:` | `no-dupe:` | `no-filter-bar:` | `no-filters-sidebar:` | `no-folders-first:` |
| `no-folders-last:` | `no-folders-sidebar:` | `no-fullscreen-menu:` | `no-grid-lines:` | `no-group-colors:` |
| `no-group-lines:` | `no-header:` | `no-hide-empty-search-results:` | `no-invert-layout:` | `no-menu:` |
| `no-mix-sort:` | `no-new-results:` | `no-on-top:` | `nop:` | `no-preview:` |
| `no-sort-mix:` | `no-status-bar:` | `no-subfolders:` | `note-count:` | `nothing:` |
| `number:` | `number-range:` | `object-id:` | `offline:` | `offline-availability:` |
| `offline-status:` | `online:` | `ontop:` | `opened-by:` | `open-filelist:` |
| `opens-with:` | `orientation:` | `original-filename:` | `original-location:` | `or-search:` |
| `out-of-date:` | `owner:` | `page-count:` | `paragraph-count:` | `parent:` |
| `parent+1:` | `parent+2:` | `parent+3:` | `parent+4:` | `parent+5:` |
| `parent+6:` | `parent+7:` | `parent+8:` | `parent+9:` | `parental-rating:` |
| `parental-rating-reason:` | `parent-child:` | `parent-child-file:` | `parent-child-folder:` | `parent-count:` |
| `parent-date-created:` | `parent-date-modified:` | `parent-depth1:` | `parent-depth2:` | `parent-depth3:` |
| `parent-depth4:` | `parent-depth5:` | `parent-depth6:` | `parent-depth7:` | `parent-depth8:` |
| `parent-depth9:` | `parent-file-id:` | `parent-filelist0:` | `parent-filelist1:` | `parent-filelist2:` |
| `parent-filelist3:` | `parent-filelist4:` | `parent-filelist5:` | `parent-filelist6:` | `parent-filelist7:` |
| `parent-filelist8:` | `parent-filelist9:` | `parent-full-path:` | `parent-location:` | `parent-name:` |
| `parent-path:` | `parent-sibling:` | `parent-sibling-file:` | `parent-sibling-folder:` | `parent-size:` |
| `parse-full-path:` | `parse-name:` | `part-of-a-compilation:` | `part-of-set:` | `path-dupe:` |
| `path-length:` | `path-list:` | `path-part:` | `path-part-length:` | `people:` |
| `perceived-type:` | `period:` | `photo-metric-interpretation:` | `physical-bytes-per-sector-for-atomicity:` | `physical-bytes-per-sector-for-performance:` |
| `plain-text-content:` | `plain-text-line-count:` | `presentation-format:` | `preview:` | `producer:` |
| `product-name:` | `product-version:` | `promotion-url:` | `property-system:` | `property-system-content:` |
| `property-system-date:` | `property-system-duration:` | `property-system-integer:` | `property-system-real:` | `property-system-text:` |
| `property-system-unsigned-integer:` | `protected:` | `publisher:` | `quicktime-meta-data:` | `randomize:` |
| `rar-file-count:` | `rar-filenames:` | `rating:` | `recent-change:` | `referrer-url:` |
| `regmatch0:` | `regmatch0-align:` | `regmatch0-format:` | `regmatch1:` | `regmatch1-align:` |
| `regmatch1-format:` | `regmatch2:` | `regmatch2-align:` | `regmatch2-format:` | `regmatch3:` |
| `regmatch3-align:` | `regmatch3-format:` | `regmatch4:` | `regmatch4-align:` | `regmatch4-format:` |
| `regmatch5:` | `regmatch5-align:` | `regmatch5-format:` | `regmatch6:` | `regmatch6-align:` |
| `regmatch6-format:` | `regmatch7:` | `regmatch7-align:` | `regmatch7-format:` | `regmatch8:` |
| `regmatch8-align:` | `regmatch8-format:` | `regmatch9:` | `regmatch9-align:` | `regmatch9-format:` |
| `regmatches:` | `related-sound-file:` | `remote-protocol:` | `remote-protocol-flags:` | `remote-protocol-version:` |
| `remove-columns:` | `remove-layout:` | `reparse-tag:` | `reparse-target:` | `requery:` |
| `resolution-unit:` | `result-omissions:` | `revision-number:` | `root:` | `root-name:` |
| `root-size:` | `run-count:` | `sample-rate:` | `saturation:` | `save-filelist0:` |
| `save-filelist1:` | `save-filelist2:` | `save-filelist3:` | `save-filelist4:` | `save-filelist5:` |
| `save-filelist6:` | `save-filelist7:` | `save-filelist8:` | `save-filelist9:` | `scale:` |
| `secondary-sort:` | `secondary-sort-ascending:` | `secondary-sort-descending:` | `sector-size:` | `select-all:` |
| `sfv-crc32:` | `sfv-pass:` | `sha1:` | `sha256:` | `sha384:` |
| `sha512:` | `sha512sum-pass:` | `sha512sum-sha512:` | `shared-with:` | `sharpness:` |
| `shell-attributes:` | `shortcut-target:` | `short-full-path:` | `short-name:` | `shuffle:` |
| `shutter-speed:` | `sibling:` | `sibling-count:` | `sibling-file:` | `sibling-file-count:` |
| `sibling-filelist0:` | `sibling-filelist1:` | `sibling-filelist2:` | `sibling-filelist3:` | `sibling-filelist4:` |
| `sibling-filelist5:` | `sibling-filelist6:` | `sibling-filelist7:` | `sibling-filelist8:` | `sibling-filelist9:` |
| `sibling-filename:` | `sibling-folder:` | `sibling-folder-count:` | `sibling-folder-name:` | `sibling-name:` |
| `sidecar-md5:` | `sidecar-md5-pass:` | `sidecar-sha1:` | `sidecar-sha1-pass:` | `sidecar-sha256:` |
| `sidecar-sha256-pass:` | `sidecar-sha512:` | `sidecar-sha512-pass:` | `size:` | `size-dupe:` |
| `size-filelist0:` | `size-filelist1:` | `size-filelist2:` | `size-filelist3:` | `size-filelist4:` |
| `size-filelist5:` | `size-filelist6:` | `size-filelist7:` | `size-filelist8:` | `size-filelist9:` |
| `size-frequency:` | `size-match:` | `size-on-disk:` | `slide-count:` | `software:` |
| `sort:` | `sort-ascending:` | `sort-descending:` | `sort-mix:` | `star-rating:` |
| `status:` | `status-bar:` | `stem:` | `stem-dupe:` | `stem-filelist0:` |
| `stem-filelist1:` | `stem-filelist2:` | `stem-filelist3:` | `stem-filelist4:` | `stem-filelist5:` |
| `stem-filelist6:` | `stem-filelist7:` | `stem-filelist8:` | `stem-filelist9:` | `stem-length:` |
| `subject:` | `subject-distance:` | `subtitle:` | `subtitle-track-count:` | `system-index:` |
| `tags:` | `target-machine:` | `template:` | `temp-result-omissions:` | `text-plain:` |
| `text-plain-content:` | `text-plain-line-count:` | `thumbnails:` | `title:` | `to:` |
| `total-alternate-data-stream-size:` | `total-alternate-data-stream-size-on-disk:` | `total-bitrate:` | `total-child-size:` | `total-disk-size:` |
| `total-editing-time:` | `total-size:` | `total-size-on-disk:` | `track:` | `trademarks:` |
| `transcoded-for-sync:` | `type:` | `unicode-content:` | `unicode-offset1-content:` | `unique:` |
| `unique-sort:` | `url:` | `used-disk-size:` | `utf8-content:` | `utf8-len:` |
| `utf16be-content:` | `utf16be-offset1-content:` | `utf16le-content:` | `utf16le-offset1-content:` | `utf16-offset1-content:` |
| `valid-utf8:` | `version:` | `version-number:` | `vertical-resolution:` | `video-bitrate:` |
| `video-format:` | `video-track-count:` | `view:` | `volume-label:` | `volume-name:` |
| `volume-path:` | `volume-serial-number:` | `vorbis-comment:` | `white-balance:` | `width:` |
| `word-count:` | `writer:` | `year:` | `zip-file-count:` | `zip-filenames:` |
| `zone-id:` |  |  |  |  |

</details>

## 4. Modifiers in 1.5

95 names.

| | | | | |
|---|---|---|---|---|
| `all-strings:` | `and-precedence:` | `atof:` | `atoi:` | `binary:` |
| `byte-stream:` | `case:` | `diacritics:` | `dot-all:` | `each-line:` |
| `end-with:` | `entire:` | `exact:` | `expand:` | `fast-regex:` |
| `file:` | `folder:` | `from-disk:` | `global:` | `hex:` |
| `hex-to-number:` | `highlight:` | `ignore-punctuation:` | `ignore-whitespace:` | `indexed:` |
| `len:` | `metric:` | `multi-line:` | `multi-string:` | `no-all-strings:` |
| `no-atof:` | `no-atoi:` | `no-binary:` | `no-byte-stream:` | `no-case:` |
| `no-diacritics:` | `no-dot-all:` | `no-each-line:` | `no-end-with:` | `no-entire:` |
| `no-exact:` | `no-expand:` | `no-fast-regex:` | `no-file:` | `no-folder:` |
| `no-from-disk:` | `no-global:` | `no-hex:` | `no-hex-to-number:` | `no-highlight:` |
| `no-ignore-punctuation:` | `no-ignore-whitespace:` | `no-indexed:` | `no-len:` | `no-metric:` |
| `no-multi-line:` | `no-multi-string:` | `no-omit:` | `no-path:` | `no-pinyin:` |
| `no-prefix:` | `no-punctuation:` | `no-regex:` | `no-reorder:` | `no-soundex:` |
| `no-star-all:` | `no-start-with:` | `no-substitute:` | `no-substitution:` | `no-suffix:` |
| `no-temp-omit:` | `no-to-string:` | `no-ungreedy:` | `no-whitespace:` | `no-whole:` |
| `no-whole-word:` | `no-wildcards:` | `or-precedence:` | `path:` | `pinyin:` |
| `prefix:` | `punctuation:` | `regex:` | `reorder:` | `soundex:` |
| `star-all:` | `start-with:` | `substitute:` | `suffix:` | `to-string:` |
| `ungreedy:` | `whitespace:` | `whole:` | `whole-word:` | `wildcards:` |

## 5. Column Formula Functions (1.5)

220 functions, used after `column0:=` to `columnF:=`. Source: `src/forma15.h`.

<details>
<summary>Show all formula functions</summary>

| | | | | | |
|---|---|---|---|---|---|
| `abs` | `acos` | `acosh` | `addtrailingpathseparator` | `and` | `asin` |
| `asinh` | `atan` | `atan2` | `atanh` | `basename` | `bitand` |
| `bitlshift` | `bitor` | `bitrshift` | `bitxor` | `byteswapuint16` | `byteswapuint32` |
| `byteswapuint64` | `ceiling` | `char` | `charactercount` | `clean` | `code` |
| `concat` | `concatenate` | `convertcodepage` | `cos` | `cosh` | `crc32` |
| `crc64` | `date` | `datedif` | `datevalue` | `day` | `dec2hex` |
| `decodebase64` | `degrees` | `edate` | `element` | `elementcount` | `encodebase64` |
| `eval` | `even` | `exact` | `exefilename` | `exelocation` | `exists` |
| `existsondisk` | `exp` | `extension` | `fileexists` | `fileexistsondisk` | `filename` |
| `filetime` | `filetimetolocalfiletime` | `find` | `floor` | `folderexists` | `folderexistsondisk` |
| `formataspectratio` | `formatattributes` | `formatdatetime` | `formatduration` | `formatfileattributes` | `formatfiletime` |
| `formatfiletimeutc` | `formatindexjournalaction` | `formatnumber` | `formatsize` | `getindexedproperty` | `getproperty` |
| `getpropertyfromdisk` | `hasbasename` | `hasextension` | `hasfilename` | `hasparentpath` | `hasrelativepath` |
| `hasrootdirectory` | `hasrootname` | `hasrootpath` | `hasstem` | `hex` | `hex2dec` |
| `hour` | `if` | `iflen` | `ifs` | `int` | `isabsolute` |
| `isblank` | `iserr` | `iserror` | `iseven` | `islogical` | `isnontext` |
| `isnumber` | `isodd` | `isrelative` | `istext` | `left` | `len` |
| `linecount` | `localfiletimetofiletime` | `log` | `log10` | `lower` | `lowercase` |
| `lpad` | `ltrim` | `makepreferred` | `max` | `md5` | `mid` |
| `min` | `minute` | `mod` | `month` | `n` | `not` |
| `now` | `or` | `paragraphcount` | `pathcanonicalize` | `pathcombine` | `pathpart` |
| `pi` | `pinyin` | `power` | `printf` | `product` | `proper` |
| `quotient` | `radians` | `rand` | `randbetween` | `readuint16` | `readuint32` |
| `readuint64` | `readuint8` | `regexcount` | `regexescape` | `regexextract` | `regexfind` |
| `regexmatch` | `regexreplace` | `regexsearch` | `regexunescape` | `relativepath` | `removebasename` |
| `removediacritics` | `removeextension` | `removefilename` | `removepunctuation` | `removetrailingpathseparator` | `repeat` |
| `replace` | `replacebasename` | `replaceextension` | `replacefilename` | `rept` | `right` |
| `roman` | `rootdirectory` | `rootname` | `rootpath` | `round` | `rounddown` |
| `roundup` | `rpad` | `rtrim` | `search` | `second` | `sha1` |
| `sha256` | `sha384` | `sha512` | `sign` | `sin` | `sinh` |
| `sqrt` | `stem` | `strcmp` | `stricmp` | `stringcount` | `strlen` |
| `strlwr` | `strncmp` | `strnicmp` | `strupr` | `stuff` | `substitute` |
| `substr` | `substring` | `sum` | `switch` | `t` | `tan` |
| `tanh` | `text` | `textafter` | `textbefore` | `textjoin` | `time` |
| `timevalue` | `titlecase` | `today` | `trim` | `trunc` | `unichar` |
| `unicode` | `upper` | `uppercase` | `utf8len` | `value` | `version` |
| `weekday` | `wordcount` | `xor` | `year` |  |  |

</details>

## 6. Search Preprocessor Functions (1.5)

237 functions, used as `[name:arguments]`. Source: `src/premac15.h`.

<details>
<summary>Show all preprocessor functions</summary>

| | | | | | |
|---|---|---|---|---|---|
| `abs` | `acos` | `acosh` | `addtrailingpathseparator` | `and` | `asin` |
| `asinh` | `atan` | `atan2` | `atanh` | `basename` | `bitand` |
| `bitlshift` | `bitor` | `bitrshift` | `bitxor` | `bookmark` | `byteswapuint16` |
| `byteswapuint32` | `byteswapuint64` | `ceiling` | `char` | `charactercount` | `clean` |
| `clipboard` | `code` | `concat` | `concatenate` | `convertcodepage` | `cos` |
| `cosh` | `crc32` | `crc64` | `date` | `datedif` | `datevalue` |
| `day` | `dec2hex` | `decodebase64` | `define` | `directoryexists` | `edate` |
| `element` | `elementcount` | `encodebase64` | `eval` | `even` | `exact` |
| `exefilename` | `exelocation` | `exists` | `exp` | `extension` | `fileexists` |
| `filename` | `filetime` | `filetimetolocalfiletime` | `filter` | `find` | `fixed` |
| `floor` | `folderexists` | `formataspectratio` | `formatattributes` | `formatdatetime` | `formatduration` |
| `formatfileattributes` | `formatfiletime` | `formatfiletimeutc` | `formatindexjournalaction` | `formatnumber` | `formatsize` |
| `getattributes` | `getdatecreated` | `getdatemodified` | `getenv` | `getlongpathname` | `getproperty` |
| `getsetting` | `getsize` | `hasbasename` | `hasextension` | `hasfilename` | `hasparentpath` |
| `hasrelativepath` | `hasrootdirectory` | `hasrootname` | `hasrootpath` | `hasstem` | `hex` |
| `hex2dec` | `hour` | `if` | `ifdef` | `iflen` | `ifndef` |
| `ifs` | `include` | `instr` | `int` | `isabsolute` | `isadmin` |
| `isblank` | `isdbreadonly` | `iserr` | `iserror` | `iseven` | `isodd` |
| `isrelative` | `issafemode` | `left` | `len` | `linecount` | `localfiletimetofiletime` |
| `log` | `log10` | `lower` | `lowercase` | `lpad` | `ltrim` |
| `makepreferred` | `max` | `md5` | `mid` | `min` | `minute` |
| `mod` | `month` | `n` | `not` | `now` | `or` |
| `paragraphcount` | `pathcanonicalize` | `pathcombine` | `pathexists` | `pathpart` | `pi` |
| `pinyin` | `power` | `printf` | `product` | `proper` | `quote` |
| `quotient` | `radians` | `rand` | `randbetween` | `readuint16` | `readuint32` |
| `readuint64` | `readuint8` | `regexcount` | `regexescape` | `regexextract` | `regexfind` |
| `regexinstr` | `regexmatch` | `regexreplace` | `regexsearch` | `regexunescape` | `relativepath` |
| `removebasename` | `removediacritics` | `removeextension` | `removefilename` | `removepunctuation` | `removequotes` |
| `removetrailingpathseparator` | `repeat` | `replace` | `replacebasename` | `replaceextension` | `replacefilename` |
| `replaceterms` | `rept` | `right` | `roman` | `rootdirectory` | `rootname` |
| `rootpath` | `round` | `rounddown` | `roundup` | `rpad` | `rtrim` |
| `second` | `sha1` | `sha256` | `sha384` | `sha512` | `shell` |
| `sign` | `sin` | `sinh` | `sqrt` | `stem` | `strcmp` |
| `stricmp` | `string` | `stringcount` | `strlen` | `strlwr` | `strupr` |
| `stuff` | `substitute` | `substr` | `substring` | `sum` | `switch` |
| `t` | `tan` | `tanh` | `term` | `text` | `textafter` |
| `textbefore` | `textjoin` | `time` | `timevalue` | `titlecase` | `today` |
| `trim` | `trunc` | `undef` | `unichar` | `unicode` | `unquote` |
| `upper` | `uppercase` | `utf8len` | `value` | `version` | `weekday` |
| `wordcount` | `xor` | `year` |  |  |  |

</details>
