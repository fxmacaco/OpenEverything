#!/usr/bin/env python3
"""Build Everything 1.4.1.1032 (x86, Lite) from the source in this folder.

    python build.py                  Everything.exe and OpenEverything-1.4.1.1032.x86.Lite-Setup.exe
    python build.py --exe-only       only Everything.exe
    python build.py --tests          also core.exe and modules.exe, used by tests/
    python build.py --visible-list   test build whose result list answers to other processes
    python build.py --gen-imports    rebuild imports/ from the system DLLs (needs pefile)

Everything it needs is in this folder; nothing is shared with the other packages.
Needs GCC, ld, dlltool and windres (WinLibs / MinGW-w64) in PATH. The programs are built with
"gcc -m32" and link neither libgcc nor the CRT, so a 64-bit only toolchain is enough.
"""
import argparse
import bz2
import os
import shutil
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, 'src')
RESOURCES = os.path.join(ROOT, 'resources')
IMPORTS = os.path.join(ROOT, 'imports')
INSTALLER = os.path.join(ROOT, 'installer')
TESTS = os.path.join(ROOT, 'tests')
PACKAGE = 'OpenEverything-1.4.1.1032.x86.Lite-Setup.exe'

CFLAGS = ['-std=gnu11', '-O2', '-fno-ident', '-fno-asynchronous-unwind-tables', '-fno-stack-protector',
          '-mno-stack-arg-probe', '-fno-builtin', '-fno-tree-loop-distribute-patterns', '-w',
          '-m32', '-march=i686', '-mpreferred-stack-boundary=2', '-mincoming-stack-boundary=2']

# System DLLs an import may come from, in lookup order.
DLLS = ('msvcrt kernel32 user32 gdi32 comctl32 shell32 comdlg32 advapi32 ole32 oleaut32 '
        'ws2_32 version shlwapi uxtheme').split()


def run(*cmd, cwd=None):
    p = subprocess.run(cmd, capture_output=True, text=True, errors='replace', cwd=cwd)
    if p.returncode:
        sys.exit('FAILED: ' + ' '.join(cmd[:6]) + ' ...\n' + (p.stderr or p.stdout)[-6000:])
    return p.stdout


def fwd(path):
    return path.replace('\\', '/')


