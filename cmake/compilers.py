"""Compiler selection, patches and flags, for the CMake build.

This is config/compilers.mk as data: the same routes, the same per-source
flags and the same order of flags, which SHC writes into each object. The
Makefile reads config/compilers.mk and CMake reads this module, through
cmake/graph.py; a change to one belongs in the other until the make files
go. TOOLCHAIN.md#releases and TOOLCHAIN.md#flags give the evidence.

Make gives an object its flags by target-specific variables. flags() reads
the rules below as make does: a rule's targets are paths, or patterns with
one %, and each sets (:=) or appends to (+=) one of GAME, SDK and RUNTIME.
A := takes its value from the global variables, as make expands it as it
reads the line. For a target, the matching pattern rules apply first, the
longer stem before the shorter, then the rules that name the target, each
in the order this file gives them.
"""

import os
from pathlib import Path

SHCFLAGS = ['-cpu=sh4', '-endian=little', '-define=DREAMCAST']
GLOBAL = {
    'GAME': [*SHCFLAGS, '-fpu=single', '-speed', '-extra=a=800', '-macsave=0'],
    'SDK': list(SHCFLAGS),
    'RUNTIME': [*SHCFLAGS, '-fpu=single'],
}
# asmsh assembles FSCA and FSRRA only under -private
ASMFLAGS = ['-cpu=sh4', '-endian=little', '-sjis', '-private']

# build/shckit patches the assembly R10 writes for these sources, with the
# patches named for each object, before asmsh assembles it
PATCHED_C = ['sdk/ninja/njControl.c', 'sdk/ninja/njMotion.c', 'sdk/ninja/njMotionE.c',
             'sdk/ninja/njGetMotion.c', 'sdk/ninja/njModel.c', 'sdk/ninja/njModelE.c',
             'sdk/ninja/njModelS.c', 'sdk/ninja/njMotLinkS.c', 'sdk/ninja/njMotLinkSrc.c',
             'sdk/ninja/njMotSrc.c', 'sdk/ninja/njMotionS.c', 'src/draw/action.c',
             'src/draw/action_link.c']
PATCHES = {
    'build/sdk/ninja/njControl.obj': ['align-pool'],
    'build/sdk/ninja/njMotion.obj': ['use-assembler-pools', 'drop-r0-move-nop'],
    'build/sdk/ninja/njMotionE.obj': ['drop-inline-align', 'use-assembler-pools', 'drop-r0-move-nop'],
    'build/sdk/ninja/njGetMotion.obj': ['use-assembler-pools', 'drop-r0-move-nop'],
    'build/sdk/ninja/njModel.obj': ['drop-inline-align', 'align-pool'],
    'build/stub/sdk/ninja/njModel.obj': ['drop-inline-align', 'align-pool'],
    'build/sdk/ninja/njModelE.obj': ['drop-inline-align', 'align-pool'],
    'build/sdk/ninja/njModelS.obj': ['drop-inline-align', 'align-pool'],
    'build/sdk/ninja/njMotLinkS.obj': ['use-assembler-pools', 'drop-r0-move-nop'],
    'build/sdk/ninja/njMotLinkSrc.obj': ['drop-inline-align', 'use-assembler-pools', 'drop-r0-move-nop',
                                         'fill-call-slot'],
    'build/sdk/ninja/njMotSrc.obj': ['drop-inline-align', 'use-assembler-pools', 'drop-r0-move-nop'],
    'build/sdk/ninja/njMotionS.obj': ['use-assembler-pools', 'drop-r0-move-nop'],
    'build/src/draw/action.obj': ['use-assembler-pools'],
    'build/src/draw/action_link.obj': ['use-assembler-pools'],
    'build/sdk/ninja/njCameraMotion.obj': ['use-assembler-pools', 'drop-r0-move-nop'],
}
# ALIGN names a section and an alignment, which tools/align.py declares for
# the section in the patched text; config/compilers.mk gives the evidence
ALIGN = {'build/src/draw/action_link.obj': ['P', '32']}
# R10's assembly of njCameraMotion.c takes functions from its donor's
GRAFTED_C = ['sdk/ninja/njCameraMotion.c']
DONOR_C = 'sdk/ninja/njCameraMotionOld.c'
# R26 builds Shinobi's overlay library
R26_C = ['sdk/shinobi/ov_main.c']
# R32 also builds SDK 1.30J's GD and ADX decoders and its GD file system
R32_C = ['sdk/shinobi/gdDec.c', 'sdk/sofdec/adx_dcda.c',
         'sdk/shinobi/gdctl.c', 'sdk/shinobi/gdfs.c', 'sdk/shinobi/gdfsdir.c',
         'sdk/shinobi/gdfshn.c', 'sdk/shinobi/gdfsif.c']
