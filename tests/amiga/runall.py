#!/usr/bin/env python3
# runall.py - runs every Quill command on an emulated Amiga (Copperline: AmigaOS 3.1.4, MUI 3.8,
# PrismRTG, a 68040) and reports what each did. The list of commands is tools/cmdcheck.py's (every
# ribbon item, menu item, Quick Access button, right-button menu item and dialog button); Quill runs
# them one after another from its CMDS= start argument (amiga/main.c: windows logged and closed,
# requesters logged and not shown, the document put back after each), on tests/amiga/commands.docx.
# A run that stops (a crash, a hang) is started again after the command it stopped at.
#
#   python3 tests/amiga/runall.py --quill BINARY --sys DIR --work DIR --config TOML [--lang de]
#       [--chunk 150] [--wait 75] [--shots DIR] [--out DIR]
#
# --sys is a copy of the system (its S:User-Startup runs Work:autorun in the background), --work the
# folder mounted as Work: (this script puts Quill, its Fonts, TrueType and Dict drawers' copies there:
# give it a folder holding them in Quill/), --config a Copperline configuration mounting the two.
# Every Copperline run takes a slot through /tmp/claude-0/cl-run where it exists (four emulators may run
# at once on the shared machine), else the lock /tmp/claude-0/copperline.lock. Runs going on at the same
# time need their own --work and --sys copies and --config. The report (report.txt in --out) lists: commands run, those after which Quill stopped
# (crashed or hung), windows that don't fit 640x480, requesters' texts, strings shown untranslated.
import argparse, os, re, shutil, subprocess, sys, time

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.dirname(os.path.dirname(here))
ap = argparse.ArgumentParser()
ap.add_argument('--quill', required=True)
ap.add_argument('--sys', required=True)
ap.add_argument('--work', required=True)
ap.add_argument('--config', required=True)
ap.add_argument('--lang', default='en')
ap.add_argument('--chunk', type=int, default=150, help='commands a run (each Copperline run kept short)')
ap.add_argument('--wait', type=int, default=25, help='ticks (1/50 s) between commands')
ap.add_argument('--secs', type=float, default=0, help='emulated seconds a run (default: from chunk and wait)')
ap.add_argument('--shots', default='', help='a folder for screenshots, one taken each --shot-every seconds')
ap.add_argument('--shot-every', type=float, default=0)
ap.add_argument('--out', default='/tmp/quill-runall')
ap.add_argument('--mhz', type=int, default=100, help='the emulated 68040\'s clock (25 is a real one; faster runs the suite sooner)')
ap.add_argument('--from', dest='start', type=int, default=0)
ap.add_argument('--to', dest='stop', type=int, default=-1)
ap.add_argument('--hide', type=int, default=1, help='the page view hidden while the commands run (much quicker; windows and requesters as ever)')
ap.add_argument('--report', action='store_true', help='no runs: the report from the logs already in --out')
ap.add_argument('--only', default='', help='a file of command lines to run instead of every command')
a = ap.parse_args()

os.makedirs(a.out, exist_ok=True)
qdir = os.path.join(a.work, 'Quill')
os.makedirs(qdir, exist_ok=True)
if not a.report: shutil.copy(a.quill, os.path.join(qdir, 'Quill'))
if not a.report: shutil.copy(os.path.join(here, 'commands.docx'), os.path.join(qdir, 'commands.docx'))
cmdlist = os.path.join(a.out, 'commands.tsv')
if a.only: shutil.copy(a.only, cmdlist)
elif a.report and os.path.exists(cmdlist): pass
else: subprocess.check_call([sys.executable, os.path.join(root, 'tools', 'cmdcheck.py'), '--list', cmdlist], stdout=subprocess.DEVNULL)
names = {}
for line in open(cmdlist):
    f = line.rstrip('\n').split('\t')
    if f and f[0].isdigit(): names[int(f[0])] = (f[1] if len(f) > 1 else '', f[3] if len(f) > 3 else '')
if not a.report:
    with open(os.path.join(qdir, 'commands.txt'), 'w') as f:
        for line in open(cmdlist): f.write(line.split('\t')[0] + '\n' if not ' = ' in line else line)
    prefs = os.path.join(qdir, 'Quill.prefs')
    keep = [l for l in open(prefs, encoding='latin-1')] if os.path.exists(prefs) else []
    keep = [l for l in keep if not l.startswith('language=')] + ['language=%s\n' % a.lang]
    open(prefs, 'w', encoding='latin-1').write(''.join(keep))

