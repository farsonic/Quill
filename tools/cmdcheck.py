#!/usr/bin/env python3
# cmdcheck.py - every command a user can give Quill, checked from the interface's own tables: the
# ribbon's items (amiga/ribbon.c and each work package's groups), the Quick Access Toolbar, the menu
# bar (main.c's menus[] and the packages' WpMenu rows), the right-button menus (view.c's ctx_item and
# the packages' WP_CTX_ID / WP_CTX_LIST) and the dialogs' buttons (MUIM_Application_ReturnID notifies,
# wp_dialog's OK ids). For each it checks:
#   - the id has a handler: main.c's command(), ribbon_pick(), backstage_command() or main()'s loop for
#     Quill's own ids, the package's wpN_command() (or a function it calls) for a package's;
#   - a package's id lies in its own block (ids.h), and no two names of one block share a number;
#   - its label and help (ribbon), its label (menus) are in tools/lang with all five languages;
#   - a ribbon button has an icon or a label; its state bits (shown checked, needed enabled) are real ones;
#   - every ribbon command can also be given from the menu bar (the project's rule: menus alongside the
#     ribbon), except the lists listed in MENU_EXEMPT below with the reason;
# and, by running tools/ribbonfit.py, that every tab fits 640 pixels in every language.
# It also writes the list of every command id with where it is offered (--list FILE), which
# tests/amiga/runall.py uses to run each one on an Amiga.
#   python3 tools/cmdcheck.py [--list FILE] [--verbose]
# Exit status 1 if anything fails. Keep it in step with ribbondef.h's Item and wphooks.h.
import os, re, subprocess, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(root, 'tools'))
import mklang

args = sys.argv[1:]
listfile = args[args.index('--list') + 1] if '--list' in args else None
verbose = '--verbose' in args
ppdir = os.path.join(os.environ.get('TMPDIR', '/tmp'), 'quill-cmdcheck')

def preprocess():
    src = os.path.join(ppdir, 'src')
    for d in ('amiga', 'core'): os.makedirs(os.path.join(src, d), exist_ok=True)
    for d in ('amiga', 'core'):
        for fn in os.listdir(os.path.join(root, d)):
            if fn.endswith('.c') and d == 'core' or not (fn.endswith('.c') or fn.endswith('.h')): continue
            t = open(os.path.join(root, d, fn), encoding='latin-1').read()
            open(os.path.join(src, d, fn), 'w', encoding='latin-1').write(re.sub(r'(?m)^\s*#\s*include\s*<.*>', '', t))
    out = {}
    for fn in sorted(os.listdir(os.path.join(src, 'amiga'))):
        if fn.endswith('.c'):
            i = os.path.join(ppdir, fn[:-2] + '.i')
            subprocess.check_call(['gcc', '-E', '-P', '-w', '-DNM_BARLABEL=-1', '-I' + os.path.join(src, 'amiga'), os.path.join(src, 'amiga', fn), '-o', i])
            out[fn[:-2]] = open(i, encoding='latin-1').read()
    return out
SRC = preprocess()

# ---- C tokens (as tools/ribbonfit.py)
TOK = re.compile(r'\s+|("(?:\\.|[^"\\])*")|(\'(?:\\.|[^\'\\])*\')|([A-Za-z_]\w*)|(0[xX][0-9a-fA-F]+[uUlL]*|\d+[uUlL]*)|(->|<<|>>|&&|\|\||<=|>=|==|!=|[{}()\[\],;=&|+\-*/<>!~?:.%^])')
def tokens(src):
    out = []
    for m in TOK.finditer(src):
        for g, k in ((1, 's'), (2, 'c'), (3, 'i'), (4, 'n'), (5, 'p')):
            if m.group(g): out.append((k, m.group(g))); break
    return out
def braced(tk, i):
    i += 1; items = []; cur = []
    while True:
        t = tk[i]
        if t == ('p', '{'):
            sub, i = braced(tk, i); cur.append(sub); continue
        if t == ('p', '}'):
            if cur: items.append(cur)
            return items, i + 1
        if t == ('p', ','):
            items.append(cur); cur = []; i += 1; continue
        cur.append(t); i += 1
