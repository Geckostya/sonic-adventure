"""Build US events with SHC and verify stored PRS bytes.

python -B tools/us_events.py ../sonic-adventure/orig/us
python -B tools/us_events.py ../sonic-adventure/orig/us --only ev0100 ev0110
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess

import link
import data as event_data
import us_verify
from shc_object import definitions, references, section_table

BASE = 0x0cb80000
OUT = Path('build/us/events')
IN_PROGRESS = {'ev0100', 'ev0110'}
# Same script as Sonic's, with a separate set of voices and texts for Tails.
SCRIPT = {'ev0111': 'ev0101'}


MESSAGES = ('ev0053', 'ev006b', 'ev009c', 'ev00e1')
DIALOGUE = {
    'ev0014': 3, 'ev0100': 3, 'ev0110': 3,
    'ev008e': 2, 'ev00b9': 4, 'ev00d1': 3, 'ev00d8': 4, 'ev00db': 2,
    'ev0094': 2, 'ev00c0': 3, 'ev0101': 3, 'ev0103': 1, 'ev0106': 2, 'ev0107': 1,
    'ev0111': 3, 'ev0113': 1, 'ev0120': 1, 'ev0121': 1, 'ev0122': 2, 'ev0130': 2, 'ev0131': 1,
    'ev0140': 4, 'ev0141': 5, 'ev0150': 1,
}
# Offset of the first mouth string, immediately before the translated lines.
MOUTHS = {'ev0014': 1216, 'ev0100': 1312, 'ev0110': 1312, 'ev008e': 2496, 'ev0094': 896, 'ev0103': 288, 'ev0106': 800, 'ev0113': 288,
          'ev0120': 608, 'ev0121': 384, 'ev0122': 352}
SCENES = ('ev0176', 'ev0178', 'ev0179', 'ev017a', 'ev017c')
SHARED = {
    'ev0058': ('fade', 'sound'),
    'ev008e': ('white', 'sound'),
    'ev00b9': ('fade', 'sound'),
    'ev00db': ('white', 'sound'),
}
# US 1ST_READ.BIN exports referenced from the events' literal pools.
IMPORTS = {
    'tails_step': 0x8c0b6148,
    'sonic_step': 0x8c0a77bc,
    'tails_texlist': 0x8c257c54,
    'event_create_player': 0x8c049fae,
    'event_clear_task': 0x8c049e90,
    'event_kill_player': 0x8c04a01e,
    'event_look_at_task': 0x8c04a3c6,
    'sonic_stand_action': 0x8c1fe1a4,
    'sonic_trot_action': 0x8c20aa60,
    'sonic_object': 0x8c1ce76c,
    'tails_object': 0x8c25f968,
    'event_camera_follow': 0x8c04b220,
    'event_camera_follow_clear': 0x8c04b216,
    'event_play_pad': 0x8c04a306,
    'event_camera_set_fov': 0x8c04b308,
    'big_stand_action': 0x8c545784,
    'big_texlist': 0x8c525fb0,
    'heap_alloc': 0x8c098a80,
    '_divls': 0x8c10ca5c,
    'frame_step': 0x8c754ec8,
    'heap_calloc': 0x8c098b0c,
    'heap_free': 0x8c098b42,
    'njColorBlendingMode': 0x8c605628,
    'njDrawPolygon2D': 0x8c63ebc8,
    'sonic_texlist': 0x8c1c6c94,
    'sound_load_file': 0x8c0939b0,
    'sound_play_for': 0x8c094330,
    'sound_set_pan': 0x8c094644,
    'sound_set_pitch': 0x8c094688,
    'sound_set_volume': 0x8c094600,
    'sound_stop_id': 0x8c0945d0,
    'task_create': 0x8c09852e,
    'task_kill': 0x8c098786,
    'thread_get_data': 0x8c099d2a,
    'event_look_at': 0x8c04a3e4,
    'event_look_clear': 0x8c04a3b6,
    'event_talk_start': 0x8c04b39e,
    'event_talk_stop': 0x8c04b3b4,
    'event_camera_look_clear': 0x8c04b1c0,
    'event_run_to_speed': 0x8c04a45a,
    'knuckles_run_action': 0x8c3e37ac,
    'knuckles_stand_action': 0x8c41c234,
    'knuckles_texlist': 0x8c3537d8,
    'event_camera_look_at': 0x8c04b1ca,
    'event_camera_look_at_task': 0x8c04b1ee,
    'event_camera_set_pos_heading': 0x8c04b10c,
    'event_message_clear': 0x8c049cd4,
    'event_message_close': 0x8c049ca8,
    'event_message_show': 0x8c049b00,
    'event_voice_play': 0x8c04b3f4,
    'event_voice_stop': 0x8c04b404,
    'event_voice_wait': 0x8c04b3c2,
    'us_language_8c754bfc': 0x8c754bfc,
    'us_voice_language_8c754c00': 0x8c754c00,
    'e102_stand_action': 0x8c433ae4,
    'e102_texlist': 0x8c423454,
    'event_clear_motions': 0x8c04a168,
    'event_play_action': 0x8c04a120,
    'event_reset_player': 0x8c04a080,
    'event_camera_release': 0x8c04a840,
    'event_camera_set_ang': 0x8c04b002,
    'event_camera_set_pos': 0x8c04b01e,
    'event_camera_take': 0x8c04a75a,
    'event_get_player': 0x8c049da0,
    'event_message_wait': 0x8c049b80,
    'event_pads_off': 0x8c04921a,
    'event_pads_on': 0x8c049214,
    'event_set_ang': 0x8c049f40,
    'event_set_pos': 0x8c049eda,
    'event_take_control': 0x8c049220,
    'event_wait': 0x8c049a60,
    'stream_request_music': 0x8c107ac6,
}


def compile_event(image, unit, folder, source=None):
    shc = Path('tools/shc-v5.1r03')
    env = dict(os.environ, SHC_LIB=str(shc), SHC_TMP=str(folder),
               SHC_INC=f'sdk/include,src,modules,events,{folder.as_posix()}/gen')
    obj = folder / (unit + '.obj')
    src = str(source) if source else f'events/{image}/{unit}.c'
    subprocess.run([str(shc / 'shc.exe'), src, '-objectfile=' + str(obj),
                    '-code=machinecode', '-cpu=sh4', '-endian=little',
                    '-define=DREAMCAST,SA_US', '-fpu=single', '-speed',
                    '-extra=a=1800', '-macsave=0'], env=env, check=True)
    return obj


def dialogue(image, data, count):
    """Read the strings in language order. SHC rebuilds both pointer tables."""
    def offset(at):
        return struct.unpack_from('<I', data, at)[0] - BASE

    # EV00B9 has a task pointer between the language table and the textures.
    tables = offset(4) - 20 - (4 if image == 'ev00b9' else 0)
    lines = ['extern int us_language_8c754bfc;']
    for i in range(5):
        row = offset(tables + 4 * i)
        if row != tables - (5 - i) * count * 4:
            raise ValueError(f'unexpected language table: {image}')
        literals = []
        for j in range(count):
            start = offset(row + 4 * j)
            if image == 'ev0140' and i == 0 and j == 2:
                # The Japanese recording does not use the timed subtitle part.
                if start != -BASE:
                    raise ValueError(f'expected an empty subtitle slot: {image}')
                literals.append('0')
                continue
            end = data.index(0, start, tables)
            literals.append('"' + ''.join(f'\\x{b:02x}' for b in data[start:end]) + '"')
        lines.append(f'static const char *lines{i}[] = {{' + ','.join(literals) + '};')
    lines.append('static const char **languages[] = {lines0, lines1, lines2, lines3, lines4};')
    for j in range(count):
        lines.append(f'#define TEXT_{j+1} languages[us_language_8c754bfc][{j}]')
    if image in MOUTHS:
        start, stop = MOUTHS[image], offset(offset(tables))
        index = count + 1
        while start < stop:
            end = data.index(0, start, stop)
            mouth = data[start:end].decode('ascii')
            if not re.fullmatch('[A-Z]+', mouth):
                raise ValueError(f'unexpected mouth string: {image}')
            key = str(index)
            if image in ('ev0100', 'ev0110'):
                key = ('4', '4_EN', '5', '6', '7', '8', '8_EN', '9')[index - 4]
            lines.append(f'#define TEXT_{key} "{mouth}"')
            start = (end + 4) & ~3
            index += 1
    voices, overrides = {}, {}
    for line in Path('versions/us/voices.txt').read_text().splitlines():
        fields = line.split()
        if fields and fields[0] == 'voice':
            voices[fields[1]] = fields[2]
        elif fields[:2] == ['event', image[2:]]:
            overrides[fields[2]] = fields[3]
    voices.update(overrides)
    script = Path(f'events/{SCRIPT.get(image, image)}/script.c').read_text()
    for voice in sorted(set(re.findall(r'event_voice_play\((\d+)\)', script))):
        lines.append(f'#define US_VOICE_{voice} {voices[voice]}')
    lines.append('#define event_voice_play(x) event_voice_play(US_VOICE_##x)')
    return '\n'.join(lines) + '\n'


def motion_object(folder, image, data):
    """Rebuild the trailing animation data using the project's typed C emitter.

    The table uses JP addresses. Translate only declared pointer slots into
    that space so the emitter can name them. The US linker resolves the names.
    """
    config = event_data.Config(image)
    (source, section, low, high), = [r for r in config.placements if r[0].startswith('gen/')]
    if section != 'D' or low < BASE or high - low >= len(data):
        raise ValueError(f'{image}: unexpected motion range')
    shift = BASE + len(data) - high
    buf = bytearray(high - BASE)
    buf[low-BASE:] = data[low-BASE+shift:]
    external = {IMPORTS[name]: addr for addr, name in config.names.items()
                if name in ('sonic_object', 'tails_object')}
    for addr, kind, count, _, where in config.definitions():
        if kind in ('mkey_a', 'mkey_f'):
            continue
        stride, slots = {'mdata2': (16, (0, 4)), 'motion': (12, (0,)),
                         'action': (8, (0, 4))}[kind]
        for i in range(count or 1):
            for slot in slots:
                at = addr - BASE + i * stride + slot
                pointer, = struct.unpack_from('<I', buf, at)
                if not pointer:
                    continue
                if low + shift <= pointer < high + shift:
                    ref = pointer - shift
                elif pointer in external:
                    ref = external[pointer]
                else:
                    raise ValueError(f'{where}: unknown pointer {pointer:#x}')
                struct.pack_into('<I', buf, at, ref)
    layout = folder / (image + '.bin')
    layout.write_bytes(buf)
    generated = folder / 'motions.c'
    event_data.generate(layout, source, generated)
    return compile_event(image, 'motions', folder, generated)


def link_event(folder, image, objects):
    tables = [section_table(obj) for obj in objects]
    starts, code_ranges = [], []
    at = BASE
    for name in ('DHEAD', 'P', 'C', 'D'):
        for sections in tables:
            if name not in sections:
                continue
            size, alignment, code = sections.pop(name)
            at = (at + alignment - 1) & -alignment
            if not starts or starts[-1][1] != [name]:
                starts.append((at, [name]))
            if code:
                code_ranges.append((at, at + size))
            at += size
    if any(tables):
        raise ValueError(f'unplaced sections: {image} {tables}')
    used = set.union(*(references(obj) for obj in objects))
    defined = set.union(*(set(definitions(obj)) for obj in objects))
    names = sorted(n[1:] for n in used - defined if n.startswith('_'))
    symbols = [(IMPORTS[name], name) for name in names]
    imports = link.define(folder / 'imports.src', symbols, [])
    written = link.place([*objects, imports], starts, folder / image)
    # SHC reserves zeroes inside P. Alignment gaps between objects remain 0xff.
    result = bytearray([255]) * (at - BASE)
    for start, end in code_ranges:
        result[start-BASE:end-BASE] = bytes(end - start)
    for address, value in written.items():
        if not BASE <= address < at:
            raise ValueError(f'{image}: stray byte at {address:#x}')
        result[address - BASE] = value
    return bytes(result)


def build(image, disc, sums):
    folder = OUT / image
    source = SCRIPT.get(image, image)
    inc = folder / 'gen' / source / 'script' / 'text.inc'
    inc.parent.mkdir(parents=True, exist_ok=True)
    name = 'SONICADV/' + image.upper() + '.PRS'
    original = disc / name
    if hashlib.sha256(original.read_bytes()).hexdigest() != sums[name]:
        raise ValueError(f'wrong input: {original}')
    reference = folder / 'original.bin'
    subprocess.run(['build/prskit.exe', 'decompress', str(original), str(reference)], check=True)
    data = reference.read_bytes()
    # Import only the strings. The entry, texture list, code and
    # references are produced by the compiler and linker.
    if image in MESSAGES:
        text = data[96:137]
        if len(data) != 148 or data[137] or b'\0' in text:
            raise ValueError(f'unexpected text layout: {original}')
        inc.write_text('#define TEXT_1 "' + ''.join(f'\\x{b:02x}' for b in text) + '"\n')
    elif image in DIALOGUE:
        inc.write_text(dialogue(image, data, DIALOGUE[image]))
    objects = [compile_event(source, unit, folder) for unit in ('head', 'script')]
    for unit in SHARED.get(image, ()):
        if unit == 'fade':
            corners = folder / 'gen/shared/fade/event_fade_corners.inc'
            corners.parent.mkdir(parents=True, exist_ok=True)
            corners.write_text('{0,0},{0,480},{640,480},{640,0},\n')
        objects.append(compile_event('shared', unit, folder))
    if image in ('ev0014', 'ev0100', 'ev0110'):
        objects.append(motion_object(folder, image, data))
    rebuilt = link_event(folder, image, objects)
    binary = folder / 'linked.bin'
    binary.write_bytes(rebuilt)
    if rebuilt != data:
        count = sum(x != y for x, y in zip(rebuilt, data)) + abs(len(data) - len(rebuilt))
        first = next((i for i, (x, y) in enumerate(zip(rebuilt, data)) if x != y),
                     min(len(data), len(rebuilt)))
        raise ValueError(f'{image}: {count} differing bytes, first at {BASE + first:#x}')
    prs = folder / 'linked.prs'
    subprocess.run(['build/prskit.exe', 'compress', str(binary), str(prs)], check=True)
    stored = prs.read_bytes()
    if stored != original.read_bytes():
        raise ValueError(f'compressed binary differs: {image}')
    output = Path('build/us/disc') / name
    output.parent.mkdir(parents=True, exist_ok=True)
    prs.replace(output)
    print(f'{name}: {len(rebuilt)} linked and {len(stored)} compressed bytes match')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('disc', type=Path, nargs='?', default=Path('orig/us'))
    parser.add_argument('-j', type=int, default=4)
    supported = sorted(set(MESSAGES) | set(SCENES) | set(DIALOGUE) | set(SHARED))
    parser.add_argument('--only', nargs='+', choices=supported, help='include work in progress by name')
    args = parser.parse_args()
    if os.name == 'nt':
        if 'WIBO' not in os.environ:
            link.WIBO = ''
        # Native Python needs the MSYS runtime to start prskit.
        os.environ['PATH'] += os.pathsep + r'C:\msys64\usr\bin'
    hashes, _ = us_verify.binaries()
    if args.only:
        events = sorted(set(args.only))
    else:
        events = [event for event in supported if event not in IN_PROGRESS]
        print('Still in progress:', *sorted(IN_PROGRESS))
    with ThreadPoolExecutor(max_workers=args.j) as pool:
        jobs = [pool.submit(build, event, args.disc, hashes) for event in events]
        for job in jobs:
            job.result()
    print(f'{len(jobs)} US events matched')


if __name__ == '__main__':
    main()
