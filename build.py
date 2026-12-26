#!/usr/bin/env python3
"""Build OpenEverything.

    python build.py                     every edition and its packages
    python build.py 1.5-x64             one edition
    python build.py 1.4-x86 --exe-only  only Everything.exe
    python build.py --tests             also core.exe and modules.exe, used by tests/
    python build.py --gen-imports       rebuild editions/*/imports from the system DLLs (needs pefile)

Needs GCC, ld, dlltool and windres (WinLibs / MinGW-w64) in PATH. x86 is built with
"gcc -m32" and links neither libgcc nor the CRT, so a 64-bit only toolchain is enough.
"""
import argparse
import bz2
import os
import shutil
import struct
import subprocess
import sys
import zipfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, 'src')
INSTALLER = os.path.join(ROOT, 'installer')
TESTS = os.path.join(ROOT, 'tests')

EDITIONS = {
    '1.4-x86': dict(x86=True, ver=14, lite=False, base='1.4-x86',
                    setup='OpenEverything-1.4.1.1032.x86-Setup.exe', zip='OpenEverything-1.4.1.1032.x86.zip'),
    '1.4-x86-lite': dict(x86=True, ver=14, lite=True, base='1.4-x86',
                         setup='OpenEverything-1.4.1.1032.x86.Lite-Setup.exe', zip=None),
    '1.5-x64': dict(x86=False, ver=15, lite=False, base='1.5-x64',
                    setup='OpenEverything-1.5.0.1424b.x64-Setup.exe', zip='OpenEverything-1.5.0.1424b.x64.zip'),
}

# System DLLs an import may come from, in lookup order.
DLLS = ('msvcrt kernel32 user32 gdi32 comctl32 shell32 comdlg32 advapi32 ole32 oleaut32 '
        'ws2_32 version shlwapi uxtheme').split()

# Fixed so that two builds of the same source give the same ZIP.
ZIP_DATE = (2026, 12, 21, 0, 0, 0)


def run(*cmd):
    p = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    if p.returncode:
        sys.exit('FAILED: ' + ' '.join(cmd[:6]) + ' ...\n' + (p.stderr or p.stdout)[-6000:])
    return p.stdout


def fwd(path):
    return path.replace('\\', '/')


