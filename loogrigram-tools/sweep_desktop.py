"""Leftover sweep for LoogriGram Desktop: the app and our lib_ui fork.

A declaration is a leftover when nothing in our tree uses it, but upstream's
code at our base did (the user's sweep, 2026-12-24). Names upstream itself
never used are its own dead code and are not reported.

Bases: the app = upstream tdesktop 80158983db (origin/dev's tree), lib_ui =
74bc7775c, lib_base = 11f28747 (lib_base is indexed for uses only).
The current tree is read from disk; the base from git, cached in the work
directory (--work DIR, default <temp>/loogrigram-sweep; --rebuild-base
refreshes it), which also gets report.txt. The other pinned libraries
(lib_spellcheck, lib_webrtc, lib_lottie, lib_webview, lib_storage, lib_qr,
lib_translate) can call lib_ui and are not checked out here: fetch each at
its pinned commit into <work>/libs/<name> so their uses count. Names kept on
purpose, with the reason, are in sweep_keep.txt beside this script.

Reported, each with its remaining occurrences:
  unused      declared in SourceFiles/ or lib_ui/, no use left, used at base
  write-only  fields/variables only assigned now, read at base
  never-set   fields read now but never written, written at base
  params      function parameters the body no longer reads, read at base
  styles      style entries unreachable from st:: roots, reachable at base
  style-fields  style struct fields nothing reads (.f in C++ or styles)
  icons       icon files nothing names, named at base
  headers     headers nothing includes, included at base
  style-includes  styles/style_X.h included by a file that uses nothing of X

The C++ side is a heuristic lexer (cppscan.py), not a compiler: verify every
candidate by reading, and look for virtual overrides, Qt meta-object use,
codegen, serialization and templates that a word count misses.

Usage: python -I loogrigram-tools/sweep_desktop.py [--work DIR] [--rebuild-base]
"""
import bisect
import collections
import os
import pickle
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sweep_cppscan as cppscan  # noqa: E402

REPO = 'C:/LoogriProjects/LoogriGram/loogrigram-desktop'
TG = REPO + '/Telegram'
APP_BASE = '80158983dba09d3bf5d96701f21473d6c34bf5f5'
LIBUI_BASE = '74bc7775c875d60bc6c15c18269adb4f54bdc2cc'
LIBBASE_BASE = '11f28747ed59443cde31c82030705b5ed5ae6640'
WORK = (sys.argv[sys.argv.index('--work') + 1] if '--work' in sys.argv
        else os.path.join(tempfile.gettempdir(), 'loogrigram-sweep'))
os.makedirs(WORK, exist_ok=True)
CACHE = os.path.join(WORK, 'base_index.pickle')
SCANNER_VERSION = 4
LIBS = os.path.join(WORK, 'libs')  # other pinned libraries, uses only

CPP_EXT = ('.cpp', '.h', '.mm', '.c', '.cc', '.hpp', '.inl')
OURS = ('SourceFiles/', 'lib_ui/')
ICON_DIRS = ('Resources/icons/', 'lib_ui/icons/')
ICON_EXT = re.compile(r'\.(png|svg|tgs|lottie|webp|jpg)$')


def kind_of(path):
    low = path.lower()
    if low.endswith(CPP_EXT):
        return 'cpp'
    if low.endswith('.style'):
        return 'style'
    if low.endswith('.palette'):
        return 'palette'
    if low.endswith(('.qrc', '.cmake')) or os.path.basename(path) == 'CMakeLists.txt':
        return 'list'
    return None


def wanted(path):
    if path.startswith(ICON_DIRS):
        return 'icon'
    k = kind_of(path)
    if k is None:
        return None
    if path.startswith(('SourceFiles/', 'lib_ui/', 'lib_base/', 'Resources/qrc/',
                        'cmake/', 'xlibs/')) or path == 'CMakeLists.txt':
        return k
    return None


# -- reading trees ---------------------------------------------------------

def disk_files():
    files, icons = {}, []
    for root in ('SourceFiles', 'lib_ui', 'lib_base', 'Resources', 'cmake'):
        for dirpath, dirnames, filenames in os.walk(TG + '/' + root):
            dirnames[:] = [d for d in dirnames if d != '.git']
            for f in filenames:
                full = os.path.join(dirpath, f).replace('\\', '/')
                rel = full[len(TG) + 1:]
                w = wanted(rel)
                if w == 'icon':
                    icons.append(rel)
                elif w:
                    files[rel] = open(full, encoding='utf-8', errors='replace').read()
    files['CMakeLists.txt'] = open(TG + '/CMakeLists.txt', encoding='utf-8').read()
    files.update(lib_files())
    return files, icons


