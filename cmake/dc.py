"""make dc's graph, for cmake/graph.py: dc.mk's rules, with config/gcc.mk's
flags and config/dreamcast.mk's composition as data.

graph.py calls emit() with the lists it worked out for the matching build.
Each GCC step runs through cmake/gcc.py, each Python tool through
cmake/step.py, at the top of the tree. ${SA_SH_ELF} is the toolchain, a
path from the top of the tree or absolute; dc.mk's SH_ELF.

dc.mk keeps a record of each recipe's command and of the lists it composes
(rows.txt, pairs.txt, members.txt), so a change to one builds again. Ninja
does the first itself: a command that changes runs again. The lists come
from the tables and the tree, which configure the build again when they
change, so they need no record either.
"""

import fnmatch
import re
import sys
from pathlib import Path

import compilers as cc
import images

# config/gcc.mk
SH4ZAM_INCLUDE = 'tools/sh4zam/include'
GAS_CHECKS = ['--isa=sh4', '--fatal-warnings']
GASFLAGS = [*GAS_CHECKS, '--little', '--no-pad-sections']
GCC_TARGET = ['-ml', '-m4-single-only', '-mfsca', '-mfsrra', '-std=gnu17', '-ffreestanding',
              '-nostdinc', '-isystem', SH4ZAM_INCLUDE, '-idirafter', '${SA_SH_ELF}/lib/gcc/sh-elf/*/include',
              *[f'-Wa,{c}' for c in GAS_CHECKS], '-g', '-fdebug-prefix-map={CURDIR}=.', '-fno-working-directory',
              '-DNONMATCHING', '-DDREAMCAST', '-DSHZ_ATAN2F_TERMS=7', '-DSHZ_SH4_DOT_FIPR', '-DNDEBUG']
GCC_ZEROS_IN_DATA = ['-fno-zero-initialized-in-bss']
GCC_AS_SHC = ['-fno-strict-aliasing', '-fno-delete-null-pointer-checks', '-fwrapv', '-ffast-math',
              '-ffp-contract=fast', '-mno-ieee']
GCC_LAYOUT = ['-ffunction-sections', '-fpack-struct=4']
GCC_ABI = [f for f in GCC_TARGET + GCC_LAYOUT if f.startswith('-m') or f.startswith('-fpack-struct=')]
GCC_WARNINGS = ['-Wall', '-Wno-unused', '-Wno-missing-braces', '-Wno-address', '-Wno-int-in-bool-context',
                '-Wno-switch', '-Wno-unknown-pragmas', '-Werror']
GCC_HOT = ['src/draw/model.c', 'engine/dc/sprite.c', 'engine/dc/njSprite.c', 'sdk/ninja/kmvertex_kamui_lib.c',
           'sdk/ninja/njkm.c', 'sdk/ninja/nj%Matrix.c', 'sdk/ninja/njTranslate%', 'sdk/ninja/njRotate%',
           'sdk/ninja/njScale%', 'sdk/ninja/njCalc%', 'engine/dc/ninja/%', 'engine/dc/turn.c', 'engine/dc/xmtrx.c',
           'sdk/ninja/njDraw%', 'sdk/ninja/njNearClipping%', 'src/draw/action.c', 'src/draw/pose.c',
           'src/collision/polygon.c', 'src/collision/world.c', 'src/collision/collision.c',
           'src/object/placement.c', 'src/path/path.c', 'sdk/sofdec/adx_dcda.c', 'sdk/runtime/atan2f.c',
           'sdk/runtime/asinf.c', 'sdk/runtime/acosf.c', 'sdk/runtime/memcpy.c', 'src/player/player.c',
           'src/camera/camera.c', 'src/object/ring.c', 'src/system/util.c', 'src/path/curve.c', 'src/path/steps.c',
           'sdk/runtime/_a_sins.c', 'src/vmu/draw.c', 'modules/stg01/footprints.c']
