"""Build and verify the US startup fragments (not a full 1ST_READ.BIN).

Run from the checkout root with SHC 5.0r32 and 5.1r03 installed, and the
usual WIBO setting. This probe needs no original disc. It links actual
objects, leaving only the global section bounds and external
symbols as fixed inputs until the rest of the executable is laid out.
"""
import argparse
from collections import defaultdict
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

import link
from shc_object import section_table

BASE = 0x8c010000
RANGES = (
    (BASE, 2816, '8da41178af7ed7b6e347d11f9afca9f206beee66622a32a8f079613911289ef6'),
    (0x8c02e720, 240, '113c3ac6fcae5593781dddaceb6f17e53ab90e90030e485a97b4136c1c9ab2cc'),
    (0x8c111194, 97, '6091f749d015450253aaeea41b9b63c4989020b989b16ba62ccd1a7ab0e91d44'),
    (0x8c160600, 4, 'cca3ebd24d68b77c0e776d8bc05376d41159358f616740f926ff16b0f54703d4'),
    (0x8c66c2c0, 60, 'd8bf934ffeddbcd1d30479fcc774fef6399c0b8e7c089fb578d0bed64afe17f2'),
)
# Alignment holes are zero at the initial sections and in SHC's P tail.
ALIGNMENT_PAD = ({BASE + i for i in (0x22, 0x23, 0x132, 0x133, *range(0x17c, 0x180),
                                    *range(0x308, 0x320), *range(0x3e4, 0x400),
                                    *range(0xae4, 0xb00))}
                 | {0x8c1111ea, 0x8c1111eb})
IMPORTS = {
    '__0ShinobiVersion': 0x8c66c3ac, 'main': 0x8c053940,
    'ovMdlEntryTbl': 0x8c5ff8b8, 'ovMdlDeleteTbl': 0x8c5ff936,
    'gdg_fs_lif_tbl': 0x8c66c4b4,
    '_nj_current_matrix_ptr_': 0x8c88f5f8, 'syRtcInit': 0x8c10ba48, 'syRtcFinish': 0x8c10ba72,
    'gdFsInit': 0x8c600032, 'gdFsChangeDir': 0x8c600ddc, 'gdFsFinish': 0x8c60164a,
    'pdInitPeripheral': 0x8c601a34, 'pdExitPeripheral': 0x8c601f84,
    'syMallocInit': 0x8c602128, 'syMallocFinish': 0x8c60215e,
    'syHwInit': 0x8c6024d0, 'syHwInit2': 0x8c6024fa, 'syHwFinish': 0x8c60250a,
    'syBtExit': 0x8c60434c, 'njInitSystem': 0x8c604702, 'njExitSystem': 0x8c6052e0,
    'camera_work': 0x8c18b7ec, 'edit_mode': 0x8c19b468, 'editor_kind': 0x8c19b488,
    'editor_work': 0x8c749130, 'kmfSetTimeOutCount': 0x8c6418e8,
    'njFrameBufferBmp': 0x8c608a0e, 'njWaitVSync': 0x8c6050b0,
    'player_get_task': 0x8c07cfa0,
}
# start, end, alignment. Only the first object of D is linked here.
BOUNDS = {
    'D': (0x8c160600, 0x8c160604, 8), 'D32': (0x8c5fbb20, 0x8c5fbb20, 32),
    'R': (0x8c5fbb20, 0x8c5fbb20, 4), 'R32': (0x8c5fbb20, 0x8c5fbb20, 32),
    'B': (0x8c67c680, 0x8c7ac8c8, 4), 'B32': (0x8c7ac8e0, 0x8c88e920, 32),
    'DSG': (0x8c673400, 0x8c673400, 4), 'DSG32': (0x8c67c600, 0x8c67c600, 32),
    'RSG': (0x8c67c680, 0x8c67c680, 4), 'RSG32': (0x8c67c680, 0x8c67c680, 32),
    'BSG': (0x8c88e920, 0x8c8e9eec, 4), 'BSG32': (0x8c8e9f00, 0x8c8ec040, 32),
}


