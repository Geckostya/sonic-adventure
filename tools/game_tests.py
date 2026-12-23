#!/usr/bin/env python3
"""Build and run the game's functional tests, engine/tests/game/**/*.c.

Each test includes one of the game's sources whole and engine/tests/game/check.h.
The tool compiles it for the host by the flags the engine's host tests use, links it
with check.c, host.c, play math's reference and an archive of the SDK's C, and gives
every name the link still lacks a stub: a function that returns 0 and counts its
calls, or 64 KB of zeros for data. Each case then runs in a process of its own.

    python3 tools/game_tests.py [--coverage] [-j N] [-k PATTERN] [TEST ...]

TEST is a test's path or a part of one. --coverage builds with clang's source-based
coverage and writes build/game-tests/coverage.txt, the lines, branches and functions
of every game source the tests reach, and coverage.json, and with --all-sources lists
the sources no test includes at 0.
"""

import argparse
import concurrent.futures
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / 'engine/tests/game'
OUT = ROOT / 'build/game-tests'
WINDOWS = sys.platform in ('win32', 'cygwin', 'msys') or os.environ.get('MSYSTEM')
EXE = '.exe' if WINDOWS else ''

CC = os.environ.get('GAME_TEST_CC', 'clang')
TOOL = {name: os.environ.get('GAME_TEST_' + name.upper().replace('-', '_'), name)
        for name in ('llvm-ar', 'llvm-nm', 'llvm-profdata', 'llvm-cov')}

# engine/tests/animal.c's flags (tests/test_animal.py), without -Werror: the game's sources
# warn on the host in ways the ports allow
GAME_FLAGS = ['-std=gnu17', '-g', '-O0', '-fno-strict-aliasing', '-fwrapv', '-fno-common',
              '-Wall', '-Wextra', '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast',
              '-Wno-unused-variable', '-Wno-unused-parameter', '-Wno-unused-function',
              '-Wno-unused-but-set-variable', '-Wno-missing-field-initializers', '-Wno-sign-compare',
              '-Wno-incompatible-library-redeclaration', '-Wno-int-conversion',
              # a local starts as 0xaa bytes (a Float as a NaN), so one left unset reads the same garbage on
              # each run and not what an earlier call left on the stack
              '-ftrivial-auto-var-init=pattern',
              '-DNONMATCHING', '-DGAME_TEST', '-include', 'engine/native/prelude.h',
              *(['-include', 'engine/tests/windows.h'] if WINDOWS else ['-include', 'engine/tests/game/fakes/rand.h']),
              '-Iengine/include', '-Iengine/tests/game', '-Iengine/numeric', '-Isrc', '-Imodules', '-I.',
              # the zero bodies of the data a source includes from the disc, as make stub-includes writes them,
              # and the port's headers some sources include
              '-Ibuild/stub/src', '-Ibuild/stub/modules', '-Iengine/dc', '-Iengine', '-Iengine/sa1',
              # the SDK's math.h, which the native build reads, defines INFINITY; the host's does too. gnu89, as the
              # native build compiles, lets a source call a function it declares later
              '-include', 'math.h', '-Wno-error=implicit-function-declaration',
              '-idirafter', 'sdk/include']
# the releases each test builds for: the reference's code, as the PC game builds it, and the US release's, each
# #ifdef SA_US's first side. A test reads SA_US where the two differ
RELEASES = {'jp': [], 'us': ['-DSA_US']}
COVERAGE_FLAGS = ['-fprofile-instr-generate', '-fcoverage-mapping']
# AddressSanitizer on the test and the game source it includes: an access out of an array or a freed block fails
# the case, where it would pass unseen. the SDK, the fakes and the host's objects stay plain
ASAN_FLAGS = ['-fsanitize=address', '-fno-omit-frame-pointer']
# --m32: the same compiler for 32-bit Windows, with the C library of MSYS2's mingw-w64-i686-gcc. Pointers take four
# bytes, as the console's do, so the game's structs and the views it lays over them have the console's layout. The
# package has no AddressSanitizer
MINGW32 = os.environ.get('GAME_TEST_MINGW32', 'C:/msys64/mingw32')
M32_FLAGS = ['--target=i686-w64-windows-gnu', f'--sysroot={MINGW32}', '-march=x86-64', '-mfpmath=sse']
# the console's addresses run past 2GB, which a 32-bit program reaches only where it says it can
M32_LINK = ['-rtlib=libgcc', '-fuse-ld=lld', '-Wl,--large-address-aware']
HOST_FLAGS = ['-std=gnu17', '-g', '-O1', '-Wall', '-Wextra', '-Iengine/tests/game', '-Iengine/numeric']

