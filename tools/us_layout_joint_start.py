"""Startup section recipes for the sparse US link; global bounds are not final."""
import re

from shc_object import section_table
import us_layout_start as start


def entry_object(root):
    start.startup(root)
    asm = root / 'usentry.src'
    bounds = {**start.BOUNDS,
              'DSGLH': (start.BASE, start.BASE + 128, 4),
              'DSGLE': (start.BASE + 128, start.BASE + 160, 4)}

    def subsection(match):
        lower, upper, _ = bounds[match[1]]
        return f"H'{upper if match[2] else lower:X}"

    # The partial link does not own all of B, B32 or the SDK overlays.
    # Express their verified bounds without reserving that address space.
    text = re.sub(r'\(STARTOF (\w+)\)(\+\(SIZEOF \1\))?', subsection, asm.read_text())
    if 'STARTOF' in text or 'SIZEOF' in text:
        raise ValueError('unexpected startup boundary expression')
    blocks = re.split(r'(?m)(?=^\s*\.SECTION\b)', text.strip().removesuffix('.END'))
    nonempty = {'DSGLH', 'DSGLE', 'C', 'CSG'}
    for name, (size, _, _) in section_table(asm.with_suffix('.obj')).items():
        if bool(size) != (name in nonempty):
            raise ValueError(f'unexpected startup section: {name} size {size}')
    text = ''.join(block for block in blocks
                   if not (m := re.search(r'^\s*\.SECTION\s+(\w+)', block)) or m[1] in nonempty)
    asm.write_bytes((text.rstrip() + '\n        .END\n').encode())
    return start.assemble(asm)


def objects(root, with_overlay=True, with_card=True):
    """Rebuild startup; host already comes from the ordinary game manifest."""
    root.mkdir()
    pad, card = start.card_objects(root)
    crt, cache = start.system_assembly(root)
    placements = [
        (entry_object(root), dict(DSGLH=0x8c010000, DSGLE=0x8c010080, C=0x8c111194, CSG=0x8c66c2c0)),
        (start.handles(root, with_overlay), dict(DSGLH=0x8c010040 if with_overlay else 0x8c010060)),
        (start.initializer(root), dict(P=0x8c0100a0, C=0x8c1111bc, D=0x8c160600)),
        (start.hardware_init(root), dict(P=0x8c010180, C=0x8c1111ec, B=0x8c67c680)),
        (crt, dict(P=0x8c010320)),
        (cache, dict(PCACHE=0x8c02e720)),
        (pad, dict(D=0x8c160604)),
    ]
    if with_card:
        placements.append((card, dict(P=0x8c010b00, C=0x8c1111f8, D=0x8c160608, B=0x8c6ac5ac)))
    return placements

