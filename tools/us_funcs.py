"""Match the US release one function at a time.

us_match.py compares a source's code as a whole. This splits that code into
the functions the symbol tables name, finds where the US image holds each
one, and compares them one by one, so work can go function by function and
progress counts in matched bytes.

    python3 tools/us_funcs.py table [SOURCE...]   per-function table
    python3 tools/us_funcs.py func SOURCE NAME    one function, side by side

The same environment as us_match.py applies (US_SHC=5.1r03 US_EXTRA=1800).
US_OUT names a scratch folder of one's own (default build/us/funcs), so that
runs on different sources can go at once.

A function matches when its words do, with addresses in literal pools and
branches out of the source masked as us_match.py masks them, and its US
copy is as long as ours. Pool addresses are then checked through the
version map: a word whose reference address the map carries must hold the
US address the map gives. A mismatch there is reported as reloc=N.

table writes build/us/funcs.tsv (or US_TABLE): source, function, reference
address, bytes, US address, status, and prints the matched bytes.
"""

import bisect
import difflib
from functools import lru_cache
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
import us_match as um  # noqa: E402
from config import Config  # noqa: E402

OBJDUMP = os.environ.get('SH_OBJDUMP', '../sonic-adventure/tools/sh-elf/bin/sh-elf-objdump.exe')
US_LO = 0x8C010000


def scratch():
    p = Path(os.environ.get('US_OUT', 'build/us/funcs'))
    p.mkdir(parents=True, exist_ok=True)
    os.environ.setdefault('US_SCRATCH', str(p))
    return p


class Map:
    """The version map, both ways."""

    def __init__(self, image):
        self.rows = []
        for line in open(f'versions/us/maps/{image}.txt'):
            t = line.split()
            if t and t[0] == 'map':
                self.rows.append((int(t[1], 0), int(t[2], 0), int(t[3], 0)))
        self.rows.sort()
        self.by_us = sorted((v, r, n) for r, v, n in self.rows)

    @staticmethod
    def _find(rows, a):
        lo, hi = 0, len(rows)
        while lo < hi:
            mid = (lo + hi) // 2
            if rows[mid][0] <= a:
                lo = mid + 1
            else:
                hi = mid
        if lo and rows[lo - 1][0] <= a < rows[lo - 1][0] + rows[lo - 1][2]:
            s, t, _ = rows[lo - 1]
            return t + (a - s)
        return None

    def to_us(self, ref):
        return self._find(self.rows, ref)

    def to_ref(self, us):
        return self._find(self.by_us, us)


LISTED = {}


def build(config, cmds, source):
    """Our code for source, linked at its reference address. The compiler's
    listing gives each function's offset; LISTED keeps them by source."""
    listing = scratch() / 'listing.lis'
    if listing.exists():
        listing.unlink()
    saved = os.environ.get('US_FLAGS', '')
    os.environ['US_FLAGS'] = saved + f' -listfile={listing.as_posix()} -show=object'
    try:
        obj, log = um.compile_us(source, cmds[source])
    finally:
        os.environ['US_FLAGS'] = saved
    if obj is None:
        raise SystemExit(f'{source}: compile failed\n{log}')
    LISTED[source] = listed_functions(listing)
    if not LISTED[source] and obj.with_suffix('.lis').exists():
        # a source of inline assembly: asmsh's listing places its functions
        LISTED[source] = assembled_functions(obj.with_suffix('.lis'))
    return um.link_code(config, source, obj)


def assembled_functions(listing):
    """(name, offset) of each function asmsh's listing gives in section P."""
    out, section = [], None
    for line in open(listing, errors='replace'):
        m = re.search(r'\.SECTION\s+(\w+)', line)
        if m:
            section = m.group(1)
            continue
        m = re.match(r'\s*\d+\s+([0-9A-F]{8})\s+\d+\s+\S+:\s+; function: (\S+)', line)
        if m and section in um.CODE:
            out.append((m.group(2), int(m.group(1), 16)))
    return out


def listed_functions(listing):
    """(name, offset) of each function the listing places in section P. A
    line's first column names its section where the section changes."""
    found = []
    section = None
    for line in open(listing, encoding='latin-1'):
        m = re.match(r'([A-Z]\w*)?\s+([0-9A-F]{8})\s+\S+:\s*; function: (\w+)', line)
        if not m:
            m2 = re.match(r'([A-Z]\w*)\s+[0-9A-F]{8}\s', line)
            if m2:
                section = m2.group(1)
            continue
        if m.group(1):
            section = m.group(1)
        if section in um.CODE:
            found.append((m.group(3), int(m.group(2), 16)))
    return found