def lib_files():
    files = {}
    if not os.path.isdir(LIBS):
        return files
    for dirpath, dirnames, filenames in os.walk(LIBS):
        dirnames[:] = [d for d in dirnames if d != '.git']
        for f in filenames:
            full = os.path.join(dirpath, f).replace('\\', '/')
            rel = 'xlibs/' + full[len(LIBS.replace('\\', '/')) + 1:]
            if wanted(rel) and wanted(rel) != 'icon':
                files[rel] = open(full, encoding='utf-8', errors='replace').read()
    return files


def git_tree(repo, rev, prefixes, strip, add):
    out = subprocess.run(['git', '-C', repo, 'ls-tree', '-r', '--name-only', rev, '--']
                         + prefixes, capture_output=True, check=True).stdout.decode()
    paths = [p for p in out.splitlines() if p]
    rels = {}
    for p in paths:
        rel = add + p[len(strip):]
        rels[rel] = p
    files, icons = {}, []
    todo = []
    for rel, p in rels.items():
        w = wanted(rel)
        if w == 'icon':
            icons.append(rel)
        elif w:
            todo.append((rel, p))
    if todo:
        inp = ''.join('%s:%s\n' % (rev, p) for _, p in todo).encode()
        data = subprocess.run(['git', '-C', repo, 'cat-file', '--batch'], input=inp,
                              capture_output=True, check=True).stdout
        pos = 0
        for rel, p in todo:
            nl = data.index(b'\n', pos)
            header = data[pos:nl].decode()
            parts = header.split()
            if len(parts) < 3 or parts[1] != 'blob':
                pos = nl + 1
                continue
            size = int(parts[2])
            files[rel] = data[nl + 1:nl + 1 + size].decode('utf-8', errors='replace')
            pos = nl + 1 + size + 1
    return files, icons


def base_files():
    files, icons = git_tree(REPO, APP_BASE,
                            ['Telegram/SourceFiles', 'Telegram/Resources',
                             'Telegram/cmake', 'Telegram/CMakeLists.txt'],
                            'Telegram/', '')
    f2, i2 = git_tree(TG + '/lib_ui', LIBUI_BASE, ['.'], '', 'lib_ui/')
    f3, i3 = git_tree(TG + '/lib_base', LIBBASE_BASE, ['.'], '', 'lib_base/')
    files.update(f2)
    files.update(f3)
    files.update(lib_files())
    return files, icons + i2


# -- style files -------------------------------------------------------------

STYLE_TOK = re.compile(r'''
  (?P<sp>\s+)
| (?P<lc>//[^\n]*)
| (?P<bc>/\*.*?\*/)
| (?P<str>"(?:[^"\\\n]|\\.)*")
| (?P<id>[A-Za-z_][A-Za-z0-9_]*)
| (?P<num>\#?[0-9A-Fa-f.]+[A-Za-z0-9_]*|\#[0-9A-Fa-f]+)
| (?P<op>.)
''', re.S | re.X)


def style_tokens(text):
    out = []
    for m in STYLE_TOK.finditer(text):
        k = m.lastgroup
        if k in ('sp', 'lc', 'bc'):
            continue
        out.append((k, m.group(k), m.start()))
    return out


def parse_style(text):
    """defs: name -> (off, refs set, strings list, member-accessed fields);
    types: Name -> (off, [(field, off)]); imports."""
    toks = style_tokens(text)
    defs, types, imports = {}, {}, []
    i, n = 0, len(toks)
    while i < n:
        k, v, off = toks[i]
        if k == 'id' and v == 'using' and i + 1 < n and toks[i + 1][0] == 'str':
            imports.append(toks[i + 1][1].strip('"'))
            i += 3
            continue
        if k == 'id' and i + 1 < n and toks[i + 1][1] == ':':
            # value definition
            j = i + 2
            depth = 0
            refs, strings, maccs, fields = set(), [], [], []
            while j < n:
                kj, vj, _ = toks[j]
                if vj in ('{', '('):
                    depth += 1
                elif vj in ('}', ')'):
                    depth -= 1
                    if depth == 0 and vj == '}':
                        if j + 1 < n and toks[j + 1][1] == ';':
                            j += 1
                        # a block ends the definition unless more follows
                        if not (j + 1 < n and toks[j + 1][1] in ('{',)):
                            break
                elif vj == ';' and depth == 0:
                    break
                if kj == 'id':
                    prev = toks[j - 1][1]
                    nxt = toks[j + 1][1] if j + 1 < n else ''
                    if prev == '.':
                        maccs.append(vj)
                    elif nxt == ':' and depth > 0:
                        fields.append(vj)
                    else:
                        refs.add(vj)
                elif kj == 'str':
                    strings.append(vj.strip('"'))
                j += 1
            defs[v] = (off, refs, strings, maccs, fields)
            i = j + 1
            continue
        if k == 'id' and i + 1 < n and toks[i + 1][1] == '{':
            # struct type definition
            j = i + 2
            depth = 1
            flds = []
            while j < n and depth > 0:
                kj, vj, offj = toks[j]
                if vj == '{':
                    depth += 1
                elif vj == '}':
                    depth -= 1
                elif kj == 'id' and depth == 1 and j + 1 < n and toks[j + 1][1] == ':':
                    flds.append((vj, offj))
                j += 1
            types[v] = (off, flds)
            i = j
            continue
        i += 1
    return defs, types, imports


