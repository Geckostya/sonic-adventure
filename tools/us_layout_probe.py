"""Infer candidate US placements, relink with SHC, compare bytes without masks.

Run from the repository root on a prepared us_match checkout. US_OUT names
the directory with 1st_read.commands; US_SHC and US_EXTRA select the compiler
defaults. Give a function table from us_funcs.py and a new scratch directory
under build/. The original supplies address hypotheses and comparison
bytes, not linker input bytes. Check the resulting objects.jsonl for
cross-object conflicts with us_layout.py before using any placement.
"""
import argparse
import csv
import os
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import json

import link

from shc_object import definitions, references, section_table
from us_funcs import US_LO
import us_match as matcher
from us_verify import binaries, checked_original

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('table', type=Path)
parser.add_argument('scratch', type=Path)
parser.add_argument('--replay', type=Path, help='recompile and relink a consistent manifest without reading the original')
parser.add_argument('--source', action='append', help='probe only these sources')
args = parser.parse_args()
root = args.scratch
try:
    root = root.resolve().relative_to(Path.cwd().resolve())
    under = root.relative_to('build')
    if not under.parts:
        raise ValueError()
except ValueError:
    parser.error('scratch must be a new directory under build/')
root.mkdir(parents=True, exist_ok=False)
os.environ['US_SCRATCH'] = root.as_posix()

cmds = matcher.load_commands('1st_read')


def link_object(obj, starts, bindings, output_path):
    output_path.parent.mkdir(parents=True, exist_ok=True)
    seed = link.define(output_path.with_name('sym_' + output_path.stem + '.src'),
                       sorted((address, name) for name, address in bindings.items()), [])
    return link.place([obj, seed], sorted((address, [sec]) for sec, address in starts.items()),
                      output_path)


def linked_sections(written, placements, stored):
    """Read linker bytes and reject writes outside declared stored sections."""
    consumed = 0
    result = {}
    for sec in stored:
        start, size = placements[sec]
        buf = bytearray(size)
        for i in range(size):
            address = start + i
            if address in written:
                consumed += 1
                buf[i] = written[address]
        result[sec] = bytes(buf)
    if consumed != len(written):
        raise ValueError('link wrote outside the stored sections')
    return result


def replay(manifest):
    from us_layout import conflicts
    objects = [json.loads(line) for line in manifest.read_text(encoding='utf-8').splitlines()
               if line.strip()]
    if not objects:
        raise ValueError('empty manifest')
    problems = conflicts(objects)
    if problems:
        raise ValueError(problems[0][0])
    seen = 0
    for entry in objects:
        source = entry['source']
        if args.source and source not in args.source:
            continue
        obj, message = matcher.compile_us(source, cmds[source])
        if obj is None:
            raise ValueError(f'{source}: {message}')
        declared = section_table(obj)
        placements = entry['sections']
        starts = {}
        if set(declared) != set(placements):
            raise ValueError(f'{source}: section names changed')
        for sec, (start, size) in placements.items():
            length, align, _ = declared[sec]
            if size != length or start % align:
                raise ValueError(f'{source}:{sec}: size or alignment changed')
            starts[sec] = start
        if set(entry['imports']) != references(obj):
            raise ValueError(f'{source}: imports changed')
        exports = {name: (offset if sec is None else starts[list(declared)[sec]] + offset)
                   for name, (sec, offset) in definitions(obj).items()}
        if exports != entry['exports']:
            raise ValueError(f'{source}: exports changed')
        if set(entry['stored']) != {sec for sec in declared if not sec.startswith('B')}:
            raise ValueError(f'{source}: stored section inventory changed')
        out = root / 'linked' / Path(source).with_suffix('.bin')
        written = link_object(obj, starts, {name[1:]: addr for name, addr in entry['imports'].items()}, out)
        for sec, data in linked_sections(written, placements, entry['stored']).items():
            if sha256(data).hexdigest() != entry['stored'][sec]:
                raise ValueError(f'{source}:{sec}: digest changed')
            out.with_suffix('.' + sec + '.bin').write_bytes(data)
            seen += len(data)
    return seen


if args.replay is not None:
    print(f'Replayed {replay(args.replay)} verified bytes without reading the original')
    raise SystemExit(0)

ref = checked_original(Path('orig/us/1ST_READ.BIN'), binaries()[0]['1ST_READ.BIN'])
orig_sha = sha256(ref).hexdigest()
# rand's verified entry and the callee addresses proven by the initial actual US links.
anchors = {'rand': 0x8c10d334, '_rnext': 0x8c5fbb08, '_divls': 0x8c10ca5c}
rows = defaultdict(list)
for source, name, jp, size, us, us_size, status in csv.reader(args.table.read_text().splitlines(), delimiter='\t'):
    rows[source].append((name, int(jp, 16), int(size), int(us, 16), int(us_size), status))

def matching_layout(rows):
    offset = rows[0][3] - rows[0][1]
    return all(t - j == offset and n == m and status.startswith('MATCH')
               for _, j, n, t, m, status in rows)

