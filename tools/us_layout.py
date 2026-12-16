"""Check a partial 1ST_READ object layout; never fill unowned bytes.

Each JSONL object records source, sections (name: [address, size]), stored
(name: digest for initialized sections), imports and exports (symbol:
address). Initialized bytes have already been linked and verified by the
producer; this step checks placement and symbol consistency across objects.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path


def owner(obj):
    """Two independently compiled parts of one source have distinct ownership."""
    part = obj.get('part')
    if 'variant' in obj:
        return f"{obj['source']} ({obj['variant']})"
    if 'function_range' in obj:
        first, last = obj['function_range']
        return f"{obj['source']} ({first} through {last})"
    if part is None:
        return obj['source']
    if type(part) is not int or part < 1:
        raise ValueError(f"{obj['source']}: invalid part number")
    return f"{obj['source']} (part {part})"


def conflicts(objects):
    """Return conflicts and the sources each involves, including BSS."""
    sections, symbols, owners = [], defaultdict(lambda: defaultdict(set)), {}
    for obj in objects:
        source = owner(obj)
        if source in owners:
            raise ValueError(f'duplicate object: {source}')
        owners[source] = obj
        for name, (start, size) in obj['sections'].items():
            if not 0 <= start <= 0xffffffff or not 0 <= size <= 0x100000000 - start:
                raise ValueError(f'{source}: invalid {name} extent')
            if size:
                sections.append((start, start + size, source, name))
        for role in ('imports', 'exports'):
            for name, address in obj[role].items():
                if not 0 <= address <= 0xffffffff:
                    raise ValueError(f'{source}: invalid address for {name}')
                symbols[name][address].add(source)
    found, active = [], []
    for start, end, source, name in sorted(sections):
        active = [entry for entry in active if entry[0] > start]
        for previous_end, previous_source, previous_name in active:
            found.append((f'{start:#x}: {previous_source}:{previous_name} overlaps {source}:{name}',
                          {previous_source, source}))
        active.append((end, source, name))
    for name, matches in sorted(symbols.items()):
        if len(matches) > 1:
            locations = ', '.join(f'{address:#x}' for address in sorted(matches))
            found.append((f'{name}: contradictory bindings at {locations}',
                          set().union(*matches.values())))
    exports = defaultdict(set)
    for obj in objects:
        for name in obj['exports']:
            exports[name].add(owner(obj))
    for name, sources in sorted(exports.items()):
        if len(sources) > 1:
            found.append((f'{name}: multiply defined', sources))
    return found


def stored_spans(obj):
    """Yield verified fragments without crediting their section's unchecked bytes."""
    complete = obj['stored']
    for section, digest in complete.items():
        start, size = obj['sections'][section]
        yield section, start, size, digest
    for section, rows in obj.get('fragments', {}).items():
        if section in complete or not rows:
            raise ValueError(f"{obj['source']}:{section}: redundant or empty fragments")
        start, length = obj['sections'][section]
        end = 0
        for offset, size, digest in rows:
            if not end <= offset < offset + size <= length:
                raise ValueError(f"{obj['source']}:{section}: fragment outside section or overlapping")
            yield section, start + offset, size, digest
            end = offset + size


def coverage(objects, base, end):
    """Return stored ranges and unowned intervals in the requested image."""
    if end <= base:
        raise ValueError('invalid image extent')
    spans = []
    for obj in objects:
        for section, start, size, _ in stored_spans(obj):
            if not size or not base <= start < start + size <= end:
                raise ValueError(f"{obj['source']}:{section}: invalid stored span")
            spans.append((start, start + size, owner(obj), section))
    spans.sort()
    at, holes = base, []
    for start, stop, source, section in spans:
        if start < at:
            raise ValueError(f'{source}:{section}: overlapping stored span')
        if start > at:
            holes.append((at, start))
        at = stop
    if at < end:
        holes.append((at, end))
    return spans, holes


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('manifest', type=Path)
    p.add_argument('--base', required=True, type=lambda s: int(s, 0))
    p.add_argument('--end', required=True, type=lambda s: int(s, 0))
    p.add_argument('--consistent', type=Path, help='save only objects not implicated in a conflict')
    args = p.parse_args()
    objects = [json.loads(line) for line in args.manifest.read_text(encoding='utf-8').splitlines()
               if line.strip()]
    problems = conflicts(objects)
    for description, _ in problems:
        print(description)
    if args.consistent is None and problems:
        return 1
    excluded = set().union(*(sources for _, sources in problems))
    selected = [obj for obj in objects if owner(obj) not in excluded]
    spans, holes = coverage(selected, args.base, args.end)
    print(f'{len(selected)}/{len(objects)} consistent objects; {len(spans)} stored ranges; '
          f'{sum(stop-start for start, stop, _, _ in spans)} bytes; {len(holes)} uncovered ranges')
    if holes:
        print(f'first uncovered at {holes[0][0]:#x}')
    if args.consistent is not None:
        with args.consistent.open('x', encoding='utf-8') as stream:
            for obj in selected:
                print(json.dumps(obj, sort_keys=True), file=stream)
    # A partial layout must not pass as a complete one.
    return 1 if holes else 0


if __name__ == '__main__':
    raise SystemExit(main())