UNDEFINED = (re.compile(r'undefined symbol: (\S+)'), re.compile(r"undefined reference to [`'](\S+?)'"))
DECLARE = re.compile(r'^declare\b(.*?)@"?([\w.$]+)"?\(', re.M)
EXTERNAL = re.compile(r'^@"?([\w.$]+)"? = external\b', re.M)


def target_flags(m32):
    return M32_FLAGS if m32 else []


def variant_name(coverage, asan=False, m32=False):
    return ('coverage' if coverage else 'plain') + ('-asan' if asan else '') + ('-m32' if m32 else '')


def plain_name(name, m32):
    """a symbol's C name: 32-bit Windows puts an underscore ahead of each"""
    return name[1:] if m32 and name.startswith('_') else name


def run(command, **kwargs):
    return subprocess.run([str(part) for part in command], cwd=ROOT, text=True, capture_output=True, **kwargs)


def newer(target, sources):
    """target exists and no source is newer"""
    if not target.exists():
        return False
    stamp = target.stat().st_mtime
    return all(Path(source).stat().st_mtime <= stamp for source in sources)


def depends(depfile):
    """the files a compile's -MD file names"""
    if not depfile.exists():
        return []
    text = depfile.read_text().replace('\\\n', ' ')
    _, _, names = text.partition(': ')
    return [name for name in names.split() if Path(ROOT / name).exists() or Path(name).exists()]


def compile_object(source, target, flags):
    """compile source to target unless it and each header it read are older. None where it compiles, or the error"""
    depfile = target.with_suffix('.d')
    if newer(target, [source, *depends(depfile)]):
        return None
    target.parent.mkdir(parents=True, exist_ok=True)
    result = run([CC, *flags, '-MD', '-MF', depfile, '-c', '-o', target, source])
    return None if result.returncode == 0 else result.stderr


# the host's C library and runtime, which the SDK's runtime and heap define again for the console. An object of the
# SDK's that defines one stays out of the archive, so the host's C library keeps working under the test
HOST_NAMES = re.compile(r'(_?(mem|str)[a-z0-9]*|[a-z]*printf|[a-z]*scanf|puts|abort|exit|_?atexit|qsort|bsearch'
                        r'|malloc|calloc|realloc|free|rand|srand|abs|labs|ato[if]|strto[a-z]*|setjmp|longjmp'
                        r'|(a?sin|a?cos|a?tan|atan2|sqrt|floor|ceil|pow|log|log10|exp|fmod|ldexp|frexp|modf|fabs)f?'
                        r'|_?main|__main|_?start|__chkstk|___chkstk_ms|_alloca)')


def shadows_host(obj, m32=False):
    """obj defines a name of the host's C library or runtime. Its names are kept beside it, as reading every object's
    again takes 15 seconds a run"""
    names = obj.with_suffix('.names')
    if not newer(names, [obj]):
        result = run([TOOL['llvm-nm'], '--defined-only', '-g', '-j', obj])
        if result.returncode:
            raise RuntimeError(result.stderr)
        names.write_text(result.stdout)
    return any(HOST_NAMES.fullmatch(plain_name(name, m32)) for name in names.read_text().split())


def sdk_archive(coverage, jobs, m32=False):
    """the SDK's C, every source that compiles for the host, in one archive. A test links only the members it calls"""
    variant = variant_name(coverage, m32=m32)
    archive = OUT / variant / 'sdk.a'
    sources = sorted(ROOT.glob('sdk/**/*.c'))
    directory = OUT / variant / 'sdk'
    flags = [*GAME_FLAGS, '-w', *target_flags(m32)]
    built = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        futures = {}
        for source in sources:
            target = directory / source.relative_to(ROOT).with_suffix('.o')
            futures[pool.submit(compile_object, source.relative_to(ROOT), target, flags)] = (source, target)
        for future, (source, target) in futures.items():
            if future.result() is None and not shadows_host(target, m32):
                built.append(target)
    listing = OUT / variant / 'sdk-built.txt'
    text = ''.join(f'{t.relative_to(OUT).as_posix()}\n' for t in built)
    same = listing.exists() and listing.read_text() == text
    listing.write_text(text)
    if not same or not newer(archive, built):
        archive.unlink(missing_ok=True)
        run([TOOL['llvm-ar'], 'rcs', archive, *built]).check_returncode()
    return archive


