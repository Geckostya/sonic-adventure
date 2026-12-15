"""Locate exact US spans in existing rebuilt JP initialized-data assets.

Discovery reads the reference to locate and check spans; replay reads only
the previously rebuilt JP .bin inputs and a text placement manifest.
It proves byte content at those placements, not US link or symbol ownership.
"""
import argparse
from collections import defaultdict
from hashlib import sha256
import json
from pathlib import Path
import re

from us_verify import binaries, checked_original

BASE = 0x8c010000
IMAGE_SIZE = 6735488
WINDOW = 64
KEY = 16
ASSET_NAME = re.compile(r'd_8c[0-9a-f]{6}\.bin\Z')


def locate(assets, original):
    anchors = defaultdict(list)
    for name, data in assets.items():
        for off in range(0, len(data) - WINDOW + 1, WINDOW):
            window = data[off:off + WINDOW]
            if len(set(window)) >= 8:
                anchors[window[:KEY]].append((name, off, window))
    # Tiled textures can repeat the same prefix many times; such anchors
    # disproportionately cost time and rarely give unique placements.
    anchors = {key: rows for key, rows in anchors.items() if len(rows) <= 8}
    found = {}
    for off in range(0, len(original) - WINDOW + 1, 4):
        group = anchors.get(original[off:off + KEY])
        if not group:
            continue
        window = original[off:off + WINDOW]
        for name, i, source_window in group:
            if window == source_window:
                key = name, i
                found[key] = None if key in found else off

    bands = defaultdict(list)
    for (name, off), target in sorted(found.items()):
        if target is None:
            continue
        segments = bands[name, target - off]
        if segments and off <= segments[-1][1]:
            segments[-1][1] = off + WINDOW
        else:
            segments.append([off, off + WINDOW])

    spans = []
    for (name, shift), bands_for_source in sorted(bands.items()):
        data = assets[name]
        for start, stop in bands_for_source:
            while start > max(0, -shift) and data[start - 1] == original[start + shift - 1]:
                start -= 1
            end = min(len(data), len(original) - shift)
            while stop < end and data[stop] == original[stop + shift]:
                stop += 1
            if stop - start >= 128:
                spans.append((start + shift, stop + shift, name, start))

    # Unique anchors sometimes lead to identical expanded spans; deduplicate.
    # Discard both sides of overlaps rather than picking an owner by chance.
    spans = sorted(set(spans))
    conflicted, active = set(), []
    for i, (start, stop, _, _) in enumerate(spans):
        active = [(e, j) for e, j in active if e > start]
        if active:
            conflicted.add(i)
            conflicted.update(j for _, j in active)
        active.append((stop, i))
    result = []
    for i, (start, stop, name, offset) in enumerate(spans):
        if i in conflicted:
            continue
        got = assets[name][offset:offset + stop - start]
        if got != original[start:stop]:
            raise ValueError('inexact discovered span')
        result.append(dict(asset=name, offset=offset, address=BASE + start,
                           size=stop - start, sha256=sha256(got).hexdigest()))
    return result


def verify(spans, folder, output=None):
    assets = {}
    if not spans:
        raise ValueError('empty data layout')
    previous_end = BASE
    total = 0
    for span in spans:
        name, offset, start, size = (span[k] for k in ('asset', 'offset', 'address', 'size'))
        if (not ASSET_NAME.fullmatch(name) or offset < 0 or size < 128
                or not previous_end <= start < start + size <= BASE + IMAGE_SIZE):
            raise ValueError(f'invalid or overlapping span: {span}')
        if name not in assets:
            assets[name] = (folder / name).read_bytes()
        data = assets[name][offset:offset + size]
        if len(data) != size or sha256(data).hexdigest() != span['sha256']:
            raise ValueError(f'digest changed: {name}+{offset:#x}')
        previous_end = start + size
        total += size
    if output is not None:
        output.mkdir(parents=True, exist_ok=False)
        for span in spans:
            name, offset, start, size = (span[k] for k in ('asset', 'offset', 'address', 'size'))
            (output / f'{start:08x}.bin').write_bytes(assets[name][offset:offset + size])
    return total


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('manifest', type=Path)
    p.add_argument('--assets', type=Path, default=Path('build/1st_read/gen/1st_read'))
    p.add_argument('--replay', action='store_true')
    p.add_argument('--output', type=Path, help='new directory for verified fragments (replay only)')
    args = p.parse_args()
    if args.replay:
        spans = json.loads(args.manifest.read_text())
        print(f'Replayed {verify(spans, args.assets, args.output)} exact bytes in {len(spans)} spans, no US ROM read')
    else:
        if args.output is not None:
            p.error('--output requires --replay')
        original = checked_original(Path('orig/us/1ST_READ.BIN'), binaries()[0]['1ST_READ.BIN'])
        assets = {p.name: p.read_bytes() for p in sorted(args.assets.glob('*.bin'))
                  if ASSET_NAME.fullmatch(p.name)}
        spans = locate(assets, original)
        total = verify(spans, args.assets)
        with args.manifest.open('x', encoding='utf-8') as out:
            out.write('[\n')
            out.write(',\n'.join('  ' + json.dumps(span, separators=(',', ': ')) for span in spans))
            out.write('\n]\n')
        print(f'{total} exact initialized bytes in {len(spans)} spans from {len({s["asset"] for s in spans})} assets')


if __name__ == '__main__':
    main()
