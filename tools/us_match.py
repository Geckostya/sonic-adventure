"""Measure how close each code source of an image comes to the US release's
bytes, and compile it as the US release would.

The matching build places each source where the reference, the Japanese
disc, holds it. The US disc holds the same sources at other addresses, built
from slightly other text. This compiles a source with SA_US defined, links
its code section at its reference address with every other section out of
the way, and compares the code with the US image at the address
versions/us/maps puts it at, word for word:

- a word in a literal pool that looks like an address in RAM is masked on
  both sides, since the US release's addresses differ,
- a BSR or BRA whose target lies outside the source's own code is masked,
  for the same reason,
- everything else, PC-relative loads included, must match.

    python3 tools/us_match.py commands IMAGE     cache each source's SHC command
    python3 tools/us_match.py check IMAGE [SOURCE...]
    python3 tools/us_match.py diff IMAGE SOURCE  disassemble both sides

check writes build/us/IMAGE.txt: each source, matched or its share of
matching bytes, and where the US release holds it.
"""

import bisect
import os
import re
import shlex
import struct
import subprocess
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from config import Config  # noqa: E402
from link import define, exported, place, symbols  # noqa: E402
from shc_object import references, section_table  # noqa: E402

OUT = Path('build/us')
# the code section: P, or PSG in the SDK libraries (-section=p=PSG)
CODE = ('P', 'PSG')
US_DISC = {'1st_read': 'orig/us/1ST_READ.BIN'}
DEFINE = 'SA_US'
ELSEWHERE = 0x8CE00000


def image_file(image):
    if image in US_DISC:
        return Path(US_DISC[image])
    raise SystemExit(f'{image}: only 1st_read for now')


def code_sources(config):
    found = {}
    for source, section, start, end in config.placements:
        # P, or PSG for the SDK libraries built with -section=p=PSG
        if section not in CODE or source.startswith('gen/') or not source.endswith('.c'):
            continue
        found.setdefault(source, []).append((start, end))
    return found


def commands(image):
    config = Config(image)
    sources = list(code_sources(config))
    objs = [f'build/{s[:-2]}.obj' for s in sources]
    args = []
    for s in sources:
        args += ['-W', s]
    out = subprocess.run(['make', '-n', *args, *objs], capture_output=True, text=True).stdout
    found = {}
    for line in out.splitlines():
        m = re.search(r'(SHC_LIB=\S+ SHC_TMP=\S+ SHC_INC=\S+) timeout .*? (tools/shc-[^ ]+/shc\.exe \S+\.c .*?) >', line)
        if m:
            src = m.group(2).split()[1]
            found[src] = m.group(1) + ' ' + m.group(2)
    OUT.mkdir(parents=True, exist_ok=True)
    with open(OUT / f'{image}.commands', 'w') as f:
        for s in sources:
            if s in found:
                f.write(f'{s}\t{found[s]}\n')
    print(f'{len(found)} of {len(sources)} sources')


def load_commands(image):
    return dict(line.rstrip('\n').split('\t', 1) for line in open(OUT / f'{image}.commands'))


PER_SOURCE = {}


def per_source():
    if not PER_SOURCE:
        PER_SOURCE[None] = {}
        path = Path('versions/us/shc.txt')
        if path.exists():
            for line in open(path):
                t = line.split('#')[0].split()
                if t:
                    PER_SOURCE[t[0]] = dict(x.split('=', 1) for x in t[1:])
    return PER_SOURCE