def aligner(a, b):
    """A function from a halfword index of a to its counterpart in b, through
    the blocks the two sequences share."""
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    blocks = [m for m in sm.get_matching_blocks() if m.size]

    def mapped(i):
        after = None
        for m in blocks:
            if m.a <= i < m.a + m.size:
                return m.b + (i - m.a)
            if m.a > i and (after is None or m.a < after.a):
                after = m
        if after is not None:
            return max(0, after.b - (after.a - i))
        last = max(blocks, key=lambda m: m.a) if blocks else None
        return (last.b + (i - last.a)) if last else i
    return mapped


JP_IMAGE = {}


def our_functions(config, source, base, ours):
    """(name, offset, length) of each function in ours, from the listing."""
    starts = sorted(LISTED.get(source, []), key=lambda t: t[1])
    if not starts or starts[0][1] != 0:
        starts = [('(start)', 0)] + starts
    out = []
    for k, (name, o) in enumerate(starts):
        e = starts[k + 1][1] if k + 1 < len(starts) else len(ours)
        out.append((name, o, e - o))
    return out


def place_functions(config, source, base, ours, us_data, at, pinned=False):
    """Each function of ours as (name, offset, length, us_start, us_length).
    pinned: at came from versions/us/shc.txt, so the first function starts
    there, whatever the alignment of a mismatching first function says."""
    funcs = our_functions(config, source, base, ours)
    span = len(ours) * 3 // 2 + 0x200
    lo = max(US_LO, at - 0x100)
    window = us_data[lo - US_LO:lo - US_LO + span + 0x100]
    a = um.coarse(ours, base)
    mapped = aligner(a, um.coarse(window, lo))
    out = []
    starts = [mapped(off // 2) for _, off, _ in funcs]
    if pinned and starts:
        starts[0] = (at - lo) // 2
    ends = starts[1:] + [mapped(len(a) - 1) + 1]
    for (name, off, n), s, e in zip(funcs, starts, ends):
        out.append((name, off, n, lo + 2 * s, max(0, 2 * (e - s))))
    return out


@lru_cache(maxsize=1)
def masked_pair(ours, base, us_data, file_lo, file_hi, us_file_lo, us_file_hi):
    """Mask the two sections once for all functions of the same object."""
    return (um.masked(ours, base, file_lo, file_hi),
            um.masked(us_data[us_file_lo - US_LO:us_file_hi - US_LO], us_file_lo,
                      us_file_lo, us_file_hi))


def judge(ours, base, off, n, us_data, us_start, us_n, maps, file_lo, file_hi, us_file_lo, us_file_hi):
    """status string for one function."""
    mine, theirs = masked_pair(ours, base, us_data, file_lo, file_hi, us_file_lo, us_file_hi)
    mine = mine[off // 2:(off + n) // 2]
    us_bytes = us_data[us_start - US_LO:us_start - US_LO + n]
    k = (us_start - us_file_lo) // 2
    theirs = theirs[k:k + n // 2]
    # the fill after an object's last function: ours is zeros, the US
    # linker's is zeros or its fill halfword 0x0900 (bytes 00 09) before
    # the next object
    if off + n == len(ours) and len(theirs) == len(mine):
        theirs = list(theirs)
        i = len(mine)
        while i and mine[i - 1] == 0 and theirs[i - 1] in (0, 0x0900):
            i -= 1
            theirs[i] = 0
    same = sum(x == y for x, y in zip(mine, theirs))
    ratio = same / max(1, len(mine))
    if same == len(mine) and len(theirs) == len(mine) and us_n == n:
        # relocations through the map
        bad = 0
        for i in range(0, n - 3, 2):
            a = base + off + i
            if a % 4:
                continue
            w = struct.unpack_from('<I', ours, off + i)[0]
            if not um.address_like(w):
                continue
            want = maps.to_us(w)
            got = struct.unpack_from('<I', us_bytes, i)[0]
            if want is not None and want != got:
                bad += 1
        return 'MATCH' if not bad else f'MATCH reloc={bad}', ratio
    a = um.coarse(ours[off:off + n], base + off)
    b = um.coarse(us_data[us_start - US_LO:us_start - US_LO + max(us_n, 2)], us_start)
    sim = difflib.SequenceMatcher(None, a, b, autojunk=False).ratio()
    return f'{sim:.3f} len={n}/{us_n}', sim


def source_rows(config, cmds, source, us_data, version, maps):
    # versions/us/shc.txt gives a source the US built as several objects
    # parts=N: each part is the source built with US_PART defined as 1..N
    parts = int(um.per_source().get(source, {}).get('parts', 0))
    # and absent=1 a source the US release left out
    if um.per_source().get(source, {}).get('absent'):
        return []
    if not parts:
        return part_rows(config, cmds, source, us_data, version, maps)
    rows = []
    try:
        for k in range(1, parts + 1):
            os.environ['US_DEFINE'] = f',US_PART={k}'
            rows += part_rows(config, cmds, source, us_data, version, maps, k)
    finally:
        os.environ.pop('US_DEFINE', None)
    return rows


# US starts of matched functions of the whole table, set by table. A
# function's US copy runs to the start of its source's next function, but
# the US may have put another source's functions between the two (target.c
# after player_give_invincibility); it ends where any other function starts.
CAPS = []


def capped(placed):
    out = []
    for name, off, n, us_start, us_n in placed:
        k = bisect.bisect_right(CAPS, us_start)
        if k < len(CAPS) and CAPS[k] < us_start + us_n:
            us_n = CAPS[k] - us_start
        out.append((name, off, n, us_start, us_n))
    return out


def overlapping(lines):
    """sources with a function whose US copy runs over another's start"""
    starts = sorted({int(t[4], 16) for t in (l.split('\t') for l in lines) if t[6].startswith('MATCH')})
    found = set()
    for l in lines:
        t = l.split('\t')
        a, n = int(t[4], 16), int(t[5])
        k = bisect.bisect_right(starts, a)
        if k < len(starts) and starts[k] < a + n:
            found.add(t[0])
    return starts, found


def part_rows(config, cmds, source, us_data, version, maps, part=0):
    base, ours = build(config, cmds, source)
    ratio, at, first = um.locate(version, us_data, US_LO, ours, base, None)
    # versions/us/shc.txt can give a source's US start, as at=0x..., where
    # the search finds the wrong one
    own = um.per_source().get(source, {})
    key = f'at{part}' if part else 'at'
    if key in own:
        at = int(own[key], 16)
    if at is None:
        return []
    rows = []
    placed = capped(place_functions(config, source, base, ours, us_data, at,
                                    key in own))
    us_file_lo = min(p[3] for p in placed) if placed else at
    us_file_hi = max(p[3] + max(p[4], p[2]) for p in placed) if placed else at + len(ours)
    for name, off, n, us_start, us_n in placed:
        status, r = judge(ours, base, off, n, us_data, us_start, us_n, maps,
                          base, base + len(ours), us_file_lo, us_file_hi)
        rows.append((source, name, base + off, n, us_start, us_n, status))
    return rows


def table(image, only):
    scratch()
    config = Config(image)
    cmds = um.load_commands(image)
    us_data = um.image_file(image).read_bytes()
    version = um.Version(image)
    maps = Map(image)
    sources = [s for s in um.code_sources(config) if s in cmds and (not only or s in only)]
    path = Path(os.environ.get('US_TABLE', 'build/us/funcs.tsv'))
    keep = {}
    if path.exists() and only:
        for line in open(path):
            t = line.rstrip('\n').split('\t')
            if t[0] not in only:
                keep.setdefault(t[0], []).append(line.rstrip('\n'))
    out = []
    for s in sources:
        try:
            rows = source_rows(config, cmds, s, us_data, version, maps)
        except SystemExit as e:
            print(f'{s}\tERROR\t{str(e).splitlines()[0]}', flush=True)
            continue
        done = sum(r[3] for r in rows if r[6].startswith('MATCH'))
        total = sum(r[3] for r in rows)
        print(f'{s}\t{done}/{total} bytes\t'
              f'{sum(r[6].startswith("MATCH") for r in rows)}/{len(rows)} functions', flush=True)
        out += ['\t'.join([r[0], r[1], f'{r[2]:#x}', str(r[3]), f'{r[4]:#x}', str(r[5]), r[6]])
                for r in rows]
    lines = out
    for s, ls in keep.items():
        lines += ls
    # again, with the US ends capped, for the sources whose functions ran
    # over another's start
    CAPS[:], again = overlapping(lines)
    again &= set(sources)
    if again:
        lines = [l for l in lines if l.split('\t')[0] not in again]
        for s in sources:
            if s not in again:
                continue
            rows = source_rows(config, cmds, s, us_data, version, maps)
            done = sum(r[3] for r in rows if r[6].startswith('MATCH'))
            print(f'{s}\t{done}/{sum(r[3] for r in rows)} bytes\t'
                  f'{sum(r[6].startswith("MATCH") for r in rows)}/{len(rows)} functions (US ends capped)', flush=True)
            lines += ['\t'.join([r[0], r[1], f'{r[2]:#x}', str(r[3]), f'{r[4]:#x}', str(r[5]), r[6]])
                      for r in rows]
        CAPS[:] = []
    lines.sort(key=lambda l: int(l.split('\t')[2], 16))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text('\n'.join(lines) + '\n')
    done = sum(int(l.split('\t')[3]) for l in lines if l.split('\t')[6].startswith('MATCH'))
    total = sum(int(l.split('\t')[3]) for l in lines)
    print(f'matched {done} of {total} bytes ({100 * done / max(1, total):.1f}%), '
          f'{sum(l.split(chr(9))[6].startswith("MATCH") for l in lines)} of {len(lines)} functions')


def disasm(data, base, path):
    path.write_bytes(data)
    out = subprocess.run([OBJDUMP, '-D', '-b', 'binary', '-m', 'sh4', '-EL',
                          f'--adjust-vma={base:#x}', str(path)],
                         capture_output=True, text=True).stdout
    rows = []
    for line in out.splitlines():
        t = line.split('\t')
        if len(t) >= 3 and t[0].strip().endswith(':'):
            rows.append((int(t[0].strip()[:-1], 16), ' '.join(x.strip() for x in t[2:])))
    return rows


def func(image, source, name):
    config = Config(image)
    cmds = um.load_commands(image)
    us_data = um.image_file(image).read_bytes()
    version = um.Version(image)
    maps = Map(image)
    names = {}
    for a, n in config.symbols():
        names.setdefault(a, n)
    # a source of parts=N: US_PART=k picks the part, as table builds it
    part = int(os.environ.get('US_PART', '0'))
    if part:
        os.environ['US_DEFINE'] = f',US_PART={part}'
    base, ours = build(config, cmds, source)
    ratio, at, first = um.locate(version, us_data, US_LO, ours, base, None)
    # versions/us/shc.txt can give a source's US start, as at=0x..., where
    # the search finds the wrong one
    key = f'at{part}' if part else 'at'
    pinned = key in um.per_source().get(source, {})
    if pinned:
        at = int(um.per_source()[source][key], 16)
    # US ends capped by the table's matched starts, as table caps them
    path = Path(os.environ.get('US_TABLE', 'build/us/funcs.tsv'))
    if path.exists():
        CAPS[:] = overlapping([l.rstrip('\n') for l in open(path) if l.count('\t') >= 6])[0]
    placed = capped(place_functions(config, source, base, ours, us_data, at, pinned))
    hit = [p for p in placed if p[0] == name]
    if not hit:
        raise SystemExit(f'{name} not in {source}: ' + ' '.join(p[0] for p in placed))
    fname, off, n, us_start, us_n = hit[0]
    us_file_lo = min(p[3] for p in placed)
    us_file_hi = max(p[3] + max(p[4], p[2]) for p in placed)
    status, r = judge(ours, base, off, n, us_data, us_start, us_n, maps,
                      base, base + len(ours), us_file_lo, us_file_hi)
    print(f'{source} {fname}: ours {base + off:#x}+{n:#x} us {us_start:#x}+{us_n:#x} {status}')
    d = scratch()
    a = disasm(ours[off:off + n], base + off, d / 'ours.bin')
    b = disasm(us_data[us_start - US_LO:us_start - US_LO + max(us_n, n)], us_start, d / 'us.bin')

    def note(text, to_ref):
        if '!' not in text:
            return text
        head, tail = text.split('!', 1)
        try:
            v = int(tail.strip().split()[0], 16)
        except ValueError:
            return text
        ref = to_ref(v) if to_ref else v
        label = names.get(ref) if ref is not None else None
        return head + '! ' + (label or tail.strip())

    def norm(text):
        text = text.split('!')[0]
        return ' '.join(w if not w.startswith('0x') else '_' for w in text.replace(',', ', ').split())

    sm = difflib.SequenceMatcher(None, [norm(x[1]) for x in a], [norm(x[1]) for x in b], autojunk=False)
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        for k in range(max(i2 - i1, j2 - j1)):
            x = a[i1 + k] if i1 + k < i2 else None
            y = b[j1 + k] if j1 + k < j2 else None
            mark = ' ' if op == 'equal' else '*'
            left = f'{x[0] - base - off:5x} {note(x[1], None)}' if x else ''
            right = f'{note(y[1], maps.to_ref)}' if y else ''
            print(f'{mark} {left[:52]:52} {right[:52]}')


if __name__ == '__main__':
    what, image, *rest = sys.argv[1:]
    if what == 'table':
        table(image, set(rest))
    elif what == 'func':
        func(image, rest[0], rest[1])
    else:
        raise SystemExit(__doc__)
