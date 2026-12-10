"""Write the CMake build's graph of the PC game, as make pc builds it.

    python3 cmake/native.py OUT HOST SDL3

CMake runs this as it configures, from the top of the tree, after
cmake/graph.py, and includes OUT, build/native.cmake: a custom command for
each file engine/engine.mk and engine/mk/'s fragments build for make pc,
with the same commands and lists (ENGINE.md#native-game). HOST is windows
or linux, the host the slice builds for, which is the host CMake runs on.
SDL3 is 1 where the host has SDL3, whose window and pads play takes, and 0
where it runs headless alone.
The game's data, build/gen/, comes from the matching build's graph, which
cmake/graph.py writes.

The graph names its compilers and tools by CMake's variables:
${SA_NATIVE_CC} and ${SA_NATIVE_CXX}, the slice's clang and clang++;
${SA_NATIVE_NM}, its nm; ${SA_GLSLANG}; ${SA_CC}, the host's C compiler,
which builds play math's table of sines; ${SA_NATIVE_RESOURCE}, clang's
own headers; ${SA_NATIVE_LIBRARIES}, Windows' C library for stubs.py;
${SA_SDL3_CFLAGS} and ${SA_SDL3_LIBS}; and ${SA_NATIVE_DISC}, the disc's
directory, which the runner names. cmake/native_step.py runs the recipes
of more than one command.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / 'cmake'), str(ROOT / 'tools')]

import compilers as cc  # noqa: E402
import images  # noqa: E402
from graph import Graph, keep, tool_inline  # noqa: E402

ROOTS = ['src', 'sdk', 'modules', 'events', 'loader']
BODY_INCLUDE = re.compile(r'include "[A-Za-z0-9_/]*\.inc"$', re.M)
NATIVE_STEP = 'cmake/native_step.py'
DOMAIN = '0'
OPT = '-O2'

# engine/mk/native.mk's lists, as it gives them
NINJA = ('njAddVector njCalcPoint njCalcVector njClearMatrix njCos njDetMatrix njFraction njGetMatrix '
         'njGetTranslation njInitMatrix njInnerProduct njInvertMatrix njMirror njMultiMatrix njOuterProduct '
         'njPopMatrix njPushMatrix njRotate njRotateX njRotateXYZ njRotateY njRotateZ njRotateZXY njRoundOff njScale '
         'njScaleV njScalor njScalor2 njSetMatrix njSin njSqrt njSubVector njTan njTranslate njTranslateV '
         'njUnitMatrix njUnitVector njProjectScreen njRotateViewXAbsolute njRotateViewXRelative '
         'njRotateViewYRelative njRotateViewZAbsolute njRotateViewZRelative njTranslateViewAbsolute '
         'njTranslateViewRelative njSetView njInitView njSetPerspective njClipZ njCreateLight njSetLightAngle '
         'njSetLightRange njDraw njMotionE njMotSrc njCameraMotion njSetCamera njPointCamereInterest '
         'njRollCameraInterest njSetCameraAngle njMotLinkSrc').split()
ASM = ['src/system/math.src', 'src/system/vector.src', 'src/collision/mesh.src', 'src/system/matrix_push.c',
       'src/draw/action.c', 'src/draw/action_link.c', 'src/system/cache.src:matrix_load_parent',
       'src/draw/palette.src', *[f'sdk/ninja/{n}.c' for n in NINJA]]
SDK_C = [f'sdk/ninja/{n}.c' for n in [*NINJA, *(
    'njDistanceL2PL njDistanceP2L njDistanceP2P njDistanceP2PL njDistancePL2PL njCollisionCheckSS njMem '
    'njIsParalellL2PL njIsParalellPL2PL njSetScreen njGlobal njkm njControl njSystem kmvertex_kamui_lib '
    'kmglobal_kamui_lib njLightSystemInit njDeleteLight njSetLightAlpha njSetLightLocation njLightOn njLightOff '
    'njSetLightColor njSetLightDirection njSetLightIntensity njTranslateLight njTranslateLightV '
    'njUnitLightMatrix njGenerateFogDensity njGenerateFogTable njGenerateFogTable3 njSetFogColor njSetFogDensity '
    'njSetFogTable njFogEnable njFogDisable njModelE njModelS njDrawTriangle3D njtri_filled njtri_filled_with_tex '
    'njtri_wiredpoly njtri_wiredpoly_with_tex njNearClipping njNearClippingLine njFarClipping njTexture '
    'njSetTextureInfo njDrawPolygon2D njDrawPolygon3D njDrawLine2D njDrawLine3D njMotion njMotionS njMotLinkS '
    'njGetMotion njLinear debug').split()]] + ['sdk/shinobi/vmsutil.c']
HOST_LIB = ('memcmp memcpy memset strcat strcmp strcpy strlen strncpy sprintf vsprintf _fmtout toupper _ctype '
            'atan2 cos').split()
WIDE_C = [f'sdk/runtime/{n}.c' for n in '_duchek _log10 _unpack _xti _xtostr'.split()]
WRAPS = 'pad_scan frame_wait njDrawTriangle3D njDrawPolygon2D njDrawLine3D njDrawTexture njDrawPolygon kmRender'.split()
PC_SOURCES = 'backend storage scene world raster disc pvr ninja png sound dsp'.split()
SHC_READ = {'-fpu=single', '-double=float', '-aggressive=2'}
ENGINE_CXXFLAGS = ['-std=c++17', '-fno-exceptions', '-fno-rtti', '-Wall', '-Wextra', '-Werror', '-pedantic']
ENGINE_CFLAGS = ['-std=c17', '-Wall', '-Wextra', '-Werror', '-pedantic']


def rows(path):
    for line in Path(path).read_text().splitlines():
        if line.strip() and not line.startswith('#'):
            yield line.split()


def own_flags(stem):
    """GAME's flags config/compilers.mk's own() adds for a source, by its
    path less .c, which own() names the slice's object by too"""
    flags = []
    for targets, name, operator, value in cc._rules():
        if name == 'GAME' and operator == '+=' and f'build/dc/{stem}.o' in targets \
                and f'build/stub/{stem}.obj' in targets:
            flags += value
    return flags