def objdir(out, name):
    d = os.path.join(out, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    return d


def compile_c(files, obj, extra=()):
    objs = [os.path.join(obj, os.path.basename(f)[:-2] + '.o') for f in files]
    with ThreadPoolExecutor(6) as ex:
        list(ex.map(lambda t: run('gcc', *CFLAGS, *extra, '-I', SRC, '-c', t[0], '-o', t[1]), zip(files, objs)))
    return objs


def import_libs(group, objs, obj, generate):
    """One small import library per DLL, from the .def lists in imports/<group>."""
    folder = os.path.join(IMPORTS, group)
    if generate:
        write_defs(objs, folder)
    libs = []
    for d in sorted(os.listdir(folder)):
        lib = 'lib%s.a' % d[:-4]
        # In the object folder and with a short prefix: dlltool puts the whole path in its temporary names.
        run('dlltool', '-m', 'i386', '--as-flags', '--32', '--kill-at', '-t', d[:-4],
            '-d', os.path.join(folder, d), '-l', lib, cwd=obj)
        libs.append(os.path.join(obj, lib))
    return libs


def write_defs(objs, folder):
    import pefile
    undefined, defined = set(), set()
    for o in objs:
        for line in run('nm', '-g', o).splitlines():
            p = line.split()
            (undefined if p[-2] == 'U' else defined).add(p[-1])
    missing = undefined - defined
    os.makedirs(folder, exist_ok=True)
    for d in DLLS:
        pe = pefile.PE(os.path.join(os.environ['SystemRoot'], 'SysWOW64', d + '.dll'), fast_load=True)
        pe.parse_data_directories([0])
        exported = {e.name.decode() for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
        found = []
        for u in sorted(missing):
            b = u[6:] if u.startswith('__imp_') else u
            b = b[1:] if b.startswith('_') else b
            if b.split('@')[0] in exported:
                found.append((u, b))
        if found:
            with open(os.path.join(folder, d + '.def'), 'w', newline='\n') as f:
                f.write('LIBRARY %s.dll\nEXPORTS\n' % d + ''.join(sorted({b + '\n' for _, b in found})))
            missing -= {u for u, _ in found}
    missing -= {'___ImageBase', '__image_base__', '___image_base__'}
    if missing:
        sys.exit('no import found for: ' + ' '.join(sorted(missing)))


def link(exe, objs, libs, subsystem, *opts):
    run('ld', '-m', 'i386pe', '-e', '_entry', '--subsystem', subsystem, '--image-base', '0x400000',
        '--nxcompat', '--dynamicbase', *opts, '-o', exe, *objs, *libs, *libs)
    return exe


def windres(rc, res, *opts):
    run('windres', '-F', 'pe-i386', *opts, '-i', rc, '-o', res)
    return res


def program(out, kind='app', extra=(), generate=False):
    """kind: app (Everything.exe), core (core.exe) or modules (modules.exe)."""
    obj = objdir(out, 'obj_' + kind)
    names = [f for f in sorted(os.listdir(SRC)) if f.endswith('.c')]
    extra = list(extra)
    if kind == 'core':
        names = [f for f in names if f in ('rt.c', 'bz2.c', 'db.c', 'regex.c', 'query.c')]
    if kind == 'modules':
        names.remove('main.c')
        extra.append('-DTESTE_SERVICO')
    files = [os.path.join(SRC, f) for f in names]
    if kind == 'core':
        files.append(os.path.join(TESTS, 'core_main.c'))
    if kind == 'modules':
        files += [os.path.join(TESTS, 'modules_main.c'), os.path.join(TESTS, 'modules_stub.c')]
    objs = compile_c(files, obj, extra)
    libs = import_libs(kind, objs, obj, generate)
    if kind != 'core':
        objs = objs + [windres(os.path.join(RESOURCES, 'app.rc'), os.path.join(obj, 'app.res.o'), '-I', RESOURCES)]
    exe = os.path.join(out, {'app': 'Everything.exe'}.get(kind, kind + '.exe'))
    # The header fields below repeat the ones of the original executable.
    link(exe, objs, libs, 'windows' if kind == 'app' else 'console', '--no-insert-timestamp', '-s',
         '--major-os-version', '4', '--minor-os-version', '0', '--major-subsystem-version', '4',
         '--minor-subsystem-version', '0', '--stack', '4194304')
    shutil.rmtree(obj, ignore_errors=True)
    if kind == 'app':
        shutil.copy(os.path.join(RESOURCES, 'Everything.lng'), out)
    return exe


def setup(out, generate=False):
    """Setup = installer stub + bzip2 bundle (RCDATA 107). Uninstall.exe = the same stub without it."""
    obj = objdir(out, 'obj_setup')
    objs = compile_c([os.path.join(INSTALLER, 'setup.c'), os.path.join(INSTALLER, 'assist14.c'),
                      os.path.join(SRC, 'rt.c'), os.path.join(SRC, 'bz2.c')], obj)
    libs = import_libs('setup', objs, obj, generate)

    def stub(target, rc_text):
        rc = os.path.join(obj, os.path.basename(target) + '.rc')
        with open(rc, 'w') as f:
            f.write(rc_text)
        res = windres(rc, rc + '.o')
        return link(target, objs + [res], libs, 'windows', '--no-insert-timestamp', '-s',
                    '--major-os-version', '5', '--major-subsystem-version', '5')

    icon = fwd(os.path.join(RESOURCES, 'res', 'grupo101.ico'))
    rc = '101 ICON "%s"\n1 24 "%s"\n' % (icon, fwd(os.path.join(RESOURCES, 'res', 'manifest1.bin')))
    items = [('Everything.exe', os.path.join(out, 'Everything.exe')),
             ('Everything.lng', os.path.join(RESOURCES, 'Everything.lng'))]
    rc += '108 10 "%s"\n109 10 "%s"\n' % (fwd(os.path.join(INSTALLER, 'idiomas14.bin')),
                                          fwd(os.path.join(INSTALLER, 'modern-wizard.bmp')))
    uninstall = stub(os.path.join(out, 'Uninstall.exe'),
                     rc.replace(icon, fwd(os.path.join(INSTALLER, 'desinstalador.ico'))))
    items += [('Changes.txt', os.path.join(INSTALLER, 'Changes.txt')), ('Uninstall.exe', uninstall)]
    bundle = b'EVP1' + struct.pack('<I', len(items))
    for name, path in items:
        with open(path, 'rb') as f:
            data = f.read()
        packed = bz2.compress(data, 9)
        bundle += struct.pack('<3I', len(name), len(data), len(packed)) + name.encode() + packed
    pk = os.path.join(obj, 'bundle.bin')
    with open(pk, 'wb') as f:
        f.write(bundle)
    dest = stub(os.path.join(out, PACKAGE), rc + '107 10 "%s"\n' % fwd(pk))
    shutil.rmtree(obj, ignore_errors=True)
    return dest


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--exe-only', action='store_true', help='skip the package')
    ap.add_argument('--tests', action='store_true', help='also build core.exe and modules.exe')
    ap.add_argument('--visible-list', action='store_true',
                    help='test build whose result list answers to other processes')
    ap.add_argument('--gen-imports', action='store_true', help='rebuild the import lists (needs pefile)')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build'), help='output folder (default: build)')
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    extra = ['-DTESTE_LISTA'] if a.visible_list else []
    made = [program(out, 'app', extra, a.gen_imports)]
    if a.tests:
        made += [program(out, 'core', extra, a.gen_imports), program(out, 'modules', extra, a.gen_imports)]
    if not a.exe_only:
        made.append(setup(out, a.gen_imports))
    for f in made:
        print('%10d  %s' % (os.path.getsize(f), os.path.basename(f)))


if __name__ == '__main__':
    main()