def icon_stem(raw):
    raw = raw.lstrip('/')
    raw = re.sub(r'^:?/?gui/icons/', '', raw)
    raw = re.sub(r'^:?/?icons/', '', raw)
    raw = re.sub(r'^(?:\.\./)*icons/', '', raw)
    raw = ICON_EXT.sub('', raw)
    raw = re.sub(r'-(?:\d+x\d+|flip_[a-z]+)', '', raw)
    return raw


STRING_RE = re.compile(r'"([A-Za-z0-9_/.:-]+)"')


# -- index -------------------------------------------------------------------

def line_index(text):
    return [m.start() for m in re.finditer('\n', text)]


def build_index(files, icons):
    idx = {
        'decls': collections.defaultdict(list),
        'uses': collections.Counter(), 'writes': collections.Counter(),
        'macc': collections.Counter(), 'struses': collections.Counter(),
        'st': collections.Counter(), 'sttypes': collections.Counter(),
        'quals': collections.Counter(), 'listuses': collections.Counter(),
        'funcs': [], 'includes': {}, 'uses_by_file': {}, 'st_by_file': {},
        'sttypes_by_file': {}, 'styledefs': {}, 'styletypes': {},
        'style_macc': collections.Counter(), 'style_type_uses': collections.Counter(),
        'style_fields_set': collections.Counter(),
        'icon_refs': set(), 'icons': set(icons), 'files': set(files),
        'palette': set(),
    }
    for path, text in files.items():
        k = kind_of(path)
        if k == 'cpp':
            r = cppscan.analyze(text, path)
            nl = line_index(text)
            for name, kind, scope, off, flags in r.decls:
                idx['decls'][name].append((path, kind, scope,
                                           bisect.bisect_left(nl, off) + 1, flags))
            idx['uses'].update(r.uses)
            idx['writes'].update(r.writes)
            idx['macc'].update(r.macc)
            idx['struses'].update(r.struses)
            idx['st'].update(r.st)
            idx['sttypes'].update(r.sttypes)
            idx['quals'].update(r.quals)
            idx['uses_by_file'][path] = r.uses
            idx['st_by_file'][path] = r.st
            idx['sttypes_by_file'][path] = r.sttypes
            idx['includes'][path] = r.includes
            for q, params, body, off, flags in r.funcs:
                idx['funcs'].append((path, q, [(p, body[p]) for p, _ in params],
                                     bisect.bisect_left(nl, off) + 1, flags))
            for m in STRING_RE.finditer(text):
                idx['icon_refs'].add(icon_stem(m.group(1)))
        elif k in ('style', 'palette'):
            defs, types, imports = parse_style(text)
            nl = line_index(text)
            for name, (off, refs, strings, maccs, fields) in defs.items():
                idx['styledefs'][name] = (path, bisect.bisect_left(nl, off) + 1,
                                          refs, strings)
                if k == 'palette':
                    idx['palette'].add(name)
                for s in strings:
                    idx['icon_refs'].add(icon_stem(s))
                idx['style_macc'].update(maccs)
                idx['style_fields_set'].update(fields)
                for ref in refs:
                    idx['style_type_uses'][ref] += 1
            for name, (off, flds) in types.items():
                idx['styletypes'][name] = (path, bisect.bisect_left(nl, off) + 1,
                                           [(f, bisect.bisect_left(nl, o) + 1)
                                            for f, o in flds])
                for f, o in flds:
                    pass
        elif k == 'list':
            for w in re.findall(r'[A-Za-z_][A-Za-z0-9_]*', text):
                idx['listuses'][w] += 1
            for m in re.finditer(r'[>"\s]([A-Za-z0-9_/.@-]+\.(?:png|svg|tgs|lottie|webp|jpg))', text):
                idx['icon_refs'].add(icon_stem(m.group(1)))
            for m in re.finditer(r'alias="([^"]+)"', text):
                idx['icon_refs'].add(icon_stem(m.group(1)))
    # style reachability
    roots = set(idx['st']) | idx['palette']
    defs = idx['styledefs']
    seen = set()
    stack = [r for r in roots if r in defs]
    while stack:
        name = stack.pop()
        if name in seen:
            continue
        seen.add(name)
        for ref in defs[name][2]:
            if ref in defs and ref not in seen:
                stack.append(ref)
    idx['style_reached'] = seen
    # style-field uses inside styles: a field reached by member access
    # (defaultTable.radius) counts; fields set in instances do not.
    return idx


