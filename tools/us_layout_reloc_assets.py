"""Validate derived pointer translations inside rebuilt initialized assets."""
from bisect import bisect_right
from hashlib import sha256

from us_layout_data import ASSET_NAME, BASE, IMAGE_SIZE


def relocated_spans(placements, loaded, rows):
    lookup = []
    for row in placements:
        jp_start = int(row["asset"][2:-4], 16) + row["offset"]
        lookup.append((jp_start, jp_start + row["size"], row["address"] - jp_start))
    lookup.sort()
    starts = [lo for lo, _, _ in lookup]
    if any(b > c for (_, b, _), (c, _, _) in zip(lookup, lookup[1:])):
        raise ValueError("ambiguous source asset ranges")
    occupied = sorted((r["address"], r["address"] + r["size"]) for r in placements)
    result = []
    previous_end = BASE
    for r in rows:
        name, offset, at, size = (r[k] for k in ("asset", "offset", "address", "size"))
        if not ASSET_NAME.fullmatch(name) or name not in loaded:
            raise ValueError(f"unknown bridge asset {name}")
        if offset < 0 or not 0 < size <= 256 or not previous_end <= at < at + size <= BASE + IMAGE_SIZE:
            raise ValueError(f"invalid bridge {r}")
        previous_end = at + size
        if any(lo < at + size and at < hi for lo, hi in occupied):
            raise ValueError(f"bridge overlaps existing verified bytes: {at:#x}")
        begin, end = offset & ~3, (offset + size + 3) & ~3
        buf = bytearray(loaded[name][begin:end])
        if len(buf) != end - begin:
            raise ValueError(f"bridge exceeds {name}")
        sites = r["sites"]
        if not sites or sorted(set(sites)) != sites:
            raise ValueError(f"unordered or empty relocation sites: {r}")
        for pos in sites:
            if pos % 4 or not begin <= pos < end:
                raise ValueError(f"bad bridge relocation offset: {name}+{pos:#x}")
            i = pos - begin
            old = int.from_bytes(buf[i:i+4], "little")
            index = bisect_right(starts, old) - 1
            if index < 0 or not lookup[index][0] <= old < lookup[index][1]:
                raise ValueError(f"no verified address translation for {old:#x}")
            buf[i:i+4] = (old + lookup[index][2]).to_bytes(4, "little")
        data = bytes(buf[offset-begin:offset-begin+size])
        if sha256(data).hexdigest() != r["sha256"]:
            raise ValueError(f"relocated asset digest changed at {at:#x}")
        result.append((at, data))
    return result

