"""A small, scope-aware C++ scanner for the leftover sweep (no compiler needed).

Not a parser: it lexes C++ (comments, strings, raw strings, preprocessor
lines), tracks namespace / class / enum / function-body scopes by braces, and
classifies every identifier occurrence as one of

  decl   the name a declaration or definition introduces (function, method,
         field, variable, enumerator, class, alias, macro), with its scope
  qual   a class qualifier in a definition head (Foo:: in Foo::bar() {)
  param  a parameter name in a function declarator
  use    everything else (types, calls, reads, writes)

plus, for uses: whether it looks like a write (x.f = .., .f = .. in a
designated initializer, _f = .. at statement start, _f(..) in a constructor
initializer list) and whether it is a member access (.f / ->f).
Function definitions also report their parameters and an identifier count of
their body, for the unused-parameter check.
"""
import re
import collections

LEX = re.compile(r'''
  (?P<sp>[ \t\r\f\v\n]+)
| (?P<lc>//[^\n]*)
| (?P<bc>/\*.*?\*/)
| (?P<raw>(?:u8|[uUL])?R"(?P<dl>[^()\\ \t\n"]{0,16})\(.*?\)(?P=dl)")
| (?P<str>(?:u8|[uUL])?"(?:[^"\\\n]|\\.)*")
| (?P<chr>(?:u8|[uUL])?'(?:[^'\\\n]|\\.)*')
| (?P<id>[A-Za-z_][A-Za-z0-9_]*)
| (?P<num>\.?[0-9](?:[A-Za-z0-9_.]|'(?=[0-9A-Za-z_])|(?<=[eEpP])[+-])*)
| (?P<op>::|->|\.\.\.|&&|\|\||<<=|<=>|<<|[-+*/%&|^!=<>]=|\+\+|--|.)
''', re.S | re.X)

IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
ALLCAPS = re.compile(r'^[A-Z][A-Z0-9_]{2,}$')

KEYWORDS = set('''alignas alignof and and_eq asm auto bitand bitor bool break
case catch char char8_t char16_t char32_t class compl concept const consteval
constexpr constinit const_cast continue co_await co_return co_yield decltype
default delete do double dynamic_cast else enum explicit export extern false
float for friend goto if inline int long mutable namespace new noexcept not
not_eq nullptr operator or or_eq private protected public register
reinterpret_cast requires return short signed sizeof static static_assert
static_cast struct switch template this thread_local throw true try typedef
typeid typename union unsigned using virtual void volatile wchar_t while xor
xor_eq override final'''.split())
SPECIFIER_MACROS = set('''Q_OBJECT Q_GADGET Q_DECL_EXPORT Q_DECL_IMPORT
Q_INVOKABLE Q_SIGNAL Q_SLOT Q_REQUIRED_RESULT Q_DECL_CONSTEXPR Q_DECL_NOTHROW
Q_DECL_OVERRIDE Q_DECL_FINAL Q_NORETURN'''.split())
ACCESS = {'public', 'protected', 'private', 'signals', 'slots', 'Q_SIGNALS',
          'Q_SLOTS'}
SKIP_PAREN_HEADS = {'decltype', 'alignas', '__declspec', 'noexcept', 'sizeof',
                    'alignof', '__attribute__', 'requires', 'static_assert'}


class FileResult:
    __slots__ = ('path', 'decls', 'uses', 'writes', 'macc', 'struses', 'st',
                 'sttypes', 'funcs', 'includes', 'quals')

    def __init__(self, path):
        self.path = path
        self.decls = []          # (name, kind, scope, off, flags)
        self.uses = collections.Counter()
        self.writes = collections.Counter()
        self.macc = collections.Counter()   # .name / ->name occurrences
        self.struses = collections.Counter()  # identifiers inside strings
        self.st = collections.Counter()     # st::name
        self.sttypes = collections.Counter()  # style::Name
        self.funcs = []          # (qualname, [(param, off)], body Counter, off)
        self.includes = []       # include strings
        self.quals = collections.Counter()  # Foo in Foo::bar() definition heads