# The game's C that no SHC compiles, each whole under #ifdef NONMATCHING
NONMATCHING_C = ['src/system/pace.c', 'src/system/port.c', 'src/system/present.c',
                 'src/event/skip.c', 'src/draw/model.c']
# The text of one warning a source's compile may report once
ADMITTED = {'build/loader/sdk/kmsurfac_workaround_for_sh_lnk.obj': '1022 (W) First operand of "=" is not lvalue'}


def find(root, suffix='.c'):
    """Each file under root whose name ends with suffix, sorted, as find
    lists them for make."""
    found = []
    for top, _, names in os.walk(root):
        found.extend(f'{top}/{name}'.replace(os.sep, '/') for name in names if name.endswith(suffix))
    return sorted(found)


def movie_sdk():
    # MOVIE.BIN's own SDK members, under modules/, build as SDK code with R10
    return find('modules/movie/sdk')


def loader_sdk():
    # LOADER.BIN links its own SDK 1.20J members, beside its own code
    return find('loader/sdk')


def loader_c():
    sdk = set(loader_sdk())
    return [path for path in find('loader') if path not in sdk]


def runtime_c():
    # R32 builds the C runtime, with RUNTIME's flags
    return find('sdk/runtime')


def kamui_c():
    # SDK 1.30J's Kamui members build as game code, with R32 and the game's flags
    return sorted(path.as_posix() for path in Path('sdk/ninja').glob('*_kamui_lib.c'))


def _paths(sources, roots=('build/{}.obj', 'build/stub/{}.obj', 'build/dc/{}.o')):
    # each object of each source, a path less its .c, under roots
    return [root.format(source) for source in sources for root in roots]