def replace_one(text, before, after):
    if text.count(before) != 1:
        raise ValueError(f'startup input changed: expected one {before!r}')
    return text.replace(before, after)


def assemble(path):
    obj = path.with_suffix('.obj')
    link.run(link.R32 / 'asmsh.exe', link.dos(path), f'-object={link.dos(obj)}',
             '-cpu=sh4', '-endian=little')
    return obj


def compile_c(path, kit, *, asm=True, flags=('-size',)):
    out = path.with_suffix('.src' if asm else '.obj')
    opts = dict(SHC_LIB=kit.as_posix(), SHC_TMP=path.parent.as_posix(),
                SHC_INC='sdk/include,sdk,src')
    command = [*filter(None, [link.WIBO]), str(kit / 'shc.exe'), path.as_posix(),
               f'-objectfile={out.as_posix()}', f'-code={"asmcode" if asm else "machinecode"}', '-cpu=sh4',
               '-endian=little', '-define=DREAMCAST,SA_US', '-fpu=single', *flags]
    run = subprocess.run(command, env=dict(os.environ, **opts), capture_output=True,
                         text=True, errors='replace', timeout=120)
    log = run.stdout + run.stderr
    if run.returncode or re.search(r' \([EF]\) ', log) or not out.is_file():
        raise ValueError(f'{path}: compiler failed ({run.returncode})\n{log}')
    return out


def startup(root):
    text = Path('sdk/shinobi/strt1.src').read_text()
    text = replace_one(text, '        .EXPORT     _jump_to_init\n', '')
    text = replace_one(text, '.DATA.L     _jump_to_init', '.DATA.L     __INIT')
    first = text.index('        .SECTION    P,CODE,ALIGN=4')
    last = text.index('        .SECTION    C,DATA,ALIGN=4', first)
    text = text[:first] + text[last:]
    text = replace_one(text, '.SECTION    D,DATA,ALIGN=4', '.SECTION    D,DATA,ALIGN=8')
    # The extra US boundary word agrees with STARTOF B in the known layout.
    text = replace_one(text, '\n__BSG_BGN:', '\n        .DATA.L     (STARTOF B)\n__BSG_BGN:')
    asm = root / 'usentry.src'
    asm.write_bytes(text.encode())
    return assemble(asm)


def initializer(root):
    text = Path('sdk/shinobi/strt2.c').read_text()
    text = replace_one(text, '1.02 Build:Oct 26 1998 19:51:11', '1.07 Build:Mar 02 1999 18:01:20')
    source = root / 'usinit.c'
    source.write_bytes(text.encode())
    asm = compile_c(source, link.R32)
    text = replace_one(asm.read_bytes().decode('latin-1'), 'C,DATA,ALIGN=8', 'C,DATA,ALIGN=4')
    asm.write_bytes(text.encode('latin-1'))
    return assemble(asm)


def handles(root):
    # This stage links the declarations, not the unrelated SDK code.
    path = root / 'uslh.c'
    path.write_bytes(b'''#include <shinobi.h>
#include <sg_ov.h>
#include "shinobi/gdfs.h"
extern const struct gdfs_lif gdg_fs_lif_tbl;
#pragma section LH
OVS_LIB_OBJ ovg_libhdl = {0, OVD_VERSION_NO, OVD_REVISION_NO, 0, 0, 0, OVD_LID};
OVS_LIB_OBJ gdg_fs_libhdl = {(struct _ov_lif *)&gdg_fs_lif_tbl, 1, 6, 0, 0, 0, GDFS_LID};
#pragma section
''')
    asm = compile_c(path, Path('tools/shc-v5.1r03'))
    text, count = re.subn(rb'\bDLH,DATA,ALIGN=[48]\b', b'DSGLH,DATA,ALIGN=4', asm.read_bytes())
    if count != 1:
        raise ValueError('unexpected overlay handle section')
    asm.write_bytes(text)
    return assemble(asm)