ENUMS = {}
def enum_values(tk):
    i = 0
    while i < len(tk):
        if tk[i] == ('i', 'enum') and i + 1 < len(tk):
            j = i + 1
            if tk[j][0] == 'i': j += 1
            if tk[j] == ('p', '{'):
                body, j2 = braced(tk, j); v = 0
                for ent in body:
                    if not ent or ent[0][0] != 'i': continue
                    if len(ent) > 2 and ent[1] == ('p', '='):
                        try: v = cexpr(ent[2:])
                        except Exception: v = None
                    if v is not None: ENUMS.setdefault(ent[0][1], v); v += 1
                i = j2; continue
        i += 1
def cexpr(toks):
    s = ''
    for k, v in toks:
        if k == 'n': s += str(int(v.rstrip('uUlL'), 0))
        elif k == 'i':
            if v in ENUMS: s += str(ENUMS[v])
            elif v in ('NULL',): s += '0'
            elif v in ('int', 'long', 'ULONG', 'LONG', 'UWORD', 'u8', 'APTR', 'u16', 'unsigned'): s += ''
            else: raise ValueError(v)
        elif k == 'c': s += str(ord(mklang.c_unescape(v[1:-1]).decode('latin-1')))
        elif v == '||': s += ' or '
        elif v == '&&': s += ' and '
        elif v == '/': s += '//'
        elif v == '!': s += ' not '
        else: s += v
    s = re.sub(r'\(\s*\)', '', s)
    return int(eval(s))
def unesc(s):
    out, i = bytearray(), 0
    while i < len(s):
        if s[i] == '\\' and i + 1 < len(s) and s[i + 1] == 'x':
            j = i + 2
            while j < len(s) and j < i + 4 and s[j] in '0123456789abcdefABCDEF': j += 1
            out.append(int(s[i + 2:j], 16)); i = j; continue
        if s[i] == '\\' and i + 1 < len(s) and s[i + 1] not in '01234567nt"\\':
            out += s[i + 1].encode('latin-1'); i += 2; continue
        k = s.find('\\', i + 1) if s[i] == '\\' else s.find('\\', i)
        if s[i] == '\\':
            seg_end = i + 2
            while seg_end < len(s) and seg_end < i + 4 and s[i + 1] in '01234567' and s[seg_end] in '01234567': seg_end += 1
            out += mklang.c_unescape(s[i:seg_end]); i = seg_end; continue
        k = len(s) if k < 0 else k
        out += s[i:k].encode('latin-1'); i = k
    return bytes(out)
def cstr(toks):
    if toks and all(k == 's' for k, _ in toks): return b''.join(unesc(v[1:-1]) for _, v in toks)
    return None
def U(e): return e[0] if len(e) == 1 and isinstance(e[0], list) else e
TK = {fn: tokens(s) for fn, s in SRC.items()}
for _ in range(3):
    for tk in TK.values(): enum_values(tk)

def decls(tk, typ):
    out = {}
    for i in range(1, len(tk) - 3):
        if tk[i] == ('i', typ) and tk[i + 1][0] == 'i' and tk[i - 1] in (('i', 'const'), ('i', 'static'), ('i', 'struct')):
            j = i + 2; name = tk[i + 1][1]
            while j < len(tk) and tk[j] not in (('p', '='), ('p', ';')): j += 1
            if j < len(tk) - 1 and tk[j] == ('p', '=') and tk[j + 1] == ('p', '{'):
                body, _ = braced(tk, j + 1); out[name] = [U(e) for e in body]
    return out
