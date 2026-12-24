"""Query names for verification: every current occurrence (raw text, comments
included) and the base files that used each.

Usage: python -I loogrigram-tools/sweep_query.py [-n MAX] [--work DIR] name...
(reads the base index sweep_desktop.py cached in its work directory,
default <temp>/loogrigram-sweep)
"""
import os
import pickle
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TG = 'C:/LoogriProjects/LoogriGram/loogrigram-desktop/Telegram'


def main():
    args = sys.argv[1:]
    limit = 12
    work = os.path.join(tempfile.gettempdir(), 'loogrigram-sweep')
    while args and args[0] in ('-n', '--work'):
        if args[0] == '-n':
            limit = int(args[1])
        else:
            work = args[1]
        args = args[2:]
    base = pickle.load(open(os.path.join(work, 'base_index.pickle'), 'rb'))['idx']
    rx = re.compile(r'\b(' + '|'.join(re.escape(a) for a in args) + r')\b')
    hits = {a: [] for a in args}
    for root in ('SourceFiles', 'lib_ui', 'lib_base', 'Resources/qrc', 'cmake'):
        for dirpath, dirnames, filenames in os.walk(TG + '/' + root):
            dirnames[:] = [d for d in dirnames if d != '.git']
            for f in filenames:
                if not f.endswith(('.cpp', '.h', '.style', '.qrc', '.cmake', '.txt', '.mm')):
                    continue
                full = os.path.join(dirpath, f).replace('\\', '/')
                text = open(full, encoding='utf-8', errors='replace').read()
                if not rx.search(text):
                    continue
                rel = full[len(TG) + 1:].replace('SourceFiles/', '')
                for ln, line in enumerate(text.split('\n'), 1):
                    for m in rx.finditer(line):
                        hits[m.group(1)].append('%s:%d: %s' % (rel, ln, line.strip()[:140]))
    for a in args:
        print('##', a, 'now', len(hits[a]))
        for h in hits[a][:limit]:
            print('  ' + h)
        if len(hits[a]) > limit:
            print('  ...')
        users = sorted(((c[a], p) for p, c in base['uses_by_file'].items() if c[a]),
                       reverse=True)[:6]
        if users:
            print('  base users:', ', '.join('%s(%d)' % (p.replace('SourceFiles/', ''), n)
                                            for n, p in users))
        if base['st'].get(a):
            print('  base st:: uses', base['st'][a])


if __name__ == '__main__':
    main()
