"""Build one object with SHC or asmsh, as the Makefile's object recipes do.

    python3 cmake/shc.py KIND [OPTIONS]

KIND is the object's route:

machine   SHC compiles SOURCE to OBJECT, -code=machinecode
stub      SHC compiles SOURCE to OBJECT and its listing, the options in a
          response file, OBJECT.sub, since a stub's command line can pass
          SHC's parameter buffer
asmcode   R10 compiles SOURCE to assembly, which asmsh assembles
patched   as asmcode, with build/shckit's PATCHES between, and
          tools/align.py's ALIGN after them where one is given
grafted   as patched, with DONOR's functions set in by tools/graft.py first
asm       asmsh assembles SOURCE, a .src file
reads     the host's C compiler writes OBJECT, a source's reads, alone

Each compile sets SHC_LIB, SHC_INC and SHC_TMP, the last a directory of
OBJECT's own under build/tmp/. A tool's output goes to OBJECT.log, which
fails the step where the tool fails or reports an error or a warning (E, W
or F), but for the one ADMITTED warning. A tool still running after HUNG
seconds, by default 600, is stopped. LAUNCHER, where given, runs each tool,
as wibo does on Linux; on Windows the tools run as they are.

With --cc, the host's C compiler writes OBJECT's .d file, make's, beside it,
and the depfile Ninja reads, OBJECT.nd, from the same search SHC makes.
"""

import argparse
import os
import subprocess
import sys
from pathlib import Path, PureWindowsPath

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'cmake'))
from step import ninja_depfile  # noqa: E402

HUNG = int(os.environ.get('HUNG', '600'))


def dos(path):
    # asmsh interprets '/' as an option prefix
    return str(PureWindowsPath(path))


def fail(message):
    print(message, file=sys.stderr, flush=True)
    sys.exit(1)


class Step:
    def __init__(self, args):
        self.args = args
        self.object = args.object
        self.log = Path(f'{self.object}.log')
        self.launcher = [args.launcher] if args.launcher else []

    def tool(self, argv, env=None):
        """Run a tool of SHC's releases, quietly, as the Makefile's quiet."""
        environment = dict(os.environ)
        environment.update(env or {})
        try:
            with open(self.log, 'wb') as log:
                result = subprocess.run([*self.launcher, *map(str, argv)], stdout=log, stderr=subprocess.STDOUT,
                                        env=environment, timeout=HUNG)
        except subprocess.TimeoutExpired:
            fail(f'{self.object}: {argv[0]} still ran after {HUNG} seconds, and was stopped; run the build again')
        except OSError as error:
            fail(f'{argv[0]}: can\'t run it: {error.strerror}')
        text = self.log.read_bytes().decode('latin-1')
        admitted = self.args.admitted
        seen = False
        bad = False
        for line in text.splitlines():
            if ' (E) ' in line or ' (W) ' in line or ' (F) ' in line:
                if admitted and admitted in line and not seen:
                    seen = True
                    continue
                bad = True
        if result.returncode or bad:
            sys.stdout.write(text)
            sys.stdout.flush()
            fail(f'{self.object}: {Path(argv[0]).name} failed')

    def shc(self, release, includes, source, options):
        tmp = Path('build/tmp', Path(self.object).relative_to('build')).with_suffix('')
        tmp.mkdir(parents=True, exist_ok=True)
        self.tool([Path(release, 'shc.exe'), source, *options],
                  {'SHC_LIB': str(release), 'SHC_TMP': str(tmp), 'SHC_INC': includes})

    def asmsh(self, source, out):
        listing = Path(out).with_suffix('.lis')
        self.tool([Path(self.args.r32, 'asmsh.exe'), dos(source), f'-object={dos(out)}', f'-list={dos(listing)}',
                   *self.args.asmflag])

    def depend(self, source, target, out):
        """Write out, make's depfile for target, from the search SHC makes
        for source."""
        args = self.args
        command = [args.cc, '-MM', '-MP', '-nostdinc', *(f'-D{name}' for name in args.define),
                   *(f'-I{each}' for each in args.include.split(',')), '-MT', target, '-MF', f'{out}.tmp', source]
        result = subprocess.run(command)
        if result.returncode:
            fail(f'{target}: {args.cc} failed to read the headers of {source}')
        # A Windows compiler ends its lines with CR LF; the tools that read
        # the reads, and make, take LF
        text = Path(f'{out}.tmp').read_bytes().replace(b'\r\n', b'\n')
        Path(f'{out}.tmp').write_bytes(text)
        os.replace(f'{out}.tmp', out)

    def shckit(self, source, out):
        result = subprocess.run([self.args.shckit, 'apply', *(item for p in self.args.patches for item in ('-p', p)),
                                 '-o', out, source])
        if result.returncode:
            sys.exit(result.returncode)

    def python(self, *argv):
        result = subprocess.run([sys.executable, *map(str, argv)])
        if result.returncode:
            sys.exit(result.returncode)