def compile_us(source, command):
    # US_SCRATCH keeps one run's objects apart from another's
    scratch = Path(os.environ.get('US_SCRATCH', OUT))
    obj = scratch / 'obj' / (source[:-2] + '.obj')
    tmp = scratch / 'tmp' / source[:-2]
    obj.parent.mkdir(parents=True, exist_ok=True)
    tmp.mkdir(parents=True, exist_ok=True)
    release = os.environ.get('US_SHC')
    extra = os.environ.get('US_EXTRA')
    # versions/us/shc.txt sets a source's own compiler or -extra=a, as
    # 'SOURCE shc=5.1r03 extra=800', over the defaults the environment gives
    own = per_source().get(source, {})
    release = own.get('shc', release)
    extra = own.get('extra', extra)
    if release:
        command = re.sub(r'shc-v5\.[01]r\d+', f'shc-v{release}', command)
    if extra:
        command = command.replace('-extra=a=800', f'-extra=a={extra}')
    # optimize=1 builds optimized a source the JP build compiles with
    # -optimize=0
    if 'optimize' in own:
        command = re.sub(r'-optimize=\d', f"-optimize={own['optimize']}", command)
    env_part, cmd = command.split(' tools/', 1)
    env = dict(os.environ)
    for pair in env_part.split():
        k, v = pair.split('=', 1)
        env[k] = v
    env['SHC_TMP'] = str(tmp)
    # flags=A,B adds a source's own compiler options, as US_FLAGS adds them
    argv = (shlex.split('tools/' + cmd) + own.get('flags', '').replace(',', ' ').split()
            + shlex.split(os.environ.get('US_FLAGS', '')))
    argv = [f'-objectfile={obj}' if a.startswith('-objectfile=') else
            (a + f',{DEFINE}' + os.environ.get('US_DEFINE', '') if a.startswith('-define=') else a) for a in argv]
    # asmcode=1 sends a source the JP build compiles straight to an object
    # through SHC's assembly output and asmsh, for its US #pragma inline_asm
    if own.get('asmcode') == '1' and '-code=asmcode' not in argv:
        argv.append('-code=asmcode')
    # a source of inline assembly goes through SHC's assembly output and
    # asmsh, as the Makefile builds it
    asm = '-code=asmcode' in argv
    if asm:
        src = obj.with_suffix('.src')
        argv = [f'-objectfile={src}' if a.startswith('-objectfile=') else a for a in argv]
    run = subprocess.run(argv, env=env, capture_output=True, text=True)
    log = run.stdout + run.stderr
    if run.returncode or re.search(r' \((E|F)\) ', log):
        return None, log
    if asm and own.get('patches'):
        # shckit's patches, as the Makefile's patched route applies them,
        # then pools aligned as the US release aligns them: pool_align=32
        # puts each .POOL and the section on that boundary
        patched = obj.with_name(obj.stem + '_patched.src')
        run = subprocess.run(['build/shckit', 'apply',
                              *[x for p in own['patches'].split(',') for x in ('-p', p)],
                              '-o', str(patched), str(src)], capture_output=True, text=True)
        if run.returncode:
            return None, log + run.stdout + run.stderr
        src = patched
        if own.get('pool_align'):
            n = own['pool_align']
            text = src.read_text(errors='replace')
            text = re.sub(r'(?m)^(\s*)\.ALIGN\s+4\s*\n(\s*)\.POOL\b',
                          rf'\1.ALIGN {n}\n\2.POOL\n\2.ALIGN {n}', text)
            text = re.sub(r'(\.SECTION\s+P,CODE,ALIGN=)4', rf'\g<1>{n}', text)
            src.write_text(text)
    if asm:
        dos = lambda p: str(p).replace('/', '\\')
        run = subprocess.run(['tools/shc-v5.0r32/asmsh.exe', dos(src), f'-object={dos(obj)}',
                              f'-list={dos(obj.with_suffix(".lis"))}', '-cpu=sh4', '-endian=little',
                              '-sjis', '-private'], capture_output=True, text=True)
        log += run.stdout + run.stderr
        if run.returncode or re.search(r' \((E|F)\) ', run.stdout + run.stderr):
            return None, log
    return obj, log


def link_code(config, source, obj):
    """The object's P bytes, linked at the source's first P address."""
    ranges = config.ranges(source)
    code = next(c for c in CODE if any(name == c for name, s, e in ranges))
    start = min(s for name, s, e in ranges if name == code)
    declared = section_table(obj)
    starts = [(start, [code])]
    at = ELSEWHERE
    for name, (size, align, _) in declared.items():
        if name == code:
            continue
        starts.append((at, [name]))
        at += (size + 0x100) & ~0xFF
    names = symbols(config)
    known = {n for _, n in names}
    used = references(obj)
    ex = exported(names, used, [r for r in ranges])
    # names the reference never gives, new in the US text, bind out of the way
    missing = sorted({u[1:] for u in used if u.startswith('_')} - known)
    ex += [(0x8CF00000 + 4 * i, n) for i, n in enumerate(missing)]
    out = Path(os.environ.get('US_SCRATCH', OUT)) / 'link' / source[:-2]
    out.parent.mkdir(parents=True, exist_ok=True)
    syms = define(out.with_name(out.name + '_syms.src'), ex, [])
    written = place([obj, syms], sorted(starts), out)
    size = declared[code][0]
    return start, bytes(written.get(a, 0) for a in range(start, start + size))