def functions(tk):
    """name -> (start, end) token indices of each function body"""
    out = {}; i = 0; depth = 0
    while i < len(tk):
        t = tk[i]
        if t == ('p', '{'):
            if depth == 0:
                # a function body if the tokens before are name ( ... )
                j = i - 1
                if tk[j] == ('p', ')'):
                    d = 0
                    while j >= 0:
                        if tk[j] == ('p', ')'): d += 1
                        elif tk[j] == ('p', '('):
                            d -= 1
                            if d == 0: break
                        j -= 1
                    if j > 0 and tk[j - 1][0] == 'i':
                        name = tk[j - 1][1]; k = i; dd = 0
                        while k < len(tk):
                            if tk[k] == ('p', '{'): dd += 1
                            elif tk[k] == ('p', '}'):
                                dd -= 1
                                if dd == 0: break
                            k += 1
                        out.setdefault(name, (i, k)); i = k + 1; continue
            depth += 1
        elif t == ('p', '}'): depth -= 1
        i += 1
    return out
FUNCS = {fn: functions(tk) for fn, tk in TK.items()}

# ---- the words
TR = {}
for sect, words in mklang.all_rows():
    for e in words:
        en = mklang.c_unescape(e[0])
        if en in TR: continue
        TR[en] = len(e) == 5          # (None: as the English, on purpose)
fails = []
def fail(msg): fails.append(msg)
def words_ok(b, where):
    if b is None or b == b'' or b == b'-' or re.fullmatch(rb'[0-9 .%]+|[A-Z][0-9]', b): return
    key = b.replace(b'_', b'') if b not in TR and b.replace(b'_', b'') in TR else b
    if key not in TR: fail('%s: "%s" has no row in tools/lang' % (where, b.decode('latin-1')))
    elif not TR[key]: fail('%s: "%s" is not translated into every language' % (where, b.decode('latin-1')))

# ---- the ids
WP_BASE, WP_BLOCK = ENUMS['ID_WP_BASE'] if 'ID_WP_BASE' in ENUMS else 4000, 64
NPKG = ENUMS['WP_NPKG']
def idname(v):
    best = [n for n, x in ENUMS.items() if x == v and n.startswith('ID_') and not n.endswith(('_FIRST', '_LAST', '_BASE', '_BLOCK'))]
    return best[0] if best else str(v)
pkgfile = {}                          # package index -> source file
order = re.findall(r'&(wp\w+)_package', open(os.path.join(root, 'amiga', 'wphooks.c')).read())
for fn, tk in TK.items():
    for i in range(len(tk) - 3):
        if tk[i] == ('i', 'WpPackage') and tk[i + 1][0] == 'i' and tk[i + 1][1].endswith('_package') and tk[i + 2] == ('p', '='):
            nm = tk[i + 1][1][:-8]
            if nm in order: pkgfile[order.index(nm)] = fn
def owner(v): return (v - WP_BASE) // WP_BLOCK if WP_BASE <= v < WP_BASE + WP_BLOCK * NPKG else None

# ---- where commands are offered
offers = {}                           # id -> set of places
labels = {}                           # id -> a label
def offer(v, where, label=None):
    offers.setdefault(v, set()).add(where)
    if label and v not in labels: labels[v] = label.decode('latin-1')
RB_N = 64
def state_ok(v):
    return v == 0 or 0 < v < RB_N or 100 <= v <= 110 or (1024 <= v < 1024 + 32 * NPKG)