def try_one(source, rows):
    start = rows[0][3]
    obj, message = matcher.compile_us(source, cmds[source])
    if obj is None:
        return 'compile failed'
    sections = section_table(obj)
    if 'P' not in sections:
        return 'not a multi-section object'
    size, align, is_code = sections['P']
    if not is_code or not size or start % align or not (US_LO <= start < start+size <= US_LO+len(ref)):
        return 'invalid placement'
    if sum(row[2] for row in rows) != size:
        return 'section length changed'
    names = sorted(references(obj))
    if any(not name.startswith('_') for name in names):
        return 'unknown symbol spelling'
    if any(length >= 0x100000 for sec,(length,_,_) in sections.items() if sec != 'P'):
        return 'probe separation too small'
    outfile = root/'linked'/Path(source).with_suffix('.bin')
    outfile.parent.mkdir(parents=True, exist_ok=True)
    fake_starts = {sec: 0x8d000000+(i<<20) for i,sec in enumerate(sections) if sec!='P'}
    placeholders = {name[1:]: 0x8f000000+4*i for i,name in enumerate(names)}
    inputs = [(address,name) for name,address in placeholders.items()]
    marker = link.define(outfile.with_name('tmp_' + outfile.stem + '.src'), inputs, []) if inputs else None
    probe_objs = [obj]+([marker] if marker else [])
    layout = [(start,['P'])]+[(address,[sec]) for sec,address in fake_starts.items()]
    positions = link.place(probe_objs,layout,outfile.with_name('tmp_' + outfile.stem))
    symbols = {address:name for name,address in placeholders.items()}
    bindings = {}
    real_starts = {'P':start}
    # P usually points into C/D, and those sections can in turn carry
    # relocations that are absent from P. Iterate only over known sections.
    visited = set()
    while set(real_starts) - visited:
        for section in sorted(set(real_starts) - visited):
            visited.add(section)
            if section.startswith('B'):
                continue
            here = real_starts[section]
            linked_at = start if section == 'P' else fake_starts[section]
            length = sections[section][0]
            if not US_LO <= here <= here + length <= US_LO + len(ref):
                return f'stored section outside the executable: {section}'
            for i in range((-linked_at) % 4, length - 3, 4):
                value = int.from_bytes(bytes(positions.get(linked_at+i+j, 0)
                                             for j in range(4)), 'little')
                where = here - US_LO + i
                actual = int.from_bytes(ref[where:where+4], 'little')
                name = symbols.get(value)
                if name is not None:
                    if actual >> 24 != 0x8c or bindings.setdefault(name, actual) != actual:
                        return f'unsupported or conflicting relocation: {name}'
                    continue
                for sec, fake in fake_starts.items():
                    if fake <= value < fake + sections[sec][0]:
                        inferred = actual - (value - fake)
                        if (inferred >> 24 != 0x8c or inferred % sections[sec][1]
                                or real_starts.setdefault(sec, inferred) != inferred):
                            return f'unsupported or conflicting section relocation: {sec}'
    missing = sorted(set(sections)-set(real_starts))
    if missing:
        return 'unplaced sections: '+','.join(missing)
    if set(bindings)!=set(placeholders):
        return 'not all references are 32-bit absolute relocations'
    if any(anchors.get(name,address)!=address for name,address in bindings.items()):
        return 'contradicts a verified binding'
    mappings = sorted((address,name) for name,address in bindings.items())
    seed = link.define(outfile.with_name('sym_' + outfile.stem + '.src'),mappings,[]) if mappings else None
    layout = sorted((address,[sec]) for sec,address in real_starts.items())
    output = link.place([obj]+([seed] if seed else []),layout,outfile)
    held = []
    for sec,address in real_starts.items():
        length=sections[sec][0]
        if sec.startswith('B'):
            if any(a in output for a in range(address,address+length)):
                return 'unexpected output in bss'
            continue
        if not US_LO<=address<address+length<=US_LO+len(ref):
            return 'stored section outside the executable'
        data=bytes(output.get(a,0) for a in range(address,address+length))
        if data!=ref[address-US_LO:address-US_LO+length]:
            return f'raw byte difference in {sec}'
        held.append((sec,address,length,data))
    if len(output) != sum(sum(a in output for a in range(address,address+length)) for sec,address,length,_ in held):
        return 'unexpected section output'
    exports = {name: (rel if sec is None else real_starts[list(sections)[sec]]+rel) for name,(sec,rel) in definitions(obj).items()}
    with (root/'objects.jsonl').open('a', encoding='utf-8') as stream:
        stream.write(json.dumps(dict(source=source, sections={sec:[address,sections[sec][0]] for sec,address in real_starts.items()}, exports=exports, imports={'_'+name:address for address,name in mappings}, stored={sec:sha256(data).hexdigest() for sec,_,_,data in held}))+'\n')
    span = next(data for sec,_,_,data in held if sec=='P')
    for sec,address,length,data in held:
        if sec!='P':
            outfile.with_suffix('.'+sec+'.bin').write_bytes(data)
    print('sections',source,[(sec,hex(address),length) for sec,address,length,_ in held],flush=True)
    outfile.write_bytes(span)
    return (start, size, mappings, sha256(span).hexdigest(), outfile.as_posix())

priority = ('src/system/shuffle.c', 'sdk/runtime/rand.c', 'sdk/runtime/_rnd.c', 'sdk/runtime/_mvsto2b.c')
ordered = [s for s in priority if s in rows]
ordered += [source for source, match in sorted(rows.items())
            if source not in ordered and matching_layout(match)]
with (root/'proven.tsv').open('w', newline='') as log:
    writer = csv.writer(log, delimiter='\t', lineterminator='\n')
    writer.writerow(['source','address','length','bindings','sha256','fragment'])
    for s in args.source or ordered:
        if s not in cmds or s not in rows or matcher.per_source().get(s, {}).get('parts'):
            continue
        try:
            result = try_one(s, rows[s])
        except (SystemExit, ValueError) as e:
            result = f'link failed: {e}'
        print(s, result if isinstance(result,str) else f'{result[1]} exact bytes', flush=True)
        if not isinstance(result, str):
            start,size,mappings,digest,path = result
            writer.writerow([s,hex(start),size,','.join(f'{name}={address:#x}' for address,name in mappings),digest,path])
            log.flush()
(root/'reference.sha256').write_text(orig_sha+'\n')