def load_base(rebuild):
    if not rebuild and os.path.exists(CACHE):
        with open(CACHE, 'rb') as f:
            data = pickle.load(f)
        if data.get('version') == SCANNER_VERSION:
            return data['idx']
    files, icons = base_files()
    idx = build_index(files, icons)
    idx['decls'] = dict(idx['decls'])
    with open(CACHE, 'wb') as f:
        pickle.dump({'version': SCANNER_VERSION, 'idx': idx}, f, protocol=4)
    return idx


# -- candidates --------------------------------------------------------------

DECL_KINDS = {'method', 'func', 'def', 'field', 'var', 'enumv', 'class', 'alias',
              'macro'}
SKIP_NAME = re.compile(r'^(MTP|mtp[A-Z_]|MTPD|lng_|tr$|st$|ph$)')
# virtuals Qt or the framework calls by itself
FRAMEWORK_VIRTUALS = set('''paintEvent resizeEvent mousePressEvent
mouseReleaseEvent mouseMoveEvent mouseDoubleClickEvent wheelEvent keyPressEvent
keyReleaseEvent focusInEvent focusOutEvent enterEventHook leaveEventHook
enterEvent leaveEvent showEvent hideEvent closeEvent contextMenuEvent
eventFilter event changeEvent moveEvent dragEnterEvent dragLeaveEvent
dragMoveEvent dropEvent inputMethodEvent inputMethodQuery timerEvent
resizeGetHeight visibleTopBottomUpdated nativeEvent sizeHint minimumSizeHint
customEvent childEvent actionEvent tabletEvent'''.split())


def ours(path):
    return path.startswith(OURS)


def total_uses(idx, name, strings=False):
    return idx['uses'][name] + idx['listuses'][name] + (
        idx['struses'][name] if strings else 0)


def module_of(path):
    return os.path.splitext(path)[0]


def load_keep():
    keep = {}
    path = os.path.join(HERE, 'sweep_keep.txt')
    if os.path.exists(path):
        for line in open(path, encoding='utf-8'):
            line = line.strip()
            if line and not line.startswith('#'):
                name, _, why = line.partition('#')
                keep[name.strip()] = why.strip()
    return keep


KEEP = load_keep()