def run_from(k, total):
    """one Copperline run starting at expanded command k; the log's text"""
    log = os.path.join(qdir, 'run.log')
    if os.path.exists(log): os.replace(log, log + '.old')
    with open(os.path.join(a.work, 'autorun'), 'w') as f:
        f.write('Wait 20\nStack 300000\nCD Work:Quill\n')
        f.write('Quill Work:Quill/commands.docx DEBUG=Work:Quill/run.log CMDS=Work:Quill/commands.txt CMDFROM=%d CMDWAIT=%d CMDHIDE=%d MEMCHECK=1\n' % (k, a.wait, a.hide))
    secs = a.secs or 60 + a.chunk * (a.wait / 50.0 + 6.0)
    # a free emulator slot of the shared machine's (cl-run, four of them), else the one lock
    lock = ['/tmp/claude-0/cl-run'] if os.access('/tmp/claude-0/cl-run', os.X_OK) else ['flock', '/tmp/claude-0/copperline.lock']
    cmd = lock + ['timeout', '%d' % (int(secs) + 900), 'copperline', '--config', a.config, '--noaudio', '--native-screenshots', '--cpu-clock', str(a.mhz)]
    shots = []
    if a.shots and a.shot_every:
        os.makedirs(a.shots, exist_ok=True)
        t = 40.0
        while t < secs:
            p = os.path.join(a.shots, '%s-%05d-%07.1f.png' % (a.lang, k, t)); cmd += ['--screenshot-after', '%.1f' % t, p]; shots.append(p); t += a.shot_every
    cmd += ['--screenshot-after', '%.1f' % secs, os.path.join(a.out, '%s-end-%05d.png' % (a.lang, k))]
    t0 = time.time()
    subprocess.run(cmd, cwd=os.path.dirname(a.config), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)   # (the time limit is on Copperline, not on waiting for a slot)
    print('  run from %d: %.0f s of real time for %.0f emulated' % (k, time.time() - t0, secs), flush=True)
    return open(log, encoding='latin-1').read() if os.path.exists(log) else ''

logs = []
k = a.start
stopped = []
spoilt = []
total = None
if a.report:
    for fn in sorted(os.listdir(a.out)):
        m = re.match(r'%s-run-(\d+)\.log$' % a.lang, fn)
        if m: logs.append((int(m.group(1)), open(os.path.join(a.out, fn), encoding='latin-1').read()))
    for kk, text in logs:
        mm = re.search(r'test: (\d+) commands', text)
        if mm: total = int(mm.group(1))
        st = [int(x) for x in re.findall(r'^cmd (\d+):', text, re.M)]
        dn = set(int(x) for x in re.findall(r'^done (\d+)', text, re.M))
        if st and st[-1] not in dn and 'test: all' not in text: stopped.append(st[-1])
while not a.report:
    text = run_from(k, total)
    m = re.search(r'test: (\d+) commands', text)
    if m: total = int(m.group(1))
    logs.append((k, text))
    open(os.path.join(a.out, '%s-run-%05d.log' % (a.lang, k)), 'w', encoding='latin-1').write(text)
    started = [int(x) for x in re.findall(r'^cmd (\d+):', text, re.M)]
    done = set(int(x) for x in re.findall(r'^done (\d+)', text, re.M))
    if not started:
        print('  Quill did not start (see the log and the end screenshot)'); break
    last = started[-1]
    if 'test: all' in text: break
    lt = re.findall(r'^cmd %d: \d+.*\(t ([\d.]+)\)' % last, text, re.M)
    if last not in done and lt and float(lt[-1]) > (a.secs or 60 + a.chunk * (a.wait / 50.0 + 6.0)) - 20:
        print('  the run ended during command %d: it is run again' % last, flush=True); k = last   # (the run's time ran out, not Quill)
    elif last not in done:
        stopped.append(last); print('  stopped at command %d' % last, flush=True); k = last + 1
    else:
        k = last + 1
    if total is not None and k >= total: break
    if a.stop >= 0 and k > a.stop: break
    if len(started) and k - started[0] >= 4 * a.chunk: pass

# strings tr() found no row for that are words of the interface: not numbers, not text that is already
# a translation (the status bar's "Seite 1 von 2" made from translated parts), not document text
sys.path.insert(0, os.path.join(root, 'tools'))
import mklang
_values = set()
for _sect, _words in mklang.all_rows():
    for _e in _words:
        for _t in _e[1:]:
            if _t: _values.add(mklang.c_unescape(_t).decode('latin-1'))
_formats = []
for _v in _values:
    if '%' in _v:
        try: _formats.append(re.compile('^' + re.sub(r'%%[-0-9.]*l?[sdux]', '.*', re.escape(_v).replace('%', '%%')).replace('%%', '%') + '$', re.S))
        except re.error: pass