items_seen = 0
ITEMINFO = {}
for fn, tk in TK.items():
    for name, rows in decls(tk, 'Item').items():
        for f in rows:
            g = lambda k: f[k] if k < len(f) else []
            try: kind = cexpr(g(0)); size = cexpr(g(1)); v = cexpr(g(5))
            except Exception: continue
            if kind == 4 or not v: continue          # K_LABEL
            items_seen += 1
            label = cstr(g(4)); hlp = cstr(g(10))
            icon = g(2) and g(2) != [('n', '0')]
            xicon = len(f) > 12 and cstr(g(12))
            where = '%s.c %s: %s' % (fn, name, idname(v))
            offer(v, 'qat' if name == 'g_undo' else 'ribbon', label or hlp)
            if v not in ITEMINFO: ITEMINFO[v] = (fn, kind, g(3), g(11), label or hlp, cexpr(g(8)) if g(8) else 0)
            words_ok(label, where + ' label'); words_ok(hlp, where + ' help')
            if not (icon or xicon or label or kind in (2, 3)): fail(where + ': neither an icon nor a label')
            if size == 2 and not (icon or xicon): fail(where + ': an icon-only button without an icon')
            for k, what in ((6, 'shown checked'), (7, 'enabled')):
                try: s = cexpr(g(k)) if g(k) else 0
                except Exception: s = 0
                if not state_ok(s): fail('%s: its %s state %d is no state bit' % (where, what, s))
    for name, rows in decls(tk, 'NewMenu').items():
        for f in rows:
            if len(f) < 6 or not f[0] or f[0][0] != ('i', 'NM_ITEM') and f[0][0] != ('i', 'NM_SUB'): continue
            label = cstr([t for t in f[1] if t[0] == 's'])
            try: v = cexpr([t for t in f[5] if t != ('i', 'APTR')])
            except Exception: v = 0
            if v: offer(v, 'menu', label); words_ok(label, '%s.c menu: %s' % (fn, idname(v)))
    for name, rows in decls(tk, 'WpMenu').items():
        for f in rows:
            nm = U(f[1]) if len(f) > 1 else []
            if len(nm) < 6: continue
            label = cstr([t for t in nm[1] if t[0] == 's'])
            try: v = cexpr([t for t in nm[5] if t != ('i', 'APTR')])
            except Exception: v = 0
            if v: offer(v, 'menu', label); words_ok(label, '%s.c menu: %s' % (fn, idname(v)))
    # right-button menus, dialog buttons
    s = SRC[fn]
    for m in re.finditer(r'WP_CTX_(?:ID|LIST)\s*\(\s*(\w+)', s):
        if m.group(1) in ENUMS: offer(ENUMS[m.group(1)], 'context')
    for m in re.finditer(r'\bctx_item\s*\([^;]*?,\s*(ID_\w+)\s*[,)]', s):
        if m.group(1) in ENUMS: offer(ENUMS[m.group(1)], 'context')
    for m in re.finditer(r'MUIM_Application_ReturnID\s*,\s*(?:\(\s*ULONG\s*\)\s*)?\(?\s*(ID_\w+)', s):
        if m.group(1) in ENUMS: offer(ENUMS[m.group(1)], 'dialog')
    for m in re.finditer(r'\bwp_dialog(?:_x)?\s*\((?:[^;]*?),\s*(ID_\w+)\s*(?:,[^;]*?,\s*(ID_\w+))?\s*\)\s*;', s):
        for g in (1, 2):
            if m.group(g) and m.group(g) in ENUMS: offer(ENUMS[m.group(g)], 'dialog')

# ---- handlers
def body_tokens(fn, names, depth=2):
    """the tokens of the named functions in fn and of the functions of fn they call (depth levels)"""
    seen, out, todo = set(), [], [(n, 0) for n in names]
    F = FUNCS[fn]; tk = TK[fn]
    while todo:
        n, d = todo.pop()
        if n in seen or n not in F: continue
        seen.add(n); a, b = F[n]; body = tk[a:b]; out += body
        if d < depth:
            for i, t in enumerate(body[:-1]):
                if t[0] == 'i' and body[i + 1] == ('p', '(') and t[1] in F and not t[1].endswith(('_state', '_field', '_ctxmenu', '_key')): todo.append((t[1], d + 1))
    return out
def handled_set(body):
    """the ids the code in body answers: names used, case values, ranges compared"""
    vals = set()
    for i, t in enumerate(body):
        if t[0] == 'i' and t[1] in ENUMS: vals.add(ENUMS[t[1]])
        if t == ('i', 'case'):
            j = i + 1; e = []
            while j < len(body) and body[j] != ('p', ':'): e.append(body[j]); j += 1
            try: vals.add(cexpr(e))
            except Exception: pass
    s = ' '.join(v for _, v in body)
    for m in re.finditer(r'(\w+) >= (ID_\w+(?: \+ \d+)?) && \1 <= (ID_\w+(?: \+ \d+)?)', s):
        try:
            a = cexpr(tokens(m.group(2))); b = cexpr(tokens(m.group(3)))
            vals.update(range(a, b + 1))
        except Exception: pass
    for m in re.finditer(r'(\w+) >= (ID_\w+) && \1 < (ID_\w+)', s):
        if m.group(2) in ENUMS and m.group(3) in ENUMS: vals.update(range(ENUMS[m.group(2)], ENUMS[m.group(3)]))
    return vals