def report(cur, base, out):
    w = out.write
    sections = collections.OrderedDict()
    # 1. unused / write-only / never-set declarations
    unused, writeonly, neverset = [], [], []
    for name, decls in cur['decls'].items():
        if SKIP_NAME.match(name) or len(name) < 2:
            continue
        mine = [d for d in decls if ours(d[0]) and d[1] in DECL_KINDS]
        if not mine or name in KEEP:
            continue
        cu = total_uses(cur, name)
        bu = total_uses(base, name)
        if cu == 0 and bu > 0:
            if name in FRAMEWORK_VIRTUALS and any('override' in d[4] for d in decls):
                continue
            unused.append((name, mine, cu, bu))
            continue
        fields = [d for d in mine if d[1] in ('field', 'var')]
        if not fields:
            continue
        cw, bw = cur['writes'][name], base['writes'][name]
        creads = cu - cw
        breads = bu - bw
        if cw > 0 and creads == 0 and breads > 0:
            writeonly.append((name, fields, cu, bu))
        elif cw == 0 and 0 < creads <= 12 and bw > 0 \
                and all(d[1] == 'field' for d in fields):
            neverset.append((name, fields, cu, bu))
    sections['unused'] = unused
    sections['write-only'] = writeonly
    sections['never-set'] = neverset
    # 2. parameters
    basefuncs = collections.defaultdict(list)
    for path, q, params, line, flags in base['funcs']:
        basefuncs[q].append((path, dict(params)))
    params = []
    for path, q, plist, line, flags in cur['funcs']:
        if not ours(path) or q is None:
            continue
        for p, cnt in plist:
            if cnt or '%s(%s)' % (q, p) in KEEP:
                continue
            same = [bp for bpath, bp in basefuncs.get(q, ()) if bpath == path]
            hits = [bp for bp in (same or ([] if path in base['files']
                                          else [bp for _, bp in basefuncs.get(q, ())]))
                    if p in bp]
            if hits and any(bp[p] > 0 for bp in hits):
                params.append((q, p, path, line, flags))
    sections['params'] = params
    # 3. styles
    styles = []
    for name, (path, line, refs, strings) in cur['styledefs'].items():
        if name in cur['style_reached'] or name in cur['palette'] or name in KEEP:
            continue
        if name in base['style_reached']:
            styles.append((name, path, line))
    sections['styles'] = styles
    # 4. style struct fields
    sfields = []
    for tname, (path, line, flds) in cur['styletypes'].items():
        for f, fline in flds:
            cu = cur['macc'][f] + cur['style_macc'][f]
            bu = base['macc'][f] + base['style_macc'][f]
            if cu == 0 and bu > 0:
                sfields.append((tname, f, path, fline, bu))
    sections['style-fields'] = sfields
    # 5. icons
    icons = []
    for rel in sorted(cur['icons']):
        stem = ICON_EXT.sub('', rel)
        for d in ICON_DIRS:
            if stem.startswith(d):
                stem = stem[len(d):]
        stem = re.sub(r'@[23]x$', '', stem)
        if stem not in cur['icon_refs'] and stem in base['icon_refs']:
            icons.append(rel)
    sections['icons'] = icons
    # 6. headers nobody includes
    def include_counts(idx):
        cnt = collections.Counter()
        for path, incs in idx['includes'].items():
            d = os.path.dirname(path)
            for inc in incs:
                for cand in ('SourceFiles/' + inc, 'lib_ui/' + inc, 'lib_base/' + inc,
                             d + '/' + inc):
                    if cand in idx['files']:
                        cnt[cand] += 1
                        break
        return cnt
    ci, bi = include_counts(cur), include_counts(base)
    headers = []
    for path in sorted(cur['files']):
        if ours(path) and path.endswith('.h') and ci[path] == 0 and bi[path] > 0:
            headers.append(path)
    sections['headers'] = headers
    # 6b. modules (header + its .cpp) that nothing outside them uses
    mods = []
    tops = collections.defaultdict(set)
    for name, decls in cur['decls'].items():
        for d in decls:
            if ours(d[0]) and d[0].endswith('.h') and d[1] in ('class', 'func', 'alias',
                                                               'var', 'macro'):
                tops[d[0]].add(name)
    for h, names in sorted(tops.items()):
        mod = module_of(h)
        own = [p for p in cur['uses_by_file'] if module_of(p) == mod]
        outside = 0
        for n in names:
            total = cur['uses'][n] + cur['listuses'][n]
            inside = sum(cur['uses_by_file'][p][n] for p in own)
            outside += total - inside
        if outside == 0:
            bown = [p for p in base['uses_by_file'] if module_of(p) == mod]
            boutside = 0
            for n in names:
                total = base['uses'][n] + base['listuses'][n]
                inside = sum(base['uses_by_file'][p][n] for p in bown)
                boutside += total - inside
            if boutside > 0:
                mods.append((h, sorted(names)[:6]))
    sections['modules'] = mods
    # 7. style headers included but unused
    style_names = collections.defaultdict(set)
    style_types = collections.defaultdict(set)
    for name, (path, line, refs, strings) in cur['styledefs'].items():
        style_names[os.path.basename(path)[:-6]].add(name)
    for name, (path, line, flds) in cur['styletypes'].items():
        style_types[os.path.basename(path)[:-6]].add(name)
    bstyle_names = collections.defaultdict(set)
    for name, (path, line, refs, strings) in base['styledefs'].items():
        bstyle_names[os.path.basename(path)[:-6]].add(name)
    sinc = []
    for path, incs in cur['includes'].items():
        if not ours(path):
            continue
        for inc in incs:
            m = re.match(r'styles/style_(\w+)\.h$', inc)
            if not m:
                continue
            x = m.group(1)
            if x not in style_names:
                continue
            used = set(cur['st_by_file'][path]) & style_names[x]
            usedt = set(cur['sttypes_by_file'][path]) & style_types[x]
            if used or usedt:
                continue
            bst = base['st_by_file'].get(path)
            if bst is None:
                continue
            bused = set(bst) & bstyle_names[x]
            if bused:
                sinc.append((path, inc, sorted(bused)[:4]))
    sections['style-includes'] = sinc
    return sections


