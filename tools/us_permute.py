"""Permute a function's US text until SHC allocates its registers as the US
release does. No model in the loop: random source rewrites that keep the
meaning, each compiled with the US compiler and flags and scored against the
US image, the best kept (as decomp-permuter does for other decomps).

    python3 tools/us_permute.py one SOURCE FUNCTION [--minutes M] [--seed S]
    python3 tools/us_permute.py run [-j N] [--minutes M] [--list FILE] [--forever] [--again]

one works on one function. run works through the list (default
build/us/regswap.tsv: SOURCE<TAB>FUNCTION<TAB>SIMILARITY<TAB>note, # for
comments), N functions at a time, M minutes each (default 30), and skips a
function whose source text it already tried. With --forever it reads the
list again when done, every 10 minutes, for an unattended night, and
gives each miss --tries attempts in all (default 4) with other seeds.

The permuter reads the source and never writes it. It takes the text as
SA_US sees it (#ifdef SA_US blocks resolved), rewrites only FUNCTION's
body, and compiles each candidate from its own scratch folder. Results go
to build/us/permute/SOURCE__FUNCTION/ (US_PERMUTE sets the folder):

    base.c, best.c     the function before and after, as US text
    best.diff          the change, to carry into the source under SA_US
    log.txt            score over time (halfwords that differ; 0 = MATCH)

and one line per attempt to build/us/permute/results.tsv. A MATCH there is
confirmed with us_funcs.py's own judge. Rewrites: commutative operands
swapped, comparisons mirrored, !x and x == 0 traded, adjacent declarations
or independent statements swapped, declarators reordered, an initialiser
split from its declaration, register added or dropped, x++ / ++x / x += 1,
a variable split from an assignment on, a declaration moved into or out of
a block, G.f / (&G)->f, p->f / (*p).f, a[i] / *(a + i), an assignment
taken into or out of an if's test, x op= y / x = x op y, a counting loop's
a[i] walked by a pointer (alone or beside i), and for as while or do-while.
Each rewrite keeps the meaning in the cases it accepts, but check the
result reads right before committing it, and keep JP's text under #else.

Same environment as us_funcs.py (US_SHC=5.1r03 US_EXTRA=1800); parts=N
sources are searched part by part for FUNCTION.
"""

import argparse
import difflib
import gc
import hashlib
import os
from pathlib import Path
import random
import re
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).parent))
import us_match as um  # noqa: E402
import us_funcs as uf  # noqa: E402
from config import Config  # noqa: E402

ROOT = Path(os.environ.get('US_PERMUTE', 'build/us/permute'))


# -- the text as SA_US sees it ------------------------------------------------

# what the US build defines, and leaves undefined, among the names the
# sources test; conditionals on any other name stay as they are
KNOWN = {'SA_US': True, 'DREAMCAST': True, 'NONMATCHING': False}
COND = re.compile(r'\s*#\s*(?:(ifdef|ifndef)\s+(\w+)|if\s+(!)?\s*defined\s*\(?\s*(\w+)\s*\)?|if\s+(\w+))'
                  r'\s*(?://.*|/\*.*)?$')


def us_text(text):
    """text with every conditional on a name of KNOWN resolved as the US
    build sees it; the other conditionals stay. Dropped lines become blank,
    so lines keep their numbers."""
    out, stack = [], []
    for line in text.split('\n'):
        m = COND.match(line)
        d = re.match(r'\s*#\s*(\w+)', line)
        word = d.group(1) if d else None
        name = m and (m.group(2) or m.group(4) or m.group(5))
        if m and name in KNOWN:
            keep = KNOWN[name]
            if m.group(1) == 'ifndef' or m.group(3):
                keep = not keep
            stack.append(['known', keep, keep])     # kind, this branch, any branch so far
            out.append('')
            continue
        if word in ('if', 'ifdef', 'ifndef'):
            stack.append(['other', True, True])
        elif word == 'else' and stack and stack[-1][0] == 'known':
            stack[-1][1] = not stack[-1][2]
            stack[-1][2] = True
            out.append('')
            continue
        elif word == 'elif' and stack and stack[-1][0] == 'known':
            e = re.match(r'\s*#\s*elif\s+(!)?\s*defined\s*\(?\s*(\w+)\s*\)?\s*(?://.*|/\*.*)?$', line)
            if not e or e.group(2) not in KNOWN:
                raise ValueError(f'cannot resolve {line.strip()}')
            val = KNOWN[e.group(2)] != bool(e.group(1))
            stack[-1][1] = val and not stack[-1][2]
            stack[-1][2] = stack[-1][2] or val
            out.append('')
            continue
        elif word == 'endif':
            if stack and stack.pop()[0] == 'known':
                out.append('')
                continue
        out.append(line if all(x[1] for x in stack) else '')
    return '\n'.join(out)


def find_function(text, name):
    """(start, open brace, end) of name's definition in text."""
    for m in re.finditer(r'(?m)^[A-Za-z_][^;{}#\n]*\b' + re.escape(name) + r'\s*\(', text):
        i = m.end()
        depth = 1
        while depth and i < len(text):
            depth += {'(': 1, ')': -1}.get(text[i], 0)
            i += 1
        # spaces and comments between the parameters and the body (from
        # Dot's scratch patch)
        j = i + re.match(r'(?:\s+|/\*.*?\*/|//[^\n]*(?:\n|$))*', text[i:], re.S).end()
        if j < len(text) and text[j] == '{':
            k = end_of_block(text, j)
            return m.start(), j, k
    raise SystemExit(f'{name}: no definition found')


def end_of_block(text, j):
    toks = tokens(text[j:])
    depth = 0
    pos = j
    for t in toks:
        pos += len(t.ws) + len(t.s)
        if t.s == '{':
            depth += 1
        elif t.s == '}':
            depth -= 1
            if not depth:
                return pos
    raise SystemExit('unbalanced braces')


# -- tokens ------------------------------------------------------------------

TOKEN = re.compile(r'''
    (?P<ws>(?:\s+|/\*.*?\*/|//[^\n]*)+)
  | (?P<pp>\#(?:\\\n|\\.|[^\n\\])*)
  | (?P<str>"(?:\\.|[^"\\\n])*")
  | (?P<chr>'(?:\\.|[^'\\\n])*')
  | (?P<num>\.?\d(?:[\w.]|[eEpP][+-])*)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[-+*/%&|^~!<>=?:;,.(){}\[\]])
''', re.S | re.X)


class Tok:
    __slots__ = ('s', 'ws', 'kind')

    def __init__(self, s, ws='', kind='op'):
        self.s, self.ws, self.kind = s, ws, kind

    def __repr__(self):
        return self.s


def tokens(text):
    out, ws, i = [], '', 0
    while i < len(text):
        m = TOKEN.match(text, i)
        if not m:
            raise ValueError(f'cannot read {text[i:i + 20]!r}')
        i = m.end()
        if m.lastgroup == 'ws':
            ws += m.group()
        else:
            out.append(Tok(m.group(), ws, m.lastgroup))
            ws = ''
    if ws:
        out.append(Tok('', ws, 'end'))
    return out


def join(toks):
    return ''.join(t.ws + t.s for t in toks)


def text_of(toks):
    return ' '.join(t.s for t in toks if t.s)


# -- reading the body --------------------------------------------------------

PREC = {'*': 13, '/': 13, '%': 13, '+': 12, '-': 12, '<<': 11, '>>': 11,
        '<': 10, '<=': 10, '>': 10, '>=': 10, '==': 9, '!=': 9, '&': 8, '^': 7,
        '|': 6, '&&': 5, '||': 4, '?': 3, ':': 3,
        '=': 2, '+=': 2, '-=': 2, '*=': 2, '/=': 2, '%=': 2, '&=': 2, '|=': 2,
        '^=': 2, '<<=': 2, '>>=': 2, ',': 1}
OPEN = {'(': ')', '[': ']', '{': '}'}
CLOSE = {v: k for k, v in OPEN.items()}
KEYWORDS = {'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'default',
            'return', 'goto', 'break', 'continue', 'sizeof'}
TYPE_WORDS = {'int', 'char', 'short', 'long', 'float', 'double', 'void',
              'signed', 'unsigned', 'struct', 'union', 'enum', 'const',
              'volatile', 'register', 'static'}
COMMUTE = {'+', '*', '&', '|', '^', '==', '!='}
MIRROR = {'<': '>', '>': '<', '<=': '>=', '>=': '<='}