base_handled = handled_set(body_tokens('main', ['command', 'ribbon_pick', 'ribbon_choice', 'backstage_command', 'main', 'obj_choice', 'table_menu', 'dispatch', 'run_id', 'route'], 2))
pkg_handled = {}
for p, fn in pkgfile.items():
    cname = {i: n for i, n in enumerate(order)}[p] + '_command'
    pkg_handled[p] = handled_set(body_tokens(fn, [cname], 3))

nhandled = 0
for v in sorted(offers):
    where = ', '.join(sorted(offers[v]))
    o = owner(v)
    if v >= 1000 and v < WP_BASE: continue          # notifications
    if o is None:
        ok = v in base_handled
    else:
        ok = o in pkg_handled and v in pkg_handled[o]
        if not ok and v in base_handled: ok = True  # (a package's id Quill's own code runs, e.g. ID_FX_REPLACE)
    if ok: nhandled += 1
    else: fail('%s (%d, %s): no handler found%s' % (idname(v), v, where, ' in ' + pkgfile.get(o, '?') + '.c' if o is not None else ' in main.c'))

# a package's ids in its own block, none sharing a number with another name of the block (the enums
# that start from ID_WPn_FIRST, in the sources as written)
for d in ('amiga',):
    for fn in sorted(os.listdir(os.path.join(root, d))):
        if not fn.endswith(('.c', '.h')): continue
        raw = open(os.path.join(root, d, fn), encoding='latin-1').read()
        raw = re.sub(r'/\*.*?\*/', ' ', raw, flags=re.S)
        for m in re.finditer(r'enum\s*\{([^{}]*)\}', raw):
            ents = [x.strip() for x in m.group(1).split(',') if x.strip()]
            if not ents: continue
            f0 = re.match(r'(\w+)\s*=\s*(ID_WP(\w+?)_FIRST)\b', ents[0])
            if not f0: continue
            blk = owner(ENUMS.get(f0.group(2), -1))
            seen = {}
            for e in ents:
                n = re.match(r'(\w+)', e).group(1)
                v = ENUMS.get(n)
                if v is None or n.endswith(('_N', '_END', '_LAST', '_COUNT')): continue
                if owner(v) != blk: fail('%s: %s = %d is outside its package\'s block' % (fn, n, v))
                if v in seen and '=' not in e: fail('%s: %s and %s are both %d' % (fn, seen[v], n, v))
                seen.setdefault(v, n)

# menus alongside the ribbon
MENU_EXEMPT = {
    # the ribbon's fields that show a value and the gallery: the menus give the same through their dialogs
    'ID_FONTDD': 'Format > Font...', 'ID_SIZEDD': 'Format > Font...', 'ID_STYLEPICK': 'Format > Styles', 'ID_ZOOMDD': 'View > Zoom',
    # lists whose entries are made at run time: the menus give the same choices in a window
    'ID_TH_THEMES': 'Format > Styles and Themes > Office Theme...', 'ID_TH_COLORS': 'Format > Styles and Themes > Customize Colors...',
    'ID_TH_FONTS': 'Format > Styles and Themes > Customize Fonts...', 'ID_TH_EFFECTS': 'Format > Styles and Themes > Office Theme...',
    'ID_WW_SWITCH': 'View > Window > 1-8 (the open windows)', 'ID_DR_MYPENS': 'empty until Draw > Add Pen; the pens added are Next Pen\'s',
}
# a ribbon list or button whose own id isn't on a menu, but a menu item of the same name is (the menus
# give a list's entries as items of their own: Layout > Margins > Normal ...)
def norm(b): return re.sub(rb'[._:]|\(.*\)|\s+$', b'', (b or b'').lower()).strip()
menu_labels = set()
for fn, tk in TK.items():
    for m in re.finditer(r'\{\s*NM_(?:ITEM|SUB|TITLE)\s*,\s*(?:\(\s*STRPTR\s*\))?\s*"((?:\\.|[^"\\])*)"', SRC[fn]):
        menu_labels.add(norm(unesc(m.group(1))))