GCC_SH4ZAM_FLAGS = [*GCC_TARGET, '-O2', *GCC_ZEROS_IN_DATA, '-ffast-math', '-ffp-contract=fast', '-mno-ieee',
                    *GCC_WARNINGS]
GCC_APART = ['sdk/runtime/consts.c', 'sdk/shinobi/_0sbver.c', 'engine/dc/unfused.c']
GCC_LTO_LINK = [f for f in GCC_TARGET if f.startswith('-m')] + [
    '-O2', '-flto=8', '-flto-partition=1to1', '-fuse-linker-plugin', '-ffunction-sections', '-fdata-sections',
    *GCC_ZEROS_IN_DATA, *GCC_AS_SHC, *[f'-Wa,{c}' for c in GAS_CHECKS], '-Werror', '-g0']
ENGINE = ['-Iengine/include', '-Iengine/sa1', '-Iengine/dc']
# gcc.mk's appends to an object's GCCFLAGS, in its order: (objects, flags)
APPENDS = [
    (['build/dc/engine/dc/unfused.o'], ['-fno-fast-math', '-ffp-contract=off']),
    (['build/dc/modules/adv00/traffic.o'], ['-fno-delayed-branch']),
    (['build/dc/gen/%/content.o'], ['-fdata-sections', '-fno-toplevel-reorder']),
    (['build/dc/sdk/shinobi/gdfs.o'], ['-fdata-sections']),
    (['build/dc/loader/sdk/gdfs.o'], ['-fdata-sections']),
    (['build/dc/modules/summary/summary.o'], ['-fdata-sections']),
    (['build/dc/src/draw/model.o'], ['-fdata-sections', *ENGINE]),
    (['build/dc/src/draw/model.o'], ['-O3', '-fno-unswitch-loops', '-fno-split-paths']),
    (['build/dc/src/draw/sprite.o', 'build/dc/sdk/ninja/njSprite.o'], ENGINE),
    ([f'build/dc/sdk/ninja/{n}.o' for n in ('njDraw', 'njDrawPolygon2D', 'njDrawLine2D', 'njDrawLine3D',
                                            'njDebug', 'njModelE')], ENGINE),
    (['build/dc/engine/dc/overlay.o'], ENGINE),
    (['build/dc/src/system/pace.o', 'build/dc/engine/dc/wide.o'], ['-Iengine/include', '-Iengine/dc']),
    (['build/dc/src/system/present.o'], ['-Iengine/include']),
]
CONTRACTS = {
    'build/dc/sdk/shinobi/syIntIsr.o': 'syIntExpISRTop syIntISRTop syIntMasterISR_2 syIntBrkRteRte',
    'build/dc/sdk/shinobi/sg_syf2.o': 'syFbrSwitchToFiber_ISR_START save_context patch_interrupt_return',
    'build/dc/src/system/crt0.o': '_SetSP',
    'build/dc/loader/stack.o': '_SetSP',
    'build/dc/src/system/thread.o': 'thread_yield resume run prepare',
    'build/dc/sdk/runtime/longjmp.o': 'longjmp',
    'build/dc/sdk/ninja/njModel.o': 'restore_queue_cursor',
    'build/dc/sdk/ninja/njModelS.o': 'save_queue_cursor restore_queue_cursor',
    'build/dc/sdk/ninja/njLtSrcs.o': 'lt_rgb_02 lt_rgb_82 lt_rgb_04 lt_rgb_c4 lt_rgb_08 lt_rgb_88 lt_rgb_c8 lt_rgb_10 '
                                     'lt_rgb_90 lt_rgb_20 lt_rgb_a0 lt_rgb_e0 lt_rgb_03 lt_rgb_83 lt_rgb_05 lt_rgb_c5 '
                                     'lt_rgb_13 lt_rgb_93 lt_rgb_25 lt_rgb_a5 lt_rgb_e5',
    'build/dc/sdk/ninja/njCreateLight.o': 'create_light',
}