def operand_end(t, toks=None, k=None):
    """whether t can end an operand; with toks and k, a cast's ) cannot."""
    if t.s == ')' and toks is not None:
        j = match_back(toks, k)
        if j is not None and is_cast(toks, j, k):
            return False
    return t.kind in ('id', 'num', 'str', 'chr') and t.s not in KEYWORDS or t.s in (')', ']', '++', '--')


def is_cast(toks, j, k):
    """whether ( at j and ) at k enclose a type name."""
    inner = toks[j + 1:k]
    if not inner or any(t.kind != 'id' and t.s != '*' for t in inner):
        return False
    if inner[0].s in TYPE_WORDS or inner[-1].s == '*':
        return True
    # (Name) x: a lone name before an operand
    if j and toks[j - 1].kind == 'id' and toks[j - 1].s not in KEYWORDS:
        return False      # a call: f(x)
    nxt = toks[k + 1] if k + 1 < len(toks) else None
    return len(inner) == 1 and nxt is not None and (nxt.kind in ('id', 'num') or nxt.s in ('(', '&', '!', '~'))


def match_fwd(toks, i):
    """index of the bracket closing toks[i]."""
    want, depth = OPEN[toks[i].s], 0
    for j in range(i, len(toks)):
        if toks[j].s == toks[i].s:
            depth += 1
        elif toks[j].s == want:
            depth -= 1
            if not depth:
                return j
    return None


def match_back(toks, i):
    want, depth = CLOSE[toks[i].s], 0
    for j in range(i, -1, -1):
        if toks[j].s == toks[i].s:
            depth += 1
        elif toks[j].s == want:
            depth -= 1
            if not depth:
                return j
    return None


def postfix_back(toks, e):
    """start of the postfix expression ending at e, or None."""
    i = e
    while True:
        t = toks[i]
        if t.s in ('++', '--'):
            i -= 1
            continue
        if t.s in (')', ']'):
            j = match_back(toks, i)
            if j is None:
                return None
            if t.s == ')' and not (j > 0 and operand_end(toks[j - 1])):
                # a parenthesised primary: (a + b), but not a cast's (type)
                start = j
                if start > 0 and toks[start - 1].s == ')':
                    return None
                return start
            i = j - 1
            continue
        if t.kind in ('id', 'num', 'str', 'chr') and t.s not in KEYWORDS:
            if i > 0 and toks[i - 1].s in ('.', '->'):
                i -= 2
                continue
            return i
        return None


def postfix_fwd(toks, s):
    """end of the postfix expression starting at s, or None."""
    t = toks[s]
    if t.s == '(':
        j = match_fwd(toks, s)
        if j is None:
            return None
        # (type) x is a cast; take a parenthesised primary only
        if j + 1 < len(toks) and (toks[j + 1].kind in ('id', 'num') or toks[j + 1].s == '('):
            return None
        i = j
    elif t.kind in ('id', 'num', 'str', 'chr') and t.s not in KEYWORDS:
        i = s
    else:
        return None
    while i + 1 < len(toks):
        n = toks[i + 1]
        if n.s in ('[', '('):
            j = match_fwd(toks, i + 1)
            if j is None:
                return None
            i = j
        elif n.s in ('.', '->') and i + 2 < len(toks) and toks[i + 2].kind == 'id':
            i += 2
        elif n.s in ('++', '--'):
            i += 1
        else:
            break
    return i


LEFT_EDGE = {'(', '[', ',', ';', '{', '}', '?', ':', 'return'}


def operands(toks, k):
    """(ls, le, rs, re) of binary operator toks[k]'s operands where both are
    whole postfix expressions bound to it alone."""
    op = toks[k].s
    if k == 0 or not operand_end(toks[k - 1], toks, k - 1):
        return None
    le = k - 1
    ls = postfix_back(toks, le)
    if ls is None or ls == 0:
        return None
    before = toks[ls - 1]
    # what precedes binds less tightly: an edge, or a binary operator of
    # lower precedence (not a unary one, whose left is no operand)
    binary_before = before.s in PREC and ls > 1 and operand_end(toks[ls - 2], toks, ls - 2) and PREC[before.s] < PREC[op]
    if before.s not in LEFT_EDGE and not binary_before:
        return None
    rs = k + 1
    if rs >= len(toks):
        return None
    re_ = postfix_fwd(toks, rs)
    if re_ is None or re_ + 1 >= len(toks):
        return None
    after = toks[re_ + 1].s
    if not (after in (')', ']', ',', ';', '?', ':', '}') or (after in PREC and PREC[after] <= PREC[op])):
        return None
    return ls, le, rs, re_


def body_range(toks):
    """indices of the body's braces: the first '{' and its match."""
    i = next(k for k, t in enumerate(toks) if t.s == '{')
    return i, match_fwd(toks, i)


def statements(toks):
    """simple statements: (block, start, end, is_decl) with end the ';'."""
    out = []
    lo, hi = body_range(toks)
    blocks = []
    start = None
    paren = 0
    for i in range(lo, hi + 1):
        s = toks[i].s
        if s == '(':
            paren += 1
        elif s == ')':
            paren -= 1
        if paren:
            continue
        if s == '{':
            blocks.append(i)
            start = i + 1
            continue
        if s == '}':
            blocks.pop() if blocks else None
            start = i + 1
            continue
        if s == ':' and start is not None and i == start + 1 and toks[start].kind == 'id':
            start = i + 1      # a label
            continue
        if s == ';' and start is not None and start < i and blocks:
            words = [t.s for t in toks[start:i]]
            if (not KEYWORDS & set(words) and toks[start].kind != 'pp'
                    and not any(t.kind == 'pp' for t in toks[start:i])):
                out.append((blocks[-1], start, i, is_decl(toks[start:i])))
            start = i + 1
            continue
        if toks[i].kind == 'pp' or s in ('else', 'do'):
            start = i + 1
        elif s in KEYWORDS and start == i:
            start = None       # if (...), for (...), return x;, case x: ...
        elif s in ('case', 'default'):
            start = None
    return out


def is_decl(st):
    if not st:
        return False
    if st[0].s in TYPE_WORDS:
        return True
    # TYPE name..., TYPE *name...
    k = 1
    while k < len(st) and st[k].s == '*':
        k += 1
    return st[0].kind == 'id' and k < len(st) and st[k].kind == 'id' and \
        (k + 1 == len(st) or st[k + 1].s in ('=', ',', '[', ';'))


def writes(st):
    """names a statement assigns or steps."""
    out = set()
    for k, t in enumerate(st):
        if t.s in PREC and PREC[t.s] == 2 or t.s in ('++', '--'):
            j = k - 1
            while j >= 0 and st[j].s not in (';', ',', '(') and not (st[j].s in PREC and PREC[st[j].s] == 2):
                if st[j].kind == 'id':
                    out.add(st[j].s)
                j -= 1
            if t.s in ('++', '--') and k + 1 < len(st) and st[k + 1].kind == 'id':
                out.add(st[k + 1].s)
    return out


def names(st):
    return {t.s for t in st if t.kind == 'id'}


# -- rewrites ----------------------------------------------------------------

def m_commute(toks, rng):
    ks = [k for k, t in enumerate(toks) if t.s in COMMUTE or t.s in MIRROR]
    rng.shuffle(ks)
    for k in ks:
        o = operands(toks, k)
        if not o:
            continue
        ls, le, rs, re_ = o
        left, right = toks[ls:le + 1], toks[rs:re_ + 1]
        lw, rw = left[0].ws, right[0].ws
        left = [Tok(t.s, t.ws, t.kind) for t in left]
        right = [Tok(t.s, t.ws, t.kind) for t in right]
        right[0].ws, left[0].ws = lw, rw
        op = Tok(MIRROR.get(toks[k].s, toks[k].s), toks[k].ws, 'op')
        return toks[:ls] + right + [op] + left + toks[re_ + 1:], f'swap operands of {toks[k].s}: {text_of(toks[ls:re_ + 1])}'
    return None


