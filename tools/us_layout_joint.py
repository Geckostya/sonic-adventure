"""Recompile and jointly link verified US code/model groups without the US ROM."""
import argparse
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import sys

import link
from shc_object import SECTIONS, definitions, records, references, section_table
from us_layout import conflicts, owner as object_owner, stored_spans
from us_layout_asset_object import materialize
from us_layout_models import place_split
import us_layout_joint_start as boot


def write_json(path, doc):
    with path.open('x', encoding='utf-8') as f:
        json.dump(doc, f, indent=2, sort_keys=True)
        f.write('\n')


def renamed_string(rec, at, replacement):
    end = at + 1 + rec[at]
    if end >= len(rec) or len(replacement) > 255:
        raise ValueError('invalid SHC name field')
    body = rec[2:at] + bytes((len(replacement),)) + replacement + rec[end:-1]
    result = bytes((rec[0], len(body) + 3)) + body
    return result + bytes(((255 - sum(result)) & 0xff,))


def rename_object(src, dst, prefix):
    """Give sections and units unique names; relocations still use ordinal IDs."""
    rename = {name: f'{prefix}{i:X}' for i, name in enumerate(section_table(src))}
    remaining = set(rename)
    units, out = {}, []
    for _, rec in records(src):
        # The header and module records repeat the file's unqualified unit
        # name. LNK silently drops a later unit of the same name even when
        # its sections differ, e.g. collision/draw.c versus draw/draw.c.
        if rec[0] in (0x84, 0x86):
            at = 30 if rec[0] == 0x84 else 9
            if len(rec) <= at:
                raise ValueError(f'{src}: truncated SHC unit name')
            units[rec[0]] = rec[at+1:at+1+rec[at]]
            out.append(renamed_string(rec, at, prefix.encode('ascii')))
            continue
        if rec[0] & 0x7f != SECTIONS:
            out.append(rec)
            continue
        # LNK expects one completed section-record run per table entry.
        old_len = rec[18]
        if rec[0] != 0x80 | SECTIONS or len(rec) != old_len + 20:
            raise ValueError(f'{src}: unsupported section record')
        name = rec[19:-1].decode('ascii')
        if name not in remaining:
            raise ValueError(f'{src}: unexpected or repeated section {name}')
        remaining.remove(name)
        out.append(renamed_string(rec, 18, rename[name].encode('ascii')))
    if remaining or (units and (len(units) != 2 or len(set(units.values())) != 1)):
        raise ValueError(f'{src}: inconsistent unit or section metadata')
    dst.write_bytes(b''.join(out))
    if (list(section_table(dst)) != list(rename.values())
            or definitions(src) != definitions(dst) or references(src) != references(dst)):
        raise ValueError(f'{src}: unit or section rename changed symbol metadata')
    return rename


def prepare(root, index, spec):
    recipe = root / f'group{index:02x}.json'
    inventory = root / f'inventory{index:02x}.json'
    write_json(recipe, spec)
    command = [sys.executable, '-B', 'tools/us_layout_models.py', str(recipe),
               str(root / f'r{index:02x}'), '--inventory', str(inventory),
               '--unit', f'model{index:02x}']
    proc = subprocess.run(command, capture_output=True, text=True, timeout=120)
    if proc.returncode:
        raise ValueError(f'{spec["code"]["source"]} failed: {proc.stdout}{proc.stderr}')
    return json.loads(inventory.read_text())