def double_float():
    """the sources config/compilers.mk builds with -double=float in SDK, by
    their path less .c, as native.mk's NATIVE_DOUBLE_FLOAT reads them"""
    found = set()
    for line in Path('config/compilers.mk').read_text().splitlines():
        if re.search(r'SDK \+= .*-double=float', line):
            for word in line.split():
                m = re.fullmatch(r'build/dc/(.+)\.o:?', word)
                if m:
                    found.add(m[1])
    return found


def main(argv):
    if len(argv) != 3 or argv[1] not in ('windows', 'linux') or argv[2] not in ('0', '1'):
        sys.exit('usage: python3 cmake/native.py OUT windows|linux 0|1')
    out, host, sdl3 = argv
    import os
    os.chdir(ROOT)
    windows = host == 'windows'
    native = f'build/engine/native{"-windows" if windows else ""}'
    tree = f'{native}/src'
    exe = '.exe' if windows else ''
    g = Graph()

    def step(outputs, depends, argv, comment=None, depfile=None):
        g.command(outputs, depends, argv, comment, depfile=depfile)

    def listed(name, items):
        return '@@' + g.listfile(f'native/{name}', items)

    # the images and the sources the slice compiles
    programs = sorted(p.parent.name for p in Path('config').glob('*/splits.txt')
                      if p.parent.name not in ('1st_read', 'advertise', 'movie', 'loader'))
    image_names = ['1st_read', 'advertise', *programs]
    gen_c = [f'build/gen/{i}/content.c' for i in image_names if Path(f'config/{i}/data.txt').exists()]
    c_files = sorted(p.as_posix() for r in ROOTS for p in Path(r).rglob('*.[ch]'))
    native_sources = [f for f in c_files if f.split('/')[0] in ('src', 'modules', 'events')]
    split_c = {row[0] for i in image_names for row in rows(f'config/{i}/splits.txt')}
    game_c = sorted({c for c in split_c if c.endswith('.c') and c.split('/')[0] in ('src', 'modules', 'events')}
                    | set(cc.NONMATCHING_C))
    shim_c = sorted(p.as_posix() for p in Path('engine/native').glob('*.c'))
    sa1_c = sorted(p.as_posix() for p in Path('engine/sa1').glob('*.c') if p.name != 'play.c')
    runtime_c = sorted(p.as_posix() for p in Path('sdk/runtime').glob('*.c')
                       if p.stem not in HOST_LIB)
    body_c = {p.as_posix() for r in ROOTS for p in Path(r).rglob('*.c') if BODY_INCLUDE.search(p.read_text(
        errors='replace'))}
    inline_c = tool_inline(['sdk', 'src', *cc.movie_sdk()])
    r10 = set(cc.PATCHED_C) | {c for c in inline_c if c not in set(cc.PATCHED_C) | set(cc.GRAFTED_C) | {cc.DONOR_C}}
    kamui = set(cc.kamui_c())
    doubled = double_float()

    def obj(path):
        return f'{native}/obj/{path[:-2]}.o' if not path.startswith('build/') else f'{native}/obj/{path[6:-2]}.o'

    play_math = f'{native}/obj/engine/numeric/fast.o'
    objects = ([obj(c) for c in game_c] + [obj(c) for c in gen_c] + [obj(c) for c in runtime_c]
               + [obj(c) for c in shim_c] + [obj(c) for c in sa1_c] + [obj(c) for c in SDK_C]
               + [play_math, f'{native}/asm.o'])

    # the tools and inputs each compile through the passes waits on
    floats = ['tools/floats.py', *sorted(p.as_posix() for p in Path('tools').glob('float_*.py')),
              'tools/csource.py', 'tools/tool.py', 'tools/layout.py']
    prelude = ['engine/native/prelude.h', 'engine/native/intrinsics.h', 'engine/native/intrinsics_machine.h']
    marked = f'{native}/marked.stamp'
    passes = [*prelude, 'config/compilers.mk', *floats, 'engine/tools/marks.py', 'engine/tools/refs.py',
              NATIVE_STEP, marked]

    # each image's content, from the disc, which the slice reads as make dc
    # does. The Dreamcast port's graph, cmake/dc.py, writes these commands
    # where it stands, and this one only where it doesn't
    if not Path('cmake/dc.py').exists():
        files = images.files()
        confs = {Path(f).stem.lower(): f for f in (files[n] for n in images.binaries())}
        confs.update({Path(f).stem.lower(): f for f in (files[n] for n in images.motions())})
        links = [(path.parent.name, row[0]) for path in sorted(Path('config').glob('*/splits.txt'))
                 for row in rows(path) if len(row) >= 4 and '/' in row[0]]
        for c in gen_c:
            conf = c.split('/')[2]
            f = confs[conf]
            dimg = f'build/gen/img/{Path(f).stem}.BIN' if f.endswith('.PRS') else f'orig/{f}'
            verified = [f'build/verified/{dimg[len("orig/"):]}.ok'] if dimg.startswith('orig/') else []
            bodies = sorted({f'build/gen/{re.sub(r"[.][a-z]+$", "", source)}/bodies.txt' for image, source in links
                             if image == conf and source in body_c})
            step([c, c[:-2] + '.txt', c[:-2] + '.ld', c[:-2] + '.bin', c[:-2] + '.d'],
                 [dimg, *verified, '${SA_TABLES_' + conf + '}', f'config/{conf}/data.txt', 'tools/content.py',
                  'tools/stages.py', 'tools/memory.py', 'tools/bodies.py', '${SA_DATA_TOOLS}', 'build/headers.txt',
                  *bodies],
                 ['--depfile', c[:-2] + '.d', c[:-2] + '.nd', 'tools/content.py', dimg, c], f'data {c}',
                 depfile=c[:-2] + '.nd')

    # the marked copy of the game's C
    step([marked, f'{tree}/overlaid.txt'], ['engine/tools/marks.py', 'engine/dc/dreamcast.h', *native_sources],
         ['--touch', marked, 'engine/tools/marks.py', 'tree', tree], f'marks {tree}')

    arch = ['--target=x86_64-w64-mingw32'] if windows else []
    native_cflags = [*arch, '-std=gnu89', '-ffreestanding', '-nostdinc', '-isystem', '${SA_NATIVE_RESOURCE}/include',
                     '-DNONMATCHING', '-include', 'engine/native/prelude.h', OPT, '-g', '-fcommon',
                     '-fno-strict-aliasing', '-fno-delete-null-pointer-checks', '-fwrapv', '-fno-builtin',
                     '-fms-extensions', '-Wno-error=return-mismatch', '-w', *(['-D_errno=sa1_errno'] if windows else [])]

    def pass_flags(release, shc):
        flags = [*native_cflags, '-mfma', '-frounding-math', f'-ffp-contract={"on" if release != "r10" else "off"}']
        if {'-fpu=single', '-double=float'} & set(shc):
            flags += ['-Ddouble=float', '-Dfrexp=native_frexp']
        return flags

    defs = {
        'src/main.c': ['-Dmain=sa1_main'],
        'src/draw/model.c': ['-Iengine', '-Iengine/include', '-Iengine/sa1', '-I.'],
        'src/system/pace.c': ['-Iengine/include'],
        'src/system/present.c': ['-Iengine/include', '-I.'],
        'sdk/ninja/debug.c': ['-Ibuild/gen/sdk'],
        'sdk/ninja/njSystem.c': ['-DnjInitSystem=ninja_init_system', '-DnjChangeSystem=ninja_change_system',
                                 '-DnjInitVertexBuffer=ninja_init_vertex_buffer', '-DnjWaitVSync=ninja_wait_vsync',
                                 '-DnjSetVSyncFunction=ninja_set_vsync_function',
                                 '-DnjExitSystem=ninja_exit_system'],
        'sdk/ninja/njTexture.c': ['-DnjLoadTexture=ninja_load_texture', '-DnjInitTexture=ninja_init_texture'],
        'sdk/ninja/kmglobal_kamui_lib.c': ['-DkmSetBackGroundPlane=kamui_set_back_ground_plane'],
        **{f'sdk/ninja/{n}.c': ['-UNONMATCHING'] for n in ('njDrawPolygon2D', 'njDrawLine2D', 'njDrawLine3D',
                                                            'njModelE')},
    }
    game_inc = ['-Isdk/include', *(f'-I{tree}/{r}' for r in ('src', 'modules', 'events')), '-Ibuild/gen/src',
                '-Ibuild/gen/modules', '-Ibuild/gen/events', '-Ibuild/gen/sdk']
    gen_inc = ['-Isdk/include', f'-I{tree}/src', f'-I{tree}/modules']
    refs = ','.join(['--base', DOMAIN])

    def compile_pass(source, src, o, release, shc, includes):
        # a body source's object waits for its bodies, as its SHC object does
        bodies = [f'build/gen/{source[:-2]}/bodies.txt'] if source in body_c else []
        # marks.py rewrites a copy only when it changes, so a marked copy
        # is waited for through its source and the tree's stamp
        inputs = [source, marked] if src != source else [src]
        step([o, o[:-2] + '.i', o[:-2] + '.ll'], [*inputs, *passes, *bodies],
             ['--depfile', o[:-2] + '.d', o[:-2] + '.nd', NATIVE_STEP, 'pass', o, src, tree, release,
              ','.join(['', *(f for f in shc if f in SHC_READ)]), refs, '--', '${SA_NATIVE_CC}', *pass_flags(release, shc),
              *defs.get(source, []), *includes],
             f'native {source}', depfile=o[:-2] + '.nd')

    for source in game_c:
        stem = source[:-2]
        if source in r10:
            release, shc = 'r10', [*cc.GLOBAL['SDK'], *(['-double=float'] if stem in doubled else [])]
        else:
            release, shc = 'r32', [*cc.GLOBAL['GAME'], *own_flags(stem)]
        compile_pass(source, f'{tree}/{source}', obj(source), release, shc, game_inc)
    for source in runtime_c:
        compile_pass(source, source, obj(source), 'r32', [] if source in WIDE_C else ['-fpu=single'],
                     ['-Isdk/include', '-Isdk'])
    for source in SDK_C:
        stem = source[:-2]
        if source in kamui:
            release, shc = 'r32', [*cc.GLOBAL['GAME'], *own_flags(stem)]
        else:
            release, shc = 'r10', [*cc.GLOBAL['SDK'], *(['-double=float'] if stem in doubled else [])]
        compile_pass(source, source, obj(source), release, shc, ['-Isdk/include', '-Isdk'])
    for source in gen_c:
        compile_pass(source, source, obj(source), 'r32', cc.GLOBAL['GAME'], gen_inc)

    # the runner and the shim: the host's C
    play_math_inc = '-Iengine/numeric'
    host_cflags = [*arch, '-std=gnu17', '-O1', '-g', '-fms-extensions', '-fno-strict-aliasing', '-ffp-contract=off',
                   '-frounding-math', f'-DNATIVE_DOMAIN={DOMAIN}ULL', '-Iengine/native', '-Iengine/sa1',
                   '-Iengine/include', play_math_inc]
    host_deps = ['engine/tools/refs.py', NATIVE_STEP]
    for source in shim_c:
        o = obj(source)
        flags = list(host_cflags)
        if source == 'engine/native/runner.c':
            # a quote reaches no compiler whole through Windows' command lines,
            # so native_step.py puts the string's quotes in
            flags.append('--string=NATIVE_BUILD_DISC=${SA_NATIVE_DISC}')
        step([o, o[:-2] + '.ll'], [source, *host_deps],
             ['--depfile', o[:-2] + '.d', o[:-2] + '.nd', NATIVE_STEP, 'host', o, source, DOMAIN, '--',
              '${SA_NATIVE_CC}', *flags], f'native {source}', depfile=o[:-2] + '.nd')

    # the adapter, through marks.py's marks of Ninja's records
    sa1_cflags = [*arch, *(['-DNO_OLDNAMES'] if windows else []), f'-DNATIVE_DOMAIN={DOMAIN}ULL', '-std=gnu17', '-O2',
                  '-g', '-fms-extensions', '-fno-strict-aliasing', '-ffp-contract=off', '-frounding-math',
                  '-DNONMATCHING', '-include', 'engine/native/prelude.h', '-idirafter', 'sdk/include', '-Isdk',
                  '-Isrc', '-Iengine/native', '-Iengine/sa1', '-Iengine/include', play_math_inc, '-Itools/pl_mpeg']
    for source in sa1_c:
        o = obj(source)
        step([o, o[:-2] + '.i', o[:-2] + '.ll'],
             [source, *prelude, 'engine/tools/marks.py', *host_deps, '${SA_PL_MPEG}'],
             ['--depfile', o[:-2] + '.d', o[:-2] + '.nd', NATIVE_STEP, 'ninja', o, source, DOMAIN,
              '-Wall,-Wextra,-Wno-microsoft-anon-tag', '--', '${SA_NATIVE_CC}', *sa1_cflags],
             f'native {source}', depfile=o[:-2] + '.nd')

    # play math: the host's reference writes the fast path's table of sines,
    # and the slice's clang compiles the fast path
    math_deps = ['engine/numeric/play_math.h', 'engine/numeric/sh4_fpu_approx.h']
    step(['build/engine/numeric/math.o'], ['engine/numeric/math.c', *math_deps],
         ['--mkdir', 'build/engine/numeric', '${SA_CC}', *ENGINE_CFLAGS, '-O2', '-c', '-o',
          'build/engine/numeric/math.o', 'engine/numeric/math.c'], 'numeric engine/numeric/math.c')
    step(['build/engine/numeric/sine.h'], ['engine/numeric/sine.c', 'build/engine/numeric/math.o', *math_deps],
         [NATIVE_STEP, 'sine', 'build/engine/numeric/sine.h', '--', '${SA_CC}', *ENGINE_CFLAGS, '-O2',
          'engine/numeric/sine.c', 'build/engine/numeric/math.o'], 'numeric build/engine/numeric/sine.h')
    step([play_math], ['engine/numeric/fast.c', 'engine/numeric/math.c', 'build/engine/numeric/sine.h', *math_deps],
         ['--mkdir', str(Path(play_math).parent), '${SA_NATIVE_CC}', *host_cflags, '-O2', '-Ibuild/engine/numeric',
          '-c', '-o', play_math, 'engine/numeric/fast.c'], 'native engine/numeric/fast.c')

    # asm2c.py's C
    asm_c = f'{native}/asm.c'
    step([asm_c], ['engine/tools/asm2c.py', *dict.fromkeys(a.split(':')[0] for a in ASM)],
         ['--mkdir', native, 'engine/tools/asm2c.py', asm_c, *ASM], f'asm2c {asm_c}')
    step([f'{native}/asm.o'], [asm_c, *host_deps],
         ['--depfile', f'{native}/asm.d', f'{native}/asm.nd', NATIVE_STEP, 'compile', f'{native}/asm.o', asm_c,
          '--', '${SA_NATIVE_CC}', *host_cflags, '-w'], f'native {asm_c}', depfile=f'{native}/asm.nd')

    # each program's own link, as its splits.txt places its sources
    def program_obj(p):
        sources = [r[0] for r in rows(f'config/{p}/splits.txt') if r[0].endswith('.c') and
                   not r[0].startswith('src/')]
        wanted = {obj(s) for s in sources}
        return [o for o in objects if o in wanted or o.startswith(f'{native}/obj/gen/{p}/')]
    program_objs = {p: program_obj(p) for p in programs}
    in_programs = {o for objs in program_objs.values() for o in objs}
    rest = [o for o in objects if o not in in_programs]
    anchors = f'{native}/anchors.txt'
    memory_tools = ['tools/memory.py', 'tools/csource.py', 'tools/layout.py', 'tools/config.py', 'tools/images.py',
                    'tools/tables.py', 'tools/tool.py']
    step([anchors], [*memory_tools, '${SA_TABLE_FILES}'],
         [NATIVE_STEP, 'anchors', anchors, '--', 'unused'], f'anchors {anchors}')
    coff = ['engine/tools/coff.py'] if windows else []
    for p in programs:
        r = f'{native}/program-{p}.r'
        step([r], [*program_objs[p], anchors, *coff, NATIVE_STEP],
             [NATIVE_STEP, 'partial', r, anchors, p, DOMAIN, '1' if windows else '0',
              g.listfile(f'native/program-{p}', program_objs[p]), '--', '${SA_NATIVE_CC}', *arch, '-r', '-nostdlib',
              '-Wl,-d'], f'link {r}')
    programs_c = f'{native}/programs.c'
    side = [f'{native}/{kind}-{p}.txt' for p in programs for kind in ('keep', 'rename')]
    step([programs_c, f'{native}/aliases.txt', f'{native}/ambiguous.txt', *side],
         ['engine/tools/programs.py', 'config/imports.txt', 'config/1st_read/imports.txt', *memory_tools,
          *rest, *(f'{native}/program-{p}.r' for p in programs)],
         ['--env', 'NM=${SA_NATIVE_NM}', 'engine/tools/programs.py', native, *programs, '--',
          listed('rest', rest)], f'programs {programs_c}')
    objcopy = ['engine/tools/coff.py'] if windows else ['${SA_NATIVE_OBJCOPY}']
    for p in programs:
        section = (lambda kind: f'.{kind}$sa1_{p}$m') if windows else (lambda kind: f'sa1_{kind}_{p}')
        step([f'{native}/program-{p}.o'], [f'{native}/program-{p}.r', programs_c, *coff],
             [*objcopy, f'--redefine-syms={native}/rename-{p}.txt', f'--keep-global-symbols={native}/keep-{p}.txt',
              '--rename-section', f'.data={section("data")}', '--rename-section', f'.bss={section("bss")}',
              f'{native}/program-{p}.r', f'{native}/program-{p}.o'], f'objcopy {native}/program-{p}.o')

    def plain(o, c, flags, extra=()):
        step([o], [c, 'engine/native/native.h', *extra],
             ['${SA_NATIVE_CC}', *flags, '-c', '-o', o, c], f'native {c}')

    plain(f'{native}/programs.o', programs_c, host_cflags)
    disc_c = f'{native}/disc.c'
    step([disc_c], ['SHA256SUMS', NATIVE_STEP], [NATIVE_STEP, 'disc', disc_c, '--', 'unused'], f'sums {disc_c}')
    plain(f'{native}/disc.o', disc_c, host_cflags)
    link_obj = [*rest, *(f'{native}/program-{p}.o' for p in programs), f'{native}/programs.o', f'{native}/disc.o']
    if windows:
        signed = [o for o in objects if o.startswith(f'{native}/obj/')]
        signatures_c = f'{native}/signatures.c'
        step([signatures_c], ['engine/tools/signatures.py', *signed, programs_c],
             ['engine/tools/signatures.py', signatures_c, native, listed('signed', signed)],
             f'params {signatures_c}')
        plain(f'{native}/signatures.o', signatures_c, host_cflags)
        link_obj.append(f'{native}/signatures.o')

    # the stubs of each name no object defines that engine/native/stubs.txt allows
    stubs_c = f'{native}/stubs.c'
    step([stubs_c], [*link_obj, 'engine/tools/stubs.py', 'engine/native/stubs.txt', 'engine/tools/coff.py',
                     *memory_tools, 'config/1st_read/symbols.txt', 'config/1st_read/imports.txt',
                     *(f'config/{i}/splits.txt' for i in ('advertise', 'b_robo', 'b_e101_r', 'loader'))],
         ['--env', 'NM=${SA_NATIVE_NM}', 'engine/tools/stubs.py', stubs_c, listed('linked', link_obj),
          '--aliases', f'{native}/aliases.txt', '--base', DOMAIN,
          *(['--libraries', '${SA_NATIVE_LIBRARIES}'] if windows else [])], f'stubs {stubs_c}')
    step([f'{native}/stubs.o'], [stubs_c],
         ['${SA_NATIVE_CC}', *arch, '-std=gnu17', '-O1', '-w', '-c', '-o', f'{native}/stubs.o', stubs_c],
         f'native {stubs_c}')

    # the front end
    play_o = f'{native}/obj/engine/sa1/play.o'
    step([play_o], ['engine/sa1/play.c', NATIVE_STEP],
         ['--depfile', play_o[:-2] + '.d', play_o[:-2] + '.nd', NATIVE_STEP, 'compile', play_o, 'engine/sa1/play.c',
          '--', '${SA_NATIVE_CC}', *arch, '-std=gnu17', '-O2', '-g', '-Wall', '-Wextra', '-Werror', '-Iengine/native',
          '-Iengine/sa1', '-Iengine/include', '--string=NATIVE_BUILD_IMAGES=${SA_NATIVE_IMAGES}'],
         'native engine/sa1/play.c', depfile=play_o[:-2] + '.nd')

    # the shaders, each a header of its SPIR-V words
    shaders = []
    for shader in sorted(Path('engine/pc/shaders').iterdir()):
        h = f'build/engine/replay/{shader.name}.h'
        step([h], [shader.as_posix(), '${SA_GLSLANG}'],
             ['--mkdir', 'build/engine/replay', '${SA_GLSLANG}', '--quiet', '-V', '--target-env', 'vulkan1.0',
              '--vn', shader.name.replace('.', '_'), '-o', h, shader.as_posix()], f'glslang {h}')
        shaders.append(h)

    # the PC backend, SA1's client and the runtime's core: the engine's C++
    pc_dir = f'{native}/pc'
    replay_deps = [*(p.as_posix() for p in sorted(Path('engine/pc').glob('*.h'))),
                   *(p.as_posix() for p in sorted(Path('engine/include').glob('*.h'))),
                   'engine/sa1/sa_sa1.h', 'engine/sa1/sa_capture.h', 'engine/sa1/sa_client.h', 'engine/sa1/client.h',
                   'engine/sa1/basic.h', 'engine/sa1/rules.h', 'engine/runtime/runtime.h']
    # the window and the pads are SDL3's where the host has it, and a build
    # without it runs headless alone
    pc_objs = []
    for name in [*PC_SOURCES, *(['window', 'input'] if sdl3 == '1' else ['window_none'])]:
        o = f'{pc_dir}/{name}.o'
        sdl = ['${SA_SDL3_CFLAGS}'] if name in ('window', 'input') else []
        step([o], [f'engine/pc/{name}.cpp', *replay_deps, *shaders, '${SA_VULKAN_HEADERS}'],
             ['--mkdir', pc_dir, '${SA_NATIVE_CXX}', *arch, *ENGINE_CXXFLAGS, '-O2', '-Iengine/include',
              '-Iengine/sa1', '-Iengine/runtime', '-Itools/vulkan/include', '-Ibuild/engine/replay', *sdl, '-c',
              '-o', o, f'engine/pc/{name}.cpp'], f'c++ engine/pc/{name}.cpp')
        pc_objs.append(o)
    for name in ('client', 'basic'):
        o = f'{native}/sa1/{name}.o'
        step([o], [f'engine/sa1/{name}.cpp', *replay_deps],
             ['--mkdir', f'{native}/sa1', '${SA_NATIVE_CXX}', *arch, *ENGINE_CXXFLAGS, '-O2', '-Iengine/include',
              '-Iengine/sa1', '-Iengine/pc', '-c', '-o', o, f'engine/sa1/{name}.cpp'], f'c++ engine/sa1/{name}.cpp')
        pc_objs.append(o)
    o = f'{native}/runtime/engine.o'
    step([o], ['engine/runtime/engine.cpp', 'engine/runtime/runtime.h', 'engine/include/sa_engine.h'],
         ['--mkdir', f'{native}/runtime', '${SA_NATIVE_CXX}', *arch, *ENGINE_CXXFLAGS, '-Iengine/include', '-c',
          '-o', o, 'engine/runtime/engine.cpp'], 'c++ engine/runtime/engine.cpp')
    pc_objs.append(o)

    # the game: the slice's objects with the PC backend
    play = f'{native}/play{exe}'
    linked = [*link_obj, f'{native}/stubs.o', play_o, *pc_objs]
    wraps = [f'-Wl,--wrap={w}' for w in WRAPS]
    if windows:
        flags = ['-static', '-lwinpthread', '-Wl,--image-base=0x400000', '-Wl,--disable-dynamicbase', *wraps,
                 '@OBJECTS', '${SA_SDL3_LIBS}', '-lm']
        linker = '${SA_NATIVE_CXX}'
    else:
        flags = ['-no-pie', '-Wl,--defsym,syCacheICI_P2_=0xb0000000', *wraps, '@OBJECTS', '${SA_SDL3_LIBS}', '-ldl',
                 '-lstdc++', '-lm']
        linker = '${SA_NATIVE_CC}'
    step([play], [*linked, f'{native}/aliases.txt', NATIVE_STEP],
         [NATIVE_STEP, 'link', play, g.listfile('native/play', linked), f'{native}/aliases.txt',
          '1' if windows else '0', '--', linker, *flags], f'link {play}')

    lists = [f'set(SA_NATIVE {g.place(native)})', f'set(SA_NATIVE_PLAY {g.place(play)})',
             f'set(SA_NATIVE_PC_DIR {g.place(pc_dir)})']
    keep(out, '\n'.join(lists) + '\n' + g.text())


if __name__ == '__main__':
    main(sys.argv[1:])