def m_not(toks, rng):
    cands = []
    for k, t in enumerate(toks):
        if t.s == '!' and k + 1 < len(toks) and not operand_end(toks[k - 1], toks, k - 1):
            e = postfix_fwd(toks, k + 1)
            if e is not None and e + 1 < len(toks) and (toks[e + 1].s in (')', ';', ',', '?', ':')
                                                       or PREC.get(toks[e + 1].s, 99) < 9):
                cands.append(('not', k, e))
        if t.s == '==' and k + 1 < len(toks) and toks[k + 1].s == '0':
            o = operands(toks, k)
            if o and o[2] == o[3]:
                cands.append(('eq', o[0], o[1], k))
    if not cands:
        return None
    c = rng.choice(cands)
    if c[0] == 'not':
        _, k, e = c
        inner = toks[k + 1:e + 1]
        if inner[0].s == '(' and match_fwd(inner, 0) == len(inner) - 1:
            inner = inner[1:-1]
        new = [Tok('(', toks[k].ws)] + [Tok(inner[0].s, '', inner[0].kind)] + inner[1:] + \
              [Tok('==', ' '), Tok('0', ' ', 'num'), Tok(')')]
        return toks[:k] + new + toks[e + 1:], f'!{text_of(inner)} -> == 0'
    _, ls, le, k = c
    inner = toks[ls:le + 1]
    if inner[0].s == '(' and match_fwd(inner, 0) == len(inner) - 1:
        new = [Tok('!', inner[0].ws), Tok('(')] + inner[1:]
    else:
        new = [Tok('!', inner[0].ws), Tok('(')] + [Tok(inner[0].s, '', inner[0].kind)] + inner[1:] + [Tok(')')]
    return toks[:ls] + new + toks[k + 2:], f'{text_of(inner)} == 0 -> !'


def adjacent_pairs(sts, decl):
    out = []
    for a, b in zip(sts, sts[1:]):
        if a[0] == b[0] and b[1] == a[2] + 1 and a[3] == decl and b[3] == decl:
            out.append((a, b))
    return out


def swap_ranges(toks, a, b):
    x = [Tok(t.s, t.ws, t.kind) for t in toks[a[1]:a[2] + 1]]
    y = [Tok(t.s, t.ws, t.kind) for t in toks[b[1]:b[2] + 1]]
    x[0].ws, y[0].ws = y[0].ws, x[0].ws
    return toks[:a[1]] + y + x + toks[b[2] + 1:]


def declared(st):
    """the names a declaration statement (without its ';') declares"""
    return {t.s for k, t in enumerate(st)
            if t.kind == 'id' and (k + 1 == len(st) or st[k + 1].s in ('=', ',', '['))}


def m_swap_decls(toks, rng):
    # a later initialiser that reads an earlier name must stay after it
    pairs = [(a, b) for a, b in adjacent_pairs(statements(toks), True)
             if not declared(toks[a[1]:a[2]]) & names(toks[b[1]:b[2]])]
    if not pairs:
        return None
    a, b = rng.choice(pairs)
    return swap_ranges(toks, a, b), f'swap declarations {text_of(toks[a[1]:a[2]])} / {text_of(toks[b[1]:b[2]])}'


def m_swap_stmts(toks, rng):
    pairs = []
    for a, b in adjacent_pairs(statements(toks), False):
        sa, sb = toks[a[1]:a[2]], toks[b[1]:b[2]]
        wa, wb = writes(sa), writes(sb)
        calls = lambda st: any(t.s == '(' and k and st[k - 1].kind == 'id' for k, t in enumerate(st))
        derefs = lambda st: any(t.s in ('->', '[') or (t.s == '*' and (k == 0 or not operand_end(st[k - 1])))
                                for k, t in enumerate(st))
        if not wa or not wb or wa & names(sb) or wb & names(sa):
            continue
        if calls(sa) or calls(sb):
            continue
        # two stores through pointers may alias
        if derefs(sa[:[t.s for t in sa].index('=')] if '=' in [t.s for t in sa] else sa) and \
                derefs(sb[:[t.s for t in sb].index('=')] if '=' in [t.s for t in sb] else sb):
            continue
        pairs.append((a, b))
    if not pairs:
        return None
    a, b = rng.choice(pairs)
    return swap_ranges(toks, a, b), f'swap statements {text_of(toks[a[1]:a[2]])} / {text_of(toks[b[1]:b[2]])}'


def m_declarators(toks, rng):
    cands = []
    for blk, s, e, d in statements(toks):
        st = toks[s:e]
        if not d or any(t.s in ('=', '[', '*', '(') for t in st):
            continue
        commas = [k for k, t in enumerate(st) if t.s == ',']
        if commas:
            cands.append((s, e, commas))
    if not cands:
        return None
    s, e, commas = rng.choice(cands)
    st = toks[s:e]
    first = commas[0] - 1
    names_ = [st[first]] + [st[c + 1] for c in commas]
    order = names_[:]
    rng.shuffle(order)
    new = st[:first]
    for k, n in enumerate(order):
        if k:
            new.append(Tok(',', ''))
        new.append(Tok(n.s, ' ' if k else names_[0].ws, 'id'))
    return toks[:s] + new + toks[e:], 'reorder declarators ' + ' '.join(t.s for t in order)


def m_split_init(toks, rng):
    sts = statements(toks)
    cands = []
    for k, (blk, s, e, d) in enumerate(sts):
        st = toks[s:e]
        ss = [t.s for t in st]
        if not d or '=' not in ss or ',' in ss or 'static' in ss or 'const' in ss or '[' in ss:
            continue
        q = ss.index('=')
        if q < 2 or st[q - 1].kind != 'id':
            continue
        # after the last declaration of this block
        last = k
        while last + 1 < len(sts) and sts[last + 1][0] == blk and sts[last + 1][3] and \
                sts[last + 1][1] == sts[last][2] + 1:
            last += 1
        # the declarations it would move past must not read it
        if any(st[q - 1].s in names(toks[x[1]:x[2]]) for x in sts[k + 1:last + 1]):
            continue
        # nor be reordered against a call, nor have its own value changed
        calls = lambda xs: any(t.s == '(' and j and xs[j - 1].kind == 'id' for j, t in enumerate(xs))
        later = [t for x in sts[k + 1:last + 1] for t in toks[x[1]:x[2]]]
        if (calls(st[q:]) and calls(later)) or names(st[q:]) & set().union(
                *[declared(toks[x[1]:x[2]]) for x in sts[k + 1:last + 1]]):
            continue
        cands.append((s, e, q, sts[last][2]))
    if not cands:
        return None
    s, e, q, after = rng.choice(cands)
    st = toks[s:e]
    decl = st[:q] + [Tok(';', '')]
    assign = [Tok(st[q - 1].s, toks[e + 1].ws if e + 1 < len(toks) else '\n', 'id')] + \
             [Tok(t.s, t.ws, t.kind) for t in st[q:]] + [Tok(';', '')]
    out = toks[:s] + decl + toks[e + 1:after + 1] + assign + toks[after + 1:]
    return out, f'split initialiser of {st[q - 1].s}'


def m_register(toks, rng):
    sts = [x for x in statements(toks) if x[3]]
    if not sts:
        return None
    blk, s, e, d = rng.choice(sts)
    if toks[s].s == 'register':
        return toks[:s] + [Tok(toks[s + 1].s, toks[s].ws, toks[s + 1].kind)] + toks[s + 2:], 'drop register'
    if toks[s].s in ('static', 'extern', 'typedef'):
        return None
    return toks[:s] + [Tok('register', toks[s].ws, 'id'), Tok(toks[s].s, ' ', toks[s].kind)] + toks[s + 1:], \
        f'register {text_of(toks[s:e])}'


def m_step(toks, rng):
    cands = []
    for k, t in enumerate(toks):
        if t.s not in ('++', '--'):
            continue
        # x++ or ++x alone: as a statement or a for's step
        if k + 2 < len(toks) and toks[k + 1].kind == 'id' and toks[k + 2].s in (';', ')', ','):
            if toks[k - 1].s in (';', '{', '}', ',', '('):
                cands.append(('pre', k))
        if k >= 1 and toks[k - 1].kind == 'id' and k + 1 < len(toks) and toks[k + 1].s in (';', ')', ','):
            if k >= 2 and toks[k - 2].s in (';', '{', '}', ',', '('):
                cands.append(('post', k))
    if not cands:
        return None
    kind, k = rng.choice(cands)
    op = toks[k].s
    if kind == 'pre':
        name = toks[k + 1]
        new = [Tok(name.s, toks[k].ws, 'id'), Tok(op, '')]
        return toks[:k] + new + toks[k + 2:], f'++{name.s} -> {name.s}++'
    name = toks[k - 1]
    if rng.random() < 0.5:
        new = [Tok(op, name.ws), Tok(name.s, '', 'id')]
        return toks[:k - 1] + new + toks[k + 1:], f'{name.s}++ -> ++{name.s}'
    new = [Tok(name.s, name.ws, 'id'), Tok(op[0] + '=', ' '), Tok('1', ' ', 'num')]
    return toks[:k - 1] + new + toks[k + 1:], f'{name.s}{op} -> {op[0]}= 1'


def uses(toks, name, lo=0, hi=None):
    """indices of name as a variable (not a member) in toks[lo:hi]."""
    hi = len(toks) if hi is None else hi
    return [k for k in range(lo, hi) if toks[k].s == name and toks[k].kind == 'id'
            and not (k and toks[k - 1].s in ('.', '->'))]


