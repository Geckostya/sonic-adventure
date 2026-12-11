"""Run one step of the CMake build, from the tree's top.

    python3 cmake/step.py [OPTIONS] [--] [PROGRAM ARGS...]

The tools under tools/ take their paths from the top of the tree, as make
runs them, and Ninja runs each command in build/. step.py moves to the top,
where tools/ keeps Python's bytecode under build/pycache, and runs PROGRAM
with ARGS: a .py file in this interpreter, as its __main__, or any other
program as a process. An argument @@FILE stands for the words FILE holds, so
a command names a long list, such as the C sources of a route, without a
command line past cmd.exe's 8191 characters.

Options, done in this order:

--mkdir DIR       make DIR and its parents first
--rm PATH         remove PATH, a file or a tree, first
--depfile IN OUT  once PROGRAM passes, write OUT, the depfile Ninja reads,
                  from IN, make's: each path relative to build/
--touch FILE      once PROGRAM passes, set FILE's time to now, making it
--zeros LIST      write 0 and a line break to each file LIST names, each
                  that doesn't hold it
--verify ORIGINAL check ORIGINAL against its line of SHA256SUMS
--same A B        fail, with MESSAGE, unless A and B hold the same bytes
--message TEXT    what --same prints where it fails
--sha256 LIST     check each line of LIST, a hash and a path, as
                  sha256sum -c --quiet does
--checked LIST    check the line of SHA256SUMS for each path LIST names
--status LABEL TEXT  print a status line, as make's status does
--env NAME=VALUE  set NAME in the environment PROGRAM runs in
--concat OUT FILE... write OUT, the FILEs joined
--unpack GDI IMAGE PATH...  extract each PATH, a file under orig/, from
                  IMAGE, a .gdi, with GDI, build/gdi, check each against
                  SHA256SUMS, and only then move them into orig/
--offsets TABLES ORPHANED  copy into offsets/ each table of TABLES whose
                  stub build gives another, and remove each of ORPHANED
--fetch-sh4zam    fetch each file of SH4ZAM's that tools/SHA256SUMS lists
                  and is missing or differs, check it against its line,
                  remove each other file under tools/sh4zam/, and write
                  tools/sh4zam/fetched.txt, as dc.mk's fetch does
"""

import hashlib
import os
import re
import runpy
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def words(path):
    return Path(path).read_text().split()


def expand(args):
    out = []
    for arg in args:
        if arg.startswith('@@'):
            out.extend(words(arg[2:]))
        else:
            out.append(arg)
    return out


def status(label, text):
    print(f'  {label:<6} {text}', flush=True)


def fail(message):
    print(message, file=sys.stderr, flush=True)
    sys.exit(1)


def parse_depfile(text):
    """The targets and prerequisites of make's depfile, as lists of paths."""
    text = text.replace('\\\n', ' ')
    pairs = []
    for line in text.splitlines():
        if ':' not in line:
            continue
        # a Windows drive's colon is no separator
        index = line.find(': ')
        if index < 0:
            index = line.rfind(':') if line.rstrip().endswith(':') else line.find(':')
        targets, prerequisites = line[:index], line[index + 1:]
        pairs.append((targets.split(), prerequisites.split()))
    return pairs


def ninja_depfile(sources, out, exclude=()):
    """Write out, the depfile Ninja reads, from make's depfiles sources: the
    first target of the first, and every prerequisite of each but those of
    exclude, which the command writes itself, relative to build/."""
    build = ROOT / 'build'
    target = None
    prerequisites = []
    seen = set()
    for source in sources:
        for targets, each in parse_depfile(Path(source).read_text()):
            if target is None and targets:
                target = targets[0]
            for path in each:
                if path not in seen and path not in exclude:
                    seen.add(path)
                    prerequisites.append(path)

    def relative(path):
        # a Windows compiler names its own headers C:/..., which MSYS's
        # Python takes for a relative path; Ninja takes them as they are
        if re.match(r'[A-Za-z]:[/\\]', path):
            return path.replace('\\', '/').replace(' ', '\\ ')
        return Path(os.path.relpath(ROOT / path, build)).as_posix().replace(' ', '\\ ')

    text = f'{relative(target)}: {" ".join(map(relative, prerequisites))}\n'
    out = Path(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text)