# config/dreamcast.mk
NINJA_ZAM = ['njAddVector', 'njCalcVector', 'njFraction', 'njGetMatrix', 'njInvertMatrix', 'njMultiMatrix',
             'njOuterProduct', 'njPointCamereInterest', 'njRotate', 'njRotateX', 'njRotateXYZ', 'njRotateY',
             'njRotateZ', 'njRotateZXY', 'njSetCamera', 'njSetMatrix', 'njSubVector', 'njUnitMatrix']
DC_REPLACED = [('src/draw/model.src', 'src/draw/model.c'), ('src/draw/sprite.src', 'engine/dc/sprite.c'),
               ('sdk/ninja/njSprite.src', 'engine/dc/njSprite.c'),
               *[(f'sdk/ninja/{f}.c', f'engine/dc/ninja/{f}.c') for f in NINJA_ZAM],
               ('src/system/math.src', 'engine/dc/math.c'), ('src/collision/mesh.src', 'engine/dc/mesh.c')]
DC_ADDED_FIRST = ['engine/dc/overlay.c', 'engine/dc/wide.c', 'engine/dc/owner.c', 'engine/dc/crash.c',
                  'engine/dc/sh4zam_splash.c', 'engine/dc/unfused.c', 'engine/dc/turn.c', 'engine/dc/xmtrx.c']
DC_STARTS = '.rodata,.data,.bss'

DC_INC = 'sdk/include,src,.'
# GCC names the linker's plugin by the host: Cygwin's and MSYS2's take cyg
LTO_PLUGIN = 'cyglto_plugin.dll' if sys.platform in ('msys', 'cygwin') else 'liblto_plugin.so'
LINK_TIME_TOOLS = ['lto1', 'lto-wrapper', 'collect2', LTO_PLUGIN]


def matches(pattern, path):
    return fnmatch.fnmatchcase(path, pattern.replace('%', '*')) if '%' in pattern else pattern == path


def kernel_sources():
    found = []
    for table in sorted(Path('config').glob('*/kernel.txt')):
        for line in table.read_text().splitlines():
            fields = line.split('#', 1)[0].split()
            if len(fields) > 1 and fields[0] not in ('over', 'window', 'starts', 'packed'):
                found.append(fields[1])
    return found


def dc_obj(path):
    return f'build/dc/{path.rsplit(".", 1)[0]}.o'


