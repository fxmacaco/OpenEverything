"""Finds the edition under test and its files.

Every test accepts, besides its own arguments:
  --edition NAME    1.4-x86, 1.4-x86-lite or 1.5-x64 (default: 1.5-x64)
  --original FILE   the original Everything.exe, needed only by the comparisons

The two options are removed from sys.argv, so each test reads only what is its own.
"""
import json
import os
import sys

TESTS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TESTS)


def _option(name, default=None):
    if name not in sys.argv:
        return default
    i = sys.argv.index(name)
    value = sys.argv[i + 1]
    del sys.argv[i:i + 2]
    return value


EDITION = _option('--edition', '1.5-x64')
if EDITION not in ('1.4-x86', '1.4-x86-lite', '1.5-x64'):
    sys.exit('unknown edition: ' + EDITION)
cfg = {'nome': EDITION, 'ver': 14 if EDITION.startswith('1.4') else 15, 'lite': EDITION.endswith('lite')}
SRC = os.path.join(ROOT, 'src')
BUILD = os.path.join(ROOT, 'build', EDITION)
PACKAGES = os.path.join(ROOT, 'build', 'packages')
RESULTS = os.path.join(ROOT, 'build', 'results', EDITION)
FILES = os.path.join(ROOT, 'editions', '1.4-x86' if cfg['ver'] == 14 else '1.5-x64')
LNG = os.path.join(FILES, 'Everything.lng')
_original = _option('--original', os.environ.get('EVERYTHING_ORIGINAL'))
os.makedirs(RESULTS, exist_ok=True)


def original():
    if not _original or not os.path.isfile(_original):
        sys.exit('this test compares with the original program: pass --original <path to its Everything.exe>')
    return os.path.abspath(_original)


def binary(name):
    """A program from build/<edition>, refused when it is older than the sources."""
    exe = os.path.join(BUILD, name)
    newest = max(os.path.getmtime(os.path.join(SRC, f)) for f in os.listdir(SRC) if f.endswith(('.c', '.h')))
    if not os.path.exists(exe) or os.path.getmtime(exe) < newest:
        sys.exit('%s is missing or older than the sources: run  python build.py %s --tests' % (name, EDITION))
    return exe


def save(name, data):
    with open(os.path.join(RESULTS, name), 'w', encoding='utf8') as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