def fakes_archive(coverage, m32=False):
    """engine/tests/game/fakes/'s stand-ins for the console's libraries, Ninja's matrices among them, in one archive
    the link reads ahead of the SDK's. A test that defines one of a fake's functions defines every function of its
    file, or none"""
    variant = variant_name(coverage, m32=m32)
    archive = OUT / variant / 'fakes.a'
    objects = []
    for source in sorted((TESTS / 'fakes').glob('*.c')):
        target = OUT / variant / 'fakes' / source.with_suffix('.o').name
        error = compile_object(source.relative_to(ROOT), target, [*GAME_FLAGS, '-Werror', *target_flags(m32)])
        if error:
            raise SystemExit(f'{source}:\n{error}')
        objects.append(target)
    if not newer(archive, objects):
        archive.unlink(missing_ok=True)
        run([TOOL['llvm-ar'], 'rcs', archive, *objects]).check_returncode()
    return archive


def host_objects(coverage, m32=False):
    """check.c, host.c and play math's reference, compiled for every test"""
    variant = variant_name(coverage, m32=m32)
    objects = []
    for source in ('engine/tests/game/check.c', 'engine/tests/game/host.c', 'engine/numeric/math.c'):
        target = OUT / variant / 'host' / Path(source).with_suffix('.o').name
        error = compile_object(source, target, [*HOST_FLAGS, *target_flags(m32)])
        if error:
            raise SystemExit(f'{source}:\n{error}')
        objects.append(target)
    return [*objects, fakes_archive(coverage, m32)]


def classify(source, flags):
    """{name: 'function', 'float' for a function that returns one, or 'data'} for each name the source declares and doesn't define, from its LLVM IR"""
    result = run([CC, *flags, '-S', '-emit-llvm', '-o', '-', source])
    if result.returncode:
        return {}
    kinds = {name: 'data' for name in EXTERNAL.findall(result.stdout)}
    kinds.update({name: 'float' if re.search(r'\b(float|double)\b', returns) else 'function'
                  for returns, name in DECLARE.findall(result.stdout)})
    return kinds


_game_text = []


def called(name):
    """name is declared or called as a function somewhere in the game or its SDK: the kind of a name the test's own
    source doesn't declare, which an SDK source the link takes in lacks"""
    if not _game_text:
        _game_text.append('\n'.join(path.read_text(errors='replace') for part in ('sdk', 'src')
                                    for path in sorted(ROOT.glob(f'{part}/**/*.[ch]'))))
    return re.search(rf'\b{re.escape(name)}\s*\(', _game_text[0]) is not None


def stubs_source(names, kinds, m32=False):
    lines = ['/* stubs tools/game_tests.py writes for the names the link lacks */',
             'const char *const game_stub_names[] = {']
    functions = [name for name in names if kinds.get(name) in ('function', 'float')]
    data = [name for name in names if kinds.get(name) not in ('function', 'float')]
    lines += [f'    "{name}",' for name in functions] + ['    0,', '};']
    lines.append(f'long long game_stub_counts[{len(functions) + 1}];')
    lines.append(f'const int game_stub_total = {len(functions)};')
    for index, name in enumerate(functions):
        symbol = f'_{name}' if m32 else name
        directive = (f'.def {symbol}; .scl 2; .type 32; .endef\\n' if WINDOWS else f'.type {symbol}, @function\\n')
        if m32:
            # a 32-bit function returns a float on the x87 stack, which any other must leave empty
            body = (f'incl _game_stub_counts+{8 * index}\\nxorl %eax, %eax\\nxorl %edx, %edx\\n'
                    + ('fldz\\n' if kinds.get(name) == 'float' else '') + 'ret\\n')
        else:
            body = f'incq game_stub_counts+{8 * index}(%rip)\\nxorl %eax, %eax\\nxorps %xmm0, %xmm0\\nret\\n'
        lines.append(f'__asm__(".text\\n.globl {symbol}\\n{directive}.p2align 4\\n{symbol}:\\n{body}");')
    for name in data:
        lines.append(f'__attribute__((aligned(64))) char {name}[65536];')
    return '\n'.join(lines) + '\n'


