"""Check the stored Dreamcast binaries, including PRS compression, without masks.

python -B tools/us_verify.py --disc ../sonic-adventure/orig/us --inputs
python -B tools/us_verify.py --disc ../sonic-adventure/orig/us --build build/us/disc
python -B tools/us_verify.py --main build/us/disc/1ST_READ.BIN

The four JP aliases are absent from the PC port's maps. Two are distinct
US programs. Only the other two may share a build result.
"""

import argparse
import hashlib
from pathlib import Path

import images


def binaries():
    sums = {}
    for name in ('SHA256SUMS', 'events.sha256'):
        for line in (Path('versions/us') / name).read_text().splitlines():
            digest, path = line.split()
            key = Path(path).relative_to('orig/us').as_posix()
            if key in sums:
                raise ValueError(f'duplicate: {key}')
            sums[key] = digest
    files = images.files()
    names = [files[i] for i in images.binaries() if i not in ('loader', 'ev0134')]
    aliases = {}
    for alias, event in images.EVENT_ALIASES.items():
        src, dst = (f'SONICADV/{x}.PRS' for x in (alias, event))
        if sums[src] == sums[dst]:
            aliases[src] = dst
        else:
            names.append(src)
    if len(set(names)) != 247 or len(aliases) != 2:
        raise ValueError('unexpected US binary inventory')
    return {n: sums[n] for n in names}, aliases


def checked_original(original, digest):
    data = original.read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f'wrong US original: {original}')
    return data


def verify_main(disc, output):
    """Compare the complete executable, not a probe or a masked function table."""
    expected, _ = binaries()
    name = '1ST_READ.BIN'
    original = disc / name
    reference = checked_original(original, expected[name])
    if not output.is_file():
        print(f'US {name}: no build at {output}')
        return False
    if output.samefile(original):
        raise ValueError(f'output is the original: {output}')
    candidate = output.read_bytes()
    if candidate != reference:
        first = next((i for i, (a, b) in enumerate(zip(candidate, reference)) if a != b),
                     min(len(candidate), len(reference)))
        print(f'US {name}: first difference at file offset {first:#x}; '
              f'{len(candidate)} built bytes, {len(reference)} original bytes')
        return False
    print(f'US {name}: all {len(reference)} bytes match')
    return True


def verify(disc, build):
    expected, aliases = binaries()
    missing, different = [], []
    for name, digest in expected.items():
        original = disc / name
        data = checked_original(original, digest)
        if build is None:
            continue
        output = build / name
        if not output.is_file():
            missing.append(name)
        elif output.samefile(original):
            raise ValueError(f'output is the original: {output}')
        elif output.read_bytes() != data:
            different.append(name)
    for alias, name in aliases.items():
        if (disc / alias).read_bytes() != (disc / name).read_bytes():
            raise ValueError(f'wrong US alias: {alias}')
    print(f'US originals: {len(expected)} binaries and {len(aliases)} aliases verified')
    if build is not None:
        good = len(expected) - len(missing) - len(different)
        print(f'US byte-identical: {good}/{len(expected)}, missing {len(missing)}, different {len(different)}')
        for name in different:
            print(f'differs: {name}')
    return not (missing or different)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--disc', type=Path, default=Path('orig/us'))
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--inputs', action='store_true')
    mode.add_argument('--build', type=Path)
    mode.add_argument('--main', type=Path, metavar='FILE', help='verify only the complete US 1ST_READ.BIN')
    args = parser.parse_args()
    ok = verify_main(args.disc, args.main) if args.main is not None else verify(args.disc, args.build)
    raise SystemExit(0 if ok else 1)
