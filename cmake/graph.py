"""Write the CMake build's graph of the matching build.

    python3 cmake/graph.py OUT

CMake runs this as it configures, from the top of the tree, and includes
OUT, build/graph.cmake: a custom command for each file the Makefile's
rules build for make and make check, with the same commands, the same
inputs and the same lists. The lists come from the tree and its tables, as
the Makefile's do; config/compilers.mk's routes and flags come from
cmake/compilers.py.

Every path a command takes is from the top of the tree, as the tools want
them, and cmake/step.py and cmake/shc.py run there. A command's OUTPUT and
DEPENDS name files by ${S}, the top of the tree, and ${B}, build/. The
graph names its tools by CMake's variables: ${SA_PYTHON}, the Python that
runs the tools; ${SA_CC}, the C compiler that writes the dependencies; R10,
R26 and R32, the releases of SHC; ${SA_LAUNCHER}, what runs them, if
anything; and the host tools' targets.

OUT is written only where its text changes. build/headers.txt and
build/tables.txt, the inventories of the headers and tables, likewise: each
object depends on the first, so a header added or removed under the
sources' roots compiles each object again, as under make.
"""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / 'cmake'), str(ROOT / 'tools')]

import compilers as cc  # noqa: E402
import dc  # noqa: E402
import images  # noqa: E402
import tables  # noqa: E402

ROOTS = ['src', 'sdk', 'modules', 'events', 'loader']
CONFIG_TOOLS = ['tools/config.py', 'tools/images.py', 'tools/tables.py', 'tools/tool.py']
DATA_TOOLS = ['tools/data.py', 'tools/items.py', 'tools/cdata.py', 'tools/csource.py', 'tools/layout.py',
              'tools/offsets.py', 'tools/shc_listing.py', '${SA_CONFIG_TOOLS}']
SPLICE_TOOLS = ['tools/splice.py', 'tools/bodies.py', '${SA_CONFIG_TOOLS}', 'tools/link.py', 'tools/shc_object.py',
                'tools/code_ranges.py']
LINK_TOOLS = ['tools/link.py', 'tools/shc_object.py', '${SA_CONFIG_TOOLS}']

GAME_INC = 'sdk/include,src,modules,events,build/gen/src,build/gen/modules,build/gen/events,build/gen/sdk'
STUB_INC = 'sdk/include,src,modules,events,build/stub/src,build/stub/modules,build/stub/events,build/stub/sdk'
GEN_INC = 'sdk/include,src,modules'
SDK_INC = 'sdk/include,sdk,modules,.,build/gen/sdk,build/gen/modules,build/gen/loader'
SDK_STUB_INC = 'sdk/include,sdk,modules,.,build/stub/sdk,build/stub/modules,build/stub/loader'
R26_SDK_INC = 'sdk/include'
R32_SDK_INC = 'sdk/include,sdk'
ASMCODE_INC = 'sdk/include,src'
LOADER_INC = 'sdk/include,.'

BODY_INCLUDE = re.compile(r'include "[A-Za-z0-9_/]*\.inc"$', re.M)
STUB_INCLUDE = re.compile(r'include "([A-Za-z0-9_/]*\.inc)"$', re.M)


def fail(message):
    print(f'cmake/graph.py: {message}', file=sys.stderr)
    sys.exit(1)


def find(roots, suffix):
    return sorted(path for root in roots for path in cc.find(root, suffix))


def o(path, suffix='.obj'):
    # a source's object, under build/
    return f'build/{path.rsplit(".", 1)[0]}{suffix}'


def stub(path, suffix='.obj'):
    return f'build/stub/{path.rsplit(".", 1)[0]}{suffix}'


def keep(path, text):
    # write text to path unless it holds it already
    path = Path(path)
    if not path.exists() or path.read_text() != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)