def real_untranslated(u):
    if not re.search(r'[A-Za-z]{2}', u): return False
    if u in _values: return False
    if any(f.match(u) for f in _formats): return False
    if re.match(r'^[\d.,% ]*\S*[\d.,% ]+\S*$', u) and not re.search(r'[A-Za-z]{3}', u): return False
    for v in _values:
        if len(v) > 3 and v in u and len(u) - len(v) < 12 and re.sub(r'[\d.,%: ]', '', u.replace(v, '')) == '': return False
    return True
# ---- the report
ran, windows, big, reqs, untrans, files = 0, [], [], [], {}, []
rawuntrans = set()
cur = None
# the screenshots taken while each command's windows were open: between its "done" and the next
# "reset" (the Amiga's clock, with no battery clock, counts from the emulator's start)
shots_by_run = {}
if a.shots:
    for fn in sorted(os.listdir(a.shots)):
        m = re.match(r'%s-(\d+)-([\d.]+)\.png$' % a.lang, fn)
        if m: shots_by_run.setdefault(int(m.group(1)), []).append((float(m.group(2)), os.path.join(a.shots, fn)))
def shot_for(run, t0, t1):
    for t, f in shots_by_run.get(run, []):
        if t0 <= t <= t1: return f
    return ''
for k, text in logs:
    tdone = {}; treset = []
    for m in re.finditer(r'^done (\d+) \(t ([\d.]+)\)', text, re.M): tdone[int(m.group(1))] = float(m.group(2))
    for m in re.finditer(r'^reset \(t ([\d.]+)\)', text, re.M): treset.append(float(m.group(1)))
    for line in text.split('\n'):
        m = re.match(r'cmd (\d+): (\d+)(?: = (-?\d+))?', line)
        if m: cur = (int(m.group(1)), int(m.group(2)), m.group(3)); ran += 1; continue
        if cur is None: continue
        nm = names.get(cur[1], ('?', ''))
        what = '%s%s %s' % (nm[0], ' = ' + cur[2] if cur[2] else '', '(' + nm[1] + ')' if nm[1] else '')
        if line.startswith('  window '):
            t0 = tdone.get(cur[0], 0); t1 = next((t for t in treset if t > t0), t0 + 3)
            sh = shot_for(k, t0, t1 + 1) if a.shots else ''
            windows.append((what, line.strip() + ('  [' + os.path.basename(sh) + ']' if sh else '')))
            if 'TOO BIG' in line: big.append((what, line.strip()))
        elif line.startswith('memcheck: SPOILT'): spoilt.append((what, line.strip()))
        elif line.startswith('requester '): reqs.append((what, line))
        elif line.startswith('file requester'): files.append((what, line))
        elif 'untranslated: ' in line:
            u = line[line.index('untranslated: ') + 14:]
            rawuntrans.add(u)
            if real_untranslated(u): untrans.setdefault(u, what)
# a string cut short to fit (the status bar measures shorter and shorter copies): not one of its own
for u in list(untrans):
    if any(len(r) > len(u) and r.startswith(u) for r in rawuntrans) or u.startswith('\x1b'): del untrans[u]
with open(os.path.join(a.out, 'report-%s.txt' % a.lang), 'w', encoding='latin-1') as f:
    f.write('Quill: every command run on the Amiga (%s)\n\n' % a.lang)
    f.write('commands run: %d of %s\n' % (ran, total))
    f.write('stopped after (crashed or hung): %d\n' % len(stopped))
    for s in stopped: f.write('  command %d\n' % s)
    f.write('the free memory lists spoilt (MEMCHECK=1): %d\n' % len(spoilt))
    for w, l in spoilt: f.write('  %s: %s\n' % (w, l))
    f.write('windows opened: %d, too big for 640x480: %d\n' % (len(windows), len(big)))
    for w, l in big: f.write('  %s: %s\n' % (w, l))
    f.write('requesters: %d, file requesters: %d\n' % (len(reqs), len(files)))
    for w, l in reqs: f.write('  %s: %s\n' % (w, l[:300]))
    f.write('strings shown without a translation: %d\n' % len(untrans))
    for s, w in sorted(untrans.items()): f.write('  %r (first by %s)\n' % (s, w))
    f.write('\nwindows:\n')
    for w, l in windows: f.write('  %s: %s\n' % (w, l))
print(open(os.path.join(a.out, 'report-%s.txt' % a.lang), encoding='latin-1').read()[:3000])