def address_like(word):
    return (word & 0x1F000000) == 0x0C000000 and (word >> 29) in (0, 4, 5, 7)


def masked(data, base, low, high):
    """data at base as halfwords, with addresses and calls outside
    [low, high) masked."""
    n = len(data) // 2
    h = list(struct.unpack(f'<{n}H', data[:2 * n]))
    for i in range(n):
        a = base + 2 * i
        if a % 4 == 0 and i + 1 < n and address_like(h[i] | h[i + 1] << 16):
            h[i] = h[i + 1] = 0xEEEE
    for i in range(n):
        x = h[i]
        if x >> 12 in (0xA, 0xB) and x != 0xEEEE:
            d = x & 0xFFF
            d = d - 0x1000 if d & 0x800 else d
            target = base + 2 * i + 4 + 2 * d
            if not low <= target < high:
                h[i] = x & 0xF000
    return h


class Version:
    def __init__(self, image):
        self.rows = []
        for line in open(f'versions/us/maps/{image}.txt'):
            t = line.split()
            if t and t[0] in ('map', 'fill'):
                self.rows.append((int(t[1], 0), int(t[2], 0), int(t[3], 0)))
        self.rows.sort()
        self.starts = [r[0] for r in self.rows]

    def deltas(self, start, end):
        i = bisect.bisect_left(self.starts, start)
        found = Counter()
        while i < len(self.rows) and self.rows[i][0] < end:
            ref, ver, n = self.rows[i]
            found[ver - ref] += n
            i += 1
        return [d for d, _ in found.most_common(12)]


def compare(ours, base, us, us_base):
    a = masked(ours, base, base, base + len(ours))
    b = masked(us, us_base, us_base, us_base + len(us))
    same = sum(x == y for x, y in zip(a, b))
    first = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), None)
    return same / max(1, len(a)), first


GRAM = 8
INDEX = {}


def coarse(data, base):
    """data as halfwords, every address and branch displacement masked."""
    h = masked(data, base, 0, 0)
    return [x & 0xF000 if x >> 12 in (0xA, 0xB) else x for x in h]


def index(us_data, us_lo):
    if not INDEX:
        h = coarse(us_data, us_lo)
        INDEX['h'] = h
        for i in range(len(h) - GRAM):
            INDEX.setdefault(tuple(h[i:i + GRAM]), []).append(i)
    return INDEX


def window_candidates(us_data, us_lo, ours, base):
    found = index(us_data, us_lo)
    h = coarse(ours, base)
    votes = Counter()
    for k in range(0, max(1, len(h) - GRAM), 16):
        hits = found.get(tuple(h[k:k + GRAM]), ())
        if 0 < len(hits) <= 4:
            for i in hits:
                votes[us_lo + 2 * (i - k)] += 1
    return [a for a, _ in votes.most_common(6)]