def simple_decl(toks, s, e):
    """(type tokens, name) of a declaration of one plain variable with no
    initialiser, array or function, else None."""
    st = toks[s:e]
    ss = [t.s for t in st]
    if any(x in ss for x in ('=', ',', '[', '(', 'static', 'extern', 'typedef')):
        return None
    if len(st) < 2 or st[-1].kind != 'id':
        return None
    return st[:-1], st[-1].s


def blocks_of(toks):
    """{open brace index: close brace index} within the body."""
    out = {}
    for k, t in enumerate(toks):
        if t.s == '{':
            out[k] = match_fwd(toks, k)
    return out


def loop_block(toks, k):
    """whether the block opening at k is a loop's body."""
    if k and toks[k - 1].s == 'do':
        return True
    if k and toks[k - 1].s == ')':
        j = match_back(toks, k - 1)
        return j is not None and j and toks[j - 1].s in ('for', 'while')
    return False


def fresh(toks, name):
    have = {t.s for t in toks}
    k = 2
    while f'{name}_{k}' in have:
        k += 1
    return f'{name}_{k}'


def m_split_var(toks, rng):
    """from a plain assignment in the function's own block on, a new
    variable of the same type takes over: a split live range."""
    if any(t.s == 'goto' for t in toks):
        return None
    lo, hi = body_range(toks)
    sts = statements(toks)
    decls = {}
    for blk, s, e, d in sts:
        if d and blk == lo:
            got = simple_decl(toks, s, e)
            if got:
                decls[got[1]] = (got[0], e)
    cands = []
    for blk, s, e, d in sts:
        if blk == lo and not d and toks[s].s in decls and s + 1 < e and toks[s + 1].s == '=' \
                and not re.search(r'_\d+$', toks[s].s) \
                and not uses(toks, toks[s].s, s + 2, e):
            cands.append(s)
    # for (v = ...; in the function's own block
    depth = 0
    for k in range(lo, hi):
        if toks[k].s == '{':
            depth += 1
        elif toks[k].s == '}':
            depth -= 1
        if depth == 1 and toks[k].s == 'for' and toks[k + 1].s == '(' and toks[k + 2].s in decls \
                and toks[k + 3].s == '=' and not re.search(r'_\d+$', toks[k + 2].s):
            semi = next(j for j in range(k + 3, hi) if toks[j].s == ';')
            if not uses(toks, toks[k + 2].s, k + 4, semi):
                cands.append(k + 2)
    if not cands:
        return None
    s = rng.choice(cands)
    v = toks[s].s
    typ, decl_end = decls[v]
    if decl_end > s:
        return None
    new = fresh(toks, v)
    out = [Tok(t.s, t.ws, t.kind) for t in toks]
    for k in uses(out, v, s, hi):
        out[k].s = new
    ws = toks[decl_end + 1].ws if decl_end + 1 < len(toks) else '\n    '
    decl = [Tok(typ[0].s, ws, typ[0].kind)] + [Tok(t.s, t.ws, t.kind) for t in typ[1:]] + \
        [Tok(new, ' ', 'id'), Tok(';')]
    return out[:decl_end + 1] + decl + out[decl_end + 1:], f'split {v} into {new} from {text_of(toks[s:s + 3])}'


def m_move_decl(toks, rng):
    """a plain declaration into the innermost block that holds all its uses
    and sets it first, or an inner block's out to the function's block."""
    lo, hi = body_range(toks)
    blocks = blocks_of(toks)
    sts = statements(toks)
    moves = []
    for blk, s, e, d in sts:
        if not d:
            continue
        got = simple_decl(toks, s, e)
        if not got:
            continue
        typ, v = got
        if blk == lo:
            us = uses(toks, v, e + 1, hi)
            if not us:
                continue
            inner = [b for b, c in blocks.items() if b != lo and b < us[0] and us[-1] < c]
            if not inner:
                continue
            b = max(inner)
            if loop_block(toks, b):
                continue
            first = [x for x in sts if x[1] <= us[0] <= x[2]]
            if not first or first[0][0] != b or first[0][1] != us[0] or toks[us[0] + 1].s != '=' \
                    or uses(toks, v, us[0] + 1, first[0][2]):
                continue
            moves.append(('in', s, e, b, typ, v))
        else:
            if uses(toks, v, lo, s) or uses(toks, v, blocks[blk] + 1, hi + 1):
                continue
            moves.append(('out', s, e, lo, typ, v))
    if not moves:
        return None
    way, s, e, b, typ, v = rng.choice(moves)
    decl = [Tok(typ[0].s, '\n    ', typ[0].kind)] + [Tok(t.s, t.ws, t.kind) for t in typ[1:]] + \
        [Tok(v, ' ', 'id'), Tok(';')]
    rest = toks[:s] + toks[e + 1:]
    at = b if b < s else b   # the brace stays where it was: it opens before s or after e
    if b > e:
        at = b - (e + 1 - s)
    return rest[:at + 1] + decl + rest[at + 1:], f'move declaration of {v} {way}'


def m_spelling(toks, rng):
    """G.f and (&G)->f, p->f and (*p).f, a[i] and *(a + i)."""
    cands = []
    for k, t in enumerate(toks):
        if t.kind == 'id' and k + 1 < len(toks) and toks[k + 1].s == '.' and \
                not (k and toks[k - 1].s in ('.', '->')):
            cands.append(('dot', k))
        if t.s == '(' and k + 4 < len(toks) and toks[k + 1].s == '&' and toks[k + 2].kind == 'id' \
                and toks[k + 3].s == ')' and toks[k + 4].s == '->':
            cands.append(('undot', k))
        if t.kind == 'id' and k + 1 < len(toks) and toks[k + 1].s == '->' and \
                not (k and toks[k - 1].s in ('.', '->')):
            cands.append(('arrow', k))
        if t.s == '(' and k + 4 < len(toks) and toks[k + 1].s == '*' and toks[k + 2].kind == 'id' \
                and toks[k + 3].s == ')' and toks[k + 4].s == '.':
            cands.append(('unarrow', k))
        if t.s == '[' and k and operand_end(toks[k - 1], toks, k - 1):
            cands.append(('index', k))
    if not cands:
        return None
    kind, k = rng.choice(cands)
    T = lambda s, ws='', kind='op': Tok(s, ws, kind)
    if kind == 'dot':
        g = toks[k]
        return toks[:k] + [T('(', g.ws), T('&'), T(g.s, '', 'id'), T(')'), T('->')] + toks[k + 2:], \
            f'{g.s}. -> (&{g.s})->'
    if kind == 'undot':
        g = toks[k + 2]
        return toks[:k] + [T(g.s, toks[k].ws, 'id'), T('.')] + toks[k + 5:], f'(&{g.s})-> -> {g.s}.'
    if kind == 'arrow':
        p = toks[k]
        return toks[:k] + [T('(', p.ws), T('*'), T(p.s, '', 'id'), T(')'), T('.')] + toks[k + 2:], \
            f'{p.s}-> -> (*{p.s}).'
    if kind == 'unarrow':
        p = toks[k + 2]
        return toks[:k] + [T(p.s, toks[k].ws, 'id'), T('->')] + toks[k + 5:], f'(*{p.s}). -> {p.s}->'
    s = postfix_back(toks, k - 1)
    e = match_fwd(toks, k)
    if s is None or e is None:
        return None
    base, index = toks[s:k], toks[k + 1:e]
    new = [T('(', toks[s].ws), T('*'), T('(')] + [Tok(base[0].s, '', base[0].kind)] + base[1:] + \
        [T('+', ' '), T('(', ' ')] + [Tok(index[0].s, '', index[0].kind)] + index[1:] + [T(')'), T(')'), T(')')]
    return toks[:s] + new + toks[e + 1:], f'{text_of(toks[s:e + 1])} -> *(+)'


