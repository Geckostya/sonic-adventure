"""Run one of the native slice's compiles, as engine/mk/native.mk's recipes do.

    python3 cmake/step.py [--depfile IN OUT] cmake/native_step.py KIND ARGS...

cmake/native.py names these in the PC game's graph. step.py runs this from
the top of the tree, and turns the .d file a compile writes into Ninja's.
Each KIND is a recipe of native.mk's that runs more than one command:

pass OBJ SRC TREE RELEASE SHC_FLAGS REFS -- CLANG FLAGS...
    native_pass: preprocess SRC, give its floats SHC's values under RELEASE
    and SHC_FLAGS, one word of flags joined by commas, mark it under TREE,
    lower it to IR, run refs.py over it with REFS, one word of options
    joined by commas, and compile the IR to OBJ. CLANG and FLAGS are
    native_pass_flags' compiler and flags, and the source's includes
host OBJ SRC DOMAIN -- CLANG FLAGS...
    the runner's and the shim's C: IR under FLAGS and the warnings make
    holds them to, refs.py --host, and the object
ninja OBJ SRC DOMAIN EXTRA -- CLANG FLAGS...
    native_ninja: the adapter's C, through marks.py ninja and refs.py
    --host, with EXTRA, one word of flags joined by commas, for its IR
compile OBJ SRC -- CLANG FLAGS...
    native_reads, then a compile: the .d file first, as clang writes it
    after the object of the same command
link OUT LIST ALIASES WINDOWS -- LINKER FLAGS...
    link OUT from the objects LIST names, in a response file, with each
    alias ALIASES gives as the linker takes one: an alternate name on
    Windows, where WINDOWS is 1, and a symbol defined as another elsewhere
partial OUT ANCHORS PROGRAM DOMAIN WINDOWS LIST -- CLANG FLAGS...
    a program's partial link, with each anchor ANCHORS gives the program at
    DOMAIN plus its address: coff.py's on Windows, the compiler's elsewhere
sine OUT -- CC FLAGS...
    build play math's writer of the table of sines, run it, and keep what it
    prints in OUT
anchors OUT -- unused
    each anchor of the memory contract, an image, a name and an address
disc OUT -- unused
    the build's disc: each original file's line of SHA256SUMS, as gdfs.c's
    table
"""

import subprocess
import sys
from pathlib import Path


def run(argv):
    result = subprocess.run([str(a) for a in argv])
    if result.returncode:
        sys.exit(result.returncode)


def tool(path, *args):
    run([sys.executable, path, *args])


def split(argv):
    at = argv.index('--')
    return argv[:at], argv[at + 1:]


def words(text):
    return [w for w in text.split(',') if w]


def depends(obj):
    return ['-MD', '-MP', '-MT', obj, '-MF', str(Path(obj).with_suffix('.d'))]


def response(path, items):
    Path(path).write_text('\n'.join('"' + i.replace('\\', '/') + '"' for i in items) + '\n')
    return '@' + path