def lex(text, res):
    """Token list [(kind, value, offset)]; kind in id/str/num/op.
    Preprocessor lines are consumed here."""
    toks = []
    pos = 0
    n = len(text)
    match = LEX.match
    while pos < n:
        m = match(text, pos)
        if m is None:
            pos += 1
            continue
        kind = m.lastgroup
        start = pos
        pos = m.end()
        if kind == 'sp' or kind == 'lc' or kind == 'bc':
            continue
        if kind == 'id':
            toks.append(('id', m.group('id'), start))
        elif kind == 'op':
            v = m.group('op')
            if v == '#':
                nl = text.rfind('\n', 0, start)
                if text[nl + 1:start].strip() == '':
                    # preprocessor directive with continuations
                    end = start
                    while True:
                        e = text.find('\n', end)
                        if e == -1:
                            e = n
                            break
                        if text[e - 1] == '\\' or (text[e - 1] == '\r' and text[e - 2] == '\\'):
                            end = e + 1
                            continue
                        break
                    directive(text[start + 1:e], start, res)
                    pos = e
                    continue
            toks.append(('op', v, start))
        elif kind == 'str' or kind == 'raw':
            s = m.group(kind)
            for w in IDENT.findall(s):
                res.struses[w] += 1
            toks.append(('str', '""', start))
        elif kind == 'chr':
            toks.append(('num', "''", start))
        else:
            toks.append(('num', '0', start))
    return toks


DIRECTIVE = re.compile(r'\s*(\w+)\s*(.*)', re.S)


def directive(body, off, res):
    body = re.sub(r'/\*.*?\*/', ' ', body, flags=re.S)
    body = re.sub(r'//[^\n]*', ' ', body)
    m = DIRECTIVE.match(body)
    if not m:
        return
    d, rest = m.group(1), m.group(2)
    if d == 'include':
        mm = re.match(r'\s*["<]([^">]+)[">]', rest)
        if mm:
            res.includes.append(mm.group(1))
        return
    if d == 'define':
        mm = re.match(r'\s*([A-Za-z_]\w*)(\([^)]*\))?(.*)', rest, re.S)
        if mm:
            res.decls.append((mm.group(1), 'macro', '', off, ''))
            params = set(IDENT.findall(mm.group(2) or ''))
            for w in IDENT.findall(mm.group(3)):
                if w not in params and w not in KEYWORDS:
                    res.uses[w] += 1
        return
    if d in ('pragma', 'error', 'warning', 'line'):
        return
    for w in IDENT.findall(rest):
        if w not in KEYWORDS and w != 'defined':
            res.uses[w] += 1


class Scope:
    __slots__ = ('kind', 'name', 'buf', 'par', 'ang', 'func', 'counter',
                 'initbrace', 'expect_enum', 'stmt', 'pending')

    def __init__(self, kind, name=''):
        self.kind = kind      # ns / class / enum / body
        self.name = name
        self.buf = []         # (kind, val, off, par, ang) for ns/class
        self.par = 0
        self.ang = 0
        self.func = None      # function info for function bodies
        self.counter = None
        self.initbrace = False
        self.expect_enum = True
        self.stmt = []        # recent tokens in a body (local class detection)
        self.pending = collections.Counter()  # uses in braces of this statement


def analyze(text, path):
    res = FileResult(path)
    toks = lex(text, res)
    Parser(toks, res).run()
    return res


