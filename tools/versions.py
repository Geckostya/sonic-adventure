"""Other releases of the game than the build's own disc, and the images the
PC build reads from them.

The tables under config/ describe one disc, the reference: the Japanese
release, HDR-0001, version 1.007, in orig/. Another release is a version, a
directory of its own under versions/, named as VERSION names it to make. Its
disc sits in orig/VERSION/, named as on that disc (ENGINE.md#versions).

A version's images hold the reference's data, mostly byte for byte, at other
addresses: the code around it grew or shrank, and so did some of the data.
versions/VERSION/maps/IMAGE.txt maps each image of the version onto the
reference's layout, so that the build reads the version's bytes where its
tables say the reference holds them. normalize() writes that image: each
range a map row names, copied from the version's image to the reference's
address, and each address-like word in it rewritten as the address the
reference gives the same thing. Where the reference's disc is on hand, the
data no row places takes the reference's bytes; else zeros (normalize()).

map() writes the maps, and reads both discs. It aligns each image of the
version with the reference's, words for words, with words that look like
addresses masked; then it rewrites each word as normalize() would, and wherever
that gives another word than the reference holds there, it records the word
the version's address stands for. A range between rows is copied from each
end while the two agree on each word's kind, an address, a small integer or
anything else; past that it is unplaced. Copies of one model, whose words no
window tells apart, are placed in order (greedy()). The rows:

    size SIZE             the reference image's length
    map REF VER LENGTH    the version's LENGTH bytes at VER stand at REF
    fill REF VER LENGTH   as map, but the version changed these bytes
    point VER REF         the address VER, in a word of the image's data,
                          stands for REF
    at REF WORD           the word at REF is WORD, whatever the version's

An address in a word is rewritten through the image's own point rows, then
its map rows, then 1ST_READ.BIN's, which every other image can name; an
address that none of them place stays as the version gives it.

versions/VERSION/SHA256SUMS sums the version's files the build reads, as the
root SHA256SUMS sums the reference's, and versions/VERSION/files.txt gives
the files the game opens by the reference's names that the version's disc
names otherwise (engine/native/gdfs.c).

    python3 tools/versions.py map VERSION [IMAGE...]
    python3 tools/versions.py files VERSION
    python3 tools/versions.py normalize VERSION IMAGE VERSION_IMAGE OUT
    python3 tools/versions.py images VERSION
"""

import bisect
import hashlib
import os
import struct
import subprocess
import sys
import tempfile
from array import array
from pathlib import Path

from config import Config
from images import files, images
from tool import fail

VERSIONS = Path('versions')
REFERENCE = 'jp'
# a window of WINDOW words anchors an alignment where it appears once in each
# image
WINDOW = 6
# what a masked word reads as
MASK = 0xDDCCBBAA
# a gap longer than this, on both sides, is aligned by its anchors alone
DIFFED = 40_000_000


def address_like(word):
    """Whether word looks like an address in RAM, in any of its views."""
    return (word & 0x1F000000) == 0x0C000000 and (word >> 29) in (0, 4, 5, 7)


def rewritten(word):
    """Whether normalize() rewrites word: an address in RAM's cached,
    uncached or physical view."""
    return (word & 0x1F000000) == 0x0C000000 and (word >> 29) in (0, 4, 5)