def hardware_init(root):
    source = root / 'ushw.c'
    text = Path('src/system/sbinit.c').read_text()
    text = replace_one(text, '#define GD_ENTRIES 1920', '#define GD_ENTRIES 2100')
    # This reserve places the next object's B section at its verified address.
    # The original US declaration is not known; the P bytes also verify.
    text = replace_one(text, 'gd_directory[GDFS_DIRREC_SIZE(GD_ENTRIES) + 32]',
                       'gd_directory[GDFS_DIRREC_SIZE(GD_ENTRIES) + 28]')
    source.write_bytes(text.encode())
    return compile_c(source, Path('tools/shc-v5.1r03'), asm=False,
                     flags=('-speed', '-extra=a=1800', '-macsave=0'))


def system_assembly(root):
    # crt0 follows sbinit; cache lives in a non-contiguous part of P.
    # The section name is private to this link; the exported symbol is not.
    objects = []
    for name in ('crt0', 'cache'):
        src = root / (name + '.src')
        text = Path('src/system', name + '.src').read_text()
        if name == 'cache':
            text = replace_one(text, 'P,CODE,ALIGN=32', 'PCACHE,CODE,ALIGN=32')
        src.write_bytes(text.encode())
        objects.append(assemble(src))
    return objects


def build(root):
    hw = hardware_init(root)
    host_src = root / 'ushost.c'
    host_src.write_bytes(Path('src/debug/host.c').read_bytes())
    host = compile_c(host_src, Path('tools/shc-v5.1r03'), asm=False,
                     flags=('-speed', '-extra=a=1800', '-macsave=0'))
    objs = [startup(root), handles(root), initializer(root), hw, *system_assembly(root), host]
    hw_bss = section_table(hw)['B'][0]
    host_bss = section_table(host)['B'][0]
    if BOUNDS['B'][0] + hw_bss != 0x8c6ac374 or host_bss != 568:
        raise ValueError('hardware/host BSS boundary changed')
    # B begins with hardware initialization and host. The rest isn't linked yet.
    reserves = [(name, end - start - (hw_bss + host_bss if name == 'B' else 0), align, False) for name, (start, end, align) in BOUNDS.items()
                if end > start and name != 'D']
    objs.append(link.define(root / 'anchors.src',
                            sorted((address, name) for name, address in IMPORTS.items()), reserves))
    groups = defaultdict(list)
    for address, name in ((BASE, 'DSGLH'), (BASE + 0x80, 'DSGLE'), (BASE + 0xa0, 'P'),
                          (0x8c02e720, 'PCACHE'), (0x8c111194, 'C'), (0x8c66c2c0, 'CSG')):
        groups[address].append(name)
    # A zero-size section at a shared address must not follow a reserved one.
    for name, (start, _, _) in sorted(BOUNDS.items(), key=lambda row: row[1][1] - row[1][0]):
        groups[start].append(name)
    written = link.place(objs, sorted(groups.items()), root / 'startup', 'align_section')
    expected = {i for start, size, _ in RANGES for i in range(start, start + size)}
    if written.keys() - expected or expected - written.keys() != ALIGNMENT_PAD:
        raise ValueError('unexpected linker ranges or padding')
    fragments = []
    for start, size, expected_hash in RANGES:
        data = bytes(written.get(i, 0) for i in range(start, start + size))
        if hashlib.sha256(data).hexdigest() != expected_hash:
            raise ValueError(f'US startup differs at range {start:#x}+{size}')
        fragments.append((start, data, expected_hash))
    result = []
    for start, data, expected_hash in fragments:
        path = root / f'{start:08x}.bin'
        path.write_bytes(data)
        result.append(dict(address=start, size=len(data), sha256=expected_hash, path=path.name))
        print(f'{start:#010x}: {len(data)} exact bytes')
    report = dict(partial=True, fixed_external_addresses=IMPORTS, fragments=result)
    (root / 'fragments.json').write_bytes((json.dumps(report, indent=2) + '\n').encode())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scratch', type=Path, help='new short directory under build/')
    args = parser.parse_args()
    try:
        root = args.scratch.resolve().relative_to(Path.cwd().resolve())
        under = root.relative_to('build')
        if not under.parts:
            raise ValueError('scratch is build/ itself')
    except ValueError:
        parser.error('scratch must be a new short directory under build/')
    root.mkdir(parents=True, exist_ok=False)
    build(root)


if __name__ == '__main__':
    main()
