"""Files of the package under test.

Every test accepts, besides its own arguments:
  --original FILE   the original Everything.exe, needed only by the comparisons

The option is removed from sys.argv, so each test reads only what is its own.
"""
import json
import os
import sys

TESTS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TESTS)
NAME = 'Everything-1.4.1.1032.x86.Lite-Setup'
PACKAGE = 'OpenEverything-1.4.1.1032.x86.Lite-Setup.exe'
cfg = {'nome': NAME, 'ver': 14, 'lite': True}
SRC = os.path.join(ROOT, 'src')
BUILD = os.path.join(ROOT, 'build')
RESULTS = os.path.join(BUILD, 'results')
FILES = os.path.join(ROOT, 'resources')
LNG = os.path.join(FILES, 'Everything.lng')


def _option(name, default=None):
    if name not in sys.argv:
        return default
    i = sys.argv.index(name)
    value = sys.argv[i + 1]
    del sys.argv[i:i + 2]
    return value


_original = _option('--original', os.environ.get('EVERYTHING_ORIGINAL'))
os.makedirs(RESULTS, exist_ok=True)


def original():
    if not _original or not os.path.isfile(_original):
        sys.exit('this test compares with the original program: pass --original <path to its Everything.exe>')
    return os.path.abspath(_original)


def binary(name):
    """A program from build/, refused when it is older than the sources."""
    exe = os.path.join(BUILD, name)
    newest = max(os.path.getmtime(os.path.join(SRC, f)) for f in os.listdir(SRC) if f.endswith(('.c', '.h')))
    if not os.path.exists(exe) or os.path.getmtime(exe) < newest:
        sys.exit('%s is missing or older than the sources: run  python build.py --tests' % name)
    return exe


def save(name, data):
    with open(os.path.join(RESULTS, name), 'w', encoding='utf8') as f:
        json.dump(data, f, ensure_ascii=False, indent=1)
