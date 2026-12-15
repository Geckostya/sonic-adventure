"""Rank small differences without recompiling. Use the same US_OUT and
US_TABLE as tools/us_funcs.py table 1st_read. Only compare equal lengths.
An exact row concerns the linked probe at the reported location only.
"""

import os
from collections import Counter, defaultdict
from pathlib import Path

from link import srecords
from us_funcs import US_LO
from us_match import image_file, masked, per_source


def report(folder, table, limit=3):
    us = image_file('1st_read').read_bytes()
    groups = defaultdict(list)
    for line in table.read_text().splitlines():
        source, name, start, size, target, length, status = line.split('\t')
        groups[source].append((name, int(start, 16), int(size), int(target, 16), int(length), status))
    counts = Counter()
    gaps = []
    for source, rows in groups.items():
        path = folder / 'link' / Path(source).with_suffix('.mot')
        # The probe overwrites the first part's object with the last one.
        if per_source().get(source, {}).get('parts') or not path.exists():
            counts['unavailable'] += len(rows)
            continue
        written = srecords(path)
        base = min(r[1] for r in rows)
        end = max(r[1] + r[2] for r in rows)
        low = min(r[3] for r in rows)
        high = max(r[3] + max(r[2], r[4]) for r in rows)
        data = bytes(written.get(i, 0) for i in range(base, end))
        ours = masked(data, base, base, end)
        theirs = masked(us[low-US_LO:high-US_LO], low, low, high)
        for name, start, size, target, length, status in rows:
            if size != length or not size:
                counts['length'] += 1
                continue
            i = (start - base) // 2
            j = (target - low) // 2
            a = ours[i:i + size // 2]
            b = theirs[j:j + size // 2]
            if len(a) != len(b) or (a == b) != status.startswith('MATCH'):
                counts['inconsistent'] += 1
                continue
            if a == b:
                raw = data[start-base:start-base+size]
                ref = us[target-US_LO:target-US_LO+size]
                counts['exact' if raw == ref else 'masked only'] += 1
                continue
            counts['diff'] += 1
            changes = [f'+{2*k:04x} {x:04x}>{y:04x}'
                       for k, (x, y) in enumerate(zip(a, b)) if x != y]
            if len(changes) <= limit:
                gaps.append((len(changes), -size, source, name, changes))
    print(dict(counts))
    for _, size, source, name, changes in sorted(gaps):
        print(source, name, -size, *changes)


if __name__ == '__main__':
    report(Path(os.getenv('US_OUT', 'build/us/funcs')),
           Path(os.getenv('US_TABLE', 'build/us/funcs.tsv')))