def m_assign_test(toks, rng):
    """v = e; if (v ...) and if ((v = e) ...), both ways."""
    cands = []
    for blk, s, e, d in statements(toks):
        if d or toks[s].kind != 'id' or toks[s + 1].s != '=' or uses(toks, toks[s].s, s + 2, e):
            continue
        if e + 3 < len(toks) and toks[e + 1].s in ('if', 'while') and toks[e + 2].s == '(' \
                and toks[e + 3].s == toks[s].s and toks[e + 1].s == 'if':
            cands.append(('in', s, e))
    for k, t in enumerate(toks):
        if t.s == 'if' and k + 4 < len(toks) and toks[k + 1].s == '(' and toks[k + 2].s == '(' \
                and toks[k + 3].kind == 'id' and toks[k + 4].s == '=':
            close = match_fwd(toks, k + 2)
            if close is not None and toks[k - 1].s in (';', '{', '}') and \
                    not uses(toks, toks[k + 3].s, k + 5, close):
                cands.append(('out', k, close))
    if not cands:
        return None
    way, a, b = rng.choice(cands)
    T = lambda s, ws='', kind='op': Tok(s, ws, kind)
    if way == 'in':
        s, e = a, b
        assign = toks[s:e]
        k = e + 3     # the v in if (v
        new = [T('(')] + [Tok(assign[0].s, '', 'id')] + [Tok(t.s, t.ws, t.kind) for t in assign[1:]] + [T(')')]
        head = Tok(toks[e + 1].s, toks[s].ws, 'id')
        return toks[:s] + [head, toks[e + 2]] + new + toks[k + 1:], f'{text_of(assign)} into the test'
    k, close = a, b
    inner = toks[k + 3:close]
    stmt = [Tok(inner[0].s, toks[k].ws, 'id')] + [Tok(t.s, t.ws, t.kind) for t in inner[1:]] + [T(';')]
    return toks[:k] + stmt + [Tok('if', ' ', 'id'), toks[k + 1], Tok(inner[0].s, '', 'id')] + toks[close + 1:], \
        f'{text_of(inner)} out of the test'


def m_compound(toks, rng):
    """v = v op e; and v op= e;, both ways, for a plain variable v."""
    cands = []
    for blk, s, e, d in statements(toks):
        st = toks[s:e]
        if d or len(st) < 3 or st[0].kind != 'id':
            continue
        if st[1].s in ('+=', '-=', '*=', '&=', '|=', '^=', '<<=', '>>=') and \
                not any(t.s in PREC and PREC[t.s] < 12 for t in st[2:]):
            cands.append(('expand', s, e))
        if len(st) >= 5 and st[1].s == '=' and st[2].s == st[0].s and st[3].s + '=' in \
                ('+=', '-=', '*=', '&=', '|=', '^=', '<<=', '>>=') and \
                not any(t.s in PREC and PREC[t.s] <= PREC[st[3].s] for t in st[4:]):
            cands.append(('fold', s, e))
    if not cands:
        return None
    way, s, e = rng.choice(cands)
    st = toks[s:e]
    if way == 'expand':
        op = st[1].s[:-1]
        new = [st[0], Tok('=', ' '), Tok(st[0].s, ' ', 'id'), Tok(op, ' '), Tok('(', ' ')] + \
            [Tok(st[2].s, '', st[2].kind)] + st[3:] + [Tok(')')]
        return toks[:s] + new + toks[e:], f'{st[0].s} {st[1].s} -> = {st[0].s} {op}'
    new = [st[0], Tok(st[3].s + '=', ' ')] + st[4:]
    return toks[:s] + new + toks[e:], f'= {st[0].s} {st[3].s} -> {st[3].s}='


# where m_index_walk looks for an array's element type: the source's US
# text and every header under src/, set by permute
CONTEXT = {'text': ''}


def element_type(name, func_text):
    """the C type of name[i], from name's declaration as an array or a
    pointer: in the function, then the source, then the headers."""
    n = re.escape(name)
    lead = r'(?:^|[;{(,])\s*(?:(?:extern|static|const|register)\s+)*'
    for text in (func_text, CONTEXT['text']):
        m = re.search(lead + r'((?:struct\s+|union\s+|enum\s+|unsigned\s+|signed\s+)?[A-Za-z_]\w*)'
                      r'\s*(\**)\s*' + n + r'\s*\[', text, re.M)
        if m and m.group(1) not in KEYWORDS:
            return m.group(1) + (' ' + m.group(2) if m.group(2) else '')
        m = re.search(lead + r'((?:struct\s+|union\s+|enum\s+|unsigned\s+|signed\s+)?[A-Za-z_]\w*)'
                      r'\s*(\*+)\s*' + n + r'\s*[,;)=]', text, re.M)
        if m and m.group(1) not in KEYWORDS:
            return m.group(1) + (' ' + m.group(2)[1:] if len(m.group(2)) > 1 else '')
    return None


def counting_loops(toks):
    """for (i = 0; i < LIMIT; i++) { ... }: (for, i, limit start, limit end,
    body open, body close)."""
    out = []
    for k, t in enumerate(toks):
        if t.s != 'for' or k + 6 >= len(toks) or toks[k + 1].s != '(':
            continue
        close = match_fwd(toks, k + 1)
        if close is None or close + 1 >= len(toks) or toks[close + 1].s != '{':
            continue
        i = toks[k + 2].s
        if toks[k + 2].kind != 'id' or toks[k + 3].s != '=' or toks[k + 4].s != '0' or toks[k + 5].s != ';':
            continue
        if toks[k + 6].s != i or toks[k + 7].s != '<':
            continue
        semi = next((j for j in range(k + 8, close) if toks[j].s == ';'), None)
        if semi is None:
            continue
        step = [x.s for x in toks[semi + 1:close]]
        if step not in ([i, '++'], ['++', i]):
            continue
        out.append((k, i, k + 8, semi, close + 1, match_fwd(toks, close + 1)))
    return out


def m_index_walk(toks, rng):
    """for (i = 0; i < n; i++) ... a[i] ... as a walk of a pointer through
    a: alone, or beside i."""
    cands = []
    lo, hi = body_range(toks)
    for k, i, ls, le, bo, bc in counting_loops(toks):
        if bc is None:
            continue
        idx = uses(toks, i, bo, bc)
        if not idx or uses(toks, i, bc, hi):
            continue
        arrays = {toks[j - 2].s for j in idx if toks[j - 1].s == '[' and j + 1 < len(toks)
                  and toks[j + 1].s == ']' and toks[j - 2].kind == 'id'
                  and not (j > 2 and toks[j - 3].s in ('.', '->'))}
        if len(arrays) != 1 or any(toks[j - 1].s != '[' or toks[j + 1].s != ']' for j in idx):
            continue
        a = arrays.pop()
        if any(toks[j - 2].s != a for j in idx):
            continue
        typ = element_type(a, join(toks))
        if typ:
            cands.append((k, i, ls, le, bo, bc, a, typ))
    if not cands:
        return None
    k, i, ls, le, bo, bc, a, typ = rng.choice(cands)
    p = fresh(toks, a + '_p')
    T = lambda s, ws='', kind='op': Tok(s, ws, kind)
    limit = [Tok(x.s, x.ws, x.kind) for x in toks[ls:le]]
    body = []
    j = bo
    while j <= bc:
        if j + 3 <= bc and toks[j].s == a and toks[j + 1].s == '[' and toks[j + 2].s == i and toks[j + 3].s == ']' \
                and not (toks[j - 1].s in ('.', '->')):
            body += [T('(', toks[j].ws), T('*'), T(p, '', 'id'), T(')')]
            j += 4
        else:
            body.append(toks[j])
            j += 1
    keep_i = rng.random() < 0.5
    if keep_i:
        head = [T('for', toks[k].ws, 'id'), T('(', ' '), T(i, '', 'id'), T('=', ' '), T('0', ' ', 'num'),
                T(','), T(p, ' ', 'id'), T('=', ' '), T(a, ' ', 'id'), T(';'), T(i, ' ', 'id'), T('<', ' ')] + \
            limit + [T(';'), T(i, ' ', 'id'), T('++'), T(','), T(p, ' ', 'id'), T('++'), T(')')]
    else:
        head = [T('for', toks[k].ws, 'id'), T('(', ' '), T(p, '', 'id'), T('=', ' '), T(a, ' ', 'id'), T(';'),
                T(p, ' ', 'id'), T('<', ' '), T(a, ' ', 'id'), T('+', ' '), T('(', ' ')] + limit + \
            [T(')'), T(';'), T(p, ' ', 'id'), T('++'), T(')')]
    decl = [T(typ.split()[0], '\n    ', 'id')] + [T(w, ' ', 'id' if w != '*' else 'op') for w in typ.split()[1:]] + \
        [T('*', ' '), T(p, '', 'id'), T(';')]
    out = toks[:k] + head + body + toks[bc + 1:]
    return out[:lo + 1] + decl + out[lo + 1:], f'{a}[{i}] as a walk of {p}' + (f' beside {i}' if keep_i else '')