def sums():
    # SHA256SUMS's lines, and each release's of versions/, whose paths lie
    # under orig/ in a directory of their own (ENGINE.md#versions)
    lines = {}
    for listed in [ROOT / 'SHA256SUMS', *sorted((ROOT / 'versions').glob('*/SHA256SUMS'))]:
        for line in listed.read_text().splitlines():
            digest, _, path = line.partition('  ')
            lines.setdefault(path, []).append(digest)
    return lines


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as file:
        for chunk in iter(lambda: file.read(1 << 20), b''):
            digest.update(chunk)
    return digest.hexdigest()


def check_lines(lines):
    # sha256sum -c --quiet: name each file that fails, and fail
    failed = 0
    for digest, path in lines:
        try:
            ok = sha256(path) == digest
        except OSError:
            print(f'{path}: FAILED open or read', flush=True)
            failed += 1
            continue
        if not ok:
            print(f'{path}: FAILED', flush=True)
            failed += 1
    if failed:
        fail(f'WARNING: {failed} computed checksum{"s" if failed > 1 else ""} did NOT match')


def unpack(gdi, image, paths):
    """Extract paths, each under the directory of image, orig/ or a
    release's orig/VERSION/, from image with gdi, and move them there only
    once each matches its line of SHA256SUMS, so a failed check leaves the
    directory as it was."""
    status('gdi', image)
    shutil.rmtree('build/unpack', ignore_errors=True)
    top = Path(image).parent.as_posix()
    names = [path[len(top) + 1:] for path in paths]
    result = subprocess.run([gdi, 'extract', image, 'build/unpack', *names])
    if result.returncode:
        sys.exit(result.returncode)
    lines = sums()
    for name in names:
        digests = lines.get(f'{top}/{name}')
        if not digests:
            fail(f'{top}/{name}: not in SHA256SUMS')
        if sha256(f'build/unpack/{name}') not in digests:
            fail(f"{image}: its {name} isn't the original")
    for name in names:
        Path(top, name).parent.mkdir(parents=True, exist_ok=True)
        os.replace(f'build/unpack/{name}', f'{top}/{name}')


SH4ZAM_AT = 'https://raw.githubusercontent.com/gyrovorbis/sh4zam/4fb8aa074384826069528b5c767720c008f88c80'


def fetch_sh4zam():
    import urllib.request
    pinned = [line.split(None, 1) for line in Path('tools/SHA256SUMS').read_text().splitlines()
              if len(line.split()) == 2 and line.split()[1].startswith('tools/sh4zam/')]
    if not pinned:
        fail('tools/SHA256SUMS: no line for a file under tools/sh4zam/, so the build removes none')
    root = Path('tools/sh4zam')
    if root.is_dir():
        for path in root.rglob('*'):
            if path.is_symlink() and path.is_dir():
                fail(f'{path.as_posix()}: a link to a directory, which the build writes no file through; remove it')
    Path('tools/sh4zam/fetched.txt').unlink(missing_ok=True)
    for digest, name in pinned:
        path = Path(name)
        if path.exists() and sha256(name) == digest:
            continue
        status('fetch', name)
        path.parent.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(f'{SH4ZAM_AT}/{name[len("tools/sh4zam/"):]}') as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != digest:
            fail(f'{name}: the fetch differs from its line of tools/SHA256SUMS')
        part = Path(f'{name}.part')
        part.write_bytes(data)
        os.replace(part, path)
    kept = {name for _, name in pinned}
    for path in sorted(root.rglob('*')):
        if (path.is_file() or path.is_symlink()) and path.as_posix() not in kept:
            path.unlink()
    for digest, name in pinned:
        if sha256(name) != digest:
            fail('tools/sh4zam: a file differs from its line of tools/SHA256SUMS; the build fetches it again')
    Path('tools/sh4zam/fetched.txt').write_text(''.join(f'{d}  {n}\n' for d, n in pinned))