class Graph:
    def __init__(self):
        self.blocks = []
        self.lists = {}

    def place(self, path):
        """path, from the top of the tree, as CMake names it: quoted where
        it holds a space, a parenthesis or a semicolon."""
        if path.startswith('$'):
            return path
        if path.startswith('build/'):
            path = '${B}/' + path[len('build/'):]
        else:
            path = '${S}/' + path
        if any(c in path for c in ' ();"\\#'):
            return '"' + path.replace('\\', '\\\\').replace('"', '\\"').replace(';', '\\;') + '"'
        return path

    def listfile(self, name, items):
        """A list file under build/lists/, which step.py reads as @@FILE."""
        path = f'build/lists/{name}.txt'
        keep(path, ''.join(f'{item}\n' for item in items))
        return path

    @staticmethod
    def quote(arg):
        arg = str(arg)
        if arg.startswith('${') and arg.endswith('}') and arg.count('${') == 1:
            return arg
        if '${' in arg:
            return '"' + arg.replace('\\', '\\\\').replace('"', '\\"') + '"'
        level = ''
        while f']{level}]' in arg:
            level += '='
        return f'[{level}[{arg}]{level}]'

    def command(self, outputs, depends, argv, comment=None, depfile=None, script='step', more=()):
        lines = ['add_custom_command(OUTPUT']
        lines += [f'  {self.place(path)}' for path in outputs]
        if depends:
            lines.append(' DEPENDS')
            lines += [f'  {self.place(path)}' if not path.startswith('$') else f'  {path}'
                      for path in dict.fromkeys(depends)]
        if depfile:
            lines.append(f' DEPFILE {self.place(depfile)}')
        script = {'step': '${SA_STEP}', 'shc': '${SA_SHC}', 'gcc': '${SA_GCC}'}[script]
        lines.append(f' COMMAND ${{SA_PYTHON}} {script}')
        lines += [f'  {self.quote(arg)}' for arg in argv]
        for each in more:
            # a further command, through step.py
            lines.append(' COMMAND ${SA_PYTHON} ${SA_STEP}')
            lines += [f'  {self.quote(arg)}' for arg in each]
        if comment:
            lines.append(f' COMMENT {self.quote(comment)}')
        lines.append(' VERBATIM)')
        self.blocks.append('\n'.join(lines))

    def text(self):
        return '\n'.join(self.blocks) + '\n'


def tool_inline(paths):
    """The C sources under paths holding inline assembly, as make's
    inline_asm reads them from tools/tags.py --inline."""
    result = subprocess.run([sys.executable, 'tools/tags.py', '--inline', *paths], stdout=subprocess.PIPE, text=True)
    if result.returncode:
        fail("tools/tags.py --inline failed; can't tell which sources hold inline assembly")
    return result.stdout.split()


def rows(path):
    for line in Path(path).read_text().splitlines():
        fields = line.split('#', 1)[0].split()
        if fields:
            yield fields


