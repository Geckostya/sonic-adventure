"""write the table of the game's functions' parameters, for a JSR on Windows

usage: signatures.py OUT.c NATIVE OBJECT...

asm2c.py's C reaches the game's C by a JSR through a register, which names
no function. On x86-64 Linux it calls the target by the System V
convention, whose integer and float arguments take registers of their own,
in order, as SHC's R4 to R7 and FR4 to FR11 do, so it needs no signature.
Windows' convention gives each argument a place by its position whichever
its class, so engine/native/jsr.c needs each target's parameters, in order,
to place SHC's registers. This reads them from the LLVM IR the slice keeps
beside each object, OBJECT with .ll for .o, and writes them as a table
sorted by name, which jsr.c searches by the name the executable's own
symbols give the target. A parameter is i, an integer or a pointer, or f, a
float. A function whose parameter is neither, as a double or a struct
passed by value is, gets x, which jsr.c refuses. A name two functions
define with other parameters gets x too, as the symbols name either. A
program's link renames some of its names, as NATIVE/rename-PROGRAM.txt
gives them, and each such name takes its source's row too
"""
import re
import sys
from pathlib import Path

DEFINE = re.compile(r'^define\s[^@]*@("(?:[^"\\]|\\.)*"|[\w.$]+)\((.*)\)[^)]*\{\s*$')


def params(text):
    """the classes of a define's parameter list"""
    if not text.strip():
        return ''
    kinds = []
    depth, start = 0, 0
    parts = []
    for i, c in enumerate(text):
        if c in '([{<':
            depth += 1
        elif c in ')]}>':
            depth -= 1
        elif c == ',' and not depth:
            parts.append(text[start:i])
            start = i + 1
    parts.append(text[start:])
    for part in parts:
        words = part.split()
        if not words or words[0] == '...':
            kinds.append('x')
        elif 'byval' in part or 'sret' in part or words[0] in ('double', 'x86_fp80', 'fp128'):
            kinds.append('x')
        elif words[0] == 'float':
            kinds.append('f')
        elif words[0] == 'ptr' or re.fullmatch(r'i(8|16|32|64)', words[0]):
            kinds.append('i')
        else:
            kinds.append('x')
    return ''.join(kinds)


def main(out, native, *objects):
    table = {}
    for obj in objects:
        ll = Path(obj).with_suffix('.ll')
        if not ll.exists():
            continue
        for line in ll.read_text(errors='replace').splitlines():
            m = DEFINE.match(line)
            if not m:
                continue
            name = m[1].strip('"')
            kinds = params(m[2])
            table[name] = kinds if table.get(name, kinds) == kinds else 'x'
    for renames in sorted(Path(native).glob('rename-*.txt')):
        for line in renames.read_text().splitlines():
            words = line.split()
            if len(words) == 2 and words[0] in table:
                kinds = table[words[0]]
                table[words[1]] = kinds if table.get(words[1], kinds) == kinds else 'x'
    rows = [f'    {{"{name}", "{kinds}"}},' for name, kinds in sorted(table.items())]
    Path(out).write_text('\n'.join([
        '/* written by engine/tools/signatures.py: each function of the game\'s C and its parameters */',
        '#include "native.h"', '',
        'const struct native_signature native_signatures[] = {', *rows, '};',
        'const int native_signature_count = sizeof native_signatures / sizeof *native_signatures;', '']))
    print(f'{out}: {len(rows)} functions')


if __name__ == '__main__':
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