TEST_FLAGS = re.compile(r'^/\* game-test-flags: (.*?) \*/$', re.M)


def test_flags(test):
    """the flags a test's own comment, `/* game-test-flags: ... */`, adds for its build"""
    return [flag for found in TEST_FLAGS.findall(test.read_text()) for flag in shlex.split(found)]


def console_sources(test, shadow, directory):
    """a directory of the sources the test includes that the native slice builds with some guards at their matching
    side, engine/tools/marks.py's CONSOLE, each as that pass leaves it, or None where the test includes none. A
    shadow's mutant takes the source's place. Each copy keeps the source's name and lines, for the compiler's words
    and the coverage"""
    sys.path.insert(0, str(ROOT / 'engine/tools'))
    import marks  # noqa: E402

    text = test.read_text()
    out = directory / 'console'
    used = False
    for path in marks.CONSOLE:
        relative = Path(*Path(path).parts[1:])
        if f'#include "{relative.as_posix()}"' not in text:
            continue
        mutant = Path(shadow) / relative if shadow else None
        source = mutant if mutant and mutant.exists() else ROOT / path
        try:
            body = f'#line 1 "{path}"\n' + marks.console(path, source.read_text())
        except SystemExit as error:
            # a mutant of a guard's first line, which the slice doesn't build: no program
            raise RuntimeError(str(error)) from None
        target = out / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists() or target.read_text() != body:
            target.write_text(body)
        used = True
    return out if used else None


def build(test, coverage, archive, hosts, shadow=None, directory=None, release='jp', asan=False,
          m32=False):
    """the test's program, or raise with the compiler's or linker's words. A shadow directory's sources come ahead of
    the game's, as a mutant's do; directory is where the program goes. release is a key of RELEASES"""
    variant = variant_name(coverage, asan, m32)
    relative = test.relative_to(TESTS).with_suffix('')
    directory = directory or OUT / variant / release / 'tests' / relative
    obj = directory / 'test.o'
    program = directory / ('test' + EXE)
    console = console_sources(test, shadow, directory)
    flags = [*(['-I', console] if console else []), *(['-I', shadow] if shadow else []), *GAME_FLAGS, *RELEASES[release], *test_flags(test),
             *(COVERAGE_FLAGS if coverage else []), *(ASAN_FLAGS if asan else []), *target_flags(m32)]
    error = compile_object(test.relative_to(ROOT), obj, flags)
    if error:
        raise RuntimeError(error)
    if newer(program, [obj, archive, *hosts]):
        return program
    link = [CC, *([*M32_FLAGS, *M32_LINK] if m32 else []), *(COVERAGE_FLAGS if coverage else []), *(ASAN_FLAGS if asan else []), '-o', program, obj, *hosts]
    libraries = [archive, '-lm'] if not WINDOWS else [archive]
    stubs_c = directory / 'stubs.c'
    stubs_c.write_text(stubs_source([], {}))
    stubs_o = directory / 'stubs.o'
    run([CC, *target_flags(m32), '-c', '-o', stubs_o, stubs_c]).check_returncode()
    result = run([*link, stubs_o, *libraries, '-Wl,--error-limit=0' if WINDOWS else '-Wl,--no-demangle'])
    if result.returncode:
        names = sorted({plain_name(name, m32) for pattern in UNDEFINED for name in pattern.findall(result.stdout + result.stderr)})
        if not names:
            raise RuntimeError(result.stdout + result.stderr)
        kinds = classify(test.relative_to(ROOT), flags)
        kinds.update({name: 'function' for name in names if name not in kinds and called(name)})
        stubs_c.write_text(stubs_source(names, kinds, m32))
        run([CC, *target_flags(m32), '-c', '-o', stubs_o, stubs_c]).check_returncode()
        result = run([*link, stubs_o, *libraries])
        if result.returncode:
            raise RuntimeError(result.stdout + result.stderr)
    return program


def cases(program):
    env = dict(os.environ, LLVM_PROFILE_FILE=str(program.parent / 'list.profraw'))
    result = subprocess.run([str(program), '--list'], capture_output=True, text=True, timeout=60, env=env)
    if result.returncode:
        raise RuntimeError(f'--list failed: {result.stderr}')
    return result.stdout.split()