def run(program, args):
    if program.endswith('.py'):
        tool = Path(program)
        sys.argv = [str(tool), *args]
        sys.path.insert(0, str(tool.parent))
        try:
            runpy.run_path(str(tool), run_name='__main__')
        except SystemExit as stop:
            if stop.code not in (None, 0):
                raise
        return
    # a program the build made sits in build/; one named by its path alone
    # runs from there
    result = subprocess.run([program, *args])
    if result.returncode:
        sys.exit(result.returncode)


def main(argv):
    os.chdir(ROOT)
    os.environ['PYTHONPYCACHEPREFIX'] = 'build/pycache'
    sys.pycache_prefix = 'build/pycache'
    argv = expand(argv)
    depfiles = []
    touch = []
    message = None
    same = None
    i = 0
    while i < len(argv) and argv[i].startswith('--'):
        option = argv[i]
        if option == '--':
            i += 1
            break
        if option == '--mkdir':
            Path(argv[i + 1]).mkdir(parents=True, exist_ok=True)
            i += 2
        elif option == '--rm':
            path = Path(argv[i + 1])
            if path.is_dir():
                shutil.rmtree(path)
            elif path.exists():
                path.unlink()
            i += 2
        elif option == '--depfile':
            depfiles.append((argv[i + 1], argv[i + 2]))
            i += 3
        elif option == '--touch':
            touch.append(argv[i + 1])
            i += 2
        elif option == '--env':
            name, _, value = argv[i + 1].partition('=')
            os.environ[name] = value
            i += 2
        elif option == '--concat':
            out = argv[i + 1]
            j = i + 2
            parts = []
            while j < len(argv) and not argv[j].startswith('--'):
                parts.append(Path(argv[j]).read_bytes())
                j += 1
            Path(out).write_bytes(b''.join(parts))
            i = j
        elif option == '--unpack':
            unpack(argv[i + 1], argv[i + 2], argv[i + 3:])
            i = len(argv)
        elif option == '--offsets':
            for table in words(argv[i + 1]):
                built = Path('build', table)
                if not Path(table).exists() or Path(table).read_bytes() != built.read_bytes():
                    status('offset', table)
                    Path(table).parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(built, table)
            for table in words(argv[i + 2]):
                status('remove', table)
                Path(table).unlink()
            i += 3
        elif option == '--fetch-sh4zam':
            fetch_sh4zam()
            i += 1
        elif option == '--status':
            status(argv[i + 1], argv[i + 2])
            i += 3
        elif option == '--zeros':
            for path in words(argv[i + 1]):
                path = Path(path)
                if not path.exists() or path.read_bytes() != b'0\n':
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_bytes(b'0\n')
            i += 2
        elif option == '--verify':
            original = argv[i + 1]
            digests = sums().get(original)
            if not digests:
                fail(f'{original}: not in SHA256SUMS')
            if sha256(original) not in digests:
                fail(f'{original}: not the original file; replace it')
            i += 2
        elif option == '--message':
            message = argv[i + 1]
            i += 2
        elif option == '--same':
            same = (argv[i + 1], argv[i + 2])
            i += 3
        elif option == '--sha256':
            check_lines([line.split(None, 1) for line in Path(argv[i + 1]).read_text().splitlines() if line])
            i += 2
        elif option == '--checked':
            lines = sums()
            check_lines([(digest, path) for path in words(argv[i + 1]) for digest in lines.get(path, [])])
            i += 2
        else:
            fail(f'step.py: no option {option}')
    if same is not None:
        a, b = (Path(path).read_bytes() if Path(path).exists() else None for path in same)
        if a is None or a != b:
            fail(message or f'{same[0]}: differs from {same[1]}')
    if i < len(argv):
        run(argv[i], argv[i + 1:])
    for source, out in depfiles:
        ninja_depfile([source], out)
    for path in touch:
        path = Path(path)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.touch()
        os.utime(path)


if __name__ == '__main__':
    main(sys.argv[1:])
