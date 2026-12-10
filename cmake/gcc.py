"""Run one of make dc's steps, as dc.mk's recipes run it.

    python3 cmake/gcc.py KIND --sh-elf DIR [options]

KIND is what the step builds:

    c        compile C to an object: --source, --object, --flag, --include
    float    the same, through tools/floats.py: the C's .i as SHC reads its
             floats under --release and the --shcflag it reads
    split    a C source with inline assembly: tools/inline.py splits it, and
             build/shckit translates its assembly; the C compiles as c
    content  an image's content: float, then GNU ld links it at the disc's
             addresses and the bytes must be the image's, --bin
    asm      a .src file, translated by build/shckit for GNU as
    gas      GNU as alone, --gasflag
    archive  --archive OUT and the objects
    stamp    --stamp OUT and the files: their hashes, written where they
             change, as the Makefile's tool stamps are
    sums     --sums OUT and the files: sha256sum's lines, sorted by path

cmake/graph.py writes every step's command. The step runs at the top of the
tree, as cmake/step.py does, and writes the object's .d file where dc.mk's
recipe does, and Ninja's depfile, OBJECT.nd, beside it. GCC's output goes to
OBJECT.log, which a step that fails prints.
"""

import argparse
import glob
import hashlib
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / 'cmake')]

from step import expand, ninja_depfile  # noqa: E402


def fail(message):
    print(f'cmake/gcc.py: {message}', file=sys.stderr)
    sys.exit(1)


def globbed(args):
    """Each argument with a shell glob, as the shell expands it: dc.mk's flags
    name GCC's directories by its version as *."""
    result = []
    for arg in args:
        if '*' in arg:
            head, sep, tail = arg.partition('=') if arg.startswith('-') and '=' in arg else ('', '', arg)
            prefix = ''
            for flag in ('-idirafter', '-isystem', '-I'):
                if tail.startswith(flag) and not sep:
                    prefix, tail = flag, tail[len(flag):]
            found = sorted(glob.glob(tail))
            if len(found) != 1:
                fail(f'{tail}: matches {len(found)} files, and the step takes one')
            result.append(f'{head}{sep}{prefix}{found[0]}')
        else:
            result.append(arg)
    return result


def run(argv, log=None, env=None):
    """Run argv, its output to log where given; print it and stop on a
    failure."""
    argv = globbed(argv)
    if log is None:
        status = subprocess.run(argv, env=env).returncode
        if status:
            sys.exit(status)
        return
    with open(log, 'wb') as out:
        status = subprocess.run(argv, stdout=out, stderr=subprocess.STDOUT, env=env).returncode
    if status:
        sys.stdout.write(Path(log).read_text(errors='replace'))
        sys.exit(status)


def python(*argv):
    run([sys.executable, *argv])