class Parser:
    def __init__(self, toks, res):
        self.toks = toks
        self.res = res
        self.stack = [Scope('ns', '')]

    # -- helpers ---------------------------------------------------------
    def scope_name(self):
        return '::'.join(s.name for s in self.stack
                         if s.kind in ('ns', 'class', 'enum') and s.name)

    def collector(self):
        for s in reversed(self.stack):
            if s.counter is not None:
                return s.counter
        return None

    def use(self, name, write=False, macc=False):
        if name in KEYWORDS:
            return
        r = self.res
        r.uses[name] += 1
        if write:
            r.writes[name] += 1
        if macc:
            r.macc[name] += 1
        c = self.collector()
        if c is not None:
            c[name] += 1

    def decl(self, name, kind, off, flags='', scope=None):
        if name in KEYWORDS:
            return
        self.res.decls.append((name, kind,
                               self.scope_name() if scope is None else scope,
                               off, flags))

    # -- main loop -------------------------------------------------------
    def run(self):
        toks = self.toks
        n = len(toks)
        i = 0
        while i < n:
            top = self.stack[-1]
            if top.kind == 'body':
                i = self.body_token(i)
            elif top.kind == 'enum':
                i = self.enum_token(i)
            else:
                i = self.decl_token(i)
        # flush
        for s in self.stack:
            if s.kind in ('ns', 'class') and s.buf:
                self.flush_uses(s.buf)

    def flush_uses(self, buf):
        prev = None
        for t in buf:
            if t[0] == 'id':
                self.use(t[1], macc=prev in ('.', '->'))
            prev = t[1]

    # -- body scope ------------------------------------------------------
    def body_token(self, i):
        toks = self.toks
        kind, val, off = toks[i]
        top = self.stack[-1]
        if kind == 'op':
            if val == '{':
                st = top.stmt
                head = self.local_type_head(st)
                if head is not None:
                    hk, hname = head
                    if hk == 'enum':
                        if hname:
                            self.decl(hname, 'class', off)
                        sc = Scope('enum', hname)
                    else:
                        if hname:
                            self.decl(hname, 'class', off)
                        sc = Scope('class', hname)
                    top.stmt = []
                    self.stack.append(sc)
                    return i + 1
                top.stmt = []
                self.stack.append(Scope('body'))
                return i + 1
            if val == '}':
                self.pop_body()
                return i + 1
            if val == ';':
                top.stmt = []
                return i + 1
            top.stmt.append(val)
            if len(top.stmt) > 12:
                del top.stmt[0]
            return i + 1
        if kind == 'id':
            if val == 'st' and i + 2 < len(toks) and toks[i + 1][1] == '::' \
                    and toks[i + 2][0] == 'id' and (i == 0 or toks[i - 1][1] != '::'):
                self.res.st[toks[i + 2][1]] += 1
                top.stmt.append(toks[i + 2][1])
                return i + 3
            if val == 'style' and i + 2 < len(toks) and toks[i + 1][1] == '::' \
                    and toks[i + 2][0] == 'id':
                self.res.sttypes[toks[i + 2][1]] += 1
            prev = toks[i - 1][1] if i else ';'
            nxt = toks[i + 1][1] if i + 1 < len(toks) else ''
            write = (nxt == '=' and prev in ('.', '->', ';', '{', '}', ')',
                                             'else', ':', '::', ','))
            if nxt == '=' and prev == ',' :
                # a, b = .. is rare; designated initializers use .name
                write = False
            self.use(val, write=write, macc=prev in ('.', '->'))
            top.stmt.append(val)
            if len(top.stmt) > 12:
                del top.stmt[0]
            return i + 1
        top.stmt.append(val)
        if len(top.stmt) > 12:
            del top.stmt[0]
        return i + 1

    def local_type_head(self, st):
        """`struct Name {` / `class Name final : Base {` / `enum class X {`
        inside a body, judged from the recent tokens of the statement."""
        if not st:
            return None
        kw = None
        for j, v in enumerate(st):
            if v in ('struct', 'class', 'union', 'enum'):
                kw = j
                break
            if v in ('=', '(', 'return', '[', ',', '<', '?'):
                return None
        if kw is None:
            return None
        rest = st[kw + 1:]
        if any(v in ('(', '=', ')') for v in rest):
            return None
        hk = 'enum' if st[kw] == 'enum' else 'class'
        names = [v for v in rest if IDENT.fullmatch(v) and v not in KEYWORDS
                 and v not in SPECIFIER_MACROS]
        name = ''
        if names:
            # name is the first identifier after the keyword (before ':')
            for v in rest:
                if v == ':':
                    break
                if IDENT.fullmatch(v) and v not in KEYWORDS:
                    name = v
                    break
        return (hk, name)

    def pop_body(self):
        sc = self.stack.pop()
        if sc.func is not None:
            q, params, off, flags = sc.func
            self.res.funcs.append((q, params, sc.counter, off, flags))
        parent = self.stack[-1]
        if parent.kind in ('ns', 'class'):
            if sc.initbrace:
                parent.buf.append(('brace', '{}', 0, parent.par, parent.ang))
                if sc.counter is not None:
                    parent.pending.update(sc.counter)
            elif sc.func is not None or sc.counter is not None:
                parent.buf = []
                parent.par = 0
                parent.ang = 0
        elif parent.kind == 'body':
            parent.stmt.append('}')

    # -- enum scope ------------------------------------------------------
    def enum_token(self, i):
        kind, val, off = self.toks[i]
        top = self.stack[-1]
        if kind == 'op':
            if val == '}':
                self.stack.pop()
                parent = self.stack[-1]
                if parent.kind in ('ns', 'class'):
                    parent.buf = [('mark', '<classbody>', off, 0, 0)]
                elif parent.kind == 'body':
                    parent.stmt = []
                return i + 1
            if val == '{':
                sc = Scope('body')
                self.stack.append(sc)
                return i + 1
            if val in ('(', '['):
                top.par += 1
            elif val in (')', ']'):
                top.par -= 1
            elif val == ',' and top.par == 0:
                top.expect_enum = True
            elif val == '=':
                top.expect_enum = False
            return i + 1
        if kind == 'id':
            if top.expect_enum and top.par == 0:
                self.decl(val, 'enumv', off)
                top.expect_enum = False
            else:
                prev = self.toks[i - 1][1]
                self.use(val, macc=prev in ('.', '->'))
        return i + 1

    # -- namespace / class scope ----------------------------------------
    def decl_token(self, i):
        toks = self.toks
        kind, val, off = toks[i]
        top = self.stack[-1]
        if kind == 'id':
            if not top.buf and top.par == 0:
                if val in SPECIFIER_MACROS:
                    return i + 1
                if ALLCAPS.match(val) and i + 1 < len(toks) and toks[i + 1][1] == '(':
                    # macro invocation statement (Q_DECLARE_FLAGS(..) etc.)
                    j = i + 1
                    depth = 0
                    while j < len(toks):
                        v = toks[j][1]
                        if v == '(':
                            depth += 1
                        elif v == ')':
                            depth -= 1
                            if depth == 0:
                                break
                        j += 1
                    nxt = toks[j + 1][1] if j + 1 < len(toks) else ''
                    if nxt not in (';', '{', '(', '=', ':', ',') and not (
                            j + 1 < len(toks) and toks[j + 1][0] == 'id'
                            and toks[j + 1][1] in ('const', 'override', 'final', 'noexcept')):
                        self.use(val)
                        for t in toks[i + 2:j]:
                            if t[0] == 'id':
                                self.use(t[1])
                        return j + 1
            if val == 'st' and i + 2 < len(toks) and toks[i + 1][1] == '::' \
                    and toks[i + 2][0] == 'id':
                self.res.st[toks[i + 2][1]] += 1
                top.buf.append(('stname', toks[i + 2][1], off, top.par, top.ang))
                return i + 3
            if val == 'style' and i + 2 < len(toks) and toks[i + 1][1] == '::' \
                    and toks[i + 2][0] == 'id':
                self.res.sttypes[toks[i + 2][1]] += 1
            top.buf.append(('id', val, off, top.par, top.ang))
            return i + 1
        if kind != 'op':
            top.buf.append((kind, val, off, top.par, top.ang))
            return i + 1
        if val in ('(', '['):
            top.buf.append(('op', val, off, top.par, top.ang))
            top.par += 1
            return i + 1
        if val in (')', ']'):
            top.par = max(0, top.par - 1)
            top.buf.append(('op', val, off, top.par, top.ang))
            return i + 1
        if val == '<':
            prevt = top.buf[-1] if top.buf else None
            if prevt is not None and (prevt[0] == 'id' or prevt[1] == 'template') \
                    and prevt[1] != 'operator' and not self.after_eq(top):
                top.buf.append(('op', '<', off, top.par, top.ang))
                top.ang += 1
                return i + 1
            top.buf.append(('op', '<', off, top.par, top.ang))
            return i + 1
        if val == '>':
            if top.ang > 0 and not self.after_eq(top):
                top.ang -= 1
            top.buf.append(('op', '>', off, top.par, top.ang))
            return i + 1
        if val == '{':
            if top.par > 0:
                sc = Scope('body')
                sc.initbrace = True
                sc.counter = collections.Counter()
                self.stack.append(sc)
                return i + 1
            self.open_brace(top, off)
            return i + 1
        if val == '}':
            # closing this ns/class scope
            if top.buf:
                self.flush_uses(top.buf)
            self.stack.pop()
            if not self.stack:
                self.stack.append(Scope('ns', ''))
                return i + 1
            parent = self.stack[-1]
            if top.kind == 'class' and parent.kind in ('ns', 'class'):
                parent.buf = [('mark', '<classbody>', off, 0, 0)]
            elif parent.kind in ('ns', 'class'):
                parent.buf = []
            elif parent.kind == 'body':
                parent.stmt = []
            if parent.kind in ('ns', 'class'):
                parent.par = 0
                parent.ang = 0
            return i + 1
        if val == ';' and top.par == 0:
            self.statement(top.buf, off)
            top.buf = []
            top.ang = 0
            top.pending.clear()
            return i + 1
        if val == ':' and top.par == 0 and top.kind == 'class' and top.buf \
                and all(t[1] in ACCESS for t in top.buf):
            top.buf = []
            return i + 1
        top.buf.append(('op', val, off, top.par, top.ang))
        return i + 1

    def after_eq(self, top):
        for t in top.buf:
            if t[1] == '=' and t[3] == 0:
                return True
        return False

    # -- brace at ns/class statement level --------------------------------
    def open_brace(self, top, off):
        buf = top.buf
        vals = [t[1] for t in buf]
        # namespace
        if any(t[1] == 'namespace' and t[3] == 0 for t in buf):
            name = '::'.join(t[1] for t in buf if t[0] == 'id'
                             and t[1] not in ('namespace', 'inline'))
            top.buf = []
            self.stack.append(Scope('ns', name))
            return
        if buf and buf[0][1] == 'extern' and len(buf) == 2 and buf[1][0] == 'str':
            top.buf = []
            self.stack.append(Scope('ns', ''))
            return
        first_eq = next((j for j, t in enumerate(buf) if t[1] == '=' and t[3] == 0
                         and t[4] == 0), None)
        first_par = next((j for j, t in enumerate(buf) if t[1] == '(' and t[3] == 0
                          and t[4] == 0), None)
        limit = min(x for x in (first_eq, first_par, len(buf)) if x is not None)
        # enum / class head
        for j in range(limit):
            t = buf[j]
            if t[4] != 0 or t[3] != 0:
                continue
            if t[1] == 'enum':
                name = ''
                for u in buf[j + 1:limit]:
                    if u[1] == ':':
                        break
                    if u[0] == 'id' and u[1] not in KEYWORDS:
                        name = u[1]
                        break
                for u in buf[j + 1:limit]:
                    pass
                # underlying type after ':' is a use
                seen_colon = False
                for u in buf[j + 1:limit]:
                    if u[1] == ':':
                        seen_colon = True
                    elif seen_colon and u[0] == 'id':
                        self.use(u[1])
                if name:
                    self.decl(name, 'class', buf[j][2])
                top.buf = []
                self.stack.append(Scope('enum', name))
                return
            if t[1] in ('class', 'struct', 'union'):
                name = ''
                k = j + 1
                while k < limit:
                    u = buf[k]
                    if u[1] == '[':
                        # [[attr]]
                        depth = 0
                        while k < limit:
                            if buf[k][1] == '[':
                                depth += 1
                            elif buf[k][1] == ']':
                                depth -= 1
                                if depth == 0:
                                    break
                            k += 1
                        k += 1
                        continue
                    if u[0] == 'id' and (u[1] in SPECIFIER_MACROS or ALLCAPS.match(u[1])
                                         and k + 1 < limit and buf[k + 1][0] == 'id'):
                        k += 1
                        continue
                    if u[0] == 'id' and u[1] not in KEYWORDS:
                        name = u[1]
                        # Foo::Bar nested definition: take the last
                        while k + 2 < limit and buf[k + 1][1] == '::' and buf[k + 2][0] == 'id':
                            self.res.quals[name] += 1
                            k += 2
                            name = buf[k][1]
                        specialization = k + 1 < limit and buf[k + 1][1] == '<'
                        break
                    break
                # everything else in the head (template params, bases) is a use
                for idx, u in enumerate(buf):
                    if u[0] == 'id' and idx != k and idx != j and u[1] not in KEYWORDS:
                        self.use(u[1])
                    elif u[0] == 'stname':
                        pass
                if name:
                    if specialization:
                        self.use(name)
                    else:
                        self.decl(name, 'class', buf[k][2])
                top.buf = []
                self.stack.append(Scope('class', name))
                return
        if first_eq is not None:
            sc = Scope('body')
            sc.initbrace = True
            self.stack.append(sc)
            return
        if first_par is not None:
            # function body or a member brace-init in a constructor's list
            last = buf[-1]
            in_init = self.init_list_start(buf, first_par) is not None
            if in_init and (last[0] == 'id' or last[1] == '>'):
                sc = Scope('body')
                sc.initbrace = True
                sc.counter = collections.Counter()
                self.stack.append(sc)
                return
            info = self.function_head(buf, body=True)
            sc = Scope('body')
            sc.counter = collections.Counter()
            if info is not None:
                q, params, foff, flags, init_counter = info
                sc.func = (q, params, foff, flags)
                sc.counter.update(init_counter)
            sc.counter.update(top.pending)
            top.pending.clear()
            top.buf = []
            top.par = 0
            top.ang = 0
            self.stack.append(sc)
            return
        # Foo foo{ ... } / anything else: an initializer
        sc = Scope('body')
        sc.initbrace = True
        self.stack.append(sc)

    def matching(self, buf, j):
        """Index of the paren closing buf[j] == '('."""
        depth = 0
        for k in range(j, len(buf)):
            v = buf[k][1]
            if v in ('(', '['):
                depth += 1
            elif v in (')', ']'):
                depth -= 1
                if depth == 0:
                    return k
        return len(buf) - 1

    def init_list_start(self, buf, first_par):
        close = self.matching(buf, first_par)
        for k in range(close + 1, len(buf)):
            t = buf[k]
            if t[1] == ':' and t[3] == 0:
                return k
            if t[1] in ('=', '{}'):
                return None
        return None

    # -- declarations ----------------------------------------------------
    def statement(self, buf, off):
        if not buf:
            return
        if buf[0][0] == 'mark':
            for t in buf[1:]:
                if t[0] == 'id' and t[3] == 0 and t[1] not in KEYWORDS:
                    self.decl(t[1], 'var', t[2])
            return
        vals = [t[1] for t in buf]
        if 'friend' in vals:
            self.flush_uses(buf)
            return
        if vals[0] == 'using':
            if len(vals) > 1 and vals[1] == 'namespace':
                self.flush_uses(buf[2:])
                return
            if '=' in vals:
                e = vals.index('=')
                if e >= 2 and buf[e - 1][0] == 'id':
                    self.decl(buf[e - 1][1], 'alias', buf[e - 1][2])
                self.flush_uses(buf[e + 1:])
                return
            # using Base::name;  -> re-declaration, not a use of name
            ids = [t for t in buf[1:] if t[0] == 'id']
            if ids:
                self.res.decls.append((ids[-1][1], 'usingdecl', self.scope_name(),
                                       ids[-1][2], ''))
                for t in ids[:-1]:
                    self.use(t[1])
            return
        if vals[0] == 'static_assert':
            self.flush_uses(buf)
            return
        if 'typedef' in vals:
            ids = [t for t in buf if t[0] == 'id' and t[1] not in KEYWORDS]
            name = None
            for k in range(len(buf) - 2):
                if buf[k][1] == '(' and buf[k + 1][1] == '*' and buf[k + 2][0] == 'id':
                    name = buf[k + 2]
                    break
            if name is None and ids:
                name = ids[-1]
            for t in ids:
                if t is not name:
                    self.use(t[1])
            if name is not None:
                self.decl(name[1], 'alias', name[2])
            return
        # forward declarations: class Foo; / enum class Foo : int;
        if vals[0] in ('class', 'struct', 'union', 'enum') or (
                vals[0] == 'template' and any(v in ('class', 'struct') and t[4] == 0
                                              for v, t in zip(vals, buf))):
            k = 0
            if vals[0] == 'template':
                # skip template <...>
                k = 1
                depth = 0
                while k < len(buf):
                    if buf[k][1] == '<':
                        depth += 1
                    elif buf[k][1] == '>':
                        depth -= 1
                        if depth == 0:
                            k += 1
                            break
                    k += 1
            rest = [t for t in buf[k:] if not (t[0] == 'id' and (t[1] in SPECIFIER_MACROS))]
            rv = [t[1] for t in rest]
            if rv and rv[0] in ('class', 'struct', 'union', 'enum') and '(' not in rv \
                    and '=' not in rv:
                ids = [t for t in rest[1:] if t[0] == 'id' and t[1] not in KEYWORDS]
                if ids:
                    if ':' in rv:
                        # enum class Foo : int;
                        c = rv.index(':')
                        for t in rest[c + 1:]:
                            if t[0] == 'id':
                                self.use(t[1])
                    self.res.decls.append((ids[0][1], 'fwd', self.scope_name(),
                                           ids[0][2], ''))
                    return
        self.declarators(buf)

    def split_top(self, buf):
        parts = []
        cur = []
        for t in buf:
            if t[1] == ',' and t[3] == 0 and t[4] == 0:
                parts.append(cur)
                cur = []
            else:
                cur.append(t)
        parts.append(cur)
        return parts

    def declarators(self, buf):
        # strip template <...> prefixes
        k = 0
        while k < len(buf) and buf[k][1] == 'template':
            depth = 0
            k += 1
            while k < len(buf):
                if buf[k][1] == '<':
                    depth += 1
                elif buf[k][1] == '>':
                    depth -= 1
                    if depth == 0:
                        k += 1
                        break
                k += 1
        for t in buf[:k]:
            if t[0] == 'id':
                self.use(t[1])
        buf = buf[k:]
        if not buf:
            return
        first_par = next((j for j, t in enumerate(buf) if t[1] == '(' and t[3] == 0
                          and t[4] == 0
                          and not (j > 0 and buf[j - 1][1] in SKIP_PAREN_HEADS)), None)
        first_eq = next((j for j, t in enumerate(buf) if t[1] == '=' and t[3] == 0
                         and t[4] == 0), None)
        if first_par is not None and (first_eq is None or first_par < first_eq):
            info = self.function_head(buf, body=False)
            return
        parts = self.split_top(buf)
        for pi, part in enumerate(parts):
            self.variable(part, first=(pi == 0))

    def variable(self, part, first):
        cls = self.stack[-1].kind == 'class'
        # declarator name: last identifier before =, {}, [, : (bitfield)
        end = len(part)
        for j, t in enumerate(part):
            if t[3] == 0 and t[4] == 0 and t[1] in ('=', '{}', '[', ':'):
                end = j
                break
        name_idx = None
        for j in range(end - 1, -1, -1):
            t = part[j]
            if t[0] == 'id' and t[1] not in KEYWORDS and t[4] == 0:
                name_idx = j
                break
            if t[0] in ('op',) and t[1] in ('>', '*', '&', '&&', ')', '::'):
                if t[1] == '::':
                    break
                if t[1] in ('*', '&', '&&') or j < end - 1:
                    continue
                break
        prev_is_type = name_idx is not None and name_idx > 0
        if name_idx is not None and (prev_is_type or not first):
            t = part[name_idx]
            # qualifiers (static member definitions Foo::kBar)
            q = name_idx
            scope = None
            quals = []
            while q >= 2 and part[q - 1][1] == '::' and part[q - 2][0] == 'id':
                quals.insert(0, part[q - 2][1])
                q -= 2
            if quals:
                for qq in quals:
                    self.res.quals[qq] += 1
                base = self.scope_name()
                scope = '::'.join([x for x in (base,) if x] + quals)
            flags = ''
            if end < len(part):
                flags = 'init'
            kind = 'field' if cls else ('def' if quals else 'var')
            self.decl(t[1], kind, t[2], flags, scope)
            skip = set(range(q - 2 * len(quals), name_idx + 1)) if quals else {name_idx}
            prev = None
            for j, u in enumerate(part):
                if u[0] == 'id' and j not in skip:
                    self.use(u[1], macc=prev in ('.', '->'))
                prev = u[1]
        else:
            self.flush_uses(part)

    def function_head(self, buf, body):
        """Classify a function declarator. Returns (qualname, params, off,
        flags, init_counter) or None."""
        n = len(buf)
        first_par = None
        for j, t in enumerate(buf):
            if t[1] == '(' and t[3] == 0 and t[4] == 0:
                if j > 0 and buf[j - 1][1] in SKIP_PAREN_HEADS:
                    continue
                first_par = j
                break
        if first_par is None:
            self.flush_uses(buf)
            return None
        close = self.matching(buf, first_par)
        name_t = buf[first_par - 1] if first_par > 0 else None
        is_operator = any(t[1] == 'operator' for t in buf[:first_par])
        flags = []
        vals_before = [t[1] for t in buf[:first_par]]
        if 'virtual' in vals_before:
            flags.append('virtual')
        if 'static' in vals_before:
            flags.append('static')
        trailing = buf[close + 1:]
        tv = [t[1] for t in trailing]
        if 'override' in tv:
            flags.append('override')
        if 'final' in tv:
            flags.append('final')
        if '=' in tv:
            e = tv.index('=')
            if e + 1 < len(tv) and tv[e + 1] in ('0',):
                flags.append('pure')
            if e + 1 < len(tv) and tv[e + 1] in ('default', 'delete'):
                flags.append(tv[e + 1])
        skip = set()
        qual_name = None
        scope = None
        name = None
        kind = None
        if name_t is not None and name_t[0] == 'id' and not is_operator \
                and name_t[1] not in KEYWORDS:
            name = name_t[1]
            skip.add(first_par - 1)
            q = first_par - 1
            quals = []
            while q >= 2 and buf[q - 1][1] == '::' and buf[q - 2][0] == 'id':
                quals.insert(0, buf[q - 2][1])
                skip.add(q - 2)
                q -= 2
            dtor = q >= 1 and buf[q - 1][1] == '~'
            cur_scope = self.scope_name()
            if quals:
                scope = '::'.join([x for x in (cur_scope,) if x] + quals)
                for qq in quals:
                    self.res.quals[qq] += 1
            else:
                scope = cur_scope
            cls_name = quals[-1] if quals else (
                self.stack[-1].name if self.stack[-1].kind == 'class' else None)
            if dtor:
                kind = 'dtor'
            elif cls_name is not None and name == cls_name:
                kind = 'ctor'
            elif quals:
                kind = 'def'
            elif self.stack[-1].kind == 'class':
                kind = 'method'
            else:
                kind = 'func'
            if kind not in ('dtor', 'ctor'):
                self.decl(name, kind, name_t[2], ','.join(flags), scope)
            else:
                self.res.decls.append((name, kind, scope, name_t[2], ','.join(flags)))
            qual_name = scope + '::' + name if scope else name
        # return type etc. before the name
        prev = None
        for j in range(first_par):
            t = buf[j]
            if t[0] == 'id' and j not in skip:
                self.use(t[1], macc=prev in ('.', '->'))
            prev = t[1]
        # parameters
        params = []
        inner = buf[first_par + 1:close]
        pdepth0 = buf[first_par][3] + 1
        cur = []
        groups = []
        for t in inner:
            if t[1] == ',' and t[3] == pdepth0 and t[4] == buf[first_par][4]:
                groups.append(cur)
                cur = []
            else:
                cur.append(t)
        groups.append(cur)
        for g in groups:
            if not g:
                continue
            e = next((j for j, t in enumerate(g) if t[1] == '=' and t[3] == pdepth0), len(g))
            head = g[:e]
            pname = None
            if len(head) >= 2 and head[-1][0] == 'id' and head[-1][1] not in KEYWORDS \
                    and head[-2][1] != '::':
                pname = head[-1]
            elif len(head) >= 3 and head[-1][1] == ']':
                # int x[4]
                for t in reversed(head):
                    if t[0] == 'id' and t[1] not in KEYWORDS:
                        pname = t
                        break
            prev = None
            for t in g:
                if t[0] == 'id' and t is not pname:
                    self.use(t[1], macc=prev in ('.', '->'))
                prev = t[1]
            if pname is not None:
                params.append((pname[1], pname[2]))
        # trailing: return type after ->, init list, noexcept(...) etc.
        init_counter = collections.Counter()
        colon = None
        for j, t in enumerate(trailing):
            if t[1] == ':' and t[3] == 0:
                colon = j
                break
        prev = None
        for j, t in enumerate(trailing):
            if t[0] != 'id' or t[1] in KEYWORDS:
                prev = t[1]
                continue
            nxt = trailing[j + 1][1] if j + 1 < len(trailing) else ''
            in_init = colon is not None and j > colon
            if in_init and t[3] == 0 and nxt in ('(', '{}') and prev in (':', ',', ')', '{}'):
                self.use(t[1], write=True)
                init_counter[t[1]] += 1
            else:
                self.use(t[1], macc=prev in ('.', '->'))
                if in_init:
                    init_counter[t[1]] += 1
            prev = t[1]
        if not body:
            return None
        return (qual_name, params, buf[first_par][2], ','.join(flags), init_counter)
