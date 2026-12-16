"""Build a sparse SHC object from verified, rebuilt JP assets."""
from pathlib import Path
from hashlib import sha256
import json
from us_layout_start import assemble
from us_layout_data import verify
from us_layout_reloc_assets import relocated_spans


def data_directives(data, address):
    lead = min((-address) % 4, len(data))
    for byte in data[:lead]:
        yield f"        .DATA.B H'{byte:02x}"
    data = data[lead:]
    end = len(data) & ~3
    for off in range(0, end, 64):
        words = [int.from_bytes(data[i:i+4], 'little') for i in range(off, min(end, off+64), 4)]
        yield '        .DATA.L ' + ','.join(f"H'{n:08x}" for n in words)
    for byte in data[end:]:
        yield f"        .DATA.B H'{byte:02x}"


def materialize(root, manifest, protected, bridges=None):
    assets = Path('build/1st_read/gen/1st_read')
    spans = json.loads(Path(manifest).read_text())
    verify(spans, assets)
    cached = {n: (assets / n).read_bytes() for n in {s['asset'] for s in spans}}
    protected = sorted(protected)
    # An SHC section starts on four bytes. Never reserve across the actual
    # extents of any already selected code or generated data section.
    boundaries = [(a & ~3, (b + 3) & ~3) for a,b in protected]
    candidates = []
    for span in spans:
        start, size, offset = (span[k] for k in ('address', 'size', 'offset'))
        candidates.append((start, cached[span['asset']][offset:offset+size]))
    if bridges is not None:
        candidates.extend(relocated_spans(spans, cached, json.loads(Path(bridges).read_text())))
    intervals = []
    for a, data in sorted(candidates):
        b = a + len(data)
        slices = [(a, b)]
        for c, d in boundaries:
            if d <= a:
                continue
            if c >= b:
                break
            slices = [r for l, h in slices for r in ((l, min(h, c)), (max(l, d), h)) if r[0] < r[1]]
        intervals.extend((lo, data[lo-a:hi-a]) for lo, hi in slices)
    if not intervals: raise ValueError('no usable asset ranges')
    sections, resolved, lines = [],[],[]
    at = -1
    for addr,data in intervals:
        if (at < 0 or addr-at > 0x20000
                or any(c < addr and at < d for c,d in boundaries)):
            start=addr&~3
            name=f'AS{len(sections):04X}'
            lines.append(f'        .SECTION {name},DATA,ALIGN=4')
            sections.append((start,name))
            at=start
        if at < addr:
            lines.append(f'        .RES.B {addr-at}')
        if at > addr:raise ValueError((hex(addr),hex(at)))
        lines.extend(data_directives(data, addr))
        resolved.append((addr,len(data),sha256(data).hexdigest()))
        at=addr+len(data)
    lines.append('        .END')
    asm=root/'jpasset.src'
    asm.write_bytes(('\n'.join(lines)+'\n').encode())
    return assemble(asm), sections, resolved