def _rules():
    """The target-specific rules, as (targets, variable, operator, value)."""
    rules = []

    def add(targets, variable, operator, value):
        rules.append((list(targets), variable, operator, value.split() if isinstance(value, str) else value))

    def own(sources, flags):
        # GAME's flags for each source's object, stub and GCC object
        add(_paths(sources), 'GAME', '+=', flags)

    own(['modules/advertise/game_bug', 'modules/al_race/menu', 'modules/al_race/racer',
         'modules/b_chaos0/chaos0', 'modules/b_chaos0/clock', 'modules/b_chaos2/chaos2',
         'modules/b_chaos4/camera', 'modules/b_chaos4/chaos4',
         'modules/sboard/pillar', 'modules/sboard/sand_frog',
         'modules/sboard/sand_gate', 'modules/sboard/sand_smoke',
         'modules/stg02/windy', 'modules/stg03/cart_stopper', 'modules/stg04/highway',
         'modules/stg07/aoki_switch', 'modules/stg08/big_icicle', 'modules/stg12/shelter',
         'src/camera/editor', 'src/draw/state', 'src/enemy/snake', 'src/main',
         'src/object/simple', 'src/object/switch', 'src/player/e102',
         'src/save/save', 'src/vmu/screen'], '-noinline')
    own(['modules/advertise/character_select'], '-inline=10')
    own(['modules/stg08/snow_door', 'src/path/curve'], '-aggressive=2')
    own(['src/system/binary'], '-optimize=0')
    # -size takes -speed's place: SHC warns when given both
    add(_paths(['modules/b_e101_r/files']), 'GAME', ':=',
        [('-size' if flag == '-speed' else flag) for flag in GLOBAL['GAME']] + ['-optimize=0'])
    # Event sources omit -extra=a=800, including shared event code
    add(['build/events/%', 'build/stub/events/%'], 'GAME', ':=',
        [flag for flag in GLOBAL['GAME'] if flag != '-extra=a=800'])
    # The loader's own code takes -extra=a=c00 in place of -extra=a=800
    add([f'build/{source[:-2]}.obj' for source in loader_c()], 'GAME', ':=',
        [('-extra=a=c00' if flag == '-extra=a=800' else flag) for flag in GLOBAL['GAME']])

    def sdk(objects, flags):
        add(objects, 'SDK', '+=', flags)

    sdk(['build/sdk/ninja/kmutil_workaround_for_sh_lnk.obj'], '-size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/ninja/njCameraMotion'], ('build/{}.obj', 'build/dc/{}.o')),
        '-double=float -size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/ninja/njDebug'], ('build/{}.obj', 'build/dc/{}.o')), '-double=float -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/ninja/njCreateLight'], ('build/{}.obj', 'build/dc/{}.o')),
        '-double=float -size -macsave=0 -extra=a=400')
    sdk(['build/sdk/ninja/njDeleteLight.obj'], '-extra=a=400')
    sdk(['build/sdk/ninja/njDrawLine3D.obj'], '-macsave=0')
    sdk(['build/sdk/ninja/njDrawPolygon2D.obj'], '-extra=a=400')
    sdk(['build/sdk/ninja/njDrawTriangle3D.obj'], '-macsave=0')
    both = ('build/{}.obj', 'build/dc/{}.o')
    sdk(_paths(['sdk/ninja/njGenerateFogDensity'], both), '-double=float -extra=a=400')
    sdk(['build/sdk/ninja/njGenerateFogTable.obj'], '-macsave=0 -extra=a=400')
    sdk(_paths(['sdk/ninja/njGenerateFogTable3'], both), '-double=float -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/ninja/njGetMotion'], both), '-double=float -size -macsave=0 -extra=a=400')
    sdk(['build/sdk/ninja/njInitCacheTexture.obj'], '-extra=a=400')
    sdk(['build/sdk/ninja/njLoadTextureLN.obj'], '-size -extra=a=400')
    sdk(['build/sdk/ninja/njLoadTexturePvmFile.obj'], '-size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/ninja/njLtSrcs'], both), '-double=float -size -macsave=0 -extra=a=400')
    # njMem_ alone takes bit 0x40, as a=440
    sdk(_paths(['sdk/ninja/njMem'], both), '-double=float -size -macsave=0 -extra=a=440')
    sdk(_paths(['sdk/ninja/njModel']), '-double=float -size -macsave=0 -extra=a=400')
    for name in ('njModelE', 'njModelS'):
        sdk(_paths([f'sdk/ninja/{name}'], both), '-double=float -size -macsave=0 -extra=a=400')
    sdk(['build/sdk/ninja/njMotLinkS.obj'], '-macsave=0 -extra=a=400')
    for name in ('njMotLinkSrc', 'njMotSrc', 'njMotion', 'njMotionE', 'njMotionS'):
        sdk(_paths([f'sdk/ninja/{name}'], both), '-double=float -size -macsave=0 -extra=a=400')
    for line in '''
        njNearClipping -extra=a=400
        njPalette -size -extra=a=400
        njReleaseTextureAll -extra=a=400
        njReleaseTextureNum -size
        njSetTextureParam -extra=a=400
        njSystem -size -extra=a=400
        njTexFile -size -macsave=0 -extra=a=400
        njTexList -size -extra=a=400
        njTexStride -macsave=0 -extra=a=400
        njTexinner -size -extra=a=400
        njTexpvr -size -extra=a=400
        njTexture -size -extra=a=400
        njkm -extra=a=400
        njtri_wiredpoly -extra=a=400
        njtri_wiredpoly_with_tex -extra=a=400
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/sdk/ninja/{name}.obj'], flags)
    sdk(['build/sdk/shinobi/fm.obj'], '-size -extra=a=400')
    sdk(['build/sdk/shinobi/fmcrc.obj'], '-extra=a=400')
    sdk(_paths(['sdk/shinobi/gdDec'], both), '-fpu=single -macsave=0')
    sdk(_paths(['sdk/shinobi/gdctl'], both), '-fpu=single')
    sdk(_paths(['sdk/shinobi/gdfs'], both), '-fpu=single -size -macsave=0')
    sdk(_paths(['sdk/shinobi/gdfsdir'], both), '-fpu=single -size')
    sdk(_paths(['sdk/shinobi/gdfshn'], both), '-fpu=single -size')
    sdk(_paths(['sdk/shinobi/gdfsif'], both), '-fpu=single')
    sdk(['build/sdk/shinobi/kdapi.obj'], '-size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/shinobi/lcd'], both), '-optimize=0')
    sdk(_paths(['sdk/shinobi/lcdvms'], both), '-optimize=0')
    sdk(['build/sdk/shinobi/mpapi.obj'], '-macsave=0 -extra=a=400')
    sdk(['build/sdk/shinobi/mpdrv.obj'], '-size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/shinobi/njpad'], both), '-optimize=0')
    sdk(_paths(['sdk/shinobi/pd_kbd'], both), '-optimize=0')
    sdk(_paths(['sdk/shinobi/pdmain'], both), '-optimize=0 -macsave=0 -extra=a=400')
    for line in '''
        pdvib -macsave=0 -extra=a=400
        rfiber -macsave=0 -extra=a=400
        sd_2nd_host_cmd_init_lst -macsave=0
        sd_2nd_host_cmd_send_lst -size -macsave=0
        sd_aica_reset_keep -speed
        sd_aica_reset_rel -speed
        sd_drv_init -size
        sd_memblk_cpu_transfer -size
        sd_memblk_dma_transfer -size
        sd_memblk_get_stat -size
        sd_memblk_que_push -size
        sd_memblk_transfer -size
        sd_midi_get_stat -size
        sd_module_open_port -size
        sd_pstm_get_cur_adr -size -macsave=0
        sd_pstm_get_err -size
        sd_pstm_get_flg -size
        sd_pstm_get_fx_lev -size
        sd_pstm_get_pan -size -macsave=0
        sd_pstm_get_pitch -size
        sd_pstm_get_speed -size
        sd_pstm_get_total_smp_frame -size
        sd_pstm_get_vol -size
        sd_pstm_open_port -size -macsave=0
        sd_pstm_play -size -macsave=0
        sd_pstm_set_base_vol -macsave=0
        sd_pstm_set_pan -size -macsave=0
        sd_pstm_set_pitch -size
        sd_pstm_set_use_ch -macsave=0
        sd_pstm_stop -size -macsave=0
        sd_pstm_stop_all -macsave=0
        sd_set_host_cmd -size -macsave=0
        sd_snd_mem_allocate_bank -size
        sd_snd_mem_get_bank_stat -size
        sd_snd_set_fx_out_prm -size
        sd_snd_set_fx_prg -size
        sg_fhref -speed -macsave=0 -extra=a=400
        sg_flcommon -extra=a=400
        sg_playtime -speed -extra=a=400
        sg_rdalahd -extra=a=400
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/sdk/shinobi/{name}.obj'], flags)
    sdk(_paths(['sdk/shinobi/sg_syb2'], both), '-optimize=0 -extra=a=400')
    sdk(_paths(['sdk/shinobi/sg_sybt'], both), '-optimize=0')
    sdk(_paths(['sdk/shinobi/sg_sycf'], both), '-optimize=0')
    for line in '''
        sg_syfb -extra=a=400
        sg_syrtc -macsave=0 -extra=a=400
        sg_userflag -speed -extra=a=400
        sg_userhis -extra=a=400
        sh4tmr -macsave=0 -extra=a=400
        syCache -speed -extra=a=400
        syChain -speed -extra=a=400
        syIntCtrl -speed
        syMalloc -speed -macsave=0 -extra=a=400
        sy_g2_dma_open -macsave=0
        sy_g2_dma_reset -macsave=0
        sy_g2_dma_resume_all -macsave=0
        sy_g2_dma_suspend_all -macsave=0
        sy_g2_sys_init -macsave=0
        sybtcfg -size -extra=a=400
        vms_rw -macsave=0 -extra=a=400
        vmsapi -extra=a=400
        vmscmd -extra=a=400
        vmsio -size -macsave=0 -extra=a=400
        vmsphys -size -macsave=0 -extra=a=400
        vmsutil -size -extra=a=400
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/sdk/shinobi/{name}.obj'], flags)
    sdk(_paths(['sdk/shinobi/ov_main'], both), '-fpu=single -speed -extra=a=c00')
    sdk(['build/sdk/sofdec/adx_bsc.obj'], '-size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/sofdec/adx_dcd'], both), '-double=float -extra=a=400')
    sdk(['build/sdk/sofdec/adx_dcd2.obj'], '-macsave=0 -extra=a=400')
    sdk(_paths(['sdk/sofdec/adx_dcda'], both), '-fpu=single -extra=a=400')
    for line in '''
        adx_fs -size -extra=a=400
        adx_sjd -size -extra=a=400
        adx_spsd -size -extra=a=400
        adx_stms -macsave=0 -extra=a=400
        adx_tlk2 -extra=a=400
        adx_tsvr -size -macsave=0 -extra=a=400
        adx_xpnd -macsave=0 -extra=a=400
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/sdk/sofdec/{name}.obj'], flags)
    sdk(_paths(['sdk/sofdec/adx_tlk']), '-size -macsave=0 -extra=a=400 -double=float')
    sdk(_paths(['sdk/sofdec/mw_rna'], ('build/{}.obj', 'build/stub/{}.obj')), '-size -macsave=0 -extra=a=400')
    sdk(_paths(['sdk/sofdec/mw_sdcs'], ('build/{}.obj', 'build/stub/{}.obj')), '-size -macsave=0 -extra=a=400')
    sdk(['build/sdk/sofdec/sj_mem.obj'], '-size -extra=a=400')
    sdk(['build/sdk/sofdec/sj_rbf.obj'], '-size -extra=a=400')
    sdk(['build/src/system/thread.obj'], '-speed')
    sdk(_paths(['src/draw/action'], both), '-double=float -size -macsave=0 -extra=a=400')
    sdk(_paths(['src/draw/action_link'], both), '-double=float -size -macsave=0 -extra=a=400')
    for line in '''
        cmpint64 -size
        sfd_buf -macsave=0
        sfd_lib -macsave=0
        sfd_mpv -size -macsave=0
        sfd_ply -size
        sfd_tim -macsave=0
        sfd_trn -size -macsave=0
        sfd_vom -size
        mpv_cmc -macsave=0
        mpv_err -speed
        mpv_frm -speed
        mpv_lib -speed -noinline
        mpvadec -speed -noloop -macsave=0 -extra=a=400
        gsc_gl -size
        gsc_hn -size
        gsc_if -size
        mps_dec -size
        mps_lib -macsave=0
        mwsfd -size -macsave=0 -extra=a=400
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/modules/movie/sdk/{name}.obj'], flags)
    sdk(_paths(['modules/movie/sdk/mwsfdsub'], ('build/{}.obj', 'build/stub/{}.obj')),
        '-size -macsave=0 -extra=a=400')
    for line in '''
        mwmng -extra=a=400
        mwrnv -extra=a=400
        rnv_disp -size -extra=a=400
        rnv_tex -extra=a=400
        sjrbf_gl -size -macsave=0
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/modules/movie/sdk/{name}.obj'], flags)
    for line in '''
        dma_workaround_for_sh_lnk -size -extra=a=400
        fballoc_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
        gdDec -macsave=0 -extra=a=400
        gdctl -size -extra=a=400
        gdfs -size -macsave=0 -extra=a=400
        gdfsdir -size -extra=a=400
        gdfshn -size -extra=a=400
        hwinit_workaround_for_sh_lnk -size -extra=a=400
        interupt_workaround_for_sh_lnk -size -extra=a=400
        kmcalbac_workaround_for_sh_lnk -size -extra=a=400
        kmdevice_workaround_for_sh_lnk -extra=a=400
        kmframe_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
        kmglobal_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
        kmimem_workaround_for_sh_lnk -extra=a=400
        kmsurfac_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
        kmtex_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
        kmvertex_workaround_for_sh_lnk -size -extra=a=400
        kmvtxbuf_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
        kmvtxlst_workaround_for_sh_lnk -extra=a=400
        tactrl_workaround_for_sh_lnk -macsave=0 -extra=a=400
        video_workaround_for_sh_lnk -size -macsave=0 -extra=a=400
    '''.strip().splitlines():
        name, *flags = line.split()
        sdk([f'build/loader/sdk/{name}.obj'], flags)
    # These runtime members build without -fpu=single, in double precision
    for name in ('_duchek', '_log10', '_unpack', '_xti', '_xtostr'):
        add(_paths([f'sdk/runtime/{name}'], both), 'RUNTIME', ':=', list(SHCFLAGS))
    # The runtime members in events/shared/sdk/ take the C runtime's flags
    add(['build/events/shared/sdk/%.obj'], 'GAME', ':=', list(GLOBAL['RUNTIME']))
    # These SDK members link code, constants, data and bss into PSG, CSG, DSG
    # and BSG
    sections = '-section=p=PSG,c=CSG,d=DSG,b=BSG'
    sdk(['build/sdk/ninja/%.obj', 'build/stub/sdk/ninja/%.obj'], sections)
    # njTexLoad_ holds its bss in BSG32, so njTexLoad.c's flags are set whole
    add(['build/sdk/ninja/njTexLoad.obj', 'build/stub/sdk/ninja/njTexLoad.obj'], 'SDK', ':=',
        [*GLOBAL['SDK'], '-size', '-macsave=0', '-extra=a=400', '-section=p=PSG,c=CSG,d=DSG,b=BSG32'])
    add(_paths([source[:-2] for source in kamui_c()], ('build/{}.obj', 'build/stub/{}.obj')), 'GAME', '+=',
        [sections])
    sdk(['build/sdk/sofdec/%.obj', 'build/stub/sdk/sofdec/%.obj'], sections)
    sg = '''_0sbver fm fmcrc gdDec gdctl gdfs gdfsdir gdfshn gdfsif lcd lcdvms
          njpad pd_kbd pdmain sg_fhref sg_flcommon sg_playtime sg_rdalahd
          sg_syCbl sg_syb2 sg_sybt sg_sycf sg_syfb sg_syrtc sg_userflag
          sg_userhis sh4tmr syCache syChain syIntCtrl syMalloc sySq'''.split()
    sdk([f'build/sdk/shinobi/{name}.obj' for name in sg], sections)
    sdk(['build/sdk/shinobi/sd_%.obj', 'build/stub/sdk/shinobi/sd_%.obj'], sections)
    # A library's handle lies in DSGLH
    sdk(['build/sdk/shinobi/ov_main.obj'], '-section=p=PSG,c=CSG,d=DSGLH,b=BSG')
    sdk(['build/modules/movie/sdk/%.obj', 'build/stub/modules/movie/sdk/%.obj'], sections)
    sdk(['build/loader/sdk/%.obj', 'build/stub/loader/sdk/%.obj'], sections)
    return rules


_RULES = None


def _stem(pattern, target):
    # the stem by which pattern matches target, or None
    prefix, _, suffix = pattern.partition('%')
    if len(target) > len(prefix) + len(suffix) and target.startswith(prefix) and target.endswith(suffix):
        return target[len(prefix):len(target) - len(suffix)]
    return None


def flags(target, variable):
    """The value of variable, GAME, SDK or RUNTIME, as make gives it for
    target, an object's path."""
    global _RULES
    if _RULES is None:
        _RULES = _rules()
    patterns = []
    exact = []
    for order, (targets, name, operator, value) in enumerate(_RULES):
        if name != variable:
            continue
        for each in targets:
            if '%' in each:
                stem = _stem(each, target)
                if stem is not None:
                    patterns.append((-len(stem), order, operator, value))
                    break
            elif each == target:
                exact.append((order, operator, value))
                break
    value = list(GLOBAL[variable])
    for _, _, operator, more in sorted(patterns):
        value = list(more) if operator == ':=' else value + more
    for _, operator, more in exact:
        value = list(more) if operator == ':=' else value + more
    return value