def build(root, specs, workers, asset_manifest=None, with_startup=False, bridges=None):
    if not specs:
        raise ValueError('empty job')
    clash = conflicts([s['code'] for s in specs])
    if clash:
        raise ValueError(clash[0][0])
    with ThreadPoolExecutor(max_workers=workers) as workers:
        jobs = [workers.submit(prepare, root, i, s) for i, s in enumerate(specs)]
        inventories = [job.result() for job in jobs]
    # Generated files can export thousands of declarations. Keep only their
    # inventory hash in the committed manifest, and check the derived symbols
    # with the same conflict rules used for explicit exports.
    specs = [{**spec, 'code': {**spec['code'], 'exports': inv.get('exports', spec['code']['exports'])}}
             for spec, inv in zip(specs, inventories)]
    clash = conflicts([s['code'] for s in specs])
    if clash:
        raise ValueError(clash[0][0])

    objects, start_groups = [], defaultdict(list)
    fixed, exports, by_model, wanted = {}, {}, {}, {}

    def place(obj, prefix, addresses):
        if set(addresses) != set(section_table(obj)):
            raise ValueError(f'{obj}: missing section placements')
        renamed = root / f'{prefix}.obj'
        names = rename_object(obj, renamed, prefix)
        objects.append(renamed)
        for section, address in sorted(addresses.items()):
            start_groups[address].append(names[section])

    def expect(address, size, digest, name):
        if size <= 0 or not 0x8c010000 <= address < address + size <= 0x8c67c680:
            raise ValueError(f'{name}: invalid span')
        value = (size, digest, name)
        if wanted.setdefault(address, value)[:2] != value[:2]:
            raise ValueError(f'{name}: byte expectations conflict at {address:#x}')

    def provide(symbol, address):
        if symbol in exports:
            raise ValueError(f'{symbol}: duplicate real definition')
        exports[symbol] = address

    for i, (spec, inv) in enumerate(zip(specs, inventories)):
        code = spec['code']
        name = object_owner(code)
        for symbol, address in code['imports'].items():
            if fixed.setdefault(symbol, address) != address:
                raise ValueError(f'{symbol}: contradictory bindings')
        for symbol, address in code['exports'].items():
            provide(symbol, address)
        obj = Path(inv['game'])
        place(obj, f'G{i:02X}', {s: a for s, (a, _) in code['sections'].items()})
        if code.get('fragments'):
            actual = section_table(obj)
            if any(actual[n][0] != size for n, (_, size) in code['sections'].items()):
                raise ValueError(f'{name}: fragment section lengths changed')
        for section, address, size, digest in stored_spans(code):
            expect(address, size, digest, f'{name}:{section}')
        if 'asset' not in inv:
            continue
        asset, placements = Path(inv['asset']), spec['placements']
        model_meta = {n: (a, inv['asset_sizes'][n], spec['hashes'][n])
                      for n, a in placements.items()}
        reused = by_model.keys() & model_meta.keys()
        for n in reused:
            if by_model[n] != model_meta[n]:
                raise ValueError(f'{n}: reused model differs')
        if reused == model_meta.keys():
            continue
        if reused:
            raise ValueError(f'{name}: partially overlapping model object')
        by_model.update(model_meta)
        sections = list(section_table(asset))
        mapped = {}
        for symbol, (i_section, offset) in definitions(asset).items():
            if i_section is None:
                raise ValueError(f'{symbol}: absolute generated definition')
            address, size, digest = model_meta[symbol[1:]]
            provide(symbol, address)
            expect(address, size, digest, symbol)
            section = sections[i_section]
            if mapped.setdefault(section, address - offset) != address - offset:
                raise ValueError(f'{name}:{section}: inconsistent placement')
        place(asset, f'A{i:02X}', mapped)

    extra_anchors = {}
    if with_startup:
        has_card = any(spec['code']['source'] == 'src/save/card.c' for spec in specs)
        startup = boot.objects(root / 'boot', with_overlay='_ovg_libhdl' not in exports, with_card=not has_card)
        for i, (obj, sections) in enumerate(startup):
            table = section_table(obj)
            actual = list(table)
            place(obj, f'S{i:02X}', sections)
            for symbol, (section, offset) in definitions(obj).items():
                if section is None:
                    raise ValueError(f'{symbol}: unexpected absolute startup export')
                provide(symbol, sections[actual[section]] + offset)
        extra_anchors = {'_' + n: a for n, a in {**boot.start.IMPORTS, **boot.start.CARD_IMPORTS}.items()}
        for name, address in extra_anchors.items():
            if name in fixed and fixed[name] != address:
                raise ValueError(f'{name}: contradictory startup binding')
            if name in exports and exports[name] != address:
                raise ValueError(f'{name}: contradictory startup export')

    for name, addr in exports.items():
        if name in fixed and fixed.pop(name) != addr:
            raise ValueError(f'{name}: linked export contradicts expected binding')
    unresolved = set().union(*(references(obj) for obj in objects)) - exports.keys()
    if not fixed.keys() <= unresolved:
        raise ValueError(f'unused external anchors: {sorted(fixed.keys() - unresolved)}')
    for name in unresolved & extra_anchors.keys():
        fixed.setdefault(name, extra_anchors[name])
    unknown = sorted(unresolved - fixed.keys())
    if unknown and not with_startup:
        raise ValueError(f'missing external anchors: {unknown}')

    def anchors(path, unknown_base):
        symbolic = {name: unknown_base + i * 4 for i, name in enumerate(unknown)}
        return link.define(root / path, sorted((ad, n[1:]) for n, ad in (fixed | symbolic).items()), [])

    seed = anchors('ext.src', 0x8f000000)
    if asset_manifest is not None:
        sizes = {name: entry[0] for obj in objects for name, entry in section_table(obj).items()}
        protected = [(addr, addr + sizes[name]) for addr, names in start_groups.items()
                     for name in names if sizes[name]]
        asset, placements, checked = materialize(root, asset_manifest, protected, bridges)
        objects.append(asset)
        for addr, section in placements:
            start_groups[addr].append(section)
        for addr, size, digest in checked:
            expect(addr, size, digest, 'rebuilt JP asset')
    layout = sorted(start_groups.items())
    occupied = []
    sizes = {name: entry[0] for obj in objects for name, entry in section_table(obj).items()}
    for address, names in layout:
        if len([n for n in names if sizes[n]]) > 1:
            raise ValueError(f'multiple occupied sections at {address:#x}')
        occupied.extend((address, address + sizes[n]) for n in names if sizes[n])
    if any(left[1] > right[0] for left, right in zip(occupied, occupied[1:])):
        raise ValueError('occupied linked sections overlap')
    result = place_split([*objects, seed], layout, root / 'joint')

    def extract(written, address, size):
        return bytes(written.get(i, 0) for i in range(address, address + size))

    if with_startup:
        existing = sorted((a, a + size) for a, (size, _, _) in wanted.items())
        for address, size, digest in boot.start.RANGES:
            full = extract(result, address, size)
            if sha256(full).hexdigest() != digest:
                raise ValueError(f'US startup range changed at {address:#x}')
            # The host module is already verified in the game manifest.
            # Record only the uncovered parts of the verified startup ranges.
            cursor = address
            for lo, hi in existing:
                if hi <= cursor:
                    continue
                if lo >= address + size:
                    break
                if lo > cursor:
                    expect(cursor, lo - cursor, sha256(full[cursor-address:lo-address]).hexdigest(), 'startup')
                cursor = max(cursor, hi)
            if cursor < address + size:
                expect(cursor, address + size - cursor, sha256(full[cursor-address:]).hexdigest(), 'startup')

    # Check unplaced references cannot contribute to any verified byte.
    alternate = None
    if unknown:
        alternate = place_split([*objects, anchors('alt.src', 0x8e501800)], layout, root / 'alt')

    end = total = 0
    spans = []
    for address, (size, digest, owner) in sorted(wanted.items()):
        if address < end:
            raise ValueError(f'{owner}: verified ranges overlap')
        end = address + size
        data = extract(result, address, size)
        if alternate is not None and data != extract(alternate, address, size):
            raise ValueError(f'{owner}: unknown reference affects verified bytes at {address:#x}')
        if sha256(data).hexdigest() != digest:
            raise ValueError(f'{owner}: digest changed at {address:#x}')
        total += size
        spans.append(dict(address=address, size=size, owner=owner, sha256=digest))
    write_json(root / 'proof.json', dict(partial=True, verified_bytes=total, fragments=spans,
                                        defined_symbols=exports, fixed_external_addresses=fixed,
                                        unresolved_outside_verified_ranges=unknown))
    print(f'{len(objects)} compiled objects, {len(exports)} real symbols, '
          f'{len(spans)} ranges, {total} exact bytes in one link without US ROM')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('scratch', type=Path, help='new short path inside build/')
    parser.add_argument('-j', type=int, default=4)
    parser.add_argument('--assets', type=Path, metavar='MANIFEST',
                        help='also link verified sparse ranges from rebuilt JP data assets')
    parser.add_argument("--startup", action="store_true", help="also link the verified bootstrap and VMU prefix")
    parser.add_argument("--asset-relocations", type=Path, metavar="MANIFEST",
                        help="link additional gaps with pointers translated through the asset map")
    args = parser.parse_args()
    if args.asset_relocations is not None and args.assets is None:
        parser.error("--asset-relocations requires --assets")
    try:
        root = args.scratch.resolve().relative_to(Path.cwd().resolve())
        if not root.relative_to('build').parts:
            raise ValueError
    except ValueError:
        parser.error('scratch must be a new directory under build/')
    if not 1 <= args.j <= 16:
        parser.error('-j must be between 1 and 16')
    root.mkdir(parents=True, exist_ok=False)
    build(root, json.loads(args.manifest.read_text()), args.j, args.assets, args.startup, args.asset_relocations)


if __name__ == '__main__':
    main()