# where Windows has put something of its own at an address the console's memory needs, which a 32-bit process meets
# at random, the case runs again
NO_ROOM = re.compile(r"can't map 0x|no memory at ")
# a case's exit where it can't run on this host as built, which counts apart: Linux's AddressSanitizer keeps the
# console's hardware addresses for its shadow (fakes/dreamcast_memory.h)
SKIPPED = 77
MAP_TRIES = 40


def asan_left_out():
    """{test::case: why} for the cases AddressSanitizer stops for a reason of their own"""
    listed = TESTS / 'src/smoke/asan_left_out.txt'
    rows = [line.split(None, 1) for line in listed.read_text().splitlines() if line and not line.startswith('#')]
    return dict(rows)


# the characters' sweeps take over 120 s with --m32 on a busy machine
CASE_SECONDS = 300


def run_case(program, case, profiles):
    env = dict(os.environ)
    if profiles:
        env['LLVM_PROFILE_FILE'] = str(profiles / f'{program.parent.name}-{case}-%p-%m.profraw')
    started = time.monotonic()
    try:
        for _ in range(MAP_TRIES):
            result = subprocess.run([str(program), case], capture_output=True, text=True, timeout=CASE_SECONDS, env=env)
            output = (result.stdout + result.stderr).strip()
            code = result.returncode
            if not code or not NO_ROOM.search(output):
                break
    except subprocess.TimeoutExpired:
        output, code = f'timed out after {CASE_SECONDS} s', -1
    return case, code, output, time.monotonic() - started


def source_name(filename):
    """a coverage file name relative to the root, whether the tools wrote it C:/... or /c/..."""
    name = filename.replace('\\', '/')
    drive = re.match(r'([A-Za-z]):/', name)
    root = ROOT.as_posix()
    if drive and root.startswith('/'):
        name = f'/{drive.group(1).lower()}/{name[3:]}'
    elif not drive and re.match(r'[A-Za-z]:/', root):
        mounted = re.match(r'/([a-z])/', name)
        if mounted:
            name = f'{mounted.group(1).upper()}:/{name[3:]}'
    if name.lower().startswith(root.lower() + '/'):
        return name[len(root) + 1:]
    return name


def coverage_report(programs, profiles, all_sources):
    raws = sorted(profiles.glob('*.profraw'))
    if not raws:
        print('no profiles to report')
        return
    merged = OUT / 'coverage' / 'merged.profdata'
    # a list in a file: more profiles than a command line holds. relative, as MSYS2 turns no paths inside it
    listed = OUT / 'coverage' / 'profiles.txt'
    listed.write_text('\n'.join(os.path.relpath(raw, ROOT) for raw in raws) + '\n')
    run([TOOL['llvm-profdata'], 'merge', '-sparse', '-o', merged, f'--input-files={listed}']).check_returncode()
    objects = []
    for program in programs:
        objects += ['-object', program]
    objects[0:1] = []  # the first program is positional
    ignore = r'(engine|sdk|build)[/\\]|[/\\]include[/\\]|\.h$'
    export = run([TOOL['llvm-cov'], 'export', '-summary-only', f'-instr-profile={merged}',
                  f'-ignore-filename-regex={ignore}', *objects])
    export.check_returncode()
    files = {}
    for entry in json.loads(export.stdout)['data'][0]['files']:
        name = source_name(entry['filename'])
        files[name] = entry['summary']
    if all_sources:
        for source in sorted(ROOT.glob('src/**/*.c')):
            name = source.relative_to(ROOT).as_posix()
            if name not in files:
                lines = sum(1 for _ in source.open(errors='replace'))
                files[name] = {'lines': {'count': None, 'covered': 0, 'raw': lines}}
    rows = []
    total = {'lines': [0, 0], 'branches': [0, 0], 'functions': [0, 0]}
    for name in sorted(files):
        summary = files[name]
        cells = []
        for kind in ('lines', 'branches', 'functions'):
            part = summary.get(kind, {})
            count, covered = part.get('count'), part.get('covered', 0)
            if count:
                total[kind][0] += covered
                total[kind][1] += count
                cells.append(f'{covered:>6}/{count:<6} {100 * covered / count:6.1f}%')
            else:
                cells.append(f'{"-":>21}')
        rows.append(f'{name:<48} ' + '  '.join(cells))
    header = f'{"source":<48} {"lines":^21}  {"branches":^21}  {"functions":^21}'
    totals = '  '.join(f'{c:>6}/{n:<6} {100 * c / n if n else 0:6.1f}%' for c, n in total.values())
    text = '\n'.join([header, *rows, f'{"total":<48} {totals}']) + '\n'
    (OUT / 'coverage.txt').write_text(text)
    (OUT / 'coverage.json').write_text(json.dumps(files, indent=1))
    show = run([TOOL['llvm-cov'], 'show', '-format=html', f'-output-dir={OUT / "coverage" / "html"}',
                f'-instr-profile={merged}', f'-ignore-filename-regex={ignore}', '-show-branches=count', *objects])
    print(text if len(rows) < 80 else '\n'.join([header, f'{"total":<48} {totals}']))
    print(f'coverage: {(OUT / "coverage.txt").relative_to(ROOT)}'
          + (f', html: {(OUT / "coverage/html/index.html").relative_to(ROOT)}' if show.returncode == 0 else ''))


