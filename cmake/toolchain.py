"""Build make dc's toolchain, tools/sh-elf, as dc.mk's recipe does.

    python3 cmake/toolchain.py [--check]

binutils 2.47, and GCC 16.2 for C alone with libgcc, from the sources
tools/SHA256SUMS pins under tools/sh-elf.src/, with dc.mk's configure
flags. It fetches and checks the sources, builds under build/toolchain/,
installs in tools/sh-elf.part, checks GCC installed the programs make dc's
link-time compile runs, writes the receipt, request.txt, and only then puts
tools/sh-elf in place. A package's output goes to build/toolchain/NAME.log,
which a failure names.

The configures and makes run under sh, as make's recipe does. On Windows,
that is MSYS2's: the toolchain is built with MSYS2's own gcc, as under make,
not with the MinGW gcc that builds the host tools, so its receipt names the
host make's does.

--check passes where tools/sh-elf's receipt is the one this file writes.

dc.mk's SH_ELF_REQUEST and this file's request() must hold the same flags: a
toolchain either built is the other's, and each refuses one whose receipt
names another build.
"""

import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

SOURCES = ['binutils/binutils-2.47.tar.xz', 'gcc/gcc-16.2.0/gcc-16.2.0.tar.xz', 'gmp/gmp-6.3.0.tar.xz',
           'mpc/mpc-1.3.1.tar.gz', 'mpfr/mpfr-4.2.1.tar.xz']
BINUTILS = ['--target=sh-elf', '--disable-nls', '--disable-werror', '--without-zstd',
            '--enable-deterministic-archives', '--enable-plugins']
GCC = ['--target=sh-elf', '--enable-languages=c', '--with-newlib', '--without-headers', '--with-endian=little',
       '--with-cpu=m4-single-only', '--disable-multilib', '--disable-nls', '--disable-shared', '--disable-threads',
       '--enable-lto', '--without-isl', '--without-zstd', '--disable-libssp', '--disable-libquadmath',
       '--disable-libgomp']
# GCC names the linker's plugin by the host: Cygwin's and MSYS2's take cyg
LTO_PLUGIN = 'cyglto_plugin.dll' if sys.platform in ('msys', 'cygwin') else 'liblto_plugin.so'
LINK_TIME_TOOLS = ['lto1', 'lto-wrapper', 'collect2', LTO_PLUGIN]


def fail(message):
    print(f'cmake/toolchain.py: {message}', file=sys.stderr)
    sys.exit(1)


def status(label, text):
    print(f'  {label:<6} {text}', flush=True)


def sh(command, env=None):
    """The output of command, run by sh."""
    return subprocess.run(['sh', '-c', command], stdout=subprocess.PIPE, text=True, env=env, check=True).stdout


def shell_env():
    env = dict(os.environ)
    for name in ('MAKEFLAGS', 'MFLAGS', 'MAKELEVEL', 'CFLAGS_FOR_TARGET', 'CPATH', 'C_INCLUDE_PATH'):
        env.pop(name, None)
    if sys.platform in ('msys', 'cygwin'):
        # MSYS2's tools first: its gcc builds the toolchain, as under make
        env['PATH'] = '/usr/bin:' + env.get('PATH', '')
        env['MSYSTEM'] = 'MSYS'
    return env


def pinned():
    lines = [line.split() for line in (ROOT / 'tools/SHA256SUMS').read_text().splitlines()]
    return [f'{digest}  {path}' for digest, path in (l for l in lines if len(l) == 2)
            if path.startswith('tools/sh-elf.src/')]


def request(env):
    # On Windows uname's system name holds the release, as MSYS_NT-10.0-26300,
    # which an update changes, so the receipt names the environment's family
    # alone, as the Makefile's HOST does
    system, machine = sh('uname -s', env).strip(), sh('uname -m', env).strip()
    windows = system.startswith(('MSYS_NT', 'MINGW', 'CYGWIN_NT'))
    host = f'{system.split("_")[0]} {machine}' if windows else f'{system} {machine}'
    words = [*SOURCES, *' '.join(pinned()).split(), 'host', *host.split(), 'binutils', *BINUTILS, 'gcc', *GCC,
             '--with-debug-prefix-map=CURDIR=.']
    return ' '.join(words)