def words(data):
    found = array('I')
    found.frombytes(data[:len(data) // 4 * 4])
    if sys.byteorder != 'little':
        found.byteswap()
    return found


def masked(found):
    return array('I', (MASK if address_like(word) else word for word in found))


def unique_windows(found):
    """Each window of WINDOW words that occurs once in found, by its bytes, at its index."""
    raw = found.tobytes()
    seen, repeated = {}, set()
    for index in range(len(found) - WINDOW + 1):
        key = raw[4 * index:4 * (index + WINDOW)]
        if key in seen:
            repeated.add(key)
        else:
            seen[key] = index
    for key in repeated:
        del seen[key]
    return seen


def chain(pairs):
    """The longest run of pairs, sorted by their first, whose seconds rise too."""
    tails, ends, before = [], [], [-1] * len(pairs)
    for index, (_, second) in enumerate(pairs):
        at = bisect.bisect_left(tails, second)
        if at == len(tails):
            tails.append(second)
            ends.append(index)
        else:
            tails[at] = second
            ends[at] = index
        before[index] = ends[at - 1] if at else -1
    found, index = [], ends[-1] if ends else -1
    while index >= 0:
        found.append(pairs[index])
        index = before[index]
    return found[::-1]


def align(reference, version):
    """The runs of equal masked words in the two images, as [ref, ver, count]
    in words, sorted and apart. Most follow both images in order; a run that
    the version moved elsewhere joins them where the reference's words are
    otherwise unplaced."""
    ref, ver = masked(words(reference)), masked(words(version))
    ref_windows, ver_windows = unique_windows(ref), unique_windows(ver)
    pairs = sorted((at, ver_windows[key]) for key, at in ref_windows.items()
                   if key in ver_windows and len(set(ref[at:at + WINDOW])) > 2)
    runs = []
    for at, to in chain(pairs):
        if runs and runs[-1][1] - runs[-1][0] == to - at and at <= runs[-1][0] + runs[-1][2]:
            runs[-1][2] = max(runs[-1][2], at + WINDOW - runs[-1][0])
        else:
            runs.append([at, to, WINDOW])
    runs = extended(split(runs, ref, ver), ref, ver)
    runs = sorted(runs + diffed(runs, ref, ver))
    placed = bytearray(len(ref))
    for at, _, count in runs:
        placed[at:at + count] = b'\1' * count
    moved = []
    for at, to in pairs:
        if placed[at] or placed[at + WINDOW - 1] or ref[at:at + WINDOW] != ver[to:to + WINDOW]:
            continue
        count = WINDOW
        while at and to and not placed[at - 1] and ref[at - 1] == ver[to - 1]:
            at, to, count = at - 1, to - 1, count + 1
        while (at + count < len(ref) and to + count < len(ver) and not placed[at + count]
               and ref[at + count] == ver[to + count]):
            count += 1
        placed[at:at + count] = b'\1' * count
        moved.append([at, to, count])
    merged = []
    for run in sorted(runs + moved):
        last = merged[-1] if merged else None
        if last and last[1] - last[0] == run[1] - run[0] and last[0] + last[2] == run[0]:
            last[2] += run[2]
        else:
            merged.append(list(run))
    return merged, ref, ver


def split(runs, ref, ver):
    """runs, cut where their words differ."""
    found = []
    for at, to, count in runs:
        start = None
        for index in range(count + 1):
            if index < count and ref[at + index] == ver[to + index]:
                if start is None:
                    start = index
            elif start is not None:
                found.append([at + start, to + start, index - start])
                start = None
    return found


def extended(runs, ref, ver):
    """runs, each grown over the equal words beside it, up to its neighbors."""
    for index, run in enumerate(runs):
        low = runs[index - 1] if index else [0, 0, 0]
        while run[0] > low[0] + low[2] and run[1] > low[1] + low[2] and ref[run[0] - 1] == ver[run[1] - 1]:
            run[0], run[1], run[2] = run[0] - 1, run[1] - 1, run[2] + 1
        high = runs[index + 1] if index + 1 < len(runs) else [len(ref), len(ver), 0]
        while (run[0] + run[2] < high[0] and run[1] + run[2] < high[1]
               and ref[run[0] + run[2]] == ver[run[1] + run[2]]):
            run[2] += 1
    return runs


def diffed(runs, ref, ver):
    """The runs of two words or more that difflib finds in the gaps between runs."""
    import difflib
    found, at, to = [], 0, 0
    for run in runs + [[len(ref), len(ver), 0]]:
        ref_gap, ver_gap = run[0] - at, run[1] - to
        if ref_gap > 0 and ver_gap > 0 and ref_gap * ver_gap < DIFFED:
            matcher = difflib.SequenceMatcher(None, ref[at:run[0]].tolist(), ver[to:run[1]].tolist(), autojunk=False)
            found += [[at + a, to + b, n] for a, b, n in matcher.get_matching_blocks() if n >= 2]
        elif ref_gap > 0 and ver_gap > 0:
            found += greedy(ref, ver, at, run[0], to, run[1])
        at, to = run[0] + run[2], run[1] + run[2]
    return found


def greedy(ref, ver, at, end, to, ver_end):
    """The runs of a WINDOW of words or more that a gap too long for difflib
    shares, taking each of the reference's windows, in order, at the
    version's next copy of it. Unlike align() it takes a window that both
    hold more than once, as copies of one model do."""
    found = []
    ver_bytes = ver[to:ver_end].tobytes()
    while at + WINDOW <= end and to < ver_end:
        key = ref[at:at + WINDOW]
        if len(set(key.tolist())) <= 2:
            at += 1
            continue
        needle, start = key.tobytes(), (to - (ver_end - len(ver_bytes) // 4)) * 4
        hit = ver_bytes.find(needle, max(start, 0))
        while hit >= 0 and hit % 4:
            hit = ver_bytes.find(needle, hit + 1)
        if hit < 0:
            at += 1
            continue
        hit = ver_end - len(ver_bytes) // 4 + hit // 4
        count = WINDOW
        while at + count < end and hit + count < ver_end and ref[at + count] == ver[hit + count]:
            count += 1
        found.append([at, hit, count])
        at, to = at + count, hit + count
    return found


class Map:
    """An image's map onto the reference's layout: its rows, read or made."""

    def __init__(self, base, size, runs=(), fills=(), points=None, ats=None):
        self.base, self.size = base, size
        # (ref, ver, length) in bytes, sorted by ref
        self.runs, self.fills = list(runs), list(fills)
        self.points, self.ats = dict(points or {}), dict(ats or {})
        self.index()

    def index(self):
        # by physical address, as rewrite() asks, whatever view base takes
        self.by_ver = sorted((ver & 0x1FFFFFFF, ref & 0x1FFFFFFF, length) for ref, ver, length in self.runs)
        self.ver_starts = [row[0] for row in self.by_ver]

    def placed(self, address):
        """The reference's address for the version's address, through the
        map rows, or None."""
        at = bisect.bisect_right(self.ver_starts, address) - 1
        if at < 0:
            return None
        ver, ref, length = self.by_ver[at]
        return ref + address - ver if address < ver + length else None

    @classmethod
    def read(cls, path, base):
        size, runs, fills, points, ats = None, [], [], {}, {}
        for number, line in enumerate(path.read_text(encoding='utf-8').splitlines(), 1):
            row = line.split('#', 1)[0].split()
            if not row:
                continue
            try:
                kind, values = row[0], [int(field, 16) if field.startswith('0x') else int(field) for field in row[1:]]
                if kind == 'size' and len(values) == 1:
                    size = values[0]
                elif kind in ('map', 'fill') and len(values) == 3:
                    (runs if kind == 'map' else fills).append(tuple(values))
                elif kind == 'point' and len(values) == 2:
                    points[values[0]] = values[1]
                elif kind == 'at' and len(values) == 2:
                    ats[values[0]] = values[1]
                else:
                    raise ValueError
            except ValueError:
                fail(f'{path}:{number}: not a row: size, map, fill, point or at with its fields')
        if size is None:
            fail(f'{path}: no size row')
        return cls(base, size, runs, fills, points, ats)

    def write(self, path, title):
        lines = [f'# {title}', '#', '# see tools/versions.py for the rows', f'size {self.size}']
        rows = [(ref, 'map', ver, length) for ref, ver, length in self.runs]
        rows += [(ref, 'fill', ver, length) for ref, ver, length in self.fills]
        lines += [f'{kind} 0x{ref:08x} 0x{ver:08x} {length}' for ref, kind, ver, length in sorted(rows)]
        lines += [f'point 0x{ver:08x} 0x{ref:08x}' for ver, ref in sorted(self.points.items())]
        lines += [f'at 0x{ref:08x} 0x{word:08x}' for ref, word in sorted(self.ats.items())]
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('\n'.join(lines) + '\n', encoding='utf-8', newline='\n')


def rewrite(word, maps):
    """word as normalize() writes it: an address that maps, the first that
    places it, give the reference's, keeping its view."""
    if not rewritten(word):
        return word
    view, address = word & 0xE0000000, word & 0x1FFFFFFF
    for found in maps:
        if address in found.points:
            return view | found.points[address]
        placed = found.placed(address)
        if placed is not None:
            return view | placed
    return word


def laid_out(image_map, version, maps):
    """The version's image, as bytes in the reference's layout, through
    image_map. maps rewrites its addresses, image_map first."""
    out = bytearray(image_map.size)
    base = image_map.base
    for rows, copied in ((image_map.runs, True), (image_map.fills, False)):
        for ref, ver, length in rows:
            at, to = ref - base, ver - base
            take = max(0, min(length, len(version) - to, image_map.size - at))
            out[at:at + take] = version[to:to + take]
    physical = base & 0x1FFFFFFF
    for rows, filled in ((image_map.runs, False), (image_map.fills, True)):
        for ref, _, length in rows:
            start = (ref - base + 3) & ~3
            end = min(ref - base + length, image_map.size) & ~3
            for at in range(start, end, 4):
                word = struct.unpack_from('<I', out, at)[0]
                new = rewrite(word, maps)
                if (filled and new == word and rewritten(word)
                        and 0 <= (word & 0x1FFFFFFF) - physical < len(version)
                        and image_map.placed(word & 0x1FFFFFFF) is None
                        and (word & 0x1FFFFFFF) not in image_map.points):
                    # a fill's pointer at the version's own bytes that the
                    # reference's layout has no place for: none
                    new = 0
                if new != word:
                    struct.pack_into('<I', out, at, new)
    for ref, word in image_map.ats.items():
        struct.pack_into('<I', out, ref - base, word)
    return out


def unplaced_data(image_map, size, code):
    """The ranges of the reference's image outside code that no row places,
    as (start, end)."""
    base = image_map.base
    placed = bytearray(size)
    for rows in (image_map.runs, image_map.fills):
        for ref, _, length in rows:
            placed[ref - base:ref - base + length] = b'\1' * length
    for start, end in code:
        low, high = max(start - base, 0), max(min(end - base, size), 0)
        placed[low:high] = b'\1' * max(high - low, 0)
    found, at = [], placed.find(0)
    while at >= 0:
        end = placed.find(1, at)
        end = size if end < 0 else end
        found.append((base + at, base + end))
        at = placed.find(0, end)
    return found


def image_bases():
    return {name: Config(name).base for name in images()}


def map_path(version, name):
    return VERSIONS / version / 'maps' / f'{name}.txt'


def read_maps(version, name, bases):
    """The maps that rewrite name's addresses: its own, then 1ST_READ.BIN's."""
    own = Map.read(map_path(version, name), bases[name])
    if name == '1st_read':
        return own, [own]
    return own, [own, Map.read(map_path(version, '1st_read'), bases['1st_read'])]


def decoded(path, scratch):
    """The bytes of a disc file, a .PRS file decompressed by build/prskit."""
    if path.suffix.upper() != '.PRS':
        return path.read_bytes()
    out = Path(scratch) / (path.stem + '.BIN')
    prskit = next((path for path in (Path('build/prskit'), Path('build/prskit.exe')) if path.exists()), None)
    if prskit is None:
        fail('build/prskit: not built; make build/prskit first')
    subprocess.run([str(prskit), 'decompress', str(path), str(out)], check=True)
    return out.read_bytes()


def kind(word):
    """A word's kind, as gaps' ends compare them: an address, a small
    integer, or anything else, as a float or packed bytes."""
    if address_like(word):
        return 'address'
    return 'small' if word < 0x10000 or word >= 0xFFFF0000 else 'other'


def made(name, reference, version, base, code):
    """The map rows name's alignment gives, before any point or at row. A
    gap in code takes no fill row: the build compiles code, and reads none of
    the disc's."""
    runs, _, _ = align(reference, version)
    rows, fills = [], []
    for at, to, count in runs:
        rows.append((base + 4 * at, base + 4 * to, 4 * count))
    # the gaps between runs, each in both images: the words at either end of
    # one take the version's while the two agree on each word's kind. past
    # that the version holds something else, which the reference's
    # declarations can't read, so they take none
    ref_words, ver_words = words(reference).tolist(), words(version).tolist()

    def shaped(at, to):
        ours, theirs = ref_words[at], ver_words[to]
        return not ours or not theirs or kind(ours) == kind(theirs)

    ordered = sorted(runs)
    at = to = 0
    for run in ordered + [[len(reference) // 4, None, 0]]:
        gap = run[0] - at
        if gap > 0:
            following = run[1] if run[1] is not None else len(version) // 4
            ver_gap = following - to if following >= to else 0
            # a gap far longer in the version lies between runs it moved
            # apart, whose ends don't face each other
            if (0 < ver_gap <= 2 * gap + 64
                    and not any(start <= base + 4 * at < end for start, end in code)):
                most = min(gap, ver_gap)
                head = 0
                while head < most and shaped(at + head, to + head):
                    head += 1
                tail = 0
                while head + tail < most and shaped(at + gap - 1 - tail, to + ver_gap - 1 - tail):
                    tail += 1
                if head:
                    fills.append((base + 4 * at, base + 4 * to, 4 * head))
                if tail:
                    fills.append((base + 4 * (at + gap - tail), base + 4 * (to + ver_gap - tail), 4 * tail))
        at = run[0] + run[2]
        to = run[1] + run[2] if run[1] is not None else to
    # the bytes past the last whole word
    tail = len(reference) % 4
    if tail and runs:
        last = max(runs)
        if last[0] + last[2] == len(reference) // 4:
            rows.append((base + len(reference) - tail, base + 4 * (last[1] + last[2]), tail))
    return Map(base, len(reference), rows, fills)


def checked(image_map, reference, version, maps, code):
    """Add the point and at rows that make the map rows' words outside code
    the reference's, and give the count of words the map leaves differing."""
    out = laid_out(image_map, version, maps)
    base = image_map.base
    wants, fine = {}, set()
    in_code = bytearray(len(reference) // 4 + 1)
    for start, end in code:
        low, high = max(start - base, 0) // 4, max(min(end - base, len(reference)), 0) // 4
        in_code[low:high] = b'\1' * max(high - low, 0)
    for ref, ver, length in image_map.runs:
        start, end = (ref - base + 3) & ~3, (ref - base + length) & ~3
        for at in range(start, end, 4):
            if in_code[at // 4]:
                continue
            got = struct.unpack_from('<I', out, at)[0]
            want = struct.unpack_from('<I', reference, at)[0]
            ver_word = struct.unpack_from('<I', version, at + ver - ref)[0]
            if got != want:
                wants.setdefault(ver_word, []).append((base + at, want))
            elif got != ver_word:
                fine.add(ver_word & 0x1FFFFFFF)
    for ver_word, places in wants.items():
        targets = {want for _, want in places}
        # a point row rewrites the word everywhere: not where the map rows
        # already rewrite it as the reference has it
        if (len(targets) == 1 and rewritten(ver_word) and rewritten(next(iter(targets)))
                and (ver_word & 0x1FFFFFFF) not in fine
                and (ver_word & 0xE0000000) == (next(iter(targets)) & 0xE0000000)):
            image_map.points[ver_word & 0x1FFFFFFF] = next(iter(targets)) & 0x1FFFFFFF
        else:
            for place, want in places:
                image_map.ats[place] = want
    return len(wants)


def version_file(version, name):
    return Path('orig') / version / files()[name]


def make_maps(version, names):
    """Write versions/VERSION/maps/ and SHA256SUMS from both discs."""
    bases = image_bases()
    names = names or images()
    if '1st_read' in names:
        names = ['1st_read'] + [name for name in names if name != '1st_read']
    first = None
    if names[0] != '1st_read':
        first = Map.read(map_path(version, '1st_read'), bases['1st_read'])
    absent, report = [], []
    with tempfile.TemporaryDirectory() as scratch:
        for name in names:
            ref_path, ver_path = Path('orig') / files()[name], version_file(version, name)
            if not ver_path.exists():
                absent.append(name)
                map_path(version, name).unlink(missing_ok=True)
                continue
            reference, image = decoded(ref_path, scratch), decoded(ver_path, scratch)
            game, sdk = Config(name).code()
            image_map = made(name, reference, image, bases[name], game + sdk)
            maps = [image_map] + ([first] if name != '1st_read' else [])
            differing = checked(image_map, reference, image, maps, game + sdk)
            if name == '1st_read':
                first = image_map
            image_map.write(map_path(version, name), f'{files()[name]} of version {version}, in the reference\'s layout')
            placed = sum(length for _, _, length in image_map.runs)
            unplaced = unplaced_data(image_map, len(reference), game + sdk)
            report += [f'{name} 0x{start:08x} {end - start}' for start, end in unplaced]
            print(f'{name}: {placed / max(len(reference), 1):.4f} mapped, '
                  f'{sum(end - start for start, end in unplaced)} bytes of data unplaced, {len(image_map.fills)} fills, '
                  f'{len(image_map.points)} points, {len(image_map.ats)} ats, {differing} rewritten words',
                  flush=True)
    (VERSIONS / version / 'unplaced.txt').write_text(
        '# the reference\'s data that no map or fill row places, which the build takes\n'
        '# from the reference\'s disc where it has it, else as zeros (ENGINE.md#versions)\n'
        '# image address length\n' + ''.join(f'{row}\n' for row in report), newline='\n')
    if absent:
        print(f'absent from {version}: {" ".join(absent)}')
    sums = []
    for name in images():
        path = version_file(version, name)
        if path.exists():
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            sums.append(f'{digest}  {path.as_posix()}')
    (VERSIONS / version / 'SHA256SUMS').write_text('\n'.join(sorted(sums, key=lambda row: row.split()[1])) + '\n', newline='\n')


# the letters a file of a version's names its language by, past an underscore,
# before its extension: English, French, German, Spanish and Japanese
LANGUAGES = 'EFGSJ'


def make_files(version):
    """Write versions/VERSION/files.txt from both discs: for each file of the
    reference's SONICADV/ that the version gives in languages, English among
    them, as NAME_L.EXT, a row of the reference's name and the version's with
    % for the letter."""
    reference = {path.name.upper() for path in (Path('orig') / 'SONICADV').iterdir()}
    named = {}
    for path in (Path('orig') / version / 'SONICADV').iterdir():
        stem, dot, extension = path.name.upper().rpartition('.')
        if dot and len(stem) > 2 and stem[-2] == '_' and stem[-1] in LANGUAGES:
            named.setdefault(f'{stem[:-2]}.{extension}', set()).add(stem[-1])
    rows = [f'{name:<24} {name.rpartition(".")[0]}_%.{name.rpartition(".")[2]}'
            for name in sorted(reference) if 'E' in named.get(name, ())]
    (VERSIONS / version / 'files.txt').write_text(
        f'# the files of SONICADV/ that the game opens by the reference\'s names, which version {version}\n'
        '# names by language: the reference\'s name, then the version\'s, with % for the\n'
        '# letter of the language, E, F, G, S or J. The game opens the version\'s file in\n'
        '# its language, else the reference\'s name, else the version\'s in English\n'
        '# (ENGINE.md#versions)\n' + ''.join(f'{row}\n' for row in rows), newline='\n')


def normalize(version, name, source, out):
    """Write OUT, the version's image NAME from its file SOURCE in the
    reference's layout, and OUT.texts beside it.

    Where the reference's own file is on hand, under orig/, the data no row
    places takes its bytes: the version changed what lies there, in a shape
    the reference's declarations can't read, and the reference's bytes keep
    its pointers and counts whole. Without it those bytes are zeros."""
    bases = image_bases()
    image_map, maps = read_maps(version, name, bases)
    reference_file = Path('orig') / files()[name]
    with tempfile.TemporaryDirectory() as scratch:
        data = decoded(Path(source), scratch)
        reference = decoded(reference_file, scratch) if reference_file.exists() else None
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    texts = Path(texts_path(out))
    temporary = Path(f'{texts}.tmp')
    temporary.write_text(''.join(f'0x{at:08x}  {text.hex()}\n' for at, text in strings(image_map, reference, data)), newline='\n')
    os.replace(temporary, texts)
    image = laid_out(image_map, data, maps)
    if reference is not None:
        game, sdk = Config(name).code()
        for start, end in unplaced_data(image_map, image_map.size, game + sdk):
            image[start - image_map.base:end - image_map.base] = reference[start - image_map.base:end - image_map.base]
    temporary = Path(f'{out}.tmp')
    temporary.write_bytes(image)
    os.replace(temporary, out)


def texts_path(image):
    """The table of IMAGE's texts that normalize writes beside it."""
    return f'{image}.texts'


def strings(image_map, reference, version):
    """Each string the version's own pointers reach, at the reference's
    address the matching pointer of the reference reaches, as (address,
    bytes without the null). The pointers are the point rows' and each pair
    of words the map rows lay over each other, so code's constants count,
    where the reference's image is on hand: else None, and the point rows'
    alone.

    A string's length is the version's: a translated text is often longer or
    shorter than the reference's, and the map lays out only as many of its
    bytes as the reference has room for. tools/data.py takes a text from
    this table where the image has one."""
    physical = image_map.base & 0x1FFFFFFF
    pairs = {}
    for ver, ref in image_map.points.items():
        pairs.setdefault(ref, {}).setdefault(ver, 0)
        pairs[ref][ver] += 1
    for ref, ver, length in image_map.runs if reference is not None else ():
        for offset in range(0, length - 3, 4):
            at, there = ref - image_map.base + offset, ver - image_map.base + offset
            if at % 4 or there % 4 or there + 4 > len(version):
                continue
            want, got = struct.unpack_from('<I', reference, at)[0], struct.unpack_from('<I', version, there)[0]
            if want != got and address_like(want) and address_like(got):
                counts = pairs.setdefault(want & 0x1FFFFFFF, {})
                counts[got & 0x1FFFFFFF] = counts.get(got & 0x1FFFFFFF, 0) + 1
    found = []
    for ref, counts in sorted(pairs.items()):
        ver = max(counts, key=counts.get)
        at, there = ver - physical, ref - physical
        if not (0 <= at < len(version) and 0 <= there < image_map.size):
            continue
        end = version.find(0, at, at + 1024)
        text = version[at:end]
        if end > at and all(byte >= 0x20 or byte in b'\t\n\r' for byte in text):
            found.append((ref | (image_map.base & 0xE0000000), text))
    return found


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == 'map':
        make_maps(sys.argv[2], sys.argv[3:])
        if len(sys.argv) == 3:
            make_files(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == 'files':
        make_files(sys.argv[2])
    elif len(sys.argv) == 6 and sys.argv[1] == 'normalize':
        normalize(*sys.argv[2:])
    elif len(sys.argv) == 3 and sys.argv[1] == 'images':
        print(' '.join(name for name in images() if map_path(sys.argv[2], name).exists()))
    else:
        fail('usage: versions.py map VERSION [IMAGE...] | files VERSION | normalize VERSION IMAGE VERSION_IMAGE OUT | images VERSION')


if __name__ == '__main__':
    main()