def test_files():
    """the tests: the game's sources' under src/ and modules/, and the fakes' own under self/"""
    return sorted(test for part in ('src', 'modules', 'self') for test in (TESTS / part).glob('**/*.c'))


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('tests', nargs='*')
    parser.add_argument('--coverage', action='store_true')
    parser.add_argument('--all-sources', action='store_true')
    parser.add_argument('--asan', action='store_true', help='build with AddressSanitizer')
    parser.add_argument('--m32', action='store_true', help="build for 32 bits, for the console's struct layouts")
    parser.add_argument('-j', '--jobs', type=int, default=os.cpu_count())
    parser.add_argument('-k', dest='pattern', help='only the cases whose name holds this')
    parser.add_argument('-v', '--verbose', action='store_true')
    parser.add_argument('--release', choices=sorted(RELEASES), action='append',
                        help='build for this release alone; both by default')
    args = parser.parse_args()
    if args.m32 and args.asan:
        raise SystemExit('--m32 has no AddressSanitizer')
    if not shutil.which(CC):
        raise SystemExit(f'{CC} is not on PATH')
    tests = test_files()
    if args.tests:
        tests = [t for t in tests if any(want in t.relative_to(ROOT).as_posix() for want in args.tests)]
    if not tests:
        raise SystemExit('no tests')
    archive = sdk_archive(args.coverage, args.jobs, args.m32)
    hosts = host_objects(args.coverage, args.m32)
    profiles = None
    if args.coverage:
        profiles = OUT / 'coverage' / 'profiles'
        shutil.rmtree(profiles, ignore_errors=True)
        profiles.mkdir(parents=True)
    left_out = asan_left_out() if args.asan else {}
    failed = []
    programs = []
    passed = 0
    skipped = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        releases = args.release or list(RELEASES)
        builds = {pool.submit(build, test, args.coverage, archive, hosts, release=release, asan=args.asan,
                              m32=args.m32): (test, release)
                  for test in tests for release in releases}
        runs = []
        for future in concurrent.futures.as_completed(builds):
            test, release = builds[future]
            name = f"{release}:{test.relative_to(TESTS).with_suffix('').as_posix()}"
            try:
                program = future.result()
                programs.append(program)
                for case in cases(program):
                    if args.pattern and args.pattern not in case:
                        continue
                    if f"{name.partition(':')[2]}::{case}" in left_out:
                        skipped += 1
                        continue
                    runs.append((name, pool.submit(run_case, program, case, profiles)))
            except Exception as error:  # a test that doesn't build fails as a whole
                failed.append(f'{name}: does not build\n{error}')
        for name, future in runs:
            case, code, output, seconds = future.result()
            if code == 0:
                passed += 1
                if args.verbose:
                    print(f'  ok    {name}::{case} ({seconds:.2f} s)')
            elif code == SKIPPED:
                skipped += 1
                if args.verbose:
                    print(f'  skip  {name}::{case}: {output}')
            else:
                failed.append(f'{name}::{case} (exit {code})\n{output}')
    for failure in failed:
        print('FAIL  ' + failure)
    print(f'game tests: {passed} passed, {len(failed)} failed, '
          + (f"{skipped} can't run under AddressSanitizer here, " if skipped else '') + f'{len(tests)} test files')
    if args.coverage:
        coverage_report(sorted(programs), profiles, args.all_sources)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
