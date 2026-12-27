#!/usr/bin/env python3
"""Everything.lng to text files and back.

    python lng.py build  [strings] [Everything.lng]   text files -> Everything.lng
    python lng.py unpack <Everything.lng> <folder>    Everything.lng -> text files

One UTF-8 file per language. The first line holds the language id, the name, the right to left
flag and the second header number; every other line is one text, in the order of the program's
text numbers (line 2 is text 0). Backslash, line feed, carriage return and tab are written as
\\\\, \\n, \\r and \\t; a byte that is not valid UTF-8 (the official file has some) as \\xNN.
A line with only \\0 is a text that is not translated: it has length 0 in the file.

File layout: u32 size of the packed index, u32 1, bzip2 index, bzip2 block of every language.
Index: u32 count, then per language u16 id, u32 offset, u32 size, u8 length, name with NUL.
Block: u32 right to left, u32 number, then per text u32 length and the text with NUL.
"""
import bz2
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ESC = (('\\', '\\\\'), ('\n', '\\n'), ('\r', '\\r'), ('\t', '\\t'))


def escape(s):
    for a, b in ESC:
        s = s.replace(a, b)
    return ''.join('\\x%02x' % (ord(c) - 0xdc00) if 0xdc80 <= ord(c) <= 0xdcff else c for c in s)


def unescape(s):
    out, i = [], 0
    while i < len(s):
        if s[i:i + 2] == '\\x':
            out.append(chr(0xdc00 + int(s[i + 2:i + 4], 16)))
            i += 4
        elif s[i] == '\\':
            out.append({'\\': '\\', 'n': '\n', 'r': '\r', 't': '\t'}[s[i + 1]])
            i += 2
        else:
            out.append(s[i])
            i += 1
    return ''.join(out)


def unpack(lng, folder):
    with open(lng, 'rb') as f:
        b = f.read()
    size, _ = struct.unpack_from('<2I', b)
    index, base = bz2.decompress(b[8:8 + size]), 8 + size
    count, = struct.unpack_from('<I', index)
    os.makedirs(folder, exist_ok=True)
    p = 4
    for n in range(count):
        lang, off, length, ln = struct.unpack_from('<HIIB', index, p)
        name = index[p + 11:p + 11 + ln - 1].decode('utf8')
        p += 11 + ln
        block = bz2.decompress(b[base + off:base + off + length])
        rtl, number = struct.unpack_from('<2I', block)
        lines, q = ['%d\t%s\t%d\t%d' % (lang, name, rtl, number)], 8
        while q < len(block):
            k, = struct.unpack_from('<I', block, q)
            lines.append(escape(block[q + 4:q + 3 + k].decode('utf8', 'surrogateescape')) if k else '\\0')
            q += 4 + k
        with open(os.path.join(folder, '%02d-%d.txt' % (n + 1, lang)), 'w', encoding='utf8', newline='\n') as f:
            f.write('\n'.join(lines) + '\n')
    return count


def build(folder, lng):
    index, blocks = b'', b''
    names = sorted(f for f in os.listdir(folder) if f.endswith('.txt'))
    for f in names:
        with open(os.path.join(folder, f), encoding='utf8', newline='\n') as h:
            lines = h.read().split('\n')[:-1]
        lang, name, rtl, number = lines[0].split('\t')
        block = struct.pack('<2I', int(rtl), int(number))
        for line in lines[1:]:
            text = b'' if line == '\\0' else unescape(line).encode('utf8', 'surrogateescape') + b'\0'
            block += struct.pack('<I', len(text)) + text
        packed, name = bz2.compress(block, 9), name.encode('utf8') + b'\0'
        index += struct.pack('<HIIB', int(lang), len(blocks), len(packed), len(name)) + name
        blocks += packed
    index = bz2.compress(struct.pack('<I', len(names)) + index, 9)
    with open(lng, 'wb') as f:
        f.write(struct.pack('<2I', len(index), 1) + index + blocks)
    return len(names)


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['build'] and len(a) <= 3:
        out = a[2] if len(a) > 2 else os.path.join(HERE, 'Everything.lng')
        print('%d languages, %d bytes: %s' % (build(a[1] if len(a) > 1 else os.path.join(HERE, 'strings'), out),
                                              os.path.getsize(out), out))
    elif a[:1] == ['unpack'] and len(a) == 3:
        print('%d languages in %s' % (unpack(a[1], a[2]), a[2]))
    else:
        sys.exit(__doc__)