def main(argv):
    if len(argv) not in (1, 2):
        fail('usage: python3 cmake/graph.py OUT [VERSION]')
    out = argv[0]
    # the release whose disc the PC game reads: jp, the reference, orig/'s,
    # or a directory of versions/ (ENGINE.md#versions)
    version = argv[1] if len(argv) == 2 else 'jp'
    if version != 'jp' and not Path('versions', version, 'SHA256SUMS').is_file():
        fail(f'SA_VERSION={version}: no such release; versions/ holds none of that name')
    import os
    os.chdir(ROOT)
    g = Graph()

    movie_sdk = cc.movie_sdk()
    loader_sdk = cc.loader_sdk()
    loader_c = cc.loader_c()
    runtime_c = cc.runtime_c()
    kamui_c = cc.kamui_c()
    inline_c = tool_inline(['sdk', 'src', *movie_sdk])
    unsettled = sorted(set(tool_inline(['modules', 'events', 'loader'])) - set(movie_sdk))
    if unsettled:
        fail(f'{" ".join(unsettled)}: no rule gives this inline assembly its release and flags; '
             'see TOOLCHAIN.md#c-for-shc')
    patched_c, grafted_c, donor_c = cc.PATCHED_C, cc.GRAFTED_C, cc.DONOR_C
    asmcode = [c for c in inline_c if c not in set(patched_c) | set(grafted_c) | {donor_c}]

    game_found = find(['src', 'modules', 'events'], '.c')
    excluded = set(asmcode) | set(patched_c) | set(movie_sdk) | set(loader_sdk) | set(cc.NONMATCHING_C)
    r32_game = [c for c in game_found if c not in excluded] + loader_c + kamui_c
    excluded = (set(patched_c) | set(grafted_c) | {donor_c} | set(cc.R26_C) | set(cc.R32_C) | set(asmcode)
                | set(runtime_c) | set(kamui_c))
    r10_sdk = [c for c in find(['sdk'], '.c') + movie_sdk + loader_sdk if c not in excluded]
    routes = {}
    for route, sources in (('r32_game', r32_game), ('r10_sdk', r10_sdk), ('runtime', runtime_c),
                           ('patched', patched_c), ('grafted', grafted_c), ('r26', cc.R26_C), ('r32_sdk', cc.R32_C),
                           ('asmcode', asmcode)):
        for source in sources:
            routes.setdefault(source, route)
    asm_src = find(ROOTS, '.src')
    conflicts = sorted({o(s) for s in asm_src} & {o(c) for c in routes})
    if conflicts:
        fail(f'{" ".join(conflicts)}: a .c and a .src would build one object')

    # The gen/ ranges, and the links of each source in each image
    gen = sorted({row[0] for path in sorted(images.CONFIG.glob('*/splits.txt'))
                  for row in tables.table(path) if row[0].startswith('gen/')})
    gen_conf = sorted({f.split('/')[1] for f in gen})
    links = set()
    for path in sorted(Path('config').glob('*/splits.txt')):
        conf = path.parent.name
        for fields in rows(path):
            if len(fields) >= 4 and '/' in fields[0]:
                links.add(f'build/{conf}/{re.sub(r"[.][a-z]+$", ".bin", fields[0])}')
    links = sorted(links)

    def image(link):
        return link.split('/')[1]

    def stem(link):
        # the source's path, less its suffix, of a link
        return link.split('/', 2)[2][:-len('.bin')]

    placed = {f'build/{stem(link)}.obj' for link in links}
    unplaced = sorted({o(c) for c in routes} | {o(s) for s in asm_src})
    unplaced = [p for p in unplaced if p not in placed]
    if unplaced:
        fail(f'{" ".join(p[len("build/"):-len(".obj")] for p in unplaced)} has no row in any splits.txt')

    files = images.files()
    disc = [files[name] for name in images.binaries()]
    aliases = [f'SONICADV/{alias}.PRS' for alias in images.EVENT_ALIASES]
    motions = [files[name] for name in images.motions()]
    orig = [f'orig/{f}' for f in disc + aliases + motions]
    decoded = [f'build/{f[:-4]}.BIN' for f in disc if f.endswith('.PRS')]
    image_files = [f'build/{f}' for f in disc] + decoded
    confs = {Path(f).stem.lower(): f for f in disc}
    motion_confs = {Path(f).stem.lower(): f for f in motions}

    def disc_image(conf):
        if version != 'jp':
            return f'build/version/{version}/{conf}.bin'
        f = confs.get(conf) or motion_confs[conf]
        return f'build/gen/img/{Path(f).stem}.BIN' if f.endswith('.PRS') else f'orig/{f}'

    # another release's images: those its maps lay out, each from its file in
    # orig/VERSION/
    version_orig = {} if version == 'jp' else {
        path.stem: f'orig/{version}/{files[path.stem]}' for path in sorted(Path('versions', version, 'maps').glob('*.txt'))}

    def verified(path):
        return [f'build/verified/{path[len("orig/"):]}.ok'] if path.startswith('orig/') else []

    imports = Path('config/1st_read/imports.txt')
    imported = sorted({f'config/{fields[1]}/symbols.txt' for fields in rows(imports) if len(fields) > 1}) \
        if imports.exists() else []

    tabled_cache = {}

    def tabled(conf):
        if conf in tabled_cache:
            return tabled_cache[conf]
        found = [f'config/{conf}/splits.txt', f'config/{conf}/symbols.txt', 'config/1st_read/symbols.txt']
        if conf == '1st_read':
            found += ([imports.as_posix()] if imports.exists() else []) + imported
        tabled_cache[conf] = [path for path in found if Path(path).exists() or path.endswith('splits.txt')]
        return tabled_cache[conf]

    # The body sources, their stub includes, and the stub objects
    body_c = sorted(c for c in find(ROOTS, '.c') if BODY_INCLUDE.search(Path(c).read_text(errors='replace')))
    stub_incs = {}
    for c in body_c:
        root = c.split('/', 1)[0]
        stub_incs[c] = sorted({f'build/stub/{root}/{inc}'
                               for inc in STUB_INCLUDE.findall(Path(c).read_text(errors='replace'))})
    all_stub_incs = sorted({inc for incs in stub_incs.values() for inc in incs})
    texts = [inc for inc in all_stub_incs if inc.endswith('/text.inc')]
    values = [inc for inc in all_stub_incs if inc.endswith('/values.inc')]
    zeros = [inc for inc in all_stub_incs if not inc.endswith(('/text.inc', '/values.inc'))]
    unstubbed = [c for c in body_c if routes.get(c) in ('r26', 'r32_sdk', 'runtime', 'grafted', 'asmcode')
                 or c.startswith('events/shared/sdk/') or c in loader_c
                 or (routes.get(c) == 'patched' and c.startswith('src/'))]
    if unstubbed:
        fail(f'{" ".join(unstubbed)}: no rule builds this body source\'s stub on its route; '
             'see TOOLCHAIN.md#stub-and-full-builds')
    body_set = set(body_c)
    body_links = [link for link in links if f'{stem(link)}.c' in body_set]
    stub_links = [link.replace('build/', 'build/stub/', 1) for link in body_links]
    gen_set = set(gen)
    gen_links = [link for link in links if f'{stem(link)}.c' in gen_set]
    checked = sorted(set(links) - set(body_links) - set(gen_links)) + stub_links
    expected = orig + checked + body_links + decoded
    # another release's build reads its own disc's files alone
    sums_file = 'SHA256SUMS'
    if version != 'jp':
        orig, sums_file = sorted(version_orig.values()), f'versions/{version}/SHA256SUMS'

    # each source's reads: each body source's, and each C source
    # 1ST_READ.BIN's splits.txt places
    first = {f'{stem(link)}.c' for link in links if image(link) == '1st_read'}
    reads = sorted(set(body_c) | {c for c in routes if c in first})

    homes = {}
    for link in links:
        homes.setdefault(stem(link), image(link))

    def home(c):
        if c[:-2] not in homes:
            fail(f'{c}: no image links it')
        return homes[c[:-2]]

    headers = sorted(p for p in find(ROOTS, '.h'))
    keep('build/headers.txt', ' '.join(headers) + '\n')
    table_files = sorted(p.as_posix() for p in Path('config').glob('*/*.txt'))
    keep('build/tables.txt', ' '.join(table_files) + '\n')

    shckit = '${SA_SHCKIT}'
    prskit = '${SA_PRSKIT}'
    shckit_dep = '${SA_SHCKIT_DEP}'
    prskit_dep = '${SA_PRSKIT_DEP}'

    obj_deps = ['build/headers.txt']

    def compile_c(source, obj, route, stubbed=False):
        """The command that builds obj from source on route."""
        target = obj
        if route == 'r32_game':
            variable, rel = 'GAME', '${R32}'
            include = STUB_INC if stubbed else (LOADER_INC if source in loader_c else GAME_INC)
        elif route in ('r10_sdk', 'patched', 'grafted', 'asmcode'):
            variable, rel = 'SDK', '${R10}'
            if route == 'asmcode':
                include = SDK_INC if source in movie_sdk else ASMCODE_INC
            elif route == 'patched':
                include = (SDK_STUB_INC if stubbed else
                           (ASMCODE_INC if source.startswith('src/') else SDK_INC))
            else:
                include = SDK_STUB_INC if stubbed else SDK_INC
        elif route == 'runtime':
            variable, rel, include = 'RUNTIME', '${R32}', R32_SDK_INC
        elif route == 'r26':
            variable, rel, include = 'SDK', '${R26}', R26_SDK_INC
        elif route == 'r32_sdk':
            variable, rel, include = 'SDK', '${R32}', R32_SDK_INC
        else:
            fail(f'{source}: no route {route}')
        flags = cc.flags(target, variable)
        if stubbed:
            kind = 'patched' if route == 'patched' else 'stub'
        else:
            kind = {'patched': 'patched', 'grafted': 'grafted', 'asmcode': 'asmcode'}.get(route, 'machine')
        if cc.ALIGN.get(obj) and kind != 'patched':
            fail(f'{obj}: its recipe runs no tools/align.py, so it takes no ALIGN')
        args = [kind, '--source', source, '--object', obj, '--release', rel, '--include', include,
                '--r32', '${R32}', '--launcher=${SA_LAUNCHER}', '--cc', '${SA_CC}', '--define', 'DREAMCAST',
                *[f'--flag={flag}' for flag in flags]]
        deps = [source, *obj_deps]
        releases = ['${R10_FILES}'] if rel == '${R10}' else ['${R26_FILES}'] if rel == '${R26}' else []
        releases.append('${R32_FILES}')
        if kind in ('asmcode', 'patched', 'grafted'):
            args += [f'--asmflag={flag}' for flag in cc.ASMFLAGS]
        if kind in ('patched', 'grafted'):
            patches = cc.PATCHES.get(obj)
            if not patches:
                fail(f'{source}: no PATCHES names the patches shckit applies to it')
            args += ['--shckit', shckit, *[f'--patch={p}' for p in patches]]
            deps += [shckit_dep, 'tools/tool.py']
            if obj in cc.ALIGN:
                args += ['--align', *cc.ALIGN[obj]]
                deps.append('tools/align.py')
        if kind == 'grafted':
            args += ['--donor', donor_c]
            deps += [donor_c, 'tools/graft.py']
        if obj in cc.ADMITTED:
            args += ['--admitted', cc.ADMITTED[obj]]
        outputs = [obj]
        if kind in ('asmcode', 'patched', 'grafted', 'stub'):
            outputs.append(obj[:-4] + '.lis')
        label = {'${R32}': 'r32', '${R10}': 'r10', '${R26}': 'r26'}[rel]
        note = ''
        if kind in ('patched', 'grafted'):
            note = f' ({"graft, " if kind == "grafted" else ""}shckit {" ".join(cc.PATCHES[obj])}' + \
                (f', align {" ".join(cc.ALIGN[obj])}' if obj in cc.ALIGN else '') + ')'
        if stubbed:
            note = f' (stubs{", shckit " + " ".join(cc.PATCHES[obj]) if kind == "patched" else ""})'
        return outputs, deps + releases, args, f'{label} {source}{note}'

    # host tools and the zero bodies
    g.command(['build/stub/zeros.stamp', *zeros], [],
              ['--zeros', g.listfile('zeros', zeros), '--touch', 'build/stub/zeros.stamp'],
              f'zeros {len(zeros)} stub bodies')
    for inc in texts:
        source = inc[len('build/stub/'):-len('/text.inc')] + '.c'
        g.command([inc], [source, '${SA_DATA_TOOLS}'], ['tools/data.py', '--texts', source, inc])
    for inc in values:
        source = inc[len('build/stub/'):-len('/values.inc')] + '.c'
        g.command([inc], [source, '${SA_DATA_TOOLS}'], ['tools/data.py', '--values', source, inc])

    # the objects of the sources
    for source, route in sorted(routes.items()):
        obj = o(source)
        outputs, deps, args, label = compile_c(source, obj, route)
        if source in body_set:
            deps.append(f'build/gen/{source[:-2]}/bodies.txt')
        g.command(outputs, deps, args, label, depfile=f'{obj}.nd', script='shc')
    for source in asm_src:
        obj = o(source)
        g.command([obj, obj[:-4] + '.lis'], [source, '${R32_FILES}'],
                  ['asm', '--source', source, '--object', obj, '--r32', '${R32}', '--launcher=${SA_LAUNCHER}',
                   *[f'--asmflag={flag}' for flag in cc.ASMFLAGS]], f'asm {source}', script='shc')

    # the stubs, and the tables of offsets they give
    for source in body_c:
        obj = stub(source)
        outputs, deps, args, label = compile_c(source, obj, routes[source], stubbed=True)
        deps.append('build/stub/zeros.stamp')
        deps += [inc for inc in stub_incs[source] if inc.endswith(('/text.inc', '/values.inc'))]
        g.command(outputs, deps, args, label, depfile=f'{obj}.nd', script='shc')

    def reads_include(source):
        if source in body_set:
            route = routes[source]
            return SDK_STUB_INC if route in ('r10_sdk', 'patched') else STUB_INC
        route = routes[source]
        if route == 'r32_game':
            return LOADER_INC if source in loader_c else GAME_INC
        if route in ('r10_sdk', 'grafted'):
            return SDK_INC
        if route in ('runtime', 'r32_sdk'):
            return R32_SDK_INC
        if route == 'patched':
            return ASMCODE_INC if source.startswith('src/') else SDK_INC
        if route == 'r26':
            return R26_SDK_INC
        if route == 'asmcode':
            return SDK_INC if source in movie_sdk else ASMCODE_INC
        fail(f'{source}: no route for its reads')

    for source in reads:
        target = f'build/reads/{source[:-2]}.d'
        deps = [source, *obj_deps]
        if source in body_set:
            deps.append('build/stub/zeros.stamp')
            deps += [inc for inc in stub_incs[source] if inc.endswith(('/text.inc', '/values.inc'))]
        g.command([target], deps,
                  ['reads', '--source', source, '--object', target, '--include', reads_include(source),
                   '--cc', '${SA_CC}', '--define', 'DREAMCAST'], depfile=f'{target}.nd', script='shc')

    offsets = sorted(f'offsets/{c[:-2]}.txt' for c in body_c)
    missing = [t for t in offsets if not Path(t).exists()]
    for table in offsets:
        source = table[len('offsets/'):-len('.txt')] + '.c'
        built = f'build/{table}'
        g.command([built], [source, stub(source), f'build/reads/{source[:-2]}.d', '${SA_DATA_TOOLS}'],
                  ['tools/data.py', '--offsets', source, stub(source, '.lis'), f'build/reads/{source[:-2]}.d', built])
        message = (f'{table}: differs from {built}, which {source}\'s stub build gives. cmake --build build '
                   '--target offsets writes it; see TOOLCHAIN.md#stub-and-full-builds')
        if table in missing:
            message = (f'{table}: missing; it records where {source}\'s data sits in the original. cmake --build '
                       'build --target offsets writes it; a renamed source takes a git mv; '
                       'see TOOLCHAIN.md#stub-and-full-builds')
        g.command([built[:-4] + '.ok'], [built] + ([] if table in missing else [table]),
                  ['--message', message, '--same', table, built, '--touch', built[:-4] + '.ok'])
    orphaned = sorted(set(p.as_posix() for p in Path('offsets').rglob('*.txt')) - set(offsets)) \
        if Path('offsets').is_dir() else []

    # the bodies, from the disc
    for source in body_c:
        conf = home(source)
        dimg = disc_image(conf)
        outdir = f'build/gen/{source[:-2]}'
        gen_incs = [inc.replace('build/stub/', 'build/gen/', 1) for inc in stub_incs[source]]
        g.command([f'{outdir}/bodies.txt', *gen_incs],
                  [source, f'offsets/{source[:-2]}.txt', f'build/reads/{source[:-2]}.d', dimg, *verified(dimg),
                   '${SA_TABLES_' + conf + '}', '${SA_DATA_TOOLS}', f'build/offsets/{source[:-2]}.ok'],
                  ['tools/data.py', '--bodies', dimg, source, f'offsets/{source[:-2]}.txt',
                   f'build/reads/{source[:-2]}.d', outdir, conf], f'body {source}')

    # each gen/ range's C, and its object
    for f in gen:
        conf = f.split('/')[1]
        dimg = disc_image(conf)
        c = f'build/{f}'
        g.command([c, c[:-2] + '.syms', c + '.d'],
                  [dimg, *verified(dimg), '${SA_TABLES_' + conf + '}', f'config/{conf}/data.txt', '${SA_DATA_TOOLS}', *obj_deps],
                  ['--depfile', c + '.d', c + '.nd', 'tools/data.py', dimg, f, c], f'data {c}',
                  depfile=c + '.nd')
        obj = c[:-2] + '.obj'
        g.command([obj], [c, *obj_deps, '${R32_FILES}'],
                  ['machine', '--source', c, '--object', obj, '--release', '${R32}', '--include', GEN_INC,
                   '--r32', '${R32}', '--launcher=${SA_LAUNCHER}', '--cc', '${SA_CC}', '--define', 'DREAMCAST',
                   *[f'--flag={flag}' for flag in cc.flags(obj, 'GAME')]], f'r32 {c}', depfile=f'{obj}.nd',
                  script='shc')

    # the original files' checks, and the .PRS files decoded
    read_orig = sorted(set(orig))
    for path in read_orig:
        ok = verified(path)[0]
        g.command([ok], [path, sums_file], ['--verify', path, '--touch', ok])
    # another release's images, in the reference's layout
    for conf, path in version_orig.items():
        g.command([disc_image(conf), f'{disc_image(conf)}.texts'], [path, *verified(path), f'versions/{version}/maps/{conf}.txt',
                                       f'versions/{version}/maps/1st_read.txt', 'tools/versions.py', prskit_dep],
                  ['tools/versions.py', 'normalize', version, conf, path, disc_image(conf)],
                  f'version {disc_image(conf)}')
    decodes = sorted({f'build/gen/img/{Path(f).stem}.BIN' for f in disc + aliases + motions if f.endswith('.PRS')})
    for out_bin in decodes:
        prs = f'orig/SONICADV/{Path(out_bin).stem}.PRS'
        g.command([out_bin], [prs, *verified(prs), prskit_dep],
                  ['--mkdir', 'build/gen/img', prskit, 'decompress', prs, out_bin])

    # the links
    routes_file = g.listfile('routes', ['--patched', *patched_c, '--grafted', *grafted_c, '--inline', *inline_c])
    for link in links:
        conf = image(link)
        obj = f'build/{stem(link)}.obj'
        deps = [obj, '${SA_TABLES_' + conf + '}', '${SA_LINK_TOOLS}', '${R32_FILES}']
        if f'{stem(link)}.c' in gen_set:
            deps.append(f'build/{stem(link)}.syms')
        g.command([link], deps, ['tools/link.py', obj, conf], f'link {link}')
    for link in stub_links:
        conf = link.split('/')[2]
        obj = f'build/stub/{link.split("/", 3)[3][:-4]}.obj'
        g.command([link], [obj, '${SA_TABLES_' + conf + '}', '${SA_LINK_TOOLS}', '${R32_FILES}'],
                  ['tools/link.py', obj, conf], f'link {link}')

    # the images, spliced from their links
    by_image = {}
    for link in links:
        by_image.setdefault(image(link), []).append(link)
        if f'{stem(link)}.c' in body_set:
            by_image[image(link)].append(link.replace('build/', 'build/stub/', 1))
    for conf, f in sorted(confs.items()):
        bin_file = f'build/{f[:-4]}.BIN' if f.endswith('.PRS') else f'build/{f}'
        original = disc_image(conf)
        g.command([bin_file], [original, *verified(original), '${SA_SPLICE_TOOLS}', f'config/{conf}/splits.txt',
                               *by_image.get(conf, []), '${R32_FILES}', routes_file],
                  ['--mkdir', str(Path(bin_file).parent.as_posix()), 'tools/splice.py', original, bin_file,
                   '${SA_VERBOSE_FLAG}', f'@@{routes_file}'])
        if f.endswith('.PRS'):
            g.command([f'build/{f}'], [bin_file, prskit_dep], [prskit, 'compress', bin_file, f'build/{f}'])

    # make relink and make shift: each image linked whole, and at two shifted
    # bases
    fixed = []
    for conf, f in sorted(confs.items()):
        spliced = f'build/{f[:-4]}.BIN' if f.endswith('.PRS') else f'build/{f}'
        relinked = f'build/relink/{conf}.bin'
        relink_deps = [spliced, '${SA_TABLES_' + conf + '}', 'tools/relink.py', '${SA_LINK_TOOLS}', 'tools/kept.py',
                       'tools/code_ranges.py', '${R32_FILES}']
        g.command([relinked], relink_deps, ['tools/relink.py', conf, spliced, '${SA_VERBOSE_FLAG}'],
                  f'relink {spliced}')
        g.command([f'build/relink/{conf}/fixed.txt'], [relinked, 'config/kept.txt'],
                  ['tools/relink.py', conf, spliced, '--shift'])
        fixed.append(f'build/relink/{conf}/fixed.txt')
    g.command(['build/relink/fixed.txt'], fixed,
              ['--concat', 'build/relink/fixed.txt', *fixed, '--status', 'fixed', 'build/relink/fixed.txt'])

    # make: every image, checked against SHA256SUMS
    expected_file = g.listfile('expected', expected)
    g.listfile('offsets', offsets)
    g.listfile('orphaned', orphaned)
    g.listfile('c_files', find(ROOTS, '.c') + headers)
    g.listfile('asm_src', asm_src)
    g.command(['build/sums.txt', 'build/all.ok'],
              [*image_files, *stub_links, *[f'orig/{a}' for a in aliases], *verified_all(orig, verified),
               'SHA256SUMS', 'tools/sums.py', '${SA_CONFIG_TOOLS}', expected_file],
              ['tools/sums.py', expected_file, 'build/sums.txt'], 'sums')
    g.blocks[-1] = g.blocks[-1].replace(
        ' COMMENT', f' COMMAND ${{SA_PYTHON}} ${{SA_STEP}} --sha256 build/sums.txt --touch build/all.ok '
        f'--status sums {g.quote(f"{len(expected) + len(disc)} files match SHA256SUMS")}\n COMMENT')

    # make check: the links that need no disc, and the tables of offsets
    checked_file = g.listfile('checked', checked)
    orphan_step = []
    if orphaned:
        orphan_step = ['--message', f'{" ".join(orphaned)}: a table of offsets with no body source. cmake --build '
                       'build --target offsets removes it; a renamed source takes a git mv; '
                       'see TOOLCHAIN.md#stub-and-full-builds', '--same', 'SHA256SUMS', 'build/none']
    g.command(['build/check.ok'],
              [*checked, *[f'build/{t[:-4]}.ok' for t in offsets], 'SHA256SUMS', 'README.md', expected_file,
               checked_file, routes_file, 'tools/sums.py', 'tools/splice.py', 'tools/imports.py',
               'tools/progress.py', '${SA_SPLICE_TOOLS}'],
              [*orphan_step, 'tools/sums.py', expected_file], 'check')
    g.blocks[-1] = g.blocks[-1].replace(' COMMENT', '\n'.join([
        ' COMMAND ${SA_PYTHON} ${SA_STEP} tools/splice.py --check',
        ' COMMAND ${SA_PYTHON} ${SA_STEP} tools/imports.py --definitions',
        f' COMMAND ${{SA_PYTHON}} ${{SA_STEP}} --checked {checked_file} --status sums '
        f'{g.quote(f"{len(checked)} files match SHA256SUMS")}',
        f' COMMAND ${{SA_PYTHON}} ${{SA_STEP}} --touch build/check.ok tools/progress.py --check @@{routes_file}',
        ' COMMENT']))

    # the stub-includes goal, for clangd
    stub_includes = ['build/stub/zeros.stamp', *texts, *values]

    # make dc's graph
    gdis = sorted(p.as_posix() for p in Path('orig').glob('*.gdi'))
    made = dc.emit(g, {**locals(), **{name: value for name, value in globals().items() if name.endswith('_INC')},
                       'fail': fail, 'keep': keep, 'gdi': gdis[0] if len(gdis) == 1 else None,
                       'table_files': table_files, 'c_files': find(ROOTS, '.c') + headers})

    # make lint: the checks of the C, the engine's C and the assembly. The
    # pinned clang-format and clang-tidy, which make installs in tools/llvm/
    # on x86-64 Linux and macOS, check the format and tidy where they are
    # there; elsewhere the lint is the other checks
    engine_files = sorted(p.as_posix() for p in Path('engine').rglob('*')
                          if p.suffix in ('.c', '.h', '.cpp') and p.is_file())
    sources_files = find(ROOTS, '.c') + headers
    lint_files = g.listfile('lint_files', sorted(sources_files + engine_files + asm_src))
    keep('build/lint/files.txt', ' '.join(sorted(sources_files + engine_files + asm_src)) + '\n')
    lint_c = g.listfile('lint_c', sources_files + engine_files)
    lint_ok = []

    def check(name, deps, argv, label, more=()):
        ok = f'build/lint/{name}.ok'
        g.command([ok], [*deps, 'build/lint/files.txt', lint_files], argv, label,
                  more=[*more, ['--touch', ok]])
        lint_ok.append(ok)

    check('asm', ['${SA_ASM_SRC}', '${SA_SHCKIT_DEP}'], ['${SA_SHCKIT}', 'check', f'@@{g.listfile("asm_src", asm_src)}'],
          f'shckit {len(asm_src)} files', more=[['${SA_SHCKIT}', 'lint', '@@build/lists/asm_src.txt']])
    check('tags', ['${SA_LINT_FILES}', '${SA_ALL_TABLES}', 'tools/tags.py', 'tools/csource.py', 'tools/layout.py',
                   '${SA_CONFIG_TOOLS}'], ['tools/tags.py', f'@@{lint_files}'],
          f'tags {len(sources_files) + len(engine_files) + len(asm_src)} files')
    check('guards', ['${SA_LINT_FILES}', 'tools/guards.py', 'tools/csource.py', 'tools/layout.py', 'tools/tool.py'],
          ['tools/guards.py', f'@@{lint_c}'], f'guards {len(sources_files) + len(engine_files)} files')
    check('asms', ['${SA_LINT_FILES}', 'config/asms.txt', 'tools/asms.py', 'tools/csource.py', 'tools/layout.py',
                   'tools/tool.py'], ['tools/asms.py', f'@@{lint_c}'],
          f'asms {len(sources_files) + len(engine_files)} files')
    check('windows', ['${SA_LINT_FILES}', 'tools/windows.py', 'tools/tool.py'], ['tools/windows.py', '--check'],
          'windows turn windows')
    llvm = 'tools/llvm/bin'
    clang_tools = Path(llvm, 'clang-format').exists() and Path(llvm, 'clang-tidy').exists()
    if clang_tools:
        check('format', ['${SA_LINT_FILES}', '.clang-format',
                         *sorted(p.as_posix() for p in Path('engine').glob('.clang-format*')), f'{llvm}/clang-format'],
              [f'{llvm}/clang-format', '--dry-run', '-Werror', f'@@{lint_c}'],
              f'format {len(sources_files) + len(engine_files)} files')
        configs = ['.clang-tidy', *sorted(p.as_posix() for r in ROOTS for p in Path(r).rglob('.clang-tidy'))]
        for c in find(ROOTS, '.c'):
            tidy = f'build/lint/{c}.tidy'
            g.command([tidy], [c, 'compile_flags.txt', *configs, 'build/headers.txt', f'{llvm}/clang-tidy',
                               'build/stub/zeros.stamp', *texts, *values],
                      ['--depfile', f'build/lint/{c[:-2]}.c.d', f'{tidy}.nd', '--touch', tidy,
                       f'{llvm}/clang-tidy', '--quiet',
                       *[f'--extra-arg=-Xclang={a}' for a in ('-dependency-file', f'build/lint/{c[:-2]}.c.d',
                                                              '-MT', tidy, '-MP')], c],
                      f'tidy {c}', depfile=f'{tidy}.nd')
            lint_ok.append(tidy)

    groups = {'SA_CONFIG_TOOLS': CONFIG_TOOLS, 'SA_DATA_TOOLS': DATA_TOOLS, 'SA_LINK_TOOLS': LINK_TOOLS,
              'SA_SPLICE_TOOLS': SPLICE_TOOLS}
    groups.update({f'SA_TABLES_{conf}': tabled(conf) for conf in images.images()})
    groups.update(made['groups'])
    groups['SA_LINT_FILES'] = sorted(sources_files + engine_files)
    groups['SA_ASM_SRC'] = asm_src
    # Each group of inputs many commands share stands as one stamp, which a
    # change to any of them touches, so the graph names one file for them
    lists = []
    for name, paths in groups.items():
        stamp = f'build/stamps/{name[len("SA_"):].lower()}.stamp'
        lists.append(f'set({name} {g.place(stamp)})')
        lists.append(f'set({name}_FILES {" ".join(g.place(p) for p in paths)})')
        g.command([stamp], [p if not p.startswith('${') else p[:-1] + '_FILES}' for p in paths],
                  ['--touch', stamp])
    lists += [
        f'set(SA_IMAGES {" ".join(g.place(p) for p in image_files)})',
        f'set(SA_CHECKED {" ".join(g.place(p) for p in checked)})',
        f'set(SA_STUB_INCLUDES {" ".join(g.place(p) for p in stub_includes)})',
        f'set(SA_OFFSETS {" ".join(offsets)})',
        f'set(SA_ORPHANED {" ".join(orphaned)})',
        f'set(SA_CONFS {" ".join(sorted(confs))})',
        f'set(SA_ROUTES_FILE {routes_file})',
        f'set(SA_MISSING_OFFSETS {" ".join(missing)})',
        f'set(SA_ORIG {" ".join(orig)})',
        f'set(SA_ORIG_DIR {"orig" if version == "jp" else "orig/" + version})',
        f'set(SA_VERSION_IMAGES {" ".join(version_orig)})',
        f'set(SA_BUILT_OFFSETS {" ".join(g.place("build/" + t) for t in offsets)})',
        *made['lists'],
        f'set(SA_LINT {" ".join(g.place(p) for p in lint_ok)})',
        f'set(SA_CLANG_TOOLS {"ON" if clang_tools else "OFF"})',
    ]
    keep(out, '\n'.join(lists) + '\n' + g.text())


def verified_all(orig, verified):
    return [ok for path in orig for ok in verified(path)]


if __name__ == '__main__':
    main(sys.argv[1:])
