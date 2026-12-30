#!/usr/bin/env python3
# mkrexx.py - amiga/rexxnames.h: every command of the menus, the ribbon and the Quick Access Toolbar by
# name, for the ARexx port (CMD name, or the name alone as a command; core/rexx.c). The list comes from
# tools/cmdcheck.py --list, which reads the interface's own tables, so a new command gets its ARexx
# name without anyone writing it down. A command's name is its id's (ID_BOLD: BOLD, ID_RF_TOA_UPDATE:
# RF_TOA_UPDATE); an id that has no name of its own (a list's entries numbered from a base) takes its
# label's words (Rounded Rectangle: ROUNDED_RECTANGLE). Commands only a dialog's buttons give are left
# out (they act on the dialog). docs/arexx-commands.md lists them all.
#   python3 tools/mkrexx.py [--check]     (--check: exit 1 if the files are out of date)
import os, re, subprocess, sys, tempfile

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
check = '--check' in sys.argv[1:]
tmp = tempfile.mkdtemp(prefix='quill-mkrexx-')
lst = os.path.join(tmp, 'cmds.txt')
subprocess.check_call([sys.executable, os.path.join(root, 'tools', 'cmdcheck.py'), '--list', lst], stdout=subprocess.DEVNULL)

rows = []
for line in open(lst, encoding='latin-1'):
    f = line.rstrip('\n').split('\t')
    if len(f) < 4: continue
    num, sym, where, label = int(f[0]), f[1], f[2].split(','), f[3]
    if where == ['dialog']: continue
    rows.append((num, sym, label))

def from_label(label):
    w = re.sub(r'[^A-Za-z0-9]+', '_', label.replace('...', '').replace('&', 'AND')).strip('_').upper()
    return w or 'COMMAND'

names = {}
out = []
for num, sym, label in sorted(rows):
    n = sym[3:] if sym.startswith('ID_') else from_label(label)
    if not re.match(r'^[A-Z][A-Z0-9_]*$', n): n = 'C_' + n
    if n in names: n = '%s_%d' % (n, num)
    names[n] = num
    out.append((n, num, label))

def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

h = ['/* rexxnames.h - made by tools/mkrexx.py from the interface\'s tables (tools/cmdcheck.py --list): every',
     '   command of the menus, the ribbon and the Quick Access Toolbar by name, for the ARexx port (core/rexx.c).',
     '   Don\'t edit: run python3 tools/mkrexx.py after changing the menus or the ribbon */',
     '#ifndef QUILL_REXXNAMES_H', '#define QUILL_REXXNAMES_H', '#include "../core/rexx.h"',
     'static const RxName rx_ui_names[] = {']
for n, num, label in out:
    h.append('  { %s, %d, %s },' % (cstr(n), num, cstr(label)))
h += ['};', '#define RX_NUI_NAMES ((int)(sizeof rx_ui_names / sizeof rx_ui_names[0]))', '#endif', '']
htext = '\n'.join(h)

md = ['# Quill\'s menu and ribbon commands by ARexx name', '',
      'Made by `tools/mkrexx.py` from the interface\'s tables; see `docs/arexx.md`. Each name works as a command of',
      'its own (`\'ZOOM100\'`) or through `CMD` (`\'CMD ZOOM100\'`, `\'CMD 39\'`). A ribbon list takes the entry to choose',
      'as `ENTRY=n` (from 0, in the order the list shows them); without it the list\'s button does what a click does.',
      'Commands that open a window open it and return at once; the window is then the user\'s.', '',
      '| ARexx name | Id | Menu or ribbon label |', '|---|---|---|']
for n, num, label in out:
    md.append('| `%s` | %d | %s |' % (n, num, label.replace('|', '\\|')))
mdtext = '\n'.join(md) + '\n'

files = [(os.path.join(root, 'amiga', 'rexxnames.h'), htext), (os.path.join(root, 'docs', 'arexx-commands.md'), mdtext)]
bad = 0
for path, text in files:
    old = open(path, encoding='latin-1').read() if os.path.exists(path) else None
    if old == text: continue
    if check:
        print('mkrexx: %s is out of date (run python3 tools/mkrexx.py)' % os.path.relpath(path, root)); bad = 1
    else:
        open(path, 'w', encoding='latin-1').write(text)
        print('mkrexx: wrote %s' % os.path.relpath(path, root))
if not bad: print('mkrexx: %d menu and ribbon commands named for ARexx' % len(out))
sys.exit(bad)