def fetch(source):
    name = Path(source).name
    path = ROOT / 'tools/sh-elf.src' / name
    digests = [line.split()[0] for line in pinned() if line.split()[1] == f'tools/sh-elf.src/{name}']
    if len(digests) != 1:
        fail(f'tools/sh-elf.src/{name}: tools/SHA256SUMS gives it no line, or more than one')
    status('fetch', f'tools/sh-elf.src/{name}')
    digest = hashlib.sha256()
    part = Path(f'{path}.part')
    with urllib.request.urlopen(f'https://ftp.gnu.org/gnu/{source}') as response, open(part, 'wb') as out:
        for chunk in iter(lambda: response.read(1 << 20), b''):
            digest.update(chunk)
            out.write(chunk)
    if digest.hexdigest() != digests[0]:
        fail(f'tools/sh-elf.src/{name}: differs from its line of tools/SHA256SUMS')
    os.replace(part, path)


def package(name, command, env):
    """Run command in build/toolchain/NAME.build, its output added to
    NAME's log."""
    build = ROOT / 'build/toolchain' / f'{name}.build'
    build.mkdir(parents=True, exist_ok=True)
    log = ROOT / 'build/toolchain' / f'{name}.log'
    with open(log, 'ab') as out:
        # cd -P names the directory through no link, as GCC's debug prefix
        # map wants
        result = subprocess.run(['sh', '-c', f'cd -P "$1" && {command}', 'sh', str(build.as_posix())], stdout=out,
                                stderr=subprocess.STDOUT, env=env)
    if result.returncode:
        fail(f'build/toolchain/{name}.log: {name} failed')


def main():
    os.chdir(ROOT)
    env = shell_env()
    jobs = os.environ.get('SA_JOBS') or str(os.cpu_count() or 1)
    status('fetch', 'tools/sh-elf.src')
    shutil.rmtree('tools/sh-elf.src', ignore_errors=True)
    Path('tools/sh-elf.src').mkdir(parents=True)
    for source in SOURCES:
        fetch(source)
    status('build', 'tools/sh-elf')
    shutil.rmtree('build/toolchain', ignore_errors=True)
    shutil.rmtree('tools/sh-elf.part', ignore_errors=True)
    for p in ('binutils', 'gcc', 'gcc/gmp', 'gcc/mpfr', 'gcc/mpc'):
        Path('build/toolchain', p).mkdir(parents=True, exist_ok=True)
        archive = next(Path('tools/sh-elf.src').glob(f'{p.split("/")[-1]}-*.tar.*'))
        subprocess.run(['tar', '-xf', archive.as_posix(), '-C', f'build/toolchain/{p}', '--strip-components=1'],
                       env=env, check=True)
    curdir = sh('pwd', env).strip()
    prefix = f"'{curdir}/tools/sh-elf.part'"
    make = f'make -j{jobs}'
    package('binutils', f'../binutils/configure --prefix={prefix} {" ".join(BINUTILS)}', env)
    package('binutils', f'{make} MAKEINFO=true && make install MAKEINFO=true', env)
    gcc_env = ''
    if sys.platform in ('msys', 'cygwin'):
        # as dc.mk's SH_ELF_GCC_ENV says
        gcc_env = ('gcc_cv_have_decl_fputs_unlocked=no gcc_cv_have_decl_fgets_unlocked=no && '
                   'export gcc_cv_have_decl_fputs_unlocked gcc_cv_have_decl_fgets_unlocked && ')
    package('gcc', f'PATH={prefix}/bin:$PATH && export PATH && {gcc_env}../gcc/configure --prefix={prefix} '
                   f'{" ".join(GCC)} \'--with-debug-prefix-map={curdir}=.\' && '
                   f'{make} all-gcc configure-target-libgcc MAKEINFO=true && '
                   f'{make} -C sh-elf/libgcc libgcc_tm.h && {make} all-target-libgcc MAKEINFO=true && '
                   'make install-gcc install-target-libgcc MAKEINFO=true', env)
    for tool in LINK_TIME_TOOLS:
        if not list(Path('tools/sh-elf.part/libexec/gcc/sh-elf').glob(f'*/{tool}')):
            fail(f"tools/sh-elf.part: GCC's build installed no {tool}, which make dc's link-time compile runs")
    Path('tools/sh-elf.part/request.txt').write_text(request(env) + '\n')
    shutil.rmtree('tools/sh-elf', ignore_errors=True)
    os.replace('tools/sh-elf.part', 'tools/sh-elf')
    shutil.rmtree('tools/sh-elf.src', ignore_errors=True)
    shutil.rmtree('build/toolchain', ignore_errors=True)


def check():
    """Pass where tools/sh-elf's receipt is this file's request."""
    receipt = Path(ROOT / 'tools/sh-elf/request.txt')
    held = ' '.join(receipt.read_text().split()) if receipt.exists() else ''
    sys.exit(0 if held == request(shell_env()) else 1)


if __name__ == '__main__':
    if sys.argv[1:] == ['--check']:
        check()
    main()
