#!/usr/bin/env python3
"""Build void Image Viewer 1.0.0.15 (x64) from the source in this folder.

    python build.py              voidImageViewer.exe in build/
    python build.py --out DIR    in another folder

Everything it needs is in this folder. Needs a 64-bit GCC and windres (WinLibs / MinGW-w64) in PATH.
"""
import argparse
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.abspath(__file__))
BASE = os.path.join(ROOT, 'source')
COMPAT = os.path.join(ROOT, 'compat')  # what the official source expects from Visual Studio
OUTPUT = 'voidImageViewer.exe'
SOURCES = ['src', 'libwebp/src/dec', 'libwebp/src/demux', 'libwebp/src/dsp', 'libwebp/src/utils']  # folders whose .c files are compiled
CFLAGS = ['-O2', '-fno-ident', '-ffile-prefix-map=%s=.' % ROOT,  # no path of this computer in the program
          '-w', '-Wno-error=incompatible-pointer-types', '-Wno-error=int-conversion',
          '-Wno-error=implicit-function-declaration', '-DUNICODE', '-D_UNICODE',
          '-D__int64=long long', '-I' + os.path.join(BASE, 'libwebp')]
LINK = ['-mwindows', '-Wl,--allow-multiple-definition']
LIBS = 'comctl32 comdlg32 gdi32 ole32 shell32 shlwapi msimg32 imm32 urlmon uxtheme ws2_32 advapi32 uuid'.split()


def run(*cmd):
    p = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    if p.returncode:
        sys.exit('FAILED: ' + ' '.join(cmd[:6]) + ' ...\n' + (p.stderr or p.stdout)[-6000:])
    return p.stdout


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', default=os.path.join(ROOT, 'build'), help='output folder (default: build)')
    out = os.path.abspath(ap.parse_args().out)
    obj = os.path.join(out, 'obj')
    shutil.rmtree(obj, ignore_errors=True)
    os.makedirs(obj)
    files = [os.path.join(BASE, d, f) for d in SOURCES for f in sorted(os.listdir(os.path.join(BASE, d))) if f.endswith('.c')]
    objs = [os.path.join(obj, '%03d.o' % i) for i in range(len(files))]
    with ThreadPoolExecutor(6) as ex:
        list(ex.map(lambda t: run('gcc', *CFLAGS, '-c', t[0], '-o', t[1]), zip(files, objs)))
    res = os.path.join(BASE, 'res')
    for i, rc in enumerate([os.path.join(BASE, 'res', 'voidImageViewer.rc'), os.path.join(COMPAT, 'voidImageViewer.manifest.rc')]):
        objs.append(os.path.join(obj, 'res%d.o' % i))
        run('windres', '-c', '1252', '-I', COMPAT, '-I', res, '-i', rc, '-o', objs[-1])
    # GCC would add its own manifest: name the start files and leave that one out
    start = [run('gcc', '-print-file-name=' + f).strip() for f in ('crt2.o', 'crtbegin.o', 'crtend.o')]
    objs = ['-nostartfiles', *start[:2], *objs, start[2]]
    dest = os.path.join(out, OUTPUT)
    run('gcc', '-s', '-static-libgcc', '-Wl,--no-insert-timestamp', *LINK, *objs, *['-l' + n for n in LIBS], '-o', dest)
    shutil.rmtree(obj, ignore_errors=True)
    print('%10d  %s' % (os.path.getsize(dest), os.path.basename(dest)))


if __name__ == '__main__':
    main()