nomenu = []
ngenerated = 0
# (wphooks.c menus_ribbon) the menus get an item for a button with a label or help, and for a list
# whose entries are fixed words: those it can't make are the failures
LISTKIND = {}
for e in (decls(TK['ribbon'], 'List').get('lists') or []):
    try: LISTKIND[len(LISTKIND)] = (cexpr(e[2]), e[0] != [('i', 'NULL')] and e[0] != [('n', '0')])
    except Exception: LISTKIND[len(LISTKIND)] = (0, True)
XLIST = {}
for fn, tk in TK.items():
    for i in range(len(tk) - 8):
        if tk[i] == ('i', 'RibbonList') and tk[i + 1][0] == 'i' and tk[i + 2] == ('p', '=') and tk[i + 3] == ('p', '{'):
            body, _ = braced(tk, i + 3)
            try: n = cexpr(body[1])
            except Exception: n = 1
            try: kd = cexpr(body[2])
            except Exception: kd = 0
            XLIST[(fn, tk[i + 1][1])] = (kd, n > 0)
PL_FONTS, PL_STYLES, PL_TSTYLES = 4, 2, 3
def generated(v):
    if v not in ITEMINFO: return False
    fn, kind, lst, xl, label, flags = ITEMINFO[v]
    if not label: return False
    if kind == 0: return True
    if flags & 8: return True                    # a split button: its own command
    kd, has = (0, False)
    if xl and xl[0] == ('p', '&') and len(xl) > 1: kd, has = XLIST.get((fn, xl[1][1])) or next((x for (f2, n2), x in XLIST.items() if n2 == xl[1][1]), (0, False))
    else:
        try: kd, has = LISTKIND.get(cexpr(lst), (0, False))
        except Exception: pass
    return has and kd not in (PL_FONTS, PL_STYLES, PL_TSTYLES)
for v in sorted(offers):
    if 'ribbon' in offers[v] and 'menu' not in offers[v] and idname(v) not in MENU_EXEMPT:
        if norm(labels.get(v, '').encode('latin-1')) in menu_labels: continue
        if generated(v): ngenerated += 1; continue
        nomenu.append(v)
for v in nomenu: fail('%s (%s): on the ribbon but in no menu' % (idname(v), labels.get(v, '')))

# every tab fits
fit = subprocess.run([sys.executable, os.path.join(root, 'tools', 'ribbonfit.py')], capture_output=True, text=True)
if fit.returncode: fail('ribbonfit: a tab overflows 618 pixels:\n' + fit.stdout[-2000:])

if listfile:
    with open(listfile, 'w') as f:
        for v in sorted(offers):
            if 1000 <= v < WP_BASE: continue
            f.write('%d\t%s\t%s\t%s\n' % (v, idname(v), ','.join(sorted(offers[v])), labels.get(v, '')))
cnt = {}
for v, w in offers.items():
    for x in w: cnt[x] = cnt.get(x, 0) + 1
print('cmdcheck: %d commands (%s), %d ribbon items, %d with a handler, %d ribbon commands given menu items by wphooks.c, %d problems' % (
    len(offers), ', '.join('%s %d' % (k, cnt[k]) for k in sorted(cnt)), items_seen, nhandled, ngenerated, len(fails)))
for m in fails[:400 if verbose else 60]: print('  ' + m)
if len(fails) > 60 and not verbose: print('  ... (--verbose for all)')
sys.exit(1 if fails else 0)