def main(argv):
    kind, argv = argv[0], argv[1:]
    head, command = split(argv)
    cc, flags = command[0], command[1:]
    # --string=NAME=TEXT defines NAME as the string literal TEXT
    flags = [f'-D{f[9:].split("=", 1)[0]}="{f[9:].split("=", 1)[1]}"' if f.startswith('--string=') else f
             for f in flags]
    if kind == 'pass':
        obj, src, tree, release, shc, refs = head
        Path(obj).parent.mkdir(parents=True, exist_ok=True)
        i, ll = str(Path(obj).with_suffix('.i')), str(Path(obj).with_suffix('.ll'))
        run([cc, *flags, '-E', *depends(obj), '-o', i, src])
        tool('tools/floats.py', '--shc', release, *words(shc), i)
        tool('engine/tools/marks.py', 'mark', tree, i)
        run([cc, *flags, '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes', '-o', ll, i])
        tool('engine/tools/refs.py', ll, *words(refs))
        run([cc, *flags, '-c', '-o', obj, ll])
    elif kind == 'host':
        obj, src, domain = head
        Path(obj).parent.mkdir(parents=True, exist_ok=True)
        ll = str(Path(obj).with_suffix('.ll'))
        run([cc, *flags, '-Wall', '-Wextra', '-Werror', '-Wno-microsoft-anon-tag', *depends(obj), '-S', '-emit-llvm',
             '-Xclang', '-disable-llvm-passes', '-o', ll, src])
        tool('engine/tools/refs.py', ll, '--base', domain, '--host')
        run([cc, *flags, '-w', '-c', '-o', obj, ll])
    elif kind == 'ninja':
        obj, src, domain, extra = head
        Path(obj).parent.mkdir(parents=True, exist_ok=True)
        i, ll = str(Path(obj).with_suffix('.i')), str(Path(obj).with_suffix('.ll'))
        run([cc, *flags, '-E', *depends(obj), '-o', i, src])
        tool('engine/tools/marks.py', 'ninja', i)
        run([cc, *flags, *words(extra), '-Wno-unused-command-line-argument', '-S', '-emit-llvm', '-Xclang',
             '-disable-llvm-passes', '-o', ll, i])
        tool('engine/tools/refs.py', ll, '--base', domain, '--host')
        run([cc, *flags, '-w', '-Wno-unused-command-line-argument', '-c', '-o', obj, ll])
    elif kind == 'compile':
        obj, src = head
        Path(obj).parent.mkdir(parents=True, exist_ok=True)
        run([cc, *flags, '-M', '-MP', '-MT', obj, '-MF', str(Path(obj).with_suffix('.d')), src])
        run([cc, *flags, '-c', '-o', obj, src])
    elif kind == 'link':
        out, objects, aliases, windows = head
        links = []
        for line in Path(aliases).read_text().splitlines():
            if line.split():
                name, other = line.split()[:2]
                links.append(f'-Wl,--Xlink=-alternatename:{name}={other}' if windows == '1'
                             else f'-Wl,--defsym,{name}={other}')
        listed = Path(objects).read_text().split()
        at = flags.index('@OBJECTS')
        flags = [*flags[:at], response(out + '.rsp', listed), *flags[at + 1:]]
        run([cc, *links, '-o', out, *flags])
    elif kind == 'partial':
        out, anchors, program, domain, windows, objects = head
        defsym = []
        for line in Path(anchors).read_text().splitlines():
            image, name, at = line.split()
            if image == program:
                value = f'{name}={int(domain, 0) + int(at, 0):#x}'
                defsym += ['--defsym', value] if windows == '1' else [f'-Wl,--defsym,{value}']
        listed = Path(objects).read_text().split()
        if windows == '1':
            tool('engine/tools/coff.py', '-r', *defsym, '-o', out, *listed)
        else:
            run([cc, *flags, *defsym, '-o', out, *listed])
    elif kind == 'sine':
        out, = head
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        program = out + '.bin'
        run([cc, *flags, '-o', program])
        found = Path(program) if Path(program).exists() else Path(program + '.exe')
        with open(out + '.tmp', 'w') as table:
            result = subprocess.run([str(found.resolve())], stdout=table)
        found.unlink()
        if result.returncode:
            sys.exit(result.returncode)
        Path(out + '.tmp').replace(out)
    elif kind == 'anchors':
        out, = head
        sys.path[:0] = ['tools']
        import images
        import memory
        lines = [f'{image} {name} {at}\n' for image, names in memory.contract(images.images()).anchored.items()
                 for name, at in names.items()]
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        Path(out).write_text(''.join(lines))
    elif kind == 'disc':
        # the release's sums, as SHA256SUMS sums the reference's, then its
        # name, its files.txt's rows and its voices.txt's, as native.mk writes
        # them
        out, = head
        version = command[0] if command and command[0] != 'unused' else 'jp'
        orig, sums = ('orig/', Path('SHA256SUMS')) if version == 'jp' else \
            (f'orig/{version}/', Path('versions') / version / 'SHA256SUMS')
        rows = []
        for line in sums.read_text().splitlines():
            fields = line.split()
            if len(fields) == 2 and fields[1].startswith(orig):
                rows.append(f'    {{"{fields[1][len(orig):]}", "{fields[0]}"}},\n')
        if not rows:
            sys.exit(f'{sums}: no line names a file of {orig}')
        aliases = Path('versions') / version / 'files.txt'
        named = [line.split() for line in aliases.read_text().splitlines()] if aliases.exists() else []
        voices = Path('versions') / version / 'voices.txt'
        voiced = [row for row in (line.split() for line in voices.read_text().splitlines()) if
                  (row[:1] == ['voice'] and len(row) == 3) or (row[:1] == ['event'] and len(row) == 4)] \
            if voices.exists() else []
        Path(out).parent.mkdir(parents=True, exist_ok=True)
        Path(out).write_text('#include "native.h"\nconst struct native_disc_sum native_disc_sums[] = {\n'
                             + ''.join(rows) + '};\nconst int native_disc_sum_count = '
                             'sizeof native_disc_sums / sizeof *native_disc_sums;\n'
                             f'const char native_version[] = "{version}";\n'
                             'const struct native_disc_alias native_disc_aliases[] = {\n'
                             + ''.join(f'    {{"{row[0]}", "{row[1]}"}},\n' for row in named
                                       if len(row) == 2 and not row[0].startswith('#'))
                             + '    {0, 0}};\n'
                             'const struct native_voice native_voices[] = {\n'
                             + ''.join(f'    {{-1, {row[1]}, {row[2]}}},\n' if row[0] == 'voice' else
                                       f'    {{0x{row[1]}, {row[2]}, {row[3]}}},\n' for row in voiced)
                             + '    {-1, -1, -1}};\n')
    else:
        sys.exit(f'native_step.py: no kind {kind}')


if __name__ == '__main__':
    main(sys.argv[1:])