def occurrences(names, files, limit=6):
    """name -> [(path, line, text)] over current files, raw text."""
    if not names:
        return {}
    res = collections.defaultdict(list)
    names = sorted(set(names), key=len, reverse=True)
    chunks = [names[i:i + 400] for i in range(0, len(names), 400)]
    for chunk in chunks:
        rx = re.compile(r'\b(' + '|'.join(re.escape(x) for x in chunk) + r')\b')
        for path, text in files.items():
            if not rx.search(text):
                continue
            for ln, line in enumerate(text.split('\n'), 1):
                for m in rx.finditer(line):
                    lst = res[m.group(1)]
                    if len(lst) < limit:
                        lst.append((path, ln, line.strip()[:150]))
    return res


def main():
    rebuild = '--rebuild-base' in sys.argv
    out_path = os.path.join(WORK, 'report.txt')
    base = load_base(rebuild)
    files, icons = disk_files()
    cur = build_index(files, icons)
    sections = report(cur, base, None) if False else None
    with open(out_path, 'w', encoding='utf-8') as out:
        sections = report(cur, base, out)
        names = [c[0] for k in ('unused', 'write-only', 'never-set') for c in sections[k]]
        occ = occurrences(names, files)
        summary = []
        for key, items in sections.items():
            summary.append('%s=%d' % (key, len(items)))
        out.write('SUMMARY ' + ' '.join(summary) + '\n\n')
        out.write('== kept on purpose (keep.txt, %d)\n' % len(KEEP))
        for name, why in sorted(KEEP.items()):
            out.write('%s  # %s\n' % (name, why))
        out.write('\n')
        for key in ('unused', 'write-only', 'never-set'):
            out.write('== %s (%d)\n' % (key, len(sections[key])))
            for name, mine, cu, bu in sorted(sections[key], key=lambda c: (c[1][0][0], c[0])):
                d = mine[0]
                fl = ','.join(sorted({f for x in mine for f in x[4].split(',') if f}))
                out.write('%s  [%s %s%s] %s:%d  now=%d base=%d\n' % (
                    name, d[1], d[2], (' ' + fl) if fl else '', d[0], d[3], cu, bu))
                for path, ln, text in occ.get(name, []):
                    out.write('    %s:%d: %s\n' % (path, ln, text))
                users = sorted(((c[name], p) for p, c in base['uses_by_file'].items()
                                if c[name]), reverse=True)[:4]
                if users:
                    out.write('    base users: %s\n' % ', '.join(
                        '%s(%d)' % (p.replace('SourceFiles/', ''), n) for n, p in users))
            out.write('\n')
        out.write('== params (%d)\n' % len(sections['params']))
        for q, p, path, line, flags in sorted(sections['params'], key=lambda c: (c[2], c[3])):
            out.write('%s(%s)  %s:%d %s\n' % (q, p, path, line, flags))
        out.write('\n== styles (%d)\n' % len(sections['styles']))
        for name, path, line in sorted(sections['styles'], key=lambda c: (c[1], c[2])):
            out.write('%s  %s:%d\n' % (name, path, line))
        out.write('\n== style-fields (%d)\n' % len(sections['style-fields']))
        for t, f, path, line, bu in sections['style-fields']:
            out.write('%s.%s  %s:%d base=%d\n' % (t, f, path, line, bu))
        out.write('\n== icons (%d)\n' % len(sections['icons']))
        for rel in sections['icons']:
            out.write(rel + '\n')
        out.write('\n== modules (%d)\n' % len(sections['modules']))
        for h, names in sections['modules']:
            out.write('%s: %s\n' % (h, ', '.join(names)))
        out.write('\n== headers (%d)\n' % len(sections['headers']))
        for rel in sections['headers']:
            out.write(rel + '\n')
        out.write('\n== style-includes (%d)\n' % len(sections['style-includes']))
        for path, inc, bused in sections['style-includes']:
            out.write('%s: %s (base used %s)\n' % (path, inc, ', '.join(bused)))
    print('SUMMARY ' + ' '.join(summary))
    print('report:', out_path)


if __name__ == '__main__':
    main()