def main(argv):
    parser = argparse.ArgumentParser(prog='shc.py', description=__doc__.split('\n\n')[0])
    parser.add_argument('kind', choices=('machine', 'stub', 'asmcode', 'patched', 'grafted', 'asm', 'reads'))
    parser.add_argument('--source', required=True)
    parser.add_argument('--object', required=True)
    parser.add_argument('--release')
    parser.add_argument('--r32')
    parser.add_argument('--include', default='')
    parser.add_argument('--flag', action='append', default=[])
    parser.add_argument('--asmflag', action='append', default=[])
    parser.add_argument('--patch', dest='patches', action='append', default=[])
    parser.add_argument('--align', nargs=2)
    parser.add_argument('--donor')
    parser.add_argument('--shckit')
    parser.add_argument('--cc')
    parser.add_argument('--define', action='append', default=[])
    parser.add_argument('--admitted', default='')
    parser.add_argument('--launcher', default='')
    args = parser.parse_args(argv)
    os.chdir(ROOT)
    os.environ['PYTHONPYCACHEPREFIX'] = 'build/pycache'
    step = Step(args)
    target = args.object
    out = Path(target)
    out.parent.mkdir(parents=True, exist_ok=True)
    base = target[:-len('.obj')] if target.endswith('.obj') else target
    depfiles = []
    if args.cc:
        made = target if args.kind == 'reads' else f'{base}.d'
        step.depend(args.source, target, made)
        depfiles.append(made)
        if args.kind == 'grafted':
            step.depend(args.donor, target, f'{base}_donor.d')
            depfiles.append(f'{base}_donor.d')
    kind = args.kind
    if kind == 'machine':
        step.shc(args.release, args.include, args.source, [f'-objectfile={target}', '-code=machinecode', *args.flag])
    elif kind == 'stub':
        sub = Path(f'{target}.sub')
        sub.write_text(''.join(f'{line}\n' for line in [f'-objectfile={target}', f'-listfile={base}.lis',
                                                        '-show=object', '-code=machinecode', *args.flag]))
        step.shc(args.release, args.include, args.source, [f'-sub={sub}'])
    elif kind in ('asmcode', 'patched', 'grafted'):
        step.shc(args.release, args.include, args.source, [f'-objectfile={base}.src', '-code=asmcode', *args.flag])
        text = f'{base}.src'
        if kind == 'grafted':
            step.shc(args.release, args.include, args.donor,
                     [f'-objectfile={base}_donor.src', '-code=asmcode', *args.flag])
            step.python('tools/graft.py', text, f'{base}_donor.src', f'{base}_grafted.src')
            text = f'{base}_grafted.src'
        if kind != 'asmcode':
            if not args.patches:
                fail(f'{args.source}: no PATCHES names the patches shckit applies to it')
            step.shckit(text, f'{base}_patched.src')
            text = f'{base}_patched.src'
            if args.align:
                step.python('tools/align.py', *args.align, text, f'{base}_aligned.src')
                text = f'{base}_aligned.src'
        step.asmsh(text, target)
    elif kind == 'asm':
        step.asmsh(args.source, target)
    if kind != 'reads':
        # asmsh, and SHC for a stub, can write the listing after the object,
        # which depends on it, so the object is touched last
        out.touch()
        os.utime(out)
    if depfiles:
        ninja_depfile(depfiles, f'{target}.nd')


if __name__ == '__main__':
    main(sys.argv[1:])