def m_loop_form(toks, rng):
    """for (a; b; c) { ... } as a; while (b) { ... c; } or as
    a; if (b) { do { ... c; } while (b); }."""
    cands = []
    for k, t in enumerate(toks):
        if t.s != 'for' or toks[k + 1].s != '(' or toks[k - 1].s not in (';', '{', '}'):
            continue
        close = match_fwd(toks, k + 1)
        if close is None or close + 1 >= len(toks) or toks[close + 1].s != '{':
            continue
        semis = [j for j in range(k + 2, close) if toks[j].s == ';']
        if len(semis) != 2 or semis[1] + 1 == close or semis[0] + 1 == semis[1]:
            continue
        bc = match_fwd(toks, close + 1)
        if bc is None or any(x.s == 'continue' for x in toks[close + 1:bc]):
            continue
        cands.append((k, semis, close, bc))
    if not cands:
        return None
    k, (s1, s2), close, bc = rng.choice(cands)
    T = lambda s, ws='', kind='op': Tok(s, ws, kind)
    cp = lambda xs: [Tok(x.s, x.ws, x.kind) for x in xs]
    init, cond, step = cp(toks[k + 2:s1]), cp(toks[s1 + 1:s2]), cp(toks[s2 + 1:close])
    ws = toks[k].ws
    inner = cp(toks[close + 2:bc])
    stepst = [T(step[0].s, '\n' + ws.split('\n')[-1] + '    ', step[0].kind)] + step[1:] + [T(';')]
    pre = ([T(init[0].s, ws, init[0].kind)] + init[1:] + [T(';')]) if init else []
    if rng.random() < 0.6:
        loop = [T('while', ws if not init else ws, 'id'), T('(', ' ')] + cond + [T(')'), T('{', ' ')] + \
            inner + stepst + [T('}', toks[bc].ws)]
        what = 'for as while'
    else:
        loop = [T('if', ws, 'id'), T('(', ' ')] + cond + [T(')'), T('{', ' '), T('do', ' ', 'id'), T('{', ' ')] + \
            inner + stepst + [T('}', toks[bc].ws), T('while', ' ', 'id'), T('(', ' ')] + cp(cond) + \
            [T(')'), T(';'), T('}', toks[bc].ws)]
        what = 'for as do-while'
    return toks[:k] + pre + loop + toks[bc + 1:], what


REWRITES = [(m_commute, 4), (m_swap_decls, 3), (m_swap_stmts, 2), (m_not, 1),
            (m_declarators, 1), (m_split_init, 1), (m_register, 1), (m_step, 1),
            (m_split_var, 2), (m_move_decl, 2), (m_spelling, 3), (m_assign_test, 2),
            (m_compound, 1), (m_index_walk, 2), (m_loop_form, 2)]


def rewrite(toks, rng):
    fns = [f for f, w in REWRITES for _ in range(w)]
    for _ in range(20):
        try:
            got = rng.choice(fns)(toks, rng)
        except (ValueError, IndexError, TypeError):
            got = None
        if got:
            return got
    return None


# -- compiling and scoring ---------------------------------------------------

def make_command(source):
    """SOURCE's SHC command line from make -n, cached in ROOT/commands"""
    cache = ROOT / 'commands'
    if cache.exists():
        for line in open(cache):
            t = line.rstrip('\n').split('\t', 1)
            if len(t) == 2 and t[0] == source:
                return t[1]
    out = subprocess.run(['make', '-n', '-W', source, f'build/{source[:-2]}.obj'],
                         capture_output=True, text=True).stdout
    for line in out.splitlines():
        m = re.search(r'(SHC_LIB=\S+ SHC_TMP=\S+ SHC_INC=\S+) timeout .*? (tools/shc-[^ ]+/shc\.exe \S+\.c .*?) >', line)
        if m and m.group(2).split()[1] == source:
            got = m.group(1) + ' ' + m.group(2)
            ROOT.mkdir(parents=True, exist_ok=True)
            with open(cache, 'a') as f:
                f.write(f'{source}\t{got}\n')
            return got
    return None


