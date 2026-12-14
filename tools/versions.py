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
reference gives the same thing. It reads no file of the reference's disc.

map() writes the maps, and reads both discs. It aligns each image of the
version with the reference's, words for words, with words that look like
addresses masked; then it rewrites each word as normalize() would, and wherever
that gives another word than the reference holds there, it records the word
the version's address stands for. A range between rows is copied from each
end while the two agree on each word's kind, an address, a small integer or
anything else; past that it is unplaced. Copies of one model, whose words no
window tells apart, are placed in order (greedy()). A model the version
reshaped, with other strips or points than the reference's, is read by its
own counts, which the alignment knows nothing of: each array of such a model
takes a fill row of its own, whole and in one piece at the reference's array,
wherever it fits the reference's room (reshaped()). A model with an array
that outgrew its room stays apart, in the version's own image, which the game
decodes to its address as it loads the program: versions/VERSION/models.txt
gives each word of the reference's data that points at such a model, by the
name that holds it, and the version's address for the model, which the PC
game writes there as the program loads (engine/native/loads.c). The letters
an event's code gives a mouth to move by are the version's own, for its own
voices, and lie among the lines the version keeps elsewhere: each takes a
text row from the two images' calls that pass them, paired in their order
(mouth_rows()), and no line of a table takes their place. The rows:

    size SIZE             the reference image's length
    map REF VER LENGTH    the version's LENGTH bytes at VER stand at REF
    fill REF VER LENGTH   as map, but the version changed these bytes
    point VER REF         the address VER, in a word of the image's data,
                          stands for REF
    at REF WORD           the word at REF is WORD, whatever the version's
    text REF VER          the reference's text at REF is the version's
                          string at VER, of the version's own length

An address in a word is rewritten through the image's own point rows, then
its map rows, then 1ST_READ.BIN's, which every other image can name; an
address that none of them place stays as the version gives it.

versions/VERSION/SHA256SUMS sums the version's files the build reads, as the
root SHA256SUMS sums the reference's, and versions/VERSION/files.txt gives
the files the game opens by the reference's names that the version's disc
names otherwise (engine/native/gdfs.c).

    python3 tools/versions.py map VERSION [IMAGE...]
    python3 tools/versions.py files VERSION
    python3 tools/versions.py voices VERSION
    python3 tools/versions.py normalize VERSION IMAGE VERSION_IMAGE OUT
    python3 tools/versions.py images VERSION