class Edition:
    def __init__(self, name, out, visible_list=False, gen_imports=False):
        self.name = name
        self.cfg = EDITIONS[name]
        self.x86 = self.cfg['x86']
        self.ver = self.cfg['ver']
        self.dir = os.path.join(ROOT, 'editions', name)
        self.base = os.path.join(ROOT, 'editions', self.cfg['base'])
        self.out = os.path.join(out, name)
        self.gen = gen_imports
        self.cflags = ['-std=gnu11', '-O2', '-fno-ident', '-fno-asynchronous-unwind-tables',
                       '-fno-stack-protector', '-mno-stack-arg-probe', '-fno-builtin',
                       '-fno-tree-loop-distribute-patterns', '-w', '-DEV_VER=%d' % self.ver]
        if self.cfg['lite']:
            self.cflags.append('-DLITE')
        if visible_list:
            self.cflags.append('-DTESTE_LISTA')
        if self.x86:
            self.cflags += ['-m32', '-march=i686', '-mpreferred-stack-boundary=2',
                            '-mincoming-stack-boundary=2']
        os.makedirs(self.out, exist_ok=True)

    # -- helpers ---------------------------------------------------------
    def shared(self, *parts):
        """A file of this edition, or of the edition it is based on."""
        own = os.path.join(self.dir, *parts)
        return own if os.path.exists(own) else os.path.join(self.base, *parts)

    def objdir(self, name):
        d = os.path.join(self.out, name)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        return d

    def compile(self, files, obj, extra=()):
        objs = [os.path.join(obj, os.path.basename(f)[:-2] + '.o') for f in files]
        with ThreadPoolExecutor(6) as ex:
            list(ex.map(lambda t: run('gcc', *self.cflags, *extra, '-I', SRC, '-c', t[0], '-o', t[1]),
                        zip(files, objs)))
        return objs

    def import_libs(self, group, objs, obj):
        """One small import library per DLL, from the .def lists in the repository."""
        if self.gen:
            self.write_defs(objs, os.path.join(self.dir, 'imports', group))
        folder = self.shared('imports', group)
        libs = []
        for d in sorted(os.listdir(folder)):
            lib = os.path.join(obj, 'lib%s.a' % d[:-4])
            run('dlltool', '-m', 'i386' if self.x86 else 'i386:x86-64',
                *(['--as-flags', '--32', '--kill-at'] if self.x86 else []),
                '-d', os.path.join(folder, d), '-l', lib)
            libs.append(lib)
        return libs

    def write_defs(self, objs, folder):
        import pefile
        undefined, defined = set(), set()
        for o in objs:
            for line in run('nm', '-g', o).splitlines():
                p = line.split()
                (undefined if p[-2] == 'U' else defined).add(p[-1])
        missing = undefined - defined
        os.makedirs(folder, exist_ok=True)
        for d in DLLS:
            pe = pefile.PE(os.path.join(os.environ['SystemRoot'], 'SysWOW64' if self.x86 else 'System32',
                                        d + '.dll'), fast_load=True)
            pe.parse_data_directories([0])
            exported = {e.name.decode() for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
            found = []
            for u in sorted(missing):
                b = u[6:] if u.startswith('__imp_') else u
                if self.x86:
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

    def link(self, exe, objs, libs, subsystem, *opts):
        run('ld', '-m', 'i386pe' if self.x86 else 'i386pep', '-e', '_entry' if self.x86 else 'entry',
            '--subsystem', subsystem, '--image-base', '0x400000' if self.x86 else '0x140000000',
            '--nxcompat', '--dynamicbase', *opts, '-o', exe, *objs, *libs, *libs)
        return exe

    def windres(self, rc, res, *opts):
        run('windres', '-F', 'pe-i386' if self.x86 else 'pe-x86-64', *opts, '-i', rc, '-o', res)
        return res

    # -- targets ---------------------------------------------------------
    def program(self, kind='app'):
        """kind: app (Everything.exe), core (core.exe) or modules (modules.exe)."""
        obj = self.objdir('obj_' + kind)
        names = [f for f in sorted(os.listdir(SRC)) if f.endswith('.c')]
        if self.ver == 14:
            names.remove('wizard.c')
        extra = []
        if kind == 'core':
            keep = ['rt.c', 'bz2.c', 'db.c', 'regex.c', 'query.c'] + (['tab15.c'] if self.ver == 15 else [])
            names = [f for f in names if f in keep]
        if kind == 'modules':
            names.remove('main.c')
            extra = ['-DTESTE_SERVICO']
        files = [os.path.join(SRC, f) for f in names]
        if kind == 'core':
            files.append(os.path.join(TESTS, 'core_main.c'))
        if kind == 'modules':
            files += [os.path.join(TESTS, 'modules_main.c'), os.path.join(TESTS, 'modules_stub.c')]
        objs = self.compile(files, obj, extra)
        libs = self.import_libs(kind, objs, obj)
        if kind != 'core':
            rc = self.shared('app.rc')
            objs = objs + [self.windres(rc, os.path.join(obj, 'app.res.o'), '-I', os.path.dirname(rc))]
        exe = os.path.join(self.out, {'app': 'Everything.exe'}.get(kind, kind + '.exe'))
        # The header fields below repeat the ones of the original executables.
        self.link(exe, objs, libs, 'windows' if kind == 'app' else 'console',
                  *([] if self.x86 else ['--disable-high-entropy-va']), '--no-insert-timestamp', '-s',
                  '--major-os-version', '4', '--minor-os-version', '0',
                  '--major-subsystem-version', '4' if self.x86 else '5',
                  '--minor-subsystem-version', '0' if self.x86 else '2',
                  *([] if self.x86 else ['--tsaware']), '--stack', '4194304')
        shutil.rmtree(obj, ignore_errors=True)
        if kind == 'app':
            shutil.copy(self.shared('Everything.lng'), self.out)
        return exe

    def setup(self, dest):
        """Setup = installer stub + bzip2 bundle (RCDATA 107). Uninstall.exe = the same stub without it."""
        obj = self.objdir('obj_setup')
        files = [os.path.join(INSTALLER, 'setup.c'), os.path.join(SRC, 'rt.c'), os.path.join(SRC, 'bz2.c')]
        if self.ver == 14:
            files.append(os.path.join(INSTALLER, 'assist14.c'))
        objs = []
        for f in files:
            objs += self.compile([f], obj)
        libs = self.import_libs('setup', objs, obj)
        os_ver = '5' if self.x86 else '6'

        def stub(target, rc_text):
            rc = os.path.join(obj, os.path.basename(target) + '.rc')
            with open(rc, 'w') as f:
                f.write(rc_text)
            res = self.windres(rc, rc + '.o')
            return self.link(target, objs + [res], libs, 'windows',
                             *([] if self.x86 else ['--high-entropy-va']), '--no-insert-timestamp', '-s',
                             '--major-os-version', os_ver, '--major-subsystem-version', os_ver)

        icon = fwd(self.shared('res', 'grupo101.ico'))
        rc = '101 ICON "%s"\n1 24 "%s"\n' % (icon, fwd(self.shared('res', 'manifest1.bin')))
        items = [('Everything.exe', os.path.join(self.out, 'Everything.exe')),
                 ('Everything.lng', self.shared('Everything.lng'))]
        if self.ver == 14:
            rc += '108 10 "%s"\n109 10 "%s"\n' % (fwd(os.path.join(INSTALLER, 'idiomas14.bin')),
                                                  fwd(os.path.join(INSTALLER, 'modern-wizard.bmp')))
            uninstall = stub(os.path.join(self.out, 'Uninstall.exe'),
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
        stub(dest, rc + '107 10 "%s"\n' % fwd(pk))
        shutil.rmtree(obj, ignore_errors=True)
        return dest

    def zip(self, dest):
        with zipfile.ZipFile(dest, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for name in ('Everything.exe', 'Everything.lng'):
                info = zipfile.ZipInfo(name, ZIP_DATE)
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0x20
                with open(os.path.join(self.out, name), 'rb') as f:
                    z.writestr(info, f.read())
        return dest


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('edition', nargs='*', help='one or more of: %s (default: all)' % ', '.join(EDITIONS))
    ap.add_argument('--exe-only', action='store_true', help='skip the setup and ZIP packages')
    ap.add_argument('--tests', action='store_true', help='also build core.exe and modules.exe')
    ap.add_argument('--visible-list', action='store_true',
                    help='Lite only: test build whose result list answers to other processes')
    ap.add_argument('--gen-imports', action='store_true', help='rebuild the import lists (needs pefile)')
    ap.add_argument('--out', default=os.path.join(ROOT, 'build'), help='output folder (default: build)')
    a = ap.parse_args()
    for e in a.edition:
        if e not in EDITIONS:
            ap.error('unknown edition %r; use one of: %s' % (e, ', '.join(EDITIONS)))
    out = os.path.abspath(a.out)
    dist = os.path.join(out, 'packages')
    for name in a.edition or EDITIONS:
        ed = Edition(name, out, a.visible_list, a.gen_imports)
        made = [ed.program()]
        if a.tests:
            made += [ed.program('core'), ed.program('modules')]
        if not a.exe_only:
            os.makedirs(dist, exist_ok=True)
            made.append(ed.setup(os.path.join(dist, ed.cfg['setup'])))
            if ed.cfg['zip']:
                made.append(ed.zip(os.path.join(dist, ed.cfg['zip'])))
        for f in made:
            print('%10d  %s' % (os.path.getsize(f), os.path.relpath(f, ROOT)))


if __name__ == '__main__':
    main()