class Step:
    def __init__(self, args):
        self.args = args
        self.sh_elf = args.sh_elf
        self.env = dict(os.environ, LC_ALL='C')
        # GCC searches what these name as an -I's, so no compile takes them
        self.env.pop('CPATH', None)
        self.env.pop('C_INCLUDE_PATH', None)

    def bin(self, name):
        return f'{self.sh_elf}/bin/sh-elf-{name}'

    def gcc(self, source, quote=None, written=()):
        """dc.mk's gcc: compile source to the object, through the float pass
        for a release."""
        a = self.args
        obj = a.object
        Path(obj).parent.mkdir(parents=True, exist_ok=True)
        stem = obj[:-len('.o')]
        flags = [f.replace('{CURDIR}', os.getcwd()) for f in a.flag]
        includes = [f'-I{d}' for d in a.include.split(',')] if a.include else []
        quoted = ['-iquote', quote] if quote else []
        common = [self.bin('gcc'), *flags, *quoted, *includes, '-fdiagnostics-plain-output',
                  '-MD', '-MP', '-MT', obj, '-MF', f'{stem}.d.tmp']
        log = f'{obj}.log'
        if a.release:
            with open(f'{stem}.i', 'wb') as out, open(log, 'wb') as err:
                status = subprocess.run(globbed([*common, '-E', source]), stdout=out, stderr=err,
                                        env=self.env).returncode
            if status:
                sys.stdout.write(Path(log).read_text(errors='replace'))
                sys.exit(status)
            python('tools/floats.py', '--shc', a.release, *a.shcflag, '--system', a.system, f'{stem}.i')
            run([self.bin('gcc'), *flags, '-fdiagnostics-plain-output', '-c', '-o', obj, f'{stem}.i'], log, self.env)
        else:
            run([*common, '-c', '-o', obj, source], log, self.env)
        os.replace(f'{stem}.d.tmp', f'{stem}.d')
        Path(f'{stem}.i').unlink(missing_ok=True)
        ninja_depfile([f'{stem}.d'], f'{obj}.nd', exclude=written)

    def tags_floats(self, source, assembly):
        python('tools/tags.py', '--abi', *[f'--contract={c}' for c in self.args.contract], source)
        python('tools/floats.py', '--assembly', assembly)

    def split(self):
        a = self.args
        stem = a.object[:-len('.o')]
        Path(stem).parent.mkdir(parents=True, exist_ok=True)
        python('tools/tags.py', '--abi', *[f'--contract={c}' for c in a.contract], a.source)
        python('tools/inline.py', a.source, f'{stem}.c', f'{stem}_inline.src')
        python('tools/floats.py', '--assembly', f'{stem}_inline.src')
        if Path(f'{stem}_inline.src').stat().st_size:
            run([a.shckit, 'translate', '-o', f'{stem}_inline.s', f'{stem}_inline.src'])
        else:
            Path(f'{stem}_inline.s').unlink(missing_ok=True)
        self.gcc(f'{stem}.c', quote=str(Path(a.source).parent.as_posix()), written=(f'{stem}.c',))

    def content(self):
        a = self.args
        self.gcc(a.source)
        out = a.object[:-len('.o')] + '.bin'
        run([self.bin('ld'), '-m', 'shlelf', '--orphan-handling=error', '--fatal-warnings', '--oformat=binary',
             '-T', a.script, '-o', out, a.object], f'{out}.log')
        if Path(out).read_bytes() != Path(a.bin).read_bytes():
            fail(f"{a.object}: linked at the disc's addresses, it differs from {a.bin}")

    def asm(self):
        a = self.args
        stem = a.object[:-len('.o')]
        Path(stem).parent.mkdir(parents=True, exist_ok=True)
        self.tags_floats(a.source, a.source)
        run([a.shckit, 'translate', '-o', f'{stem}.s', a.source])
        run([self.bin('as'), *a.gasflag, '-o', a.object, f'{stem}.s'])

    def gas(self):
        a = self.args
        Path(a.object).parent.mkdir(parents=True, exist_ok=True)
        run([self.bin('as'), *a.gasflag, '-o', a.object, a.source])

    def archive(self):
        a = self.args
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        Path(a.out).unlink(missing_ok=True)
        run([self.bin('ar'), 'rcsD', a.out, *a.files])

    def hashes(self):
        lines = []
        for pattern in globbed(self.args.files):
            data = Path(pattern).read_bytes()
            lines.append(f'{hashlib.sha256(data).hexdigest()}  {pattern}')
        return lines

    def stamp(self):
        text = '\n'.join(self.hashes()) + '\n'
        out = Path(self.args.out)
        if not out.exists() or out.read_text() != text:
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_text(text)

    def sums(self):
        lines = sorted(self.hashes(), key=lambda line: line.split('  ', 1)[1].encode())
        Path(self.args.out).write_text('\n'.join(lines) + '\n')


def main(argv):
    os.chdir(ROOT)
    parser = argparse.ArgumentParser(prog='cmake/gcc.py')
    parser.add_argument('kind', choices=['c', 'float', 'split', 'content', 'asm', 'gas', 'archive', 'stamp', 'sums'])
    parser.add_argument('--sh-elf', required=True)
    parser.add_argument('--source')
    parser.add_argument('--object')
    parser.add_argument('--include', default='')
    parser.add_argument('--flag', action='append', default=[])
    parser.add_argument('--release')
    parser.add_argument('--shcflag', action='append', default=[])
    parser.add_argument('--system', default='tools/sh4zam/include')
    parser.add_argument('--contract', action='append', default=[])
    parser.add_argument('--shckit')
    parser.add_argument('--gasflag', action='append', default=[])
    parser.add_argument('--script')
    parser.add_argument('--bin')
    parser.add_argument('--out')
    parser.add_argument('files', nargs='*')
    args = parser.parse_args(expand(argv))
    step = Step(args)
    if args.kind in ('c', 'float'):
        step.gcc(args.source)
    else:
        getattr(step, {'stamp': 'stamp', 'sums': 'sums'}.get(args.kind, args.kind))()


if __name__ == '__main__':
    main(sys.argv[1:])