class Target:
    """FUNCTION of SOURCE as the US image holds it, and the means to score
    a candidate text of the source."""

    def __init__(self, image, source, name):
        self.image, self.source, self.name = image, source, name
        self.linked = {}
        self.config = Config(image)
        self.cmds = um.load_commands(image)
        if source not in self.cmds:
            # a source linked into the image after the command list was
            # cached: its command from make, as us_match.py commands gets it
            got = make_command(source)
            if got is None:
                raise SystemExit(f'{source}: not a code source of {image}')
            self.cmds[source] = got
        self.us_data = um.image_file(image).read_bytes()
        self.version = um.Version(image)
        self.maps = uf.Map(image)
        own = um.per_source().get(source, {})
        parts = int(own.get('parts', 0))
        self.part = 0
        for k in (range(1, parts + 1) if parts else [0]):
            self.set_part(k)
            base, ours = uf.build(self.config, self.cmds, source)
            if any(n == name for n, _ in uf.LISTED[source]):
                self.part = k
                break
        else:
            raise SystemExit(f'{name}: not among {source}\'s functions')
        key = f'at{self.part}' if self.part else 'at'
        if key in own:
            at = int(own[key], 16)
        else:
            ratio, at, first = um.locate(self.version, self.us_data, um_lo(), ours, base, None)
        # locate's index of the whole image is some 800 MB the worker never
        # needs again; under MSYS each compile forks the worker, and a fork
        # copies it all (about 0.35 s of CPU a compile)
        um.INDEX.clear()
        gc.collect()
        # the image's symbols, which every link reads again, once
        syms = self.config.symbols()
        self.config.symbols = lambda: list(syms)
        placed = uf.place_functions(self.config, source, base, ours, self.us_data, at)
        self.us_file_lo = min(p[3] for p in placed)
        self.us_file_hi = max(p[3] + max(p[4], p[2]) for p in placed)
        hit = [p for p in placed if p[0] == name][0]
        _, self.off, self.n, self.us_start, self.us_n = hit
        theirs = um.masked(self.us_data[self.us_file_lo - uf.US_LO:self.us_file_hi - uf.US_LO],
                           self.us_file_lo, self.us_file_lo, self.us_file_hi)
        k = (self.us_start - self.us_file_lo) // 2
        self.theirs = theirs[k:k + self.us_n // 2]
        self.coarse_us = um.coarse(self.us_data[self.us_start - uf.US_LO:self.us_start - uf.US_LO + self.us_n],
                                   self.us_start)
        self.cand = Path(os.environ['US_SCRATCH']) / 'cand' / Path(source).name
        self.cand.parent.mkdir(parents=True, exist_ok=True)

    def set_part(self, k):
        if k:
            os.environ['US_DEFINE'] = f',US_PART={k}'
        else:
            os.environ.pop('US_DEFINE', None)

    def command(self):
        cmd = self.cmds[self.source]
        cmd = cmd.replace(f' {self.source} ', f' {self.cand.as_posix()} ', 1)
        # the source's own folder first, for its "..." includes
        return re.sub(r'SHC_INC=(\S+)', lambda m: f'SHC_INC={Path(self.source).parent.as_posix()},{m.group(1)}', cmd, count=1)

    def build(self, text):
        """(base, ours) of the candidate, with uf.LISTED set; links only an
        object not seen before (most rewrites change no instruction, and
        the link is three quarters of the time)."""
        self.cand.write_text(text, newline='\n')
        listing = uf.scratch() / 'listing.lis'
        if listing.exists():
            listing.unlink(missing_ok=True)
        saved = os.environ.get('US_FLAGS', '')
        os.environ['US_FLAGS'] = saved + f' -listfile={listing.as_posix()} -show=object'
        stale = Path(os.environ['US_SCRATCH']) / 'obj' / (self.source[:-2] + '.obj')
        if stale.exists():
            stale.unlink(missing_ok=True)
        try:
            obj, log = um.compile_us(self.source, self.command())
        finally:
            os.environ['US_FLAGS'] = saved
        # an asmcode source leaves asmsh's listing beside the object instead
        assembled = obj.with_suffix('.lis') if obj is not None else None
        if obj is None or not obj.exists() or not (listing.exists() or assembled.exists()):
            return None     # SHC gave up without an error line
        key = object_key(obj)
        if key not in self.linked:
            listed = uf.listed_functions(listing) if listing.exists() else []
            if not listed and assembled.exists():
                listed = uf.assembled_functions(assembled)
            try:
                self.linked[key] = (listed, um.link_code(self.config, self.source, obj))
            except SystemExit:
                self.linked[key] = (listed, None)
        listed, got = self.linked[key]
        uf.LISTED[self.source] = listed
        return got

    def score(self, text):
        """halfwords of FUNCTION that differ from the US copy, 0 for a
        match; 1000 and up when the length differs; None if no compile."""
        got = self.build(text)
        if got is None:
            return None, None
        base, ours = got
        listed = sorted(uf.LISTED[self.source], key=lambda t: t[1])
        offs = [o for n, o in listed]
        hit = [k for k, (n, o) in enumerate(listed) if n == self.name]
        if not hit:
            return None, None
        off = offs[hit[0]]
        end = offs[hit[0] + 1] if hit[0] + 1 < len(offs) else len(ours)
        n = end - off
        if n != self.us_n:
            a = um.coarse(ours[off:end], base + off)
            sim = difflib.SequenceMatcher(None, a, self.coarse_us, autojunk=False).ratio()
            return 1000 + abs(n - self.us_n) + int(1000 * (1 - sim)), (base, ours, off, n)
        # masked a word or two either side of the function only: a word's
        # mask depends on its neighbours and the file's bounds, not on more
        lo, hi = max(0, off - 4), min(len(ours), off + n + 4)
        k = (off - lo) // 2
        mine = um.masked(ours[lo:hi], base + lo, base, base + len(ours))[k:k + n // 2]
        return sum(x != y for x, y in zip(mine, self.theirs)), (base, ours, off, n)

    def confirm(self, built):
        base, ours, off, n = built
        uf.masked_pair.cache_clear()
        status, _ = uf.judge(ours, base, off, n, self.us_data, self.us_start, self.us_n, self.maps,
                             base, base + len(ours), self.us_file_lo, self.us_file_hi)
        return status


def object_key(obj):
    """the object's records but those of kinds 0x04 and 0x06, which hold
    when it was written."""
    from shc_object import records
    return hashlib.sha1(b''.join(r for _, r in records(obj) if r[0] & 0x7F not in (0x04, 0x06))).digest()


def um_lo():
    return uf.US_LO


def out_dir(source, name):
    return ROOT / (source[:-2].replace('/', '_') + '__' + name)


def permute(image, source, name, minutes, seed, out, start_text=None, plateau=0):
    out.mkdir(parents=True, exist_ok=True)
    os.environ.setdefault('US_OUT', str(out / 'scratch'))
    os.environ['US_SCRATCH'] = os.environ['US_OUT']
    uf.scratch()
    original = Path(source).read_text(encoding='latin-1')
    text = us_text(original)
    CONTEXT['text'] = text + '\n'.join(h.read_text(encoding='latin-1', errors='replace')
                                        for h in sorted(Path('src').rglob('*.h')))
    t = Target(image, source, name)
    start, brace, end = find_function(text, name)
    head, func, tail = text[:start], text[start:end], text[end:]
    # the best spelling an earlier run found is kept in elite.c, with the
    # function it came from in elite_base.c: a retry goes on from it, as
    # long as that function has not changed since
    elite, elite_base, elite_score = out / 'elite.c', out / 'elite_base.c', out / 'elite_score'
    if start_text is None and elite.exists() and elite_base.exists() and \
            elite_base.read_text(encoding='latin-1').rstrip('\n') == func:
        start_text = elite.read_text(encoding='latin-1')
    orig = func
    if start_text is not None:
        # begin from another spelling of the function, as --start gives it
        func = start_text.rstrip('\n')
        text = head + func + tail
    base_toks = tokens(func)
    (out / 'base.c').write_text(orig + '\n', newline='\n', encoding='latin-1')
    log = open(out / 'log.txt', 'w')
    first, built = t.score(text)
    if first is None:
        raise SystemExit(f'{source}: the US text does not compile as read')
    rng = random.Random(seed)
    best, best_toks, best_steps = first, base_toks, []
    cur, cur_toks, cur_steps = first, base_toks, []
    seen = {hashlib.sha1(join(base_toks).encode('latin-1')).digest()}
    limit = len(base_toks) * 11 // 10 + 8
    deadline = time.time() + 60 * minutes
    tries = compiled = since = last_gain = 0
    scores = {}
    print(f'{source} {name}: start {first}', file=log, flush=True)
    status = 'MATCH' if first == 0 else None
    while status is None and time.time() < deadline:
        # with --plateau N, once the attempt has gained, give the slot up
        # after N compiles without another gain (from Dot's scratch patch);
        # the elite keeps what was found and the next attempt goes on there
        if plateau > 0 and last_gain and compiled - last_gain >= max(plateau, 16):
            print(f'plateau: {compiled - last_gain} compiles since the last gain', file=log, flush=True)
            break
        tries += 1
        # mostly from where the walk stands, now and then from the best
        toks, steps = (cur_toks, list(cur_steps)) if rng.random() < 0.7 else (best_toks, list(best_steps))
        for _ in range(rng.choice([1, 1, 1, 2, 2, 3])):
            got = rewrite(toks, rng)
            if got:
                toks, what = got
                steps.append(what)
        key = hashlib.sha1(join(toks).encode('latin-1')).digest()
        if key in seen:
            continue
        seen.add(key)
        compiled += 1
        s, built = t.score(head + join(toks) + tail)
        scores[s] = scores.get(s, 0) + 1
        if s is None:
            continue
        # a tie moves the walk on, while the text stays near its size
        if s < cur or (s == cur and len(toks) <= limit):
            cur, cur_toks, cur_steps = s, toks, steps
        if s < best:
            best, best_toks, best_steps = s, toks, steps
            since = 0
            last_gain = compiled
            print(f'{time.strftime("%H:%M:%S")} try {tries} score {s}: ' + '; '.join(steps[-8:])
                  + (f' (and {len(steps) - 8} before)' if len(steps) > 8 else ''), file=log, flush=True)
            write_best(out, orig, join(best_toks), best_steps)
            if s == 0:
                status = t.confirm(built)
                if status != 'MATCH':
                    print(f'  judge says {status}; going on', file=log, flush=True)
                    status = None
        else:
            since += 1
            # wander from the best again after a while
            if since % 60 == 0:
                cur, cur_toks, cur_steps = best, best_toks, list(best_steps)
    best_text = join(best_toks)
    if best < first or func != orig:
        # shrunk against the function as written, not the elite it began at
        best_text = simplify(t, head, orig, best_text, tail, best)
    write_best(out, orig, best_text, best_steps)
    kept = int(elite_score.read_text()) if elite_score.exists() and elite_base.exists() and \
        elite_base.read_text(encoding='latin-1').rstrip('\n') == orig else None
    if kept is None or best < kept:
        elite.write_text(best_text + '\n', newline='\n', encoding='latin-1')
        elite_base.write_text(orig + '\n', newline='\n', encoding='latin-1')
        elite_score.write_text(str(best))
    print(f'end: {compiled} compiled of {tries} tries, best {best} of {first}; scores '
          + ' '.join(f'{k}:{v}' for k, v in sorted(scores.items(), key=lambda kv: (kv[0] is None, kv[0] or 0))),
          file=log, flush=True)
    return status or f'best={best} start={first}', first, best, compiled


def simplify(target, head, func, best, tail, score):
    """best with each hunk of its difference from func, token by token, put
    back where the score holds without it, so the diff keeps what matters."""
    a, b = tokens(func), tokens(best)

    def hunks(a, b):
        """the differing spans, and each run of spans a few tokens apart
        as one span too, since (&g)->f against g.f is two spans that only
        go back together"""
        sm = difflib.SequenceMatcher(None, [x.s for x in a], [x.s for x in b], autojunk=False)
        ops = [o[1:] for o in sm.get_opcodes() if o[0] != 'equal']
        joined = []
        for gap in (3, 12):
            runs, run = [], []
            for o in ops:
                if run and o[0] - run[-1][1] > gap:
                    runs.append(run)
                    run = []
                run.append(o)
            if run:
                runs.append(run)
            joined += [(r[0][0], r[-1][1], r[0][2], r[-1][3]) for r in runs
                       if len(r) > 1 and (r[0][0], r[-1][1], r[0][2], r[-1][3]) not in joined]
        return [('x',) + o for o in joined + ops]

    def holds(toks):
        got, built = target.score(head + join(toks) + tail)
        return got is not None and got <= score

    # a split variable merged back into the one it came from
    have = {x.s for x in a}
    progress = True
    while progress:
        progress = False
        for v in sorted({x.s for x in b if x.kind == 'id' and x.s not in have}, key=len, reverse=True):
            m = re.fullmatch(r'(\w+)_\d+', v)
            if not m:
                continue
            trial = [Tok(m.group(1) if x.s == v and x.kind == 'id' else x.s, x.ws, x.kind) for x in b]
            # drop the declaration the split added, now a second one of the name
            for blk, s0, e0, d in statements(trial):
                if d and trial[e0 - 1].s == m.group(1) and any(x.s == v for x in b[s0:e0]):
                    rest = trial[e0 + 1:]
                    if rest:
                        ws = next((w for w in (trial[s0].ws, rest[0].ws) if '\n' in w), '\n    ')
                        rest = [Tok(rest[0].s, ws, rest[0].kind)] + rest[1:]
                    trial = trial[:s0] + rest
                    break
            if holds(trial):
                b, progress = trial, True
                break
    # one hunk alone may do it
    for tag, i1, i2, j1, j2 in sorted(hunks(a, b), key=lambda o: (o[2] - o[1]) + (o[4] - o[3])):
        after = a[i2:]
        if j1 == j2 and after:      # a deletion: what follows takes its spacing
            after = [Tok(after[0].s, a[i1].ws, after[0].kind)] + after[1:]
        trial = a[:i1] + b[j1:j2] + after
        if holds(trial):
            return join(trial)
    changed = True
    while changed:
        changed = False
        for tag, i1, i2, j1, j2 in hunks(a, b):
            trial = b[:j1] + a[i1:i2] + b[j2:]
            if holds(trial):
                b, changed = trial, True
                break
        if changed:
            continue
        # two spans that only go back together, as a declaration moved
        ops = [o[1:] for o in hunks(a, b) if o[0] != 'x' and o[2] - o[1] + o[4] - o[3] > 0]
        if len(ops) > 24:
            break
        for x in range(len(ops)):
            for y in range(x + 1, len(ops)):
                (i1, i2, j1, j2), (k1, k2, l1, l2) = ops[x], ops[y]
                trial = b[:j1] + a[i1:i2] + b[j2:l1] + a[k1:k2] + b[l2:]
                if holds(trial):
                    b, changed = trial, True
                    break
            if changed:
                break
    # the spacing of every token the two share, as it was
    sm = difflib.SequenceMatcher(None, [x.s for x in a], [x.s for x in b], autojunk=False)
    b = list(b)
    plain = lambda w: '/*' not in w and '//' not in w
    for i, j, n in sm.get_matching_blocks():
        # inside a shared run, where the token before is shared too
        for k in range(1, n):
            if plain(a[i + k].ws) and plain(b[j + k].ws):
                b[j + k] = Tok(b[j + k].s, a[i + k].ws, b[j + k].kind)
    return join(b)


def write_best(out, func, best, steps):
    (out / 'best.c').write_text(best + '\n', newline='\n', encoding='latin-1')
    diff = difflib.unified_diff(func.splitlines(True), best.splitlines(True), 'base.c', 'best.c')
    path = ''.join(f'#   {s}\n' for s in steps)
    (out / 'best.diff').write_text(''.join(diff) + ('# the rewrites on the way, before shrinking:\n' + path if path else ''),
                                   newline='\n', encoding='latin-1')


def source_hash(source):
    return hashlib.sha1(Path(source).read_bytes()).hexdigest()[:12]


def one(args):
    out = out_dir(args.source, args.function)
    start = Path(args.start).read_text(encoding='latin-1') if args.start else None
    try:
        status, first, best, n = permute('1st_read', args.source, args.function, args.minutes, args.seed, out, start,
                                         args.plateau)
    except SystemExit as e:
        # recorded, so that run does not hand the same broken entry out
        # again until its source changes
        status, n = 'ERROR ' + str(e.code).splitlines()[0].replace('\t', ' '), 0
    line = '\t'.join([time.strftime('%Y-%m-%d %H:%M'), args.source, args.function,
                      source_hash(args.source), status, str(n), str(out.as_posix())])
    ROOT.mkdir(parents=True, exist_ok=True)
    with open(ROOT / 'results.tsv', 'a', newline='\n') as f:
        f.write(line + '\n')
    print(line, flush=True)


def wanted(listfile):
    rows = []
    if not Path(listfile).exists():
        return rows
    for line in open(listfile, encoding='utf-8', errors='replace'):
        t = line.rstrip('\r\n').split('\t')
        if len(t) >= 2 and not t[0].startswith('#') and t[0].endswith('.c'):
            if (t[0], t[1]) not in rows:
                rows.append((t[0], t[1]))
    return rows


# (source, function): whether its last attempt lowered the difference; a
# function still gaining stays in the round past --tries, up to three times
# as many attempts, each going on from its elite.c
gaining = {}


def tried():
    """attempts so far by (source, function, source hash), and the matched
    (source, function) pairs."""
    counts, matched = {}, set()
    gaining.clear()
    path = ROOT / 'results.tsv'
    if path.exists():
        for line in open(path):
            t = line.rstrip('\n').split('\t')
            if len(t) >= 5:
                key = (t[1], t[2], t[3])
                # an entry that could not be tried counts as tried out for
                # an hour: its source, or the build setup it needs, may be
                # mid-fix
                if t[4].startswith('ERROR'):
                    if time.time() - time.mktime(time.strptime(t[0], '%Y-%m-%d %H:%M')) < 3600:
                        counts[key] = counts.get(key, 0) + 99
                    continue
                counts[key] = counts.get(key, 0) + 1
                if t[4] == 'MATCH':
                    matched.add((t[1], t[2]))
                m = re.fullmatch(r'best=(\d+) start=(\d+)', t[4])
                if m:
                    # the last attempt still got the difference down
                    gaining[(t[1], t[2])] = int(m.group(1)) < int(m.group(2))
    return counts, matched


def run(args):
    # one run at a time: two would hand out the same w<slot> scratch folders
    # and delete each other's listings
    import fcntl
    ROOT.mkdir(parents=True, exist_ok=True)
    lock = open(ROOT / 'run.lock', 'w')
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        raise SystemExit(f'another run is using {ROOT}; stop it first')
    deferred = {}
    while True:
        counts, matched = tried()
        rows = [(s, f) for s, f in wanted(args.list) if Path(s).exists() and (s, f) not in matched]
        todo = [(s, f) for s, f in rows if (s, f, source_hash(s)) not in counts]
        if args.again or (not todo and args.forever):
            # nothing new: try the misses again, the least tried first, each
            # a few times at most, with other seeds
            again = sorted((counts.get((s, f, source_hash(s)), 0), k, s, f) for k, (s, f) in enumerate(rows)
                           if counts.get((s, f, source_hash(s)), 0) <
                           (3 * args.tries if gaining.get((s, f)) else args.tries))
            todo += [(s, f) for _, _, s, f in again if (s, f) not in todo]
        # a worker that died without writing a result waits ten minutes
        # (from Dot's scratch patch)
        now = time.monotonic()
        deferred = {k: t for k, t in deferred.items() if t > now}
        todo = [(s, f) for s, f in todo if (s, f, source_hash(s)) not in deferred]
        busy = bool(todo)
        if busy:
            print(f'{time.strftime("%H:%M")}: {len(todo)} to try', flush=True)
        live = []
        while todo or live:
            while todo and len(live) < args.jobs:
                s, f = todo.pop(0)
                slot = next(k for k in range(args.jobs) if k not in [w for w, _, _ in live])
                env = dict(os.environ, US_OUT=str(ROOT / f'w{slot}'), US_SCRATCH=str(ROOT / f'w{slot}'),
                           PYTHONUNBUFFERED='1')
                p = subprocess.Popen([sys.executable, __file__, 'one', s, f, '--minutes', str(args.minutes),
                                      '--plateau', str(args.plateau)], env=env)
                live.append((slot, p, (s, f, source_hash(s))))
            time.sleep(2)
            running = []
            for w, p, key in live:
                code = p.poll()
                if code is None:
                    running.append((w, p, key))
                elif code:
                    deferred[key] = time.monotonic() + 600
            live = running
        if not args.forever:
            return
        if not busy:
            time.sleep(600)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='what', required=True)
    a = sub.add_parser('one')
    a.add_argument('source')
    a.add_argument('function')
    a.add_argument('--minutes', type=float, default=30)
    a.add_argument('--seed', type=int, default=None)
    a.add_argument('--start', help='a file holding the function to begin from, in place of the source\'s')
    b = sub.add_parser('run')
    b.add_argument('-j', '--jobs', type=int, default=4)
    b.add_argument('--minutes', type=float, default=30)
    b.add_argument('--list', default='build/us/regswap.tsv')
    b.add_argument('--forever', action='store_true')
    b.add_argument('--again', action='store_true',
                   help='take the listed misses again too, up to --tries attempts each')
    b.add_argument('--tries', type=int, default=4,
                   help='with --forever, how often to try an unchanged miss again (default 4)')
    for parser in (a, b):
        parser.add_argument('--plateau', type=int, default=0,
                            help='end an attempt after N compiles without a gain (0: run the full time)')
    args = ap.parse_args()
    (one if args.what == 'one' else run)(args)


if __name__ == '__main__':
    main()