def emit(g, x):
    """Add make dc's commands to g. x holds graph.py's lists, by its names."""
    routes, inline_c, asm_src = x['routes'], x['inline_c'], x['asm_src']
    links, gen_conf, body_set = x['links'], x['gen_conf'], x['body_set']
    stem, image = x['stem'], x['image']
    fail = x['fail']

    added = [('1st_read', c) for c in DC_ADDED_FIRST] + [
        ('1st_read', c) for c in cc.NONMATCHING_C if c not in {r[1] for r in DC_REPLACED}]
    replaced_obj = {dc_obj(p): c for p, c in DC_REPLACED}
    added_obj = {dc_obj(c): c for _, c in added}
    pairs = {**replaced_obj, **added_obj}
    inline_set = set(inline_c)

    c_obj = {dc_obj(c): c for c in routes if c not in inline_set}
    inline_obj = {dc_obj(c): c for c in inline_c if c != cc.DONOR_C and dc_obj(c) not in replaced_obj}
    asm_obj = {dc_obj(s): s for s in asm_src if dc_obj(s) not in replaced_obj}
    content_obj = {f'build/dc/gen/{conf}/content.o': conf for conf in gen_conf}
    sh4zam_sources = [line.split()[1] for line in Path('tools/SHA256SUMS').read_text().splitlines()
                      if len(line.split()) > 1 and line.split()[1].startswith('tools/sh4zam/source/sh4/')]
    sh4zam_obj = {f'build/dc/sh4zam/{s[len("tools/sh4zam/source/"):].rsplit(".", 1)[0]}.o': s
                  for s in sh4zam_sources}
    divide_obj, divide_lib = 'build/dc/engine/dc/divide.o', 'build/dc/engine/dc/libdivide.a'
    sh4zam_lib = 'build/dc/sh4zam/libsh4zam.a'

    for p, c in DC_REPLACED:
        if not ((p in asm_src or p in x['asmcode']) and Path(c).exists()):
            fail(f'{p}:{c}: an entry of DC_REPLACED, and not P.src:C or P.c:C')
    overlaid = sorted(set(added_obj) & (set(c_obj) | set(inline_obj) | {dc_obj(s) for s in asm_src}))
    if overlaid:
        fail(f'{" ".join(overlaid)}: DC_ADDED names it, and it compiles to a source\'s object')
    unapart = [c for c in GCC_APART if c not in set(c_obj.values()) | set(pairs.values())]
    if unapart:
        fail(f'{" ".join(unapart)}: GCC_APART names it, and make dc compiles no such C to an object of its '
             'link-time compile')

    kernel = {dc_obj(s) for s in kernel_sources()}
    apart = {o for o, c in c_obj.items() if c in GCC_APART} | {o for o, c in pairs.items() if c in GCC_APART}
    lto = (set(c_obj) | set(pairs)) - kernel - apart

    dc_objects = [*c_obj, *pairs, *inline_obj, *asm_obj, *content_obj, *sh4zam_obj, divide_obj]
    twice = sorted({o for o in dc_objects if dc_objects.count(o) > 1}) if len(set(dc_objects)) != len(dc_objects) \
        else []
    if twice:
        fail(f'{" ".join(twice)}: two of make dc\'s rules build it')

    # the image's GCC objects: each source its splits.txt places, its gen/
    # ranges' as its content
    gen_obj = {f'build/{f[:-2]}.obj' for f in x['gen']}
    linked = set(added_obj)
    for link in links:
        shc_obj = f'build/{stem(link)}.obj'
        if shc_obj not in gen_obj:
            linked.add(f'build/dc/{stem(link)}.o')
    for conf in gen_conf:
        if any(image(link) == conf for link in links):
            linked.add(f'build/dc/gen/{conf}/content.o')
    linked = sorted(linked)

    headers = sorted(p.as_posix() for d in ('engine/include', 'engine/sa1', 'engine/dc', 'engine/dc/sa1')
                     for p in Path(d).glob('*.h'))
    x['keep']('build/dc/headers.txt', ' '.join(headers) + '\n')
    sh4zam_files = [line.split()[1] for line in Path('tools/SHA256SUMS').read_text().splitlines()
                    if len(line.split()) > 1 and line.split()[1].startswith('tools/sh4zam/')]
    x['keep']('build/dc/sh4zam/headers.txt',
              ' '.join(sorted(f for f in sh4zam_files if f.startswith(SH4ZAM_INCLUDE + '/'))) + '\n')
    header_deps = ['build/headers.txt', 'build/dc/headers.txt', 'build/dc/sh4zam/headers.txt']
    fetched = 'tools/sh4zam/fetched.txt'
    gcc_id, ld_id = 'build/tools/gcc.id', 'build/tools/ld.id'

    def gccflags(obj, source):
        if obj.startswith('build/dc/sh4zam/'):
            return list(GCC_SH4ZAM_FLAGS)
        hot = any(matches(p, source) for p in GCC_HOT)
        flags = [*GCC_TARGET, '-O2' if hot else '-Os', *GCC_ZEROS_IN_DATA, *GCC_AS_SHC, *GCC_LAYOUT, *GCC_WARNINGS]
        for targets, more in APPENDS:
            if any(matches(t, obj) for t in targets):
                flags += more
        if obj in lto:
            flags += ['-flto', '-ffat-lto-objects', f'-frandom-seed={obj}']
        return flags

    def compile_args(kind, obj, source, include, shc=None, release=None, flag_source=None):
        flags = gccflags(obj, flag_source or source)
        if shc and '-optimize=0' in shc:
            flags.append('-O0')
        args = [kind, '--sh-elf', '${SA_SH_ELF}', '--source', source, '--object', obj]
        if include:
            args += ['--include', include]
        args += [f'--flag={f}' for f in flags]
        if release:
            args += ['--release', release, '--system', SH4ZAM_INCLUDE,
                     *[f'--shcflag={f}' for f in shc if f in ('-fpu=single', '-double=float', '-aggressive=2')]]
        for contract in CONTRACTS.get(obj, '').split():
            args.append(f'--contract={contract}')
        return args

    def route_inc(source, route):
        if route == 'r32_game':
            return x['LOADER_INC'] if source in x['loader_c'] else x['GAME_INC']
        if route == 'r10_sdk':
            return x['SDK_INC']
        if route in ('runtime', 'r32_sdk'):
            return x['R32_SDK_INC']
        if route == 'patched':
            return x['ASMCODE_INC'] if source.startswith('src/') else x['SDK_INC']
        if route == 'r26':
            return x['R26_SDK_INC']
        if route == 'grafted':
            return x['SDK_INC']
        if route == 'asmcode':
            return x['SDK_INC'] if source in x['movie_sdk'] else x['ASMCODE_INC']
        fail(f'{source}: no route {route}')

    variable = {'r32_game': 'GAME', 'r10_sdk': 'SDK', 'runtime': 'RUNTIME', 'patched': 'SDK', 'r26': 'SDK',
                'r32_sdk': 'SDK', 'grafted': 'SDK', 'asmcode': 'SDK'}
    tool_deps = [gcc_id, *header_deps, fetched]

    def gcc(obj, deps, args, label):
        g.command([obj], deps, args, label, depfile=f'{obj}.nd', script='gcc')

    for obj, source in sorted(c_obj.items()):
        route = routes[source]
        shc = cc.flags(obj, variable[route])
        deps = [source, *tool_deps]
        if source in body_set:
            deps.append(f'build/gen/{source[:-2]}/bodies.txt')
        gcc(obj, deps, compile_args('c', obj, source, route_inc(source, route), shc), f'gcc {source}')
    for obj, source in sorted(pairs.items()):
        gcc(obj, [source, *tool_deps], compile_args('c', obj, source, DC_INC), f'gcc {source}')
    split_needs = ['tools/inline.py', '${SA_FLOATS}', 'tools/tags.py', 'tools/csource.py', 'tools/layout.py',
                   '${SA_CONFIG_TOOLS}', '${SA_ALL_TABLES}', '${SA_SHCKIT_DEP}', gcc_id, *header_deps, fetched]
    for obj, source in sorted(inline_obj.items()):
        route = routes.get(source, 'asmcode')
        include = route_inc(source, route) if route != 'grafted' else x['SDK_INC']
        args = compile_args('split', obj, f'build/dc/{source[:-2]}.c', include, cc.flags(obj, 'SDK'),
                            flag_source=source)
        args[args.index('--source') + 1] = source
        args += ['--shckit', '${SA_SHCKIT}']
        bodies = [f'build/gen/{source[:-2]}/bodies.txt'] if source in body_set else []
        g.command([obj, f'build/dc/{source[:-2]}.c', f'build/dc/{source[:-2]}_inline.src'],
                  [source, *split_needs, *bodies], args, f'gcc {source} (split)', depfile=f'{obj}.nd', script='gcc')
    for obj, source in sorted(asm_obj.items()):
        args = ['asm', '--sh-elf', '${SA_SH_ELF}', '--source', source, '--object', obj, '--shckit', '${SA_SHCKIT}',
                *[f'--gasflag={f}' for f in GASFLAGS], *[f'--contract={c}' for c in CONTRACTS.get(obj, '').split()]]
        g.command([obj, obj[:-2] + '.s'], [source, '${SA_SHCKIT_DEP}', 'tools/tags.py', 'tools/csource.py',
                                          '${SA_FLOATS}', 'tools/layout.py', '${SA_CONFIG_TOOLS}', '${SA_ALL_TABLES}',
                                          gcc_id], args, f'gas {source}', script='gcc')
    for obj, conf in sorted(content_obj.items()):
        c = f'build/gen/{conf}/content.c'
        args = compile_args('content', obj, c, x['GEN_INC'], cc.flags(obj, 'GAME'), release='r32')
        args += ['--script', f'build/gen/{conf}/content.ld', '--bin', f'build/gen/{conf}/content.bin']
        gcc(obj, [c, f'build/gen/{conf}/content.ld', f'build/gen/{conf}/content.bin', gcc_id, ld_id, '${SA_FLOATS}',
                  *header_deps, fetched], args, f'gcc {c}')
    for obj, source in sorted(sh4zam_obj.items()):
        if source.endswith('.c'):
            gcc(obj, [source, *tool_deps], compile_args('c', obj, source, 'sdk/include'), f'gcc {source}')
        else:
            g.command([obj], [source, gcc_id, fetched],
                      ['gas', '--sh-elf', '${SA_SH_ELF}', '--source', source, '--object', obj,
                       *[f'--gasflag={f}' for f in (*GAS_CHECKS, '--little')]], f'gas {source}', script='gcc')
    g.command([divide_obj], ['engine/dc/divide.s', gcc_id],
              ['gas', '--sh-elf', '${SA_SH_ELF}', '--source', 'engine/dc/divide.s', '--object', divide_obj,
               *[f'--gasflag={f}' for f in (*GAS_CHECKS, '--little')]], 'gas engine/dc/divide.s', script='gcc')
    g.command([sh4zam_lib], [*sorted(sh4zam_obj), ld_id],
              ['archive', '--sh-elf', '${SA_SH_ELF}', '--out', sh4zam_lib, *sorted(sh4zam_obj)], f'ar {sh4zam_lib}',
              script='gcc')
    g.command([divide_lib], [divide_obj, ld_id],
              ['archive', '--sh-elf', '${SA_SH_ELF}', '--out', divide_lib, divide_obj], f'ar {divide_lib}',
              script='gcc')
    body_bodies = {dc_obj(c) for c in body_set}

    # each image's content, from the disc
    for conf in gen_conf:
        dimg = x['disc_image'](conf)
        c = f'build/gen/{conf}/content.c'
        bodies = [f'build/gen/{stem(link)}/bodies.txt' for link in links
                  if image(link) == conf and f'{stem(link)}.c' in body_set]
        g.command([c, c[:-2] + '.txt', c[:-2] + '.ld', c[:-2] + '.bin', c[:-2] + '.d'],
                  [dimg, *x['verified'](dimg), '${SA_TABLES_' + conf + '}', f'config/{conf}/data.txt',
                   'tools/content.py', 'tools/stages.py', 'tools/memory.py', 'tools/bodies.py', '${SA_DATA_TOOLS}',
                   'build/headers.txt', *bodies],
                  ['--depfile', c[:-2] + '.d', c[:-2] + '.nd', 'tools/content.py', dimg, c], f'data {c}',
                  depfile=c[:-2] + '.nd')

    composed = [a for p, c in DC_REPLACED for a in ('--replace', p, c)] + \
        [a for i, c in added for a in ('--add', i, c)]
    tables = '${SA_ALL_TABLES}'

    # the census
    first_obj = [f'build/{stem(link)}.obj' for link in links if image(link) == '1st_read']
    reads_set = set(x['reads'])
    censused = [o[len('build/'):-4] + '.src' for o in first_obj if o[len('build/'):-4] + '.src' in set(asm_src)]
    censused += [f'build/reads/{o[len("build/"):-4]}.d' for o in first_obj if o[len('build/'):-4] + '.c' in reads_set]
    censused += [o[:-4] + '.c' for o in first_obj if o in gen_obj]
    censused += [f'build/gen/{o[len("build/"):-4]}/bodies.txt' for o in first_obj
                 if o[len('build/'):-4] + '.c' in body_set]
    motion_decoded = [f'build/gen/img/{Path(f).stem}.BIN' for f in x['motions']]
    g.command(['build/dc/census.ok'],
              [*censused, *motion_decoded, *linked, 'config/1st_read/census.txt', tables, 'tools/census.py',
               'tools/content.py', 'tools/stages.py', 'tools/memory.py', 'tools/bodies.py', '${SA_DATA_TOOLS}',
               'tools/gcclink.py', 'tools/elf.py'],
              ['tools/census.py', '--generated', '--disc'], 'census config/1st_read/census.txt',
              more=[['tools/census.py', '--dc', *composed], ['--touch', 'build/dc/census.ok']])

    # the import check
    c_files = x['c_files']
    g.command(['build/dc/imports.ok'],
              ['${SA_C_FILES}', *sorted(set(pairs.values())), *headers,
               *sorted(p.as_posix() for p in Path('engine/dc/sa1').glob('*.c')), 'build/headers.txt',
               'build/dc/headers.txt', tables, 'tools/imports.py', '${SA_CONFIG_TOOLS}', 'tools/stages.py',
               'tools/csource.py', 'tools/shc_object.py', 'tools/layout.py', 'tools/bodies.py'],
              ['tools/imports.py', '--uses', *composed], 'import config/1st_read/imports.txt',
              more=[['--touch', 'build/dc/imports.ok']])

    # the link
    import memory
    memory_sources = [p.as_posix() for p in memory.SOURCES]
    published = [each for name, path in images.files().items()
                 for each in (f'build/dc/link/{name}/final.elf', f'build/dc/{path}',
                              *([f'build/dc/{path[:-4]}.BIN'] if path.endswith('.PRS') else []))]
    adds = [a for i, c in added for a in ('--add', i, dc_obj(c))]

    def spec(directory):
        return ['--env', 'SH_ELF=${SA_SH_ELF}', 'tools/spec.py', '--archive', sh4zam_lib, '--archive', divide_lib,
                *adds, '--starts', DC_STARTS, '--list', f'{directory}/unbound.txt', f'{directory}/spec.txt']

    link_deps = [*linked, sh4zam_lib, divide_lib, *memory_sources, 'config/imports.txt', 'config/declarations.txt',
                 tables, 'tools/spec.py', 'tools/ld.py', 'tools/verify.py', 'tools/decls.py', 'tools/dwarf.py',
                 'tools/publish.py', 'tools/manifest.py', 'tools/gcclink.py', 'tools/elf.py', '${SA_MEMORY_TOOLS}',
                 '${SA_PRSKIT_DEP}', ld_id, 'build/dc/census.ok', 'build/dc/imports.ok']
    g.command(['build/dc/manifest.txt', 'build/dc/link/spec.txt', 'build/dc/link/unbound.txt', *published],
              link_deps,
              ['--rm', 'build/dc/manifest.txt', '--rm', 'build/dc/disc', '--rm', 'build/dc/disc.partial', '--mkdir', 'build/dc/link',
               *spec('build/dc/link')], 'link build/dc/link',
              more=[['--env', 'SH_ELF=${SA_SH_ELF}', 'tools/ld.py', f'--lto={" ".join(GCC_LTO_LINK)}',
                     'build/dc/link/spec.txt', 'build/dc/link'],
                    ['--env', 'SH_ELF=${SA_SH_ELF}', 'tools/verify.py', f'--abi={" ".join(GCC_ABI)}',
                     'build/dc/link/spec.txt', 'build/dc/link'],
                    ['--env', 'SH_ELF=${SA_SH_ELF}', 'tools/publish.py', 'build/dc/link/spec.txt', 'build/dc/link',
                     'build/dc/manifest.txt']])

    # make dc-disc
    gdi = x['gdi']
    g.command(['build/dc/disc.stamp'], ['build/dc/manifest.txt', '${SA_GDI_DEP}', *([gdi] if gdi else [])],
              ['--rm', 'build/dc/disc', '--rm', 'build/dc/disc.partial', 'tools/disc.py', gdi or 'orig/none.gdi',
               'build/dc/manifest.txt', 'build/dc/disc'], 'disc build/dc/disc',
              more=[['--touch', 'build/dc/disc.stamp']])

    # make dc-check: the objects that need no disc, and their sums
    checked = sorted(o for o in dc_objects if o not in body_bodies and o not in content_obj)
    compressed = {'build/dc/check/prskit.c.prs': 'tools/prskit/prskit.c', 'build/dc/check/libsh4zam.a.prs': sh4zam_lib}
    for out, source in compressed.items():
        g.command([out], [source, '${SA_PRSKIT_DEP}'], ['--mkdir', 'build/dc/check', '${SA_PRSKIT}', 'compress',
                                                         source, out])
    checked_list = g.listfile('dc_checked', checked)
    g.command(['build/dc/check.txt'], [*checked, sh4zam_lib, divide_lib, *compressed, ld_id, checked_list],
              ['sums', '--sh-elf', '${SA_SH_ELF}', '--out', 'build/dc/check.txt', f'@@{checked_list}', sh4zam_lib,
               divide_lib, *compressed, '${SA_SH_ELF}/lib/gcc/sh-elf/*/libgcc.a'], 'sums build/dc/check.txt',
              script='gcc')
    offsets = x['offsets']
    g.command(['build/dc/offsets.ok'], [*offsets, 'tools/offsets.py', 'tools/tables.py', 'tools/tool.py'],
              ['tools/offsets.py', *[t[len('offsets/'):-len('.txt')] + '.c' for t in offsets]],
              f'offset {len(offsets)} tables', more=[['--touch', 'build/dc/offsets.ok']])

    # the toolchain's stamps
    g.command([gcc_id], ['${SA_SH_ELF_GCC}'],
              ['stamp', '--sh-elf', '${SA_SH_ELF}', '--out', gcc_id, '${SA_SH_ELF}/bin/sh-elf-gcc',
               '${SA_SH_ELF}/libexec/gcc/sh-elf/*/cc1', '${SA_SH_ELF}/bin/sh-elf-as'], script='gcc')
    g.command([ld_id], ['${SA_SH_ELF_GCC}'],
              ['stamp', '--sh-elf', '${SA_SH_ELF}', '--out', ld_id, '${SA_SH_ELF}/bin/sh-elf-ld',
               '${SA_SH_ELF}/bin/sh-elf-ar', '${SA_SH_ELF}/lib/gcc/sh-elf/*/libgcc.a',
               *[f'${{SA_SH_ELF}}/libexec/gcc/sh-elf/*/{t}' for t in LINK_TIME_TOOLS]], script='gcc')

    def place(paths):
        return ' '.join(g.place(p) for p in paths)

    return {
        'groups': {'SA_FLOATS': ['tools/floats.py', *sorted(p.as_posix() for p in Path('tools').glob('float_*.py')),
                                 'tools/csource.py', 'tools/tool.py', 'tools/layout.py'],
                   'SA_MEMORY_TOOLS': ['tools/memory.py', 'tools/csource.py', 'tools/layout.py', '${SA_CONFIG_TOOLS}'],
                   'SA_ALL_TABLES': [*x['table_files'], 'build/tables.txt'],
                   'SA_C_FILES': c_files},
        'lists': [f'set(SA_DC_OBJECTS {place(sorted(dc_objects))})',
                  f'set(SA_DC_CHECKED {place(checked)})',
                  f'set(SA_READS {place(sorted(f"build/reads/{c[:-2]}.d" for c in x["reads"]))})',
                  f'set(SA_DC_ORDER_DEPS {place([*linked, sh4zam_lib, divide_lib])})',
                  f'set(SA_DC_SPEC_ORDER {" ".join(Graph_quote(a) for a in spec("build/dc/order"))})',
                  f'set(SA_DC_COMPOSED {" ".join(composed)})'],
    }


def Graph_quote(arg):
    return f'"{arg}"' if '${' in arg else f'[[{arg}]]'