def locate(version, us_data, us_lo, ours, base, prev_end):
    """The US address that best matches ours, from the map's deltas, the
    end of the previous source and windows of ours found in the US image."""
    cands = set(window_candidates(us_data, us_lo, ours, base))
    for d in version.deltas(base - 0x400, base + len(ours)):
        cands.add(base + d)
    if prev_end:
        for k in range(0, 64, 4):
            cands.add(prev_end + k)
    best = (-1, None, None, None)
    for c in sorted(cands):
        if c % 4 != base % 4 or c < us_lo or c + len(ours) > us_lo + len(us_data):
            continue
        r, first = compare(ours, base, us_data[c - us_lo:c - us_lo + len(ours)], c)
        score = (min(32, len(ours) // 2 if first is None else first), r)
        if best[0] == -1 or score > best[3]:
            best = (r, c, first, score)
    return best[:3]


def functions(config, base, ours):
    """The (offset, length) of each function the tables name in ours."""
    starts = sorted({a - base for a, n in config.symbols() if base <= a < base + len(ours)})
    return [(a, b - a) for a, b in zip(starts, starts[1:] + [len(ours)])]


def function_matches(config, base, ours, us_data, us_lo, at):
    """How many of ours's functions appear whole in the US image near at."""
    found = index(us_data, us_lo)
    h_us = found['h']
    funcs = functions(config, base, ours)
    hits = 0
    for off, n in funcs:
        h = coarse(ours[off:off + n], base + off)
        # trailing pool padding differs freely; compare the code up to its last word
        if len(h) < GRAM:
            continue
        cands = found.get(tuple(h[:GRAM]), ())
        lo, hi = (at - us_lo) // 2 - 0x2000, (at - us_lo + len(ours)) // 2 + 0x2000
        if any(lo <= i <= hi and h_us[i:i + len(h)] == h for i in cands):
            hits += 1
    return hits, len([f for f in funcs if f[1] >= 2 * GRAM])


def check(image, only):
    config = Config(image)
    cmds = load_commands(image)
    us_data = image_file(image).read_bytes()
    us_lo = 0x8C010000
    version = Version(image)
    results = {}
    report = Path(os.environ.get('US_REPORT', OUT / f'{image}.txt'))
    if report.exists():
        for line in open(report):
            t = line.split('\t')
            if len(t) >= 3:
                results[t[0]] = line.rstrip('\n')
    sources = [s for s in code_sources(config) if s in cmds]
    prev_end = None
    for source in sources:
        if only and source not in only:
            continue
        obj, log = compile_us(source, cmds[source])
        if obj is None:
            results[source] = f'{source}\tERROR\t-\t{log.strip().splitlines()[-1] if log.strip() else ""}'
            print(results[source])
            continue
        try:
            base, ours = link_code(config, source, obj)
        except SystemExit as e:
            results[source] = f'{source}\tLINKERROR\t-\t{e}'
            print(results[source])
            continue
        ratio, at, first = locate(version, us_data, us_lo, ours, base, prev_end)
        if at is None:
            results[source] = f'{source}\tNOTFOUND\t-\t{len(ours)}'
        else:
            # does the US code end where ours does?
            tag = 'MATCH' if first is None else f'{ratio:.3f}'
            if first is not None:
                import difflib
                a = coarse(ours, base)
                b = coarse(us_data[at - us_lo:at - us_lo + len(ours) * 5 // 4], at)
                sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
                tag += f' sim={sm.ratio() * (len(a) + len(b)) / (2 * len(a)):.3f}'
            where = f'{at:#x}+{len(ours):#x}' + ('' if first is None else f' first@{2 * first:#x}')
            hits, total = function_matches(config, base, ours, us_data, us_lo, at)
            results[source] = f'{source}\t{tag}\t{where}\tfuncs={hits}/{total}'
            prev_end = at + len(ours)
        print(results[source], flush=True)
    with open(report, 'w') as f:
        for s in sources:
            if s in results:
                f.write(results[s] + '\n')
    tally = Counter(r.split('\t')[1] if r.split('\t')[1] in ('MATCH', 'ERROR', 'LINKERROR', 'NOTFOUND') else 'differs'
                    for r in (results[s] for s in sources if s in results))
    print(dict(tally))


def diff(image, source):
    config = Config(image)
    cmds = load_commands(image)
    obj, log = compile_us(source, cmds[source])
    if obj is None:
        raise SystemExit(log)
    base, ours = link_code(config, source, obj)
    us_data = image_file(image).read_bytes()
    us_lo = 0x8C010000
    ratio, at, first = locate(Version(image), us_data, us_lo, ours, base, None)
    us = us_data[at - us_lo:at - us_lo + len(ours) + 64]
    names = {a: n for a, n in config.symbols()}
    for tag, data, b in (('ours', ours, base), ('us', us, at)):
        path = Path(os.environ.get('US_DIFF', OUT / 'diff')) / f'{tag}.bin'
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    print(f'ours {base:#x} us {at:#x} ratio {ratio:.3f} first {None if first is None else hex(2 * first)}')
    labels = {a - base: n for a, n in names.items() if base <= a < base + len(ours)}
    for line in sorted(labels.items()):
        print(f'  {line[0]:#06x} {line[1]}')


if __name__ == '__main__':
    what, image, *rest = sys.argv[1:]
    {'commands': lambda: commands(image),
     'check': lambda: check(image, set(rest)),
     'diff': lambda: diff(image, rest[0])}[what]()