"""

import bisect
import hashlib
import os
import re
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

    def __init__(self, base, size, runs=(), fills=(), points=None, ats=None, texts=None):
        self.base, self.size = base, size
        # (ref, ver, length) in bytes, sorted by ref
        self.runs, self.fills = list(runs), list(fills)
        self.points, self.ats = dict(points or {}), dict(ats or {})
        # the reference's text at each address: the version's string at
        # another, both physical
        self.texts = dict(texts or {})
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
        size, runs, fills, points, ats, texts = None, [], [], {}, {}, {}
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
                elif kind == 'text' and len(values) == 2:
                    texts[values[0]] = values[1]
                else:
                    raise ValueError
            except ValueError:
                fail(f'{path}:{number}: not a row: size, map, fill, point, at or text with its fields')
        if size is None:
            fail(f'{path}: no size row')
        return cls(base, size, runs, fills, points, ats, texts)

    def write(self, path, title):
        lines = [f'# {title}', '#', '# see tools/versions.py for the rows', f'size {self.size}']
        rows = [(ref, 'map', ver, length) for ref, ver, length in self.runs]
        rows += [(ref, 'fill', ver, length) for ref, ver, length in self.fills]
        lines += [f'{kind} 0x{ref:08x} 0x{ver:08x} {length}' for ref, kind, ver, length in sorted(rows)]
        lines += [f'point 0x{ver:08x} 0x{ref:08x}' for ver, ref in sorted(self.points.items())]
        lines += [f'at 0x{ref:08x} 0x{word:08x}' for ref, word in sorted(self.ats.items())]
        lines += [f'text 0x{ref:08x} 0x{ver:08x}' for ref, ver in sorted(self.texts.items())]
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


STRING_FIELD = re.compile(r'^(0x[0-9a-fA-F]+)\s+string((?:\[\d+\])+)')


def string_fields(name):
    """The ranges config/NAME/data.txt defines as strings of a fixed size,
    as (start, end, size of one)."""
    path = Path('config') / name / 'data.txt'
    found = []
    for line in path.read_text(encoding='utf-8').splitlines() if path.exists() else ():
        match = STRING_FIELD.match(line)
        if match:
            counts = [int(count) for count in re.findall(r'\d+', match.group(2))]
            start = int(match.group(1), 16)
            total = 1
            for count in counts:
                total *= count
            found.append((start, start + total, counts[-1]))
    return found


def ended(image, base, fields):
    """image with each string of fields zero past its null, as the tables
    read a string: the version's shorter text leaves the bytes of what
    followed it."""
    for start, end, size in fields:
        for at in range(start - base, end - base, size):
            null = image.find(0, at, at + size)
            if null >= 0:
                image[null:at + size] = bytes(at + size - null)
    return image


def kept_words(image_map, reference, code, fields=(), cleared=()):
    """Add an at row for each word of the reference's data that no row
    places and that holds an address or a small integer, and give their
    count. The version reshaped what lies there, so the reference's
    declarations can't read its bytes; the reference's pointers and counts
    keep what the code follows whole, and the rest reads as zeros."""
    kept = 0
    texts = bytearray(len(reference))
    for start, end, _ in fields:
        texts[start - image_map.base:end - image_map.base] = b'\1' * (end - start)
    # what a reshaped model left of the reference's room holds nothing
    for start, end in cleared:
        texts[start - image_map.base:end - image_map.base] = b'\1' * (end - start)
    for start, end in unplaced_data(image_map, len(reference), code):
        for address in range((start + 3) & ~3, end & ~3, 4):
            word = struct.unpack_from('<I', reference, address - image_map.base)[0]
            if (word and kind(word) != 'other' and address not in image_map.ats
                    and not any(texts[address - image_map.base:address - image_map.base + 4])):
                image_map.ats[address] = word
                kept += 1
    return kept


MODEL_ROW = re.compile(r'^(0x[0-9a-fA-F]+)\s+model\s*$')
# Ninja's NJS_MODEL and NJS_MESHSET, and the most a model of the game's holds
MODEL = struct.Struct('<IIiIIHH')
MODEL_SIZE, MESHSET_SIZE, MATERIAL_SIZE, POINT_SIZE = 40, 24, 20, 12
MESHSET = struct.Struct('<HHIIIII')
MOST_POINTS, MOST_SETS = 20000, 200


def model_rows(name):
    """The addresses config/NAME/data.txt gives a model."""
    path = Path('config') / name / 'data.txt'
    lines = path.read_text(encoding='utf-8').splitlines() if path.exists() else ()
    return [int(match.group(1), 16) for match in map(MODEL_ROW.match, lines) if match]


def model_arrays(image, base, address):
    """The arrays of the NJS_MODEL at address, as {key: (start, length)}, the
    model itself among them, or None where the bytes there are no model whose
    arrays lie in the image. A strip's length is its count's low 15 bits."""
    def held(start, length):
        return base <= start and start + length <= base + len(image)

    if not held(address, MODEL_SIZE):
        return None
    points, normals, count, meshsets, materials, sets, mats = MODEL.unpack_from(image, address - base)
    if not 0 <= count <= MOST_POINTS or sets > MOST_SETS or mats > MOST_SETS:
        return None
    found = {'model': (address, MODEL_SIZE)}
    for key, start, length in (('points', points, count * POINT_SIZE), ('normals', normals, count * POINT_SIZE),
                               ('materials', materials, mats * MATERIAL_SIZE),
                               ('meshsets', meshsets, sets * MESHSET_SIZE)):
        if start and length:
            if not held(start, length):
                return None
            found[key] = (start, length)
    for index in range(sets if meshsets else 0):
        kind_material, count, meshes, attributes, normals, colors, uvs = MESHSET.unpack_from(
            image, meshsets - base + MESHSET_SIZE * index)
        corners = 0
        if meshes:
            shape = kind_material >> 14
            if shape < 2:
                corners = count * (3 + shape)
                length = 2 * corners
            else:
                at = meshes - base
                for _ in range(count):
                    if at < 0 or at + 2 > len(image):
                        return None
                    strip = struct.unpack_from('<H', image, at)[0] & 0x7FFF
                    corners += strip
                    at += 2 + 2 * strip
                length = at - (meshes - base)
            found['meshes', index] = (meshes, length)
        for key, start, length in (('attributes', attributes, 4 * count), ('face normals', normals, 12 * count),
                                   ('colors', colors, 4 * corners), ('uvs', uvs, 4 * corners)):
            if start and length:
                found[key, index] = (start, length)
    if any(not held(start, length) for start, length in found.values()):
        return None
    return found


def reshaped(addresses, image_map, reference, version):
    """Give each model the version reshaped, of those at the reference's
    addresses, fill rows of its own. A model's strips are read one after another by its meshset's count,
    and its points by the model's, so an array the alignment placed in
    pieces, with the reference's room between them, reads as another model
    or as none. Each array of such a model that fits the reference's room
    takes one fill row at the room's start, a point row for its address, and
    no other row or at row in the room. It returns the rooms' ends that
    hold nothing now, as (start, end), and the models it left apart, with an
    array past the reference's room or one the reference's model lacks: each
    as (the reference's address, the version's)."""
    base = image_map.base
    cleared, left = [], []
    pieces = sorted(image_map.runs + image_map.fills)
    starts = [piece[0] for piece in pieces]
    back = {ref: ver for ver, ref in image_map.points.items()}

    def version_address(address):
        at = bisect.bisect_right(starts, address) - 1
        if at >= 0 and address < pieces[at][0] + pieces[at][2]:
            return pieces[at][1] + address - pieces[at][0]
        physical = back.get(address & 0x1FFFFFFF)
        return None if physical is None else physical | (address & 0xE0000000)

    def whole(start, ver_start, length):
        return all(version_address(start + at) == ver_start + at for at in (*range(0, length, 4), length - 1))

    moved = []
    for address in addresses:
        ours = model_arrays(reference, base, address)
        ver_address = version_address(address)
        theirs = model_arrays(version, base, ver_address) if ours and ver_address is not None else None
        if not theirs:
            continue
        if all(key in ours and ours[key][1] == length and whole(ours[key][0], start, length)
               for key, (start, length) in theirs.items()):
            continue
        if any(length > ours.get(key, (0, 0))[1] for key, (_, length) in theirs.items()):
            left.append((address, ver_address))
            continue
        moved += [(*ours[key], start, length) for key, (start, length) in sorted(theirs.items(), key=str)]
    for ref, room, ver, length in moved:
        for rows in (image_map.runs, image_map.fills):
            kept = []
            for row_ref, row_ver, row_length in rows:
                if row_ref + row_length <= ref or row_ref >= ref + room:
                    kept.append((row_ref, row_ver, row_length))
                    continue
                if row_ref < ref:
                    kept.append((row_ref, row_ver, ref - row_ref))
                if row_ref + row_length > ref + room:
                    past = ref + room - row_ref
                    kept.append((row_ref + past, row_ver + past, row_length - past))
            rows[:] = kept
        image_map.fills.append((ref, ver, length))
        image_map.points[ver & 0x1FFFFFFF] = ref & 0x1FFFFFFF
        for place in [place for place in image_map.ats if ref <= place < ref + room]:
            del image_map.ats[place]
        if length < room:
            cleared.append((ref + length, ref + room))
    image_map.fills.sort()
    image_map.index()
    return cleared, left


def pointers(name, reference, base, code, left):
    """Each word of the reference's data outside code that holds the address
    of a model of left, as (the name that holds the word, the word's offset
    in it, the version's address for the model)."""
    from tables import named
    wanted = dict(left)
    if not wanted:
        return []
    # a definition takes its row of symbols.txt for its name, and the
    # content's own name, dat_ and its address, where it has none
    symbols = dict(named(Path('config') / name / 'symbols.txt'))
    rows = sorted(int(line.split()[0], 16)
                  for line in (Path('config') / name / 'data.txt').read_text(encoding='utf-8').splitlines()
                  if line.startswith('0x'))
    found = []
    for index, word in enumerate(words(reference)):
        address = base + 4 * index
        if word not in wanted or any(start <= address < end for start, end in code):
            continue
        at = bisect.bisect_right(rows, address) - 1
        if at < 0:
            fail(f'{name}: no definition holds the word at 0x{address:08x}, which points at a model the version '
                 'reshaped')
        symbol = symbols.get(rows[at], f'dat_{rows[at]:08x}')
        found.append((symbol, address - rows[at], wanted[word]))
        print(f'{name}: the model at 0x{word:08x} is the version\'s at 0x{wanted[word]:08x}, apart: '
              f'{symbol} + {address - rows[at]} points at it', flush=True)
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
    absent, report, apart = [], [], {}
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
            cleared, left = reshaped(model_rows(name), image_map, reference, image)
            apart[name] = pointers(name, reference, bases[name], game + sdk, left)
            image_map.texts = {ref: ver for ref, ver in text_rows(image_map, reference, image, maps).items()
                               if not any(start & 0x1FFFFFFF <= ref < end & 0x1FFFFFFF for start, end in game + sdk)}
            image_map.texts.update(mouth_rows(reference, image, bases[name]))
            kept = kept_words(image_map, reference, game + sdk, string_fields(name), cleared)
            if name == '1st_read':
                first = image_map
            image_map.write(map_path(version, name), f'{files()[name]} of version {version}, in the reference\'s layout')
            placed = sum(length for _, _, length in image_map.runs)
            unplaced = unplaced_data(image_map, len(reference), game + sdk)
            report += [f'{name} 0x{start:08x} {end - start}' for start, end in unplaced]
            print(f'{name}: {placed / max(len(reference), 1):.4f} mapped, '
                  f'{sum(end - start for start, end in unplaced)} bytes of data unplaced, {len(image_map.fills)} fills, '
                  f'{len(image_map.points)} points, {len(image_map.ats)} ats ({kept} kept), '
                  f'{len(image_map.texts)} texts, {differing} rewritten words',
                  flush=True)
    # the rows of the images this run didn't map stay, each image's in its turn
    path = VERSIONS / version / 'unplaced.txt'
    kept = [row for row in (path.read_text(encoding='utf-8').splitlines() if path.exists() else ())
            if row and not row.startswith('#') and row.split()[0] not in names]
    order = {name: index for index, name in enumerate(images())}
    report = sorted(kept + report, key=lambda row: (order.get(row.split()[0], len(order)), int(row.split()[1], 16)))
    path.write_text(
        '# the reference\'s data that no map or fill row places: its addresses and small\n'
        '# integers take at rows, the rest reads as zeros (ENGINE.md#versions)\n'
        '# image address length\n' + ''.join(f'{row}\n' for row in report), newline='\n')
    # the rows of the images this run didn't map stay
    path = VERSIONS / version / 'models.txt'
    held = {files()[name].rsplit('/', 1)[-1]: name for name in images()}
    rows = [row for row in (path.read_text(encoding='utf-8').splitlines() if path.exists() else ())
            if row and not row.startswith('#') and held.get(row.split()[0]) not in apart]
    rows += [f'{files()[name].rsplit("/", 1)[-1]} {symbol} {offset} 0x{address:08x}'
             for name, found in apart.items() for symbol, offset, address in found]
    path.write_text(
        '# each word of the reference\'s data that points at a model the version reshaped\n'
        '# past the reference\'s room: the program\'s file, the name that holds the word, the\n'
        '# word\'s offset in it, and the model\'s address in the version\'s own image\n'
        '# (tools/versions.py, ENGINE.md#versions)\n' + ''.join(f'{row}\n' for row in sorted(rows)), newline='\n')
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
    % for the letter; and for each the version gives as NAME_US.EXT beside
    NAME.EXT, a row of the two, which every language but Japanese opens."""
    reference = {path.name.upper() for path in (Path('orig') / 'SONICADV').iterdir()}
    named = {}
    for path in (Path('orig') / version / 'SONICADV').iterdir():
        stem, dot, extension = path.name.upper().rpartition('.')
        if dot and len(stem) > 2 and stem[-2] == '_' and stem[-1] in LANGUAGES:
            named.setdefault(f'{stem[:-2]}.{extension}', set()).add(stem[-1])
    rows = [f'{name:<24} {name.rpartition(".")[0]}_%.{name.rpartition(".")[2]}'
            for name in sorted(reference) if 'E' in named.get(name, ())]
    # a file the version adds in English alone, beside the reference's that it
    # keeps for Japanese, as the US disc's EVENT_ADX_US.AFS
    english = {path.name.upper() for path in (Path('orig') / version / 'SONICADV').iterdir()}
    rows += [f'{name:<24} {name.rpartition(".")[0]}_US.{name.rpartition(".")[2]}'
             for name in sorted(reference) if f'{name.rpartition(".")[0]}_US.{name.rpartition(".")[2]}' in english]
    (VERSIONS / version / 'files.txt').write_text(
        f'# the files of SONICADV/ that the game opens by the reference\'s names, which version {version}\n'
        '# names by language: the reference\'s name, then the version\'s, with % for the\n'
        '# letter of the language, E, F, G, S or J. The game opens the version\'s file in\n'
        '# its language, else the reference\'s name, else the version\'s in English. A\n'
        '# name with no % is the version\'s in every language but Japanese\n'
        '# (ENGINE.md#versions)\n' + ''.join(f'{row}\n' for row in rows), newline='\n')


# the voices' archive, the reference's and the English one a version may add
# beside it, by the name the version gives it
VOICES = 'EVENT_ADX.AFS'
# the reference's functions whose first argument is a voice's number, which
# the game's code calls with numbers of the reference's archive
VOICE_CALLS = ('event_voice_play', 'stream_request_voice')


def afs_files(path):
    """The files an AFS archive holds, in order."""
    data = path.read_bytes()
    count = struct.unpack_from('<I', data, 4)[0]
    return [data[offset:offset + size]
            for offset, size in (struct.unpack_from('<II', data, 8 + 8 * index) for index in range(count))]


def calls(image, base, argument=4):
    """Each JSR or JMP in image, at base, as (its target, r4 at the call),
    or another argument's register in r4's place, where a short run of moves
    and arithmetic before it, and its delay slot, give either; None where
    they don't. A target a callee-saved register
    holds is the one a PC-relative load last put there in the function."""
    count = len(image) // 2
    code = struct.unpack_from(f'<{count}H', image)

    def literal(at, size):
        return struct.unpack_from('<h' if size == 2 else '<I', image, at) if 0 <= at <= len(image) - size else None

    def step(regs, index):
        op = code[index]
        top, n, m, low = op >> 12, (op >> 8) & 15, (op >> 4) & 15, op & 15
        here = base + 2 * index

        def put(value):
            regs[n] = None if value is None else value & 0xFFFFFFFF
        if top == 0xE:
            put((op & 0xFF) - 256 * (op & 0x80 != 0))
        elif top == 0x9:
            read = literal(here + 4 + (op & 0xFF) * 2 - base, 2)
            put(read and read[0])
        elif top == 0xD:
            read = literal((here & ~3) + 4 + (op & 0xFF) * 4 - base, 4)
            put(read and read[0])
        elif top == 0x6:
            value = regs.get(m)
            if low == 3 or value is None:
                put(value if low == 3 else None)
            else:
                put({0xB: -value, 0xC: value & 0xFF, 0xD: value & 0xFFFF,
                     0xE: ((value & 0xFF) ^ 0x80) - 0x80, 0xF: ((value & 0xFFFF) ^ 0x8000) - 0x8000}.get(low))
        elif top == 0x7:
            value = regs.get(n)
            put(None if value is None else value + (op & 0xFF) - 256 * (op & 0x80 != 0))
        elif top == 0x3:
            if low == 0xC and regs.get(n) is not None and regs.get(m) is not None:
                put(regs[n] + regs[m])
            elif low not in (0, 2, 3, 4, 6, 7):
                put(None)
        elif top == 0x4:
            shifts = {0x00: 1, 0x20: 1, 0x08: 2, 0x18: 8, 0x28: 16, 0x01: -1, 0x09: -2, 0x19: -8, 0x29: -16}
            value, kind = regs.get(n), op & 0xFF
            if kind in shifts:
                by = shifts[kind]
                put(None if value is None else value << by if by > 0 else value >> -by)
            elif kind not in (0x0B, 0x2B, 0x11, 0x15) and (kind & 0x0F) not in (0x6, 0x7, 0xA, 0xE):
                put(None)
        elif top == 0x5 or (top == 0x2 and low in (4, 5, 6)):
            put(None)
        elif top == 0x0 and op not in (0x0009, 0x000B, 0x0008, 0x0018, 0x0028, 0x0019, 0x0048, 0x0058) \
                and low not in (4, 5, 6):
            put(None)
        elif (top == 0x8 and n in (4, 5, 0xC, 0xD)) or (top == 0xC and n in (4, 5, 6, 7, 9, 0xA, 0xB, 0xC, 0xD, 0xE, 0xF)):
            regs[0] = None

    def ends(op):
        return op & 0xF0FF in (0x400B, 0x402B) or op == 0x000B or op >> 12 in (0xA, 0xB) or op >> 8 in (0x89, 0x8B, 0x8D, 0x8F)

    found = []
    for index, op in enumerate(code):
        if op & 0xF0FF not in (0x400B, 0x402B):
            continue
        register = (op >> 8) & 15
        start = max(0, index - 24)
        for back in range(index - 1, start, -1):
            if ends(code[back]):
                start = back + 1
                break
        regs = {}
        for at in range(start, index):
            step(regs, at)
        target = regs.get(register)
        if target is None and register >= 8:
            for back in range(start - 1, max(-1, start - 3000), -1):
                earlier = code[back]
                if earlier == 0x000B:
                    break
                if (earlier >> 8) & 15 == register and earlier >> 12 == 0xD:
                    read = literal(((base + 2 * back) & ~3) + 4 + (earlier & 0xFF) * 4 - base, 4)
                    target = read and read[0]
                    break
                if (earlier >> 8) & 15 == register and earlier >> 12 in (0x3, 0x5, 0x6, 0x7, 0x9, 0xE):
                    break
        if index + 1 < count:
            step(regs, index + 1)
        found.append((target, regs.get(argument)))
    return found


# the function an event gives a mouth its letters by, and the bytes of such
# letters: a mouth script's number each, as event_mouth_start reads them
MOUTH_CALL = 'event_talk_start'
MOUTH_LETTERS = re.compile(rb'[0-9A-Za-z]+')


def mouth_rows(reference, version, base):
    """The text rows of the letters an event's code gives its mouths: each
    string of the reference's that its calls of MOUTH_CALL pass, as the
    version's string its own call at the same place passes.

    The version moves its mouths by its own letters, for its own voices,
    and its code calls with them as often as the reference's or more. So the
    two images' calls pair in their order, a call with the version's that
    passes the same letters where one does. The version's function is the
    one most of whose calls pass letters."""
    physical = base & 0x1FFFFFFF

    def letters(image, word):
        if word is None or not address_like(word):
            return None
        at = (word & 0x1FFFFFFF) - physical
        end = image.find(0, at, at + 64) if 0 <= at < len(image) else -1
        return image[at:end] if end > at and MOUTH_LETTERS.fullmatch(image[at:end]) else None

    function = symbol(MOUTH_CALL)
    ours = [word & 0x1FFFFFFF for target, word in calls(reference, base, 5)
            if target == function and letters(reference, word)]
    if not ours:
        return {}
    passed = {}
    for target, word in calls(version, base, 5):
        if target is not None and letters(version, word):
            passed.setdefault(target, []).append(word & 0x1FFFFFFF)
    if not passed:
        return {}
    theirs = max(passed.values(), key=len)
    rows = {}
    for ref, ver in paired(ours, theirs,
                           lambda a, b: letters(reference, a) == letters(version, b), lambda a, b: True):
        rows.setdefault(ref, ver)
    return rows


def symbol(name):
    for line in (Path('config') / '1st_read' / 'symbols.txt').read_text().splitlines():
        fields = line.split()
        if len(fields) >= 2 and fields[1] == name:
            return int(fields[0], 16)
    fail(f'config/1st_read/symbols.txt: no {name}')


def paired(reference, version, same, loose):
    """The pairs of reference's and version's numbers, each in its order, that
    agree best: two numbers agree where same gives them, or where loose says
    neither number has a counterpart by content."""
    rows, columns = len(reference), len(version)
    score = [[0] * (columns + 1) for _ in range(rows + 1)]

    def worth(ours, theirs):
        return 3 if same(ours, theirs) else 1 if loose(ours, theirs) else -5
    for row in range(1, rows + 1):
        for column in range(1, columns + 1):
            score[row][column] = max(score[row - 1][column], score[row][column - 1],
                                     score[row - 1][column - 1] + worth(reference[row - 1], version[column - 1]))
    row, column, found = rows, columns, []
    while row and column:
        if score[row][column] == score[row - 1][column - 1] + worth(reference[row - 1], version[column - 1]):
            if worth(reference[row - 1], version[column - 1]) > 0:
                found.append((reference[row - 1], version[column - 1]))
            row, column = row - 1, column - 1
        elif score[row][column] == score[row - 1][column]:
            row -= 1
        else:
            column -= 1
    return found[::-1]


def make_voices(version):
    """Write versions/VERSION/voices.txt from both discs: the number in the
    version's voices' archive of each voice the reference's code names by
    its number in the reference's.

    The two archives hold the Japanese lines, in another order, and the
    version's drops some and repeats others. A number whose line the
    version's archive holds once, byte for byte, takes that file's. The
    version's code names its own numbers where the reference's names the
    reference's, so each image's calls of the voice functions, in order,
    pair the two where a line repeats, or the version changed its bytes; an
    event's pairs hold in that event alone. The version's functions are those
    whose calls, image by image, are as many as the reference's are."""
    reference = [hashlib.sha256(data).digest() for data in afs_files(Path('orig') / 'SONICADV' / VOICES)]
    theirs = [hashlib.sha256(data).digest()
              for data in afs_files(Path('orig') / version / 'SONICADV' / VOICES)]
    holders = {}
    for number, digest in enumerate(theirs):
        holders.setdefault(digest, []).append(number)
    bases = image_bases()
    found = {}
    with tempfile.TemporaryDirectory(dir='build') as scratch:
        for name in images():
            ver_path = version_file(version, name)
            if ver_path.exists():
                found[name] = (calls(decoded(Path('orig') / files()[name], scratch), bases[name]),
                               calls(decoded(ver_path, scratch), bases[name]))
    first = Config('1st_read')
    ours_calls = {symbol(name) for name in VOICE_CALLS}
    targets = {target for _, (_, them) in found.items() for target, _ in them
               if target is not None and first.base <= target < first.base + 0x01000000}
    theirs_calls = set()
    for function in ours_calls:
        wanted = [sum(target == function for target, _ in ours) for ours, _ in found.values()]
        theirs_calls.add(min(targets, key=lambda target: sum(
            abs(want - sum(called == target for called, _ in them)) for want, (_, them) in zip(wanted, found.values()))))

    def voices(listed, functions, count):
        return [voice for target, voice in listed if target in functions and voice is not None and 0 <= voice < count]
    known = {number: holders[digest][0] for number, digest in enumerate(reference)
             if len(holders.get(digest, ())) == 1}
    general, events = {}, {}
    for name, (ours, them) in found.items():
        pairs = paired(voices(ours, ours_calls, len(reference)), voices(them, theirs_calls, len(theirs)),
                       lambda a, b: reference[a] == theirs[b],
                       lambda a, b: reference[a] not in holders and theirs[b] not in reference)
        for ours_number, their_number in pairs:
            if re.fullmatch(r'ev[0-9a-f]{4}', name):
                if known.get(ours_number) != their_number:
                    events.setdefault(int(name[2:], 16), {})[ours_number] = their_number
            elif known.get(ours_number, their_number) == their_number:
                general[ours_number] = their_number
    # a number no call pairs takes the first file that holds its line
    for number, digest in enumerate(reference):
        general.setdefault(number, known.get(number, holders.get(digest, [None])[0]))
    events = {event: {number: their for number, their in pairs.items() if general[number] != their}
              for event, pairs in events.items()}
    rows = [f'voice {number} {general[number]}' for number in sorted(general) if general[number] is not None]
    rows += [f'event {event:04x} {number} {their}' for event in sorted(events)
             for number, their in sorted(events[event].items())]
    (VERSIONS / version / 'voices.txt').write_text(
        f'# the voices of {VOICES}, by the reference\'s numbers, which the game\'s code\n'
        f'# names, as version {version} numbers them (tools/versions.py voices):\n'
        '#\n'
        '#     voice REF VER          the reference\'s REF is the version\'s VER\n'
        '#     event EVENT REF VER    in event EVENT, in hex, REF is VER\n'
        '#\n'
        '# a number no row gives plays nothing (ENGINE.md#versions)\n' + ''.join(f'{row}\n' for row in rows),
        newline='\n')
    print(f'{version}: {len(rows)} voice rows, {sum(len(rows) for rows in events.values())} in events')


def normalize(version, name, source, out):
    """Write OUT, the version's image NAME from its file SOURCE in the
    reference's layout, and OUT.texts beside it, the version's strings that
    the text rows give for the reference's texts. Reads no file of the
    reference's disc."""
    bases = image_bases()
    image_map, maps = read_maps(version, name, bases)
    with tempfile.TemporaryDirectory() as scratch:
        data = decoded(Path(source), scratch)
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    found = []
    for ref, ver in sorted(image_map.texts.items()):
        text = string_at(data, image_map.base, ver)
        if text is None:
            # a mouth's letters may be one alone
            at = ver - (image_map.base & 0x1FFFFFFF)
            if 0 <= at < len(data) - 1 and data[at + 1] == 0 and MOUTH_LETTERS.fullmatch(data[at:at + 1]):
                text = data[at:at + 1]
        if text is not None:
            found.append((ref | (image_map.base & 0xE0000000), text))
    texts = Path(texts_path(out))
    temporary = Path(f'{texts}.tmp')
    temporary.write_text(''.join(f'0x{at:08x}  {text.hex()}\n' for at, text in found), newline='\n')
    os.replace(temporary, texts)
    temporary = Path(f'{out}.tmp')
    temporary.write_bytes(ended(laid_out(image_map, data, maps), image_map.base, string_fields(name)))
    os.replace(temporary, out)


def texts_path(image):
    """The table of IMAGE's texts that normalize writes beside it."""
    return f'{image}.texts'


# the bytes below a space a text holds: the game's mark of a message's
# colour or voice, \a, and white space. Not \f, 0x0c, which every pointer
# at RAM holds
TEXT_CONTROLS = b'\a\t\n\r'


def string_at(image, base, address):
    """The string of text at address in image, without its null, or None
    where the bytes there aren't one of two bytes or more."""
    at = address - (base & 0x1FFFFFFF)
    if not 0 <= at < len(image):
        return None
    end = image.find(0, at, at + 1024)
    text = image[at:end]
    if end < at + 2 or not all(byte >= 0x20 or byte in TEXT_CONTROLS for byte in text):
        return None
    return text


# the languages of a version's tables of texts, in their order: Japanese,
# English, French, Spanish and German. The PC build takes the English
LANGUAGE_ORDER = 'JEFSG'
TEXT_LANGUAGE = 'E'


def japanese(text):
    """Whether a string reads as Japanese: a byte past ASCII."""
    return max(text) >= 0x80


def translations(image, base):
    """The version's texts that its tables give in each language, as lists
    of (address of the Japanese string, address of the TEXT_LANGUAGE one),
    one list for each table, in its order.

    A table is five pointers, one for each language of LANGUAGE_ORDER, at
    strings or at data that holds them: lists of strings, lists of structs
    that point at strings, lists of those. The Japanese data and the
    English are read side by side, word for word, while both hold a pointer
    at the same places; a pair of strings counts where the Japanese one has
    a byte past ASCII and the English one doesn't."""
    physical, size = base & 0x1FFFFFFF, len(image)
    word_list = words(image)
    language = LANGUAGE_ORDER.index(TEXT_LANGUAGE)

    def target(word):
        address = word & 0x1FFFFFFF
        return address if address_like(word) and 0 <= address - physical < size else None

    seen, walked = set(), set()

    def walk(ours, theirs, depth, listed, ends):
        if (ours, theirs) in seen or depth > 3:
            return
        seen.add((ours, theirs))
        plain = 0
        for at in range(256):
            here, there = (ours - physical) // 4 + at, (theirs - physical) // 4 + at
            # past the end of the image, or into another language's data
            if max(here, there) >= len(word_list) or (at and ends.intersection((here, there))):
                return
            a, b = target(word_list[here]), target(word_list[there])
            walked.update((here, there))
            # a language may leave a line of the list empty
            if (a is None) != (b is None):
                if word_list[here] and word_list[there]:
                    return
                continue
            if a is None:
                plain += 1
                if plain > 16:
                    return
                continue
            plain = 0
            a_text, b_text = string_at(image, base, a), string_at(image, base, b)
            if a_text is not None and b_text is not None:
                if japanese(a_text) and not japanese(b_text):
                    listed.append((a, b))
            elif a_text is None and b_text is None and a != b:
                walk(a, b, depth + 1, listed, ends)

    found, strings = [], []
    for at in range(len(word_list) - 4):
        table = [target(word) for word in word_list[at:at + 5]]
        if None in table or len(set(table)) < 5:
            continue
        first, english = table[0], table[language]
        first_text, english_text = string_at(image, base, first), string_at(image, base, english)
        if first_text is not None and english_text is not None:
            if japanese(first_text) and not japanese(english_text):
                strings.append((at, first, english))
        elif first_text is None and english_text is None:
            listed = []
            walk(first, english, 0, listed, {(address - physical) // 4 for address in table})
            if listed:
                found.append(listed)
    # a table of five strings, not five in a row of one language's list
    found += [[(first, english)] for at, first, english in strings if not walked.intersection(range(at, at + 5))]
    # five copies of one table, one for each language, laid end to end, that
    # the code reaches by the language's number: a pointer at Japanese data,
    # and four more at the same place of each copy past it
    for at, word in enumerate(word_list):
        first = target(word)
        if first is None or at in walked:
            continue
        text = string_at(image, base, first)
        if text is None:
            listed_first = target(word_list[(first - physical) // 4]) if first - physical < size else None
            text = string_at(image, base, listed_first) if listed_first is not None else None
        if text is None or not japanese(text):
            continue
        for stride in range(1, 512):
            if at + 4 * stride >= len(word_list):
                break
            copies = [target(word_list[at + k * stride]) for k in range(5)]
            if None in copies or len(set(copies)) < 5:
                continue
            listed = []
            english = copies[language]
            english_text = string_at(image, base, english)
            if string_at(image, base, first) is not None and english_text is not None:
                if not japanese(english_text):
                    listed.append((first, english))
            elif english_text is None:
                walk(first, english, 0, listed, {(address - physical) // 4 for address in copies})
            if listed:
                found.append(listed)
                walked.update(at + k * stride for k in range(5))
                break
    return found


def following(image, base, address):
    """The address of the string past the one at address: past its null, on
    4, as the compilers align a string. Or None past the image."""
    at = image.find(0, address - (base & 0x1FFFFFFF))
    if at < 0 or (at + 4) & ~3 >= len(image):
        return None
    return (base & 0x1FFFFFFF) + ((at + 4) & ~3)


def text_rows(image_map, reference, version, maps):
    """The text rows: for each of the reference's texts that a pointer of
    the reference reaches, the version's string the version's pointer at the
    same place reaches, in TEXT_LANGUAGE where a table of the version's gives
    one. The pointers are the point rows' and each pair of words the map
    rows lay over each other, code's constants among them.

    A string's length is the version's: a translated text is often longer or
    shorter than the reference's, and the map lays out only as many of its
    bytes as the reference has room for. tools/data.py takes a text from
    these rows."""
    physical = image_map.base & 0x1FFFFFFF
    pairs = {}
    for ver, ref in image_map.points.items():
        pairs.setdefault(ref, {}).setdefault(ver, 0)
        pairs[ref][ver] += 1
    for ref, ver, length in image_map.runs:
        for offset in range(0, length - 3, 4):
            at, there = ref - image_map.base + offset, ver - image_map.base + offset
            if at % 4 or there % 4 or there + 4 > len(version):
                continue
            want, got = struct.unpack_from('<I', reference, at)[0], struct.unpack_from('<I', version, there)[0]
            if want != got and address_like(want) and address_like(got):
                counts = pairs.setdefault(want & 0x1FFFFFFF, {})
                counts[got & 0x1FFFFFFF] = counts.get(got & 0x1FFFFFFF, 0) + 1
    texts = {}
    for ref, counts in pairs.items():
        ver = max(counts, key=counts.get)
        if 0 <= ref - physical < image_map.size and string_at(version, image_map.base, ver) is not None:
            texts[ref] = ver
    tables = translations(version, image_map.base)
    translated = {japanese: ver for listed in tables for japanese, ver in filter(None, listed)}
    for ref, ver in list(texts.items()):
        texts[ref] = translated.get(ver, ver)
    # a Japanese string the version keeps, wherever the reference holds the
    # same bytes: the version's code reaches its tables in other ways than
    # the reference's code reaches its text
    by_text = {}
    for listed_at, listed in enumerate(tables):
        for index, entry in enumerate(listed):
            if entry:
                by_text.setdefault(string_at(version, image_map.base, entry[0]), (listed_at, index))
    starts = sorted({at + 1 for at in range(len(reference) - 1) if reference[at] == 0 and reference[at + 1]}
                    | set(range(0, len(reference), 4)))
    matched = {}
    for at in starts:
        ref = physical + at
        text = string_at(reference, image_map.base, ref)
        if text in by_text:
            listed_at, index = matched[ref] = by_text[text]
            texts[ref] = tables[listed_at][index][1]
    # a text the version reworded, between two it kept in one table: the
    # reference's strings between them take the table's in order, the first
    # half from the first and the rest from the last, where the version
    # split or joined one
    # a string of the reference's that isn't Japanese is no text a table
    # translates, as the letters an event gives a mouth to move by, which lie
    # among its lines: it keeps the string the pointers gave it, and takes no
    # line's place in a list
    def spoken(place):
        text = string_at(reference, image_map.base, place)
        return text is not None and japanese(text)

    ordered = sorted(matched.items())
    for (ref, (listed_at, index)), (next_ref, (next_listed, next_index)) in zip(ordered, ordered[1:]):
        if next_listed != listed_at or next_index - index < 2:
            continue
        between, at = [], following(reference, image_map.base, ref)
        while at is not None and at < next_ref and len(between) < 2 * (next_index - index):
            if spoken(at) or string_at(reference, image_map.base, at) is None:
                between.append(at)
            at = following(reference, image_map.base, at)
        if at != next_ref or not between:
            continue
        front = (len(between) + 1) // 2
        places = [(place, index + 1 + offset) for offset, place in enumerate(between[:front])]
        places += [(place, next_index - len(between) + front + offset)
                   for offset, place in enumerate(between[front:])]
        for place, offset in places:
            entry = tables[listed_at][offset] if index < offset < next_index else None
            if entry and place not in matched and string_at(reference, image_map.base, place) is not None:
                texts[place] = entry[1]
    # a text the version reworded at either end of a run it kept, from the
    # neighbours of the list in turn
    def spread(ref, listed_at, index, step):
        while True:
            place = (following(reference, image_map.base, ref) if step > 0
                     else preceding.get(ref))
            # past the strings that aren't Japanese, which take no line
            while (place is not None and place not in matched and not spoken(place)
                   and string_at(reference, image_map.base, place) is not None):
                place = (following(reference, image_map.base, place) if step > 0
                         else preceding.get(place))
            index += step
            if (place is None or place in matched or not 0 <= index < len(tables[listed_at])
                    or string_at(reference, image_map.base, place) is None):
                return
            matched[place] = (listed_at, index)
            texts[place] = tables[listed_at][index][1]
            ref = place

    preceding = {}
    for at in starts:
        ref = physical + at
        if string_at(reference, image_map.base, ref) is not None:
            after = following(reference, image_map.base, ref)
            if after is not None:
                preceding.setdefault(after, ref)
    # the texts the pointers paired with a table's line spread too
    by_english = {}
    for listed_at, listed in enumerate(tables):
        for index, entry in enumerate(listed):
            if entry:
                by_english.setdefault(entry[1], (listed_at, index))
    for ref, ver in texts.items():
        if ver in by_english and ref not in matched:
            matched[ref] = by_english[ver]
    for ref, (listed_at, index) in sorted(matched.items()):
        spread(ref, listed_at, index, -1)
        spread(ref, listed_at, index, 1)
    # where the reference holds a text
    return {ref: ver for ref, ver in texts.items() if string_at(reference, image_map.base, ref) is not None}


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == 'map':
        make_maps(sys.argv[2], sys.argv[3:])
        if len(sys.argv) == 3:
            make_files(sys.argv[2])
            make_voices(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == 'files':
        make_files(sys.argv[2])
    elif len(sys.argv) == 3 and sys.argv[1] == 'voices':
        make_voices(sys.argv[2])
    elif len(sys.argv) == 6 and sys.argv[1] == 'normalize':
        normalize(*sys.argv[2:])
    elif len(sys.argv) == 3 and sys.argv[1] == 'images':
        print(' '.join(name for name in images() if map_path(sys.argv[2], name).exists()))
    else:
        fail('usage: versions.py map VERSION [IMAGE...] | files VERSION | voices VERSION | normalize VERSION IMAGE VERSION_IMAGE OUT | images VERSION')


if __name__ == '__main__':
    main()
