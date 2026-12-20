/* the sound driver, src/sound/sound.c: the driver's start and the console's
 * stereo setting with its retries, the banks each stage and character
 * loads (and the US release's English voices), the downloads and how each
 * failure ends them, the midi messages of every channel on both ports, the
 * volume, pan and bend with their clamps, the queue's slots: how a request
 * finds one, steals one or finds none (and the sequence search that then
 * looks at the channels), the plays near and far from the camera, the
 * falloff by distance, the bank table and the alt character's banks, the
 * qsound copies and places, the update that starts, follows and stops each
 * slot, the fx levels, the sound test, the fx zones and the orbits */
#include "check.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* the matrix calls the fx zone and the orbit make, as a trace */
#define njPushMatrix trace_push
#define njPopMatrix trace_pop
#define njTranslate trace_translate
#define njScale trace_scale

#include "sound/sound.c"

/* ---- the trace ------------------------------------------------------------ */

static char midi[16384]; /* the midi messages, as port:status.data1.data2 */
static char calls[8192]; /* the other library calls */
static char files[4096]; /* the files read, as name/sectors */
static char draws[1024]; /* the fx zone's and orbit's drawing */

static void add(char *buf, size_t size, const char *format, ...)
{
    size_t used = strlen(buf);
    va_list args;

    if (used + 96 > size) {
        return;
    }
    if (used != 0) {
        buf[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(buf + used, size - used, format, args);
    va_end(args);
}

#define LOG(buf, ...) add(buf, sizeof buf, __VA_ARGS__)

static void clear_logs(void)
{
    midi[0] = calls[0] = files[0] = draws[0] = '\0';
}

/* ---- the matrix and the drawing ------------------------------------------ */

Bool trace_push(NJS_MATRIX *m)
{
    LOG(draws, "push");
    return TRUE;
}

Bool trace_pop(Uint32 n)
{
    LOG(draws, "pop%u", (unsigned)n);
    return TRUE;
}

void trace_translate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    LOG(draws, "at%g,%g,%g", x, y, z);
}

void trace_scale(NJS_MATRIX *m, Float x, Float y, Float z)
{
    LOG(draws, "scale%g,%g,%g", x, y, z);
}

void draw_tree(NJS_OBJECT *object)
{
    LOG(draws, object == &marker_object ? "marker" : "other");
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    LOG(draws, "alpha%g,%g,%g,%g", mat->a, mat->r, mat->g, mat->b);
}

static Bool leaving;
static Bool editing;

Bool placement_try_leave(struct task *task)
{
    return leaving;
}

Bool placement_editing(struct task *task)
{
    return editing;
}

/* the point through the fpu's back matrix: a turn of the world by a
 * quarter about y, so +z of the world lies along +x of the view */
static Bool turned;

void matrix_calc_point(NJS_POINT3 *point)
{
    Float x = point->x;

    if (turned) {
        point->x = point->z;
        point->z = -x;
    }
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return x * x + y * y + z * z;
}

/* ---- the console's setting ------------------------------------------------ */

static int cfg_init_fails; /* fails before syCfgInit succeeds, or -1 for all */
static int cfg_mode_fails;
static Sint32 cfg_mode;
static int cfg_inits;
static int cfg_reads;
static int cfg_exits;

Sint32 syCfgInit(void *work)
{
    cfg_inits++;
    if (cfg_init_fails < 0 || cfg_inits <= cfg_init_fails) {
        return SYD_CFG_NG;
    }
    return SYD_CFG_OK;
}

Sint32 syCfgGetSoundMode(Sint32 *mode)
{
    cfg_reads++;
    if (cfg_mode_fails < 0 || cfg_reads <= cfg_mode_fails) {
        return SYD_CFG_NG;
    }
    *mode = cfg_mode;
    return SYD_CFG_OK;
}

Sint32 syCfgExit(void)
{
    cfg_exits++;
    return SYD_CFG_OK;
}

/* ---- the sound library ---------------------------------------------------- */

static SDHANDLE port_handles[16];
static int ports_opened;

static int port_of(SDMIDI handle)
{
    return (int)(handle - port_handles);
}

SDE_ERR sdMidiOpenPort(SDMIDI *handle)
{
    *handle = &port_handles[ports_opened++ & 15];
    return SDE_ERR_NOTHING;
}

static SDS_MIDI_MES *packed_into;

SDE_ERR sdMidiSetMes(SDMIDI handle, SDS_MIDI_MES *midi_mes_ptr,
                     const Uint8 midi_mes, ...)
{
    va_list args;

    packed_into = midi_mes_ptr;
    memset(midi_mes_ptr, 0, sizeof *midi_mes_ptr);
    midi_mes_ptr->m_Member[0] = midi_mes;
    va_start(args, midi_mes);
    midi_mes_ptr->m_Member[1] = (Uint8)va_arg(args, int);
    if ((midi_mes & 0xf0) != SDD_MIDI_PRG_CHG) {
        midi_mes_ptr->m_Member[2] = (Uint8)va_arg(args, int);
    }
    va_end(args);
    return SDE_ERR_NOTHING;
}

SDE_ERR sdMidiSendMes(SDMIDI handle, const SDS_MIDI_MES *midi_mes_ptr,
                      const Sint8 priority)
{
    LOG(midi, "%d:%02x.%d.%d", port_of(handle), midi_mes_ptr->m_Member[0],
        midi_mes_ptr->m_Member[1], midi_mes_ptr->m_Member[2]);
    if (midi_mes_ptr != packed_into) {
        LOG(midi, "elsewhere");
    }
    return SDE_ERR_NOTHING;
}

SDE_ERR sdMidiPlay(SDMIDI handle, const Sint8 bank_num, const Sint8 data_num,
                   const Sint8 priority)
{
    LOG(calls, "play%d:%d.%d.%d", port_of(handle), bank_num, data_num,
        priority);
    return SDE_ERR_NOTHING;
}

SDE_ERR sdMidiStop(SDMIDI handle)
{
    LOG(calls, "stop%d", port_of(handle));
    return SDE_ERR_NOTHING;
}

SDE_ERR sdMidiSetVol(SDMIDI handle, const Sint8 vol, const Sint32 fade_time)
{
    LOG(calls, "vol%d:%d.%d", port_of(handle), vol, (int)fade_time);
    return SDE_ERR_NOTHING;
}

static Sint8 qsound_given[QSOUND_CHANNELS];
static int qsound_sends;

SDE_ERR sdQsndSetPos(const Sint8 *pos)
{
    memcpy(qsound_given, pos, sizeof qsound_given);
    qsound_sends++;
    return SDE_ERR_NOTHING;
}

SDE_ERR sdSndSetFxOutPrm(const Sint8 out_num, const Sint8 out_pan,
                         const Sint8 out_lev)
{
    LOG(calls, "fx%d:%d.%d", out_num, out_pan, out_lev);
    return SDE_ERR_NOTHING;
}

SDE_ERR sdSndSetFxPrg(const Sint8 new_fx_prg_num, const Sint8 new_fx_out_num)
{
    LOG(calls, "fxprg%d.%d", new_fx_prg_num, new_fx_out_num);
    return SDE_ERR_NOTHING;
}

SDE_ERR sdSndSetSpace(const SDE_SPACE space)
{
    LOG(calls, space == SDE_SPACE_STEREO ? "stereo"
               : space == SDE_SPACE_MONO ? "mono"
                                         : "space?");
    return SDE_ERR_NOTHING;
}

/* the memory blocks, and the call that fails */
static struct SDS_MEM_BLK *the_block = (struct SDS_MEM_BLK *)0x1000;
static SDE_ERR lib_error, create_error, prm_error, download_error,
    drv_error;

SDE_ERR sdLibInit(void *wrk_ptr, Sint32 mem_blk_handle_max,
                  Sint32 second_host_cmd_max)
{
    LOG(calls, "lib");
    return lib_error;
}

SDE_ERR sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE transfer_mode)
{
    LOG(calls, transfer_mode == SDE_MEMBLK_TRANSFER_MODE_DMA ? "dma" : "cpu");
    return SDE_ERR_NOTHING;
}

SDE_ERR sdMemBlkCreate(SDMEMBLK *handle)
{
    LOG(calls, "create");
    *handle = create_error != SDE_ERR_NOTHING ? NULL : the_block;
    return create_error;
}

SDE_ERR sdMemBlkSetPrm(SDMEMBLK handle, const void *src_blk_ptr,
                       const Sint32 src_blk_sz,
                       const SD_MEMBLK_CALLBACK_FUNC callback_func,
                       const void *callback_first_arg)
{
    LOG(calls, "prm:%s:%s:%d:%s", handle == the_block ? "B" : "?",
        src_blk_ptr == WORK_AREA ? "W" : "D", (int)src_blk_sz,
        callback_func == SDD_MEMBLK_SYNC_FUNC  ? "sync"
        : callback_func == SDD_MEMBLK_NO_FUNC ? "none"
                                              : "?");
    return prm_error;
}

SDE_ERR sdMemBlkDestroy(SDMEMBLK handle)
{
    LOG(calls, handle == the_block ? "destroy" : "destroy?");
    return SDE_ERR_NOTHING;
}

SDE_ERR sdDrvInit(SDMEMBLK handle)
{
    LOG(calls, handle == the_block ? "drv:B" : handle == NULL ? "drv:0"
                                                              : "drv:?");
    return drv_error;
}

SDE_ERR sdMultiUnitDownload(SDMEMBLK handle)
{
    LOG(calls, handle == the_block ? "multi" : "multi?");
    return download_error;
}

SDE_ERR sdBankDownload(SDMEMBLK handle, const SDE_DATA_TYPE bank_type,
                       const Sint8 bank_num)
{
    LOG(calls, "bank:%s:%d",
        bank_type == SDE_DATA_TYPE_SHOT_BANK       ? "shot"
        : bank_type == SDE_DATA_TYPE_MIDI_SEQ_BANK ? "seq"
        : bank_type == SDE_DATA_TYPE_MIDI_PRG_BANK ? "prg"
                                                   : "?",
        bank_num);
    return download_error;
}

void njSetVSyncFunction(void (*func)(void))
{
    LOG(calls, func == frame_vsync ? "vsync" : "vsync?");
}

/* ---- the disc ------------------------------------------------------------- */

static struct GDS_FS_HANDLE *the_file = (struct GDS_FS_HANDLE *)0x2000;
static Sint32 file_size = 4096;
static int closes;

GDFS gdFsOpen(const char *fname, GDFS_DIRREC gf_dirrec)
{
    return gf_dirrec == NULL ? the_file : NULL;
}

Bool gdFsGetFileSize(GDFS gdfs, Sint32 *fsize)
{
    *fsize = gdfs == the_file ? file_size : -1;
    return TRUE;
}

void loader_must_read(GDFS file, const char *name, Sint32 sectors, void *dest)
{
    LOG(files, "%s/%d%s", name, (int)sectors,
        file == the_file && dest == WORK_AREA ? "" : "?");
}

void gdFsClose(GDFS gdfs)
{
    if (gdfs == the_file) {
        closes++;
    }
}

/* ---- the streams and the game --------------------------------------------- */

static char streams[512];

void stream_request_voice(int voice)
{
    LOG(streams, "voice%d", voice);
}

void stream_request_music(int music)
{
    LOG(streams, "music%d", music);
}

void stream_mute(void)
{
    LOG(streams, "mute");
}

void stream_unmute(void)
{
    LOG(streams, "unmute");
}

static Uint16 stage_act;
static int character;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

int get_character(void)
{
    return character;
}

/* the debug page's prints */
static char prints[16384];

void njPrintC(Int loc, const char *s)
{
    LOG(prints, "%d,%d:%s", (int)(loc >> 16), (int)(loc & 0xffff), s);
}

void njPrintD(Int loc, Int val, Int digit)
{
    LOG(prints, "%d,%d:d%d/%d", (int)(loc >> 16), (int)(loc & 0xffff),
        (int)val, (int)digit);
}

void njPrintH(Int loc, Uint32 val, Int digit)
{
    LOG(prints, "%d,%d:h%x/%d", (int)(loc >> 16), (int)(loc & 0xffff),
        (unsigned)val, (int)digit);
}

/* ---- helpers -------------------------------------------------------------- */

static struct task_work camera;
static struct task_work rival;

#ifdef SA_US
#define VOICES_START 1730
#else
#define VOICES_START 594
#endif

/* a started driver, with the camera at the origin and no rival */
static void setup(void)
{
    ports_opened = 0;
    cfg_mode = SYD_CFG_STEREO;
    camera_work = &camera;
    battle_rival = -1;
    player_work[1] = NULL;
    sound_system_init();
    clear_logs();
    streams[0] = prints[0] = '\0';
    qsound_sends = 0;
}

/* the midi messages a channel sends for a program, with pan */
static const char *program_on(int port, int channel, int bank, int program,
                              int pan)
{
    static char buf[256];

    snprintf(buf, sizeof buf,
             "%d:%02x.32.%d %d:%02x.%d.0 %d:%02x.10.%d %d:%02x.0.64 "
             "%d:%02x.1.127",
             port, 0xb0 | channel, bank, port, 0xc0 | channel, program, port,
             0xb0 | channel, pan, port, 0xe0 | channel, port, 0xb0 | channel);
    return buf;
}

/* fill every slot with a held effect of priority */
static void hold_all(int priority)
{
    int slot;

    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        sound_slots[slot].time = -1;
        sound_slots[slot].priority = priority;
    }
}

static int count_of(const char *haystack, const char *needle)
{
    int count = 0;
    const char *at = haystack;

    while ((at = strstr(at, needle)) != NULL) {
        count++;
        at += strlen(needle);
    }
    return count;
}

/* ---- the console's setting ------------------------------------------------ */

TEST(stereo_and_mono)
{
    setup();
    cfg_inits = cfg_reads = cfg_exits = 0;
    sound_set_space();
    CHECK_STR(calls, "stereo");
    CHECK_INT(cfg_inits, 1);
    CHECK_INT(cfg_reads, 1);
    CHECK_INT(cfg_exits, 1);
    clear_logs();
    cfg_mode = SYD_CFG_MONO;
    sound_set_space();
    CHECK_STR(calls, "mono");
    /* any mode but stereo is mono */
    clear_logs();
    cfg_mode = 7;
    sound_set_space();
    CHECK_STR(calls, "mono");
}

TEST(the_setting_tries_again)
{
    setup();
    cfg_inits = cfg_reads = cfg_exits = 0;
    cfg_init_fails = 3;
    cfg_mode_fails = 2;
    cfg_mode = SYD_CFG_MONO;
    sound_set_space();
    CHECK_INT(cfg_inits, 4);
    CHECK_INT(cfg_reads, 3);
    CHECK_INT(cfg_exits, 1);
    CHECK_STR(calls, "mono");
}

TEST(a_setting_that_never_reads_is_stereo)
{
    setup();
    cfg_inits = cfg_reads = cfg_exits = 0;
    cfg_init_fails = -1;
    cfg_mode_fails = -1;
    cfg_mode = SYD_CFG_MONO;
    sound_set_space();
    /* CFG_TRIES + 2 tries of each, and then on */
    CHECK_INT(cfg_inits, CFG_TRIES + 2);
    CHECK_INT(cfg_reads, CFG_TRIES + 2);
    CHECK_INT(cfg_exits, 1);
    CHECK_STR(calls, "stereo");
}

/* ---- the start ------------------------------------------------------------ */

TEST(the_start_reads_the_driver_and_resets)
{
    int slot;

    ports_opened = 0;
    camera_work = &camera;
    clear_logs();
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        sound_slots[slot].time = 5;
    }
    sound_muted = -1;
    sound_next_channel = 9;
    sound_next_sequence = 0;
    midi_side = 1;
    sound_fx_request = 3;
    qsound_owners[2][1] = 7;
    qsound_sent[3] = 9;
    file_size = 2049;
    sound_system_init();
    CHECK_STR(files, "masaru.drv/2");
    CHECK_INT(closes, 1);
    CHECK_STR(calls, "lib dma create prm:B:W:0:sync drv:B destroy drv:B vsync "
                     "stereo fxprg0.0 fx0:0.-48 fx1:0.-48 fx2:0.0 fx3:0.0");
    CHECK_INT(ports_opened, PORT_COUNT);
    CHECK_INT(sound_muted, 0);
    CHECK_INT(sound_next_channel, 0);
    CHECK_INT(sound_next_sequence, SLOT_CHANNELS);
    CHECK_INT(midi_side, 0);
    CHECK_INT(sound_fx_request, FX_RESET);
    CHECK_INT(sound_fx_none, FX_RESET);
    CHECK_INT(qsound_owners[2][1], 0);
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        CHECK_INT(sound_slots[slot].time, 0);
    }
    for (slot = 0; slot < QSOUND_CHANNELS; slot++) {
        CHECK_INT(qsound_pos[slot], QSOUND_RESET_PLACE);
        CHECK_INT(qsound_sent[slot], 0);
    }
    /* every channel's controllers reset, 16 on each port */
    CHECK_INT(count_of(midi, ".121.0"), SLOT_CHANNELS);
    CHECK(strncmp(midi, "0:b0.121.0 0:b1.121.0", 21) == 0);
    CHECK(strstr(midi, "0:bf.121.0 1:b0.121.0") != NULL);
    CHECK(strstr(midi, "1:bf.121.0") != NULL);
    CHECK(strstr(midi, "elsewhere") == NULL);
}

TEST(a_driver_that_fails_to_start)
{
    clear_logs();
    lib_error = (SDE_ERR)1;
    sound_init_driver();
    CHECK_STR(calls, "lib drv:0 vsync");
    clear_logs();
    lib_error = SDE_ERR_NOTHING;
    create_error = (SDE_ERR)1;
    sound_init_driver();
    CHECK_STR(calls, "lib dma create drv:0 vsync");
    clear_logs();
    create_error = SDE_ERR_NOTHING;
    prm_error = (SDE_ERR)1;
    sound_init_driver();
    CHECK_STR(calls, "lib dma create prm:B:W:0:sync destroy drv:B vsync");
    clear_logs();
    prm_error = SDE_ERR_NOTHING;
    drv_error = (SDE_ERR)1;
    sound_init_driver();
    CHECK_STR(calls, "lib dma create prm:B:W:0:sync drv:B destroy drv:B vsync");
}

/* ---- the downloads -------------------------------------------------------- */

TEST(a_file_of_banks)
{
    setup();
    file_size = 2048;
    closes = 0;
#ifdef SA_US
    CHECK_INT(sound_load_file("beach.mlt"), 0);
#else
    sound_load_file("beach.mlt");
#endif
    CHECK_STR(files, "beach.mlt/1");
    CHECK_INT(closes, 1);
    CHECK_STR(calls, "create prm:B:W:0:sync multi destroy");
}

TEST(the_sectors_round_up)
{
    setup();
    file_size = 0;
    sound_load_file("a");
    file_size = 1;
    sound_load_file("b");
    file_size = 4097;
    sound_load_file("c");
    CHECK_STR(files, "a/0 b/1 c/3");
}

TEST(one_bank_of_each_kind)
{
    setup();
    file_size = 3000;
#ifdef SA_US
    CHECK_INT(sound_load_shot_bank(3, "shot"), 0);
    CHECK_INT(sound_load_sequence_bank(4, "seq"), 0);
    CHECK_INT(sound_load_program_bank(5, "prg"), 0);
#else
    sound_load_shot_bank(3, "shot");
    sound_load_sequence_bank(4, "seq");
    sound_load_program_bank(5, "prg");
#endif
    CHECK_STR(files, "shot/2 seq/2 prg/2");
    CHECK_STR(calls, "create prm:B:W:3000:none bank:shot:3 destroy "
                     "create prm:B:W:3000:none bank:seq:4 destroy "
                     "create prm:B:W:3000:none bank:prg:5 destroy");
}

TEST(a_download_from_memory)
{
    static Uint8 data[16];

    setup();
#ifdef SA_US
    CHECK_INT(sound_download(data), 0);
#else
    sound_download(data);
#endif
    CHECK_STR(files, "");
    CHECK_STR(calls, "create prm:B:D:0:sync multi destroy");
}

TEST(a_download_that_fails_stops_there)
{
    setup();
    create_error = (SDE_ERR)1;
    sound_send_multi_unit(WORK_AREA);
    sound_send_shot_bank(WORK_AREA, 1, 2);
    sound_send_sequence_bank(WORK_AREA, 1, 2);
    sound_send_program_bank(WORK_AREA, 1, 2);
    /* no block, nothing to destroy */
    CHECK_STR(calls, "create create create create");
    clear_logs();
    create_error = SDE_ERR_NOTHING;
    prm_error = (SDE_ERR)1;
    sound_send_multi_unit(WORK_AREA);
    sound_send_shot_bank(WORK_AREA, 1, 2);
    sound_send_sequence_bank(WORK_AREA, 1, 2);
    sound_send_program_bank(WORK_AREA, 1, 2);
    CHECK_STR(calls, "create prm:B:W:0:sync destroy "
                     "create prm:B:W:2:none destroy "
                     "create prm:B:W:2:none destroy "
                     "create prm:B:W:2:none destroy");
    clear_logs();
    prm_error = SDE_ERR_NOTHING;
    download_error = (SDE_ERR)1;
    sound_send_multi_unit(WORK_AREA);
    sound_send_program_bank(WORK_AREA, 7, 2);
    CHECK_STR(calls, "create prm:B:W:0:sync multi destroy "
                     "create prm:B:W:2:none bank:prg:7 destroy");
}

/* ---- the stage's banks ---------------------------------------------------- */

static const char *load_stage(int stage, int who)
{
    setup();
    stage_act = (Uint16)(stage << 8 | 1);
    character = who;
    sound_load_stage();
    return files;
}

static const struct {
    int stage;
    const char *file;
} stage_files[] = {
    {STAGE_PRACTICE, "eggcarrier.mlt"},
    {STAGE_BEACH, "emeraldcoast.mlt"},
    {STAGE_WINDY, "windyvalley.mlt"},
    {STAGE_TWINKLE, "twinklepark.mlt"},
    {STAGE_HIGHWAY, "highway.mlt"},
    {STAGE_MOUNTAIN, "drymountain.mlt"},
    {STAGE_SKY_DECK, "skydeck.mlt"},
    {STAGE_RUIN, "lostworld.mlt"},
    {STAGE_ICECAP, "icecap.mlt"},
    {STAGE_FINAL, "finalegg.mlt"},
    {STAGE_SHELTER, "hotshelter.mlt"},
    {STAGE_CHAOS0, "chaos0.mlt"},
    {STAGE_CHAOS2, "chaos2.mlt"},
    {STAGE_CHAOS4, "chaos4.mlt"},
    {STAGE_CHAOS6, "chaos6.mlt"},
    {STAGE_CHAOS7, "chaos7b.mlt"},
    {STAGE_EGGMOBILE1, "mobile1.mlt"},
    {STAGE_EGGMOBILE2, "mobile2.mlt"},
    {STAGE_EGGMOBILE3, "mobile3.mlt"},
    {STAGE_E101, "e101.mlt"},
    {STAGE_E101_R, "e101r.mlt"},
    {STAGE_STATION_SQUARE, "stationsquare.mlt"},
    {STAGE_STATION_SQUARE_2, "stationsquare.mlt"},
    {STAGE_STATION_SQUARE_3, "stationsquare.mlt"},
    {STAGE_EGG_CARRIER, "eggcarrier.mlt"},
    {STAGE_EGG_CARRIER_2, "eggcarrier.mlt"},
    {STAGE_EGG_CARRIER_3, "eggcarrier.mlt"},
    {STAGE_EGG_CARRIER_INSIDE, "eggcarrier.mlt"},
    {STAGE_MYSTIC_RUINS, "mysticruin.mlt"},
    {STAGE_PAST, "mysticruin.mlt"},
    {STAGE_CART, "cart.mlt"},
    {STAGE_SHOOTING1, "shooting.mlt"},
    {STAGE_SHOOTING2, "shooting.mlt"},
    {STAGE_SUNABOARD, "sandhill.mlt"},
    /* the stages with no file of their own */
    {11, "drymountain.mlt"},
    {13, "drymountain.mlt"},
    {14, "drymountain.mlt"},
    {STAGE_EGGMANROBO, "drymountain.mlt"},
    {43, "drymountain.mlt"},
    {255, "drymountain.mlt"},
};

TEST(each_stage_loads_its_file_and_sonics_voices)
{
    char expected[128];
    size_t i;

    for (i = 0; i < sizeof stage_files / sizeof stage_files[0]; i++) {
        snprintf(expected, sizeof expected,
                 "%s/2 v_sonictails.mlt/2 p_sonictails.mlt/2",
                 stage_files[i].file);
        CHECK_STR(load_stage(stage_files[i].stage, CHARACTER_SONIC), expected);
    }
}

TEST(each_character_loads_its_voices)
{
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_TAILS),
              "emeraldcoast.mlt/2 v_sonictails.mlt/2 p_sonictails.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_KNUCKLES),
              "emeraldcoast.mlt/2 v_knuckles.mlt/2 p_knuckles.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_AMY),
              "emeraldcoast.mlt/2 v_amy.mlt/2 p_amy.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_E102),
              "emeraldcoast.mlt/2 v_e102.mlt/2 p_e102.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_BIG),
              "emeraldcoast.mlt/2 v_big.mlt/2 p_big.mlt/2");
    /* anyone else is Sonic */
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_EGGMAN),
              "emeraldcoast.mlt/2 v_sonictails.mlt/2 p_sonictails.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_TIKAL),
              "emeraldcoast.mlt/2 v_sonictails.mlt/2 p_sonictails.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, -1),
              "emeraldcoast.mlt/2 v_sonictails.mlt/2 p_sonictails.mlt/2");
}

TEST(the_casino_loads_its_own_voices)
{
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_SONIC),
              "casinopolis.mlt/2 casino_sonictails.mlt/2 "
              "casino_sonictailsvoice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_TAILS),
              "casinopolis.mlt/2 casino_sonictails.mlt/2 "
              "casino_sonictailsvoice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_KNUCKLES),
              "casinopolis.mlt/2 casino_knuckles.mlt/2 "
              "casino_knucklesvoice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_AMY),
              "casinopolis.mlt/2 casino_amy.mlt/2 casino_amyvoice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_E102),
              "casinopolis.mlt/2 casino_e102.mlt/2 casino_e102voice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_BIG),
              "casinopolis.mlt/2 casino_big.mlt/2 casino_bigvoice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_TIKAL),
              "casinopolis.mlt/2 casino_sonictails.mlt/2 "
              "casino_sonictailsvoice.mlt/2");
}

TEST(the_gardens_load_their_own_voices)
{
    static const int gardens[] = {STAGE_ALIFE_SS, STAGE_ALIFE_EG,
                                  STAGE_ALIFE_MR, STAGE_ALIFE_RACE};
    int i;

    for (i = 0; i < 4; i++) {
        CHECK_STR(load_stage(gardens[i], CHARACTER_SONIC),
                  "alife.mlt/2 alife_sonic.mlt/2");
    }
    CHECK_STR(load_stage(STAGE_ALIFE_SS, CHARACTER_TAILS),
              "alife.mlt/2 alife_tails.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_SS, CHARACTER_KNUCKLES),
              "alife.mlt/2 alife_knuckles.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_SS, CHARACTER_AMY),
              "alife.mlt/2 alife_amy.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_SS, CHARACTER_E102),
              "alife.mlt/2 alife_e102.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_SS, CHARACTER_BIG),
              "alife.mlt/2 alife_big.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_SS, CHARACTER_EGGMAN),
              "alife.mlt/2 alife_sonic.mlt/2");
}

TEST(a_stage_load_resets_the_fx_qsound_and_channels)
{
    setup();
    sound_muted = -1;
    midi_side = 1;
    sound_fx_request = 4;
    qsound_pos[0] = 3;
    load_stage(STAGE_BEACH, CHARACTER_SONIC);
    /* setup's start reset these too, so set them again and load */
    sound_muted = -1;
    midi_side = 1;
    sound_fx_request = 4;
    qsound_pos[0] = 3;
    clear_logs();
    sound_load_stage();
    CHECK_INT(sound_muted, 0);
    CHECK_INT(midi_side, 0);
    CHECK_INT(sound_fx_request, FX_RESET);
    CHECK_INT(qsound_pos[0], QSOUND_RESET_PLACE);
    CHECK_INT(count_of(midi, ".121.0"), SLOT_CHANNELS);
    CHECK(strstr(calls, "fxprg0.0 fx0:0.-48 fx1:0.-48 fx2:0.0 fx3:0.0") !=
          NULL);
    /* the casino and the gardens reset too */
    sound_muted = -1;
    clear_logs();
    stage_act = STAGE_CASINO << 8;
    sound_load_stage();
    CHECK_INT(sound_muted, 0);
    CHECK_INT(count_of(midi, ".121.0"), SLOT_CHANNELS);
    clear_logs();
    stage_act = STAGE_ALIFE_MR << 8;
    sound_load_stage();
    CHECK_INT(count_of(midi, ".121.0"), SLOT_CHANNELS);
    CHECK(strstr(calls, "fxprg0.0") != NULL);
}

#ifdef SA_US
TEST(us_english_voices_for_the_stages)
{
    us_voice_language_8c754c00 = 1;
    CHECK_STR(load_stage(STAGE_SKY_DECK, CHARACTER_SONIC),
              "skydeck_e.mlt/2 v_sonictails_e.mlt/2 p_sonictails.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_TAILS),
              "emeraldcoast.mlt/2 v_sonictails_e.mlt/2 p_sonictails.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_KNUCKLES),
              "emeraldcoast.mlt/2 v_knuckles_e.mlt/2 p_knuckles.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_AMY),
              "emeraldcoast.mlt/2 v_amy_e.mlt/2 p_amy.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_E102),
              "emeraldcoast.mlt/2 v_e102_e.mlt/2 p_e102.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_BIG),
              "emeraldcoast.mlt/2 v_big_e.mlt/2 p_big.mlt/2");
    CHECK_STR(load_stage(STAGE_BEACH, CHARACTER_TIKAL),
              "emeraldcoast.mlt/2 v_sonictails_e.mlt/2 p_sonictails.mlt/2");
    /* any nonzero language is English */
    us_voice_language_8c754c00 = -3;
    CHECK_STR(load_stage(STAGE_SKY_DECK, CHARACTER_BIG),
              "skydeck_e.mlt/2 v_big_e.mlt/2 p_big.mlt/2");
}

TEST(us_english_voices_in_the_casino)
{
    us_voice_language_8c754c00 = 1;
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_SONIC),
              "casinopolis.mlt/2 casino_sonictails.mlt/2 "
              "casino_sonictailsvoice_e.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_TAILS),
              "casinopolis.mlt/2 casino_sonictails.mlt/2 "
              "casino_sonictailsvoice_e.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_KNUCKLES),
              "casinopolis.mlt/2 casino_knuckles.mlt/2 "
              "casino_knucklesvoice_e.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_TIKAL),
              "casinopolis.mlt/2 casino_sonictails.mlt/2 "
              "casino_sonictailsvoice_e.mlt/2");
    /* Amy, E-102 and Big have no English casino voices */
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_AMY),
              "casinopolis.mlt/2 casino_amy.mlt/2 casino_amyvoice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_E102),
              "casinopolis.mlt/2 casino_e102.mlt/2 casino_e102voice.mlt/2");
    CHECK_STR(load_stage(STAGE_CASINO, CHARACTER_BIG),
              "casinopolis.mlt/2 casino_big.mlt/2 casino_bigvoice.mlt/2");
}

TEST(us_english_voices_in_the_gardens)
{
    us_voice_language_8c754c00 = 1;
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_SONIC),
              "alife.mlt/2 alife_sonic_e.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_TAILS),
              "alife.mlt/2 alife_tails_e.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_KNUCKLES),
              "alife.mlt/2 alife_knuckles_e.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_AMY),
              "alife.mlt/2 alife_amy_e.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_E102),
              "alife.mlt/2 alife_e102_e.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_BIG),
              "alife.mlt/2 alife_big_e.mlt/2");
    CHECK_STR(load_stage(STAGE_ALIFE_EG, CHARACTER_EGGMAN),
              "alife.mlt/2 alife_sonic_e.mlt/2");
}
#endif

/* ---- the voices alone ----------------------------------------------------- */

static const char *load_voice(int who)
{
    setup();
    character = who;
    sound_load_voice();
    return files;
}

TEST(the_voices_alone)
{
    CHECK_STR(load_voice(CHARACTER_SONIC), "v_sonictails.mlt/2");
    CHECK_STR(load_voice(CHARACTER_TAILS), "v_sonictails.mlt/2");
    CHECK_STR(load_voice(CHARACTER_KNUCKLES), "v_knuckles.mlt/2");
    CHECK_STR(load_voice(CHARACTER_AMY), "v_amy.mlt/2");
    CHECK_STR(load_voice(CHARACTER_E102), "v_e102.mlt/2");
    CHECK_STR(load_voice(CHARACTER_BIG), "v_big.mlt/2");
    CHECK_STR(load_voice(CHARACTER_TIKAL), "v_sonictails.mlt/2");
#ifdef SA_US
    us_voice_language_8c754c00 = 1;
    CHECK_STR(load_voice(CHARACTER_SONIC), "v_sonictails_e.mlt/2");
    CHECK_STR(load_voice(CHARACTER_TAILS), "v_sonictails_e.mlt/2");
    CHECK_STR(load_voice(CHARACTER_KNUCKLES), "v_knuckles_e.mlt/2");
    CHECK_STR(load_voice(CHARACTER_AMY), "v_amy_e.mlt/2");
    CHECK_STR(load_voice(CHARACTER_E102), "v_e102_e.mlt/2");
    CHECK_STR(load_voice(CHARACTER_BIG), "v_big_e.mlt/2");
    CHECK_STR(load_voice(CHARACTER_TIKAL), "v_sonictails_e.mlt/2");
#endif
}

static const char *load_alt(int who)
{
    setup();
    battle_rival = who;
    sound_load_alt_voice();
    return files;
}

TEST(the_rivals_voices)
{
    CHECK_STR(load_alt(CHARACTER_SONIC), "alt_sonictails.mlt/2");
    CHECK_STR(load_alt(CHARACTER_KNUCKLES), "alt_knuckles.mlt/2");
    CHECK_STR(load_alt(CHARACTER_E102), "alt_e102.mlt/2");
    CHECK_STR(load_alt(CHARACTER_TAILS), "");
    CHECK_STR(load_alt(CHARACTER_AMY), "");
    CHECK_STR(load_alt(-1), "");
#ifdef SA_US
    us_voice_language_8c754c00 = 1;
    CHECK_STR(load_alt(CHARACTER_SONIC), "alt_sonictails_e.mlt/2");
    CHECK_STR(load_alt(CHARACTER_KNUCKLES), "alt_knuckles_e.mlt/2");
    CHECK_STR(load_alt(CHARACTER_E102), "alt_e102_e.mlt/2");
    CHECK_STR(load_alt(CHARACTER_BIG), "");
#endif
}

TEST(the_rivals_fields)
{
    static const struct {
        int stage;
        const char *file;
    } fields[] = {
        {STAGE_EGG_CARRIER, "alt_eggcarrier.mlt/2"},
        {STAGE_EGG_CARRIER_2, "alt_eggcarrier.mlt/2"},
        {STAGE_EGG_CARRIER_3, "alt_eggcarrier.mlt/2"},
        {STAGE_EGG_CARRIER_INSIDE, "alt_eggcarrier.mlt/2"},
        {STAGE_MYSTIC_RUINS, "alt_mysticruin.mlt/2"},
        {STAGE_PAST, "alt_mysticruin.mlt/2"},
        {STAGE_STATION_SQUARE, ""},
        {STAGE_PRACTICE, ""},
        {STAGE_CART, ""},
    };
    size_t i;

    for (i = 0; i < sizeof fields / sizeof fields[0]; i++) {
        setup();
        stage_act = (Uint16)(fields[i].stage << 8 | 2);
        sound_load_alt_field();
        CHECK_STR(files, fields[i].file);
    }
}

/* ---- the midi messages ---------------------------------------------------- */

TEST(a_channel_plays_a_program_and_a_note)
{
    char expected[512];

    setup();
    sound_slot_play(2, 5, 9, 3);
    snprintf(expected, sizeof expected, "%s 0:93.60.127",
             program_on(0, 3, 2, 5, 64));
    CHECK_STR(midi, expected);
    CHECK_INT(midi_keys[3], 60);
    CHECK_STR(calls, "");
}

TEST(the_channels_split_between_two_ports)
{
    char expected[512];

    setup();
    sound_slot_play(1, 2, 0, 0);
    snprintf(expected, sizeof expected, "%s 0:90.60.127",
             program_on(0, 0, 1, 2, 64));
    CHECK_STR(midi, expected);
    clear_logs();
    sound_slot_play(1, 2, 0, 15);
    snprintf(expected, sizeof expected, "%s 0:9f.60.127",
             program_on(0, 15, 1, 2, 64));
    CHECK_STR(midi, expected);
    clear_logs();
    sound_slot_play(1, 2, 0, 16);
    snprintf(expected, sizeof expected, "%s 1:90.60.127",
             program_on(1, 0, 1, 2, 64));
    CHECK_STR(midi, expected);
    clear_logs();
    sound_slot_play(1, 2, 0, 31);
    snprintf(expected, sizeof expected, "%s 1:9f.60.127",
             program_on(1, 15, 1, 2, 64));
    CHECK_STR(midi, expected);
    CHECK_INT(midi_keys[31], 60);
}

TEST(the_key_is_the_one_set)
{
    setup();
    midi_key = 72;
    sound_slot_play(0, 1, 0, 4);
    CHECK(strstr(midi, "0:94.72.127") != NULL);
    CHECK_INT(midi_keys[4], 72);
    clear_logs();
    sound_slot_stop(4);
    CHECK_STR(midi, "0:84.72.0");
    midi_key = 60;
}

TEST(bank_0s_program_7_pans_to_each_side_in_turn)
{
    char expected[512];

    setup();
    sound_slot_play(0, 7, 0, 1);
    snprintf(expected, sizeof expected, "%s 0:91.60.127",
             program_on(0, 1, 0, 7, 34));
    CHECK_STR(midi, expected);
    CHECK_INT(midi_side, 1);
    clear_logs();
    sound_slot_play(0, 7, 0, 17);
    snprintf(expected, sizeof expected, "%s 1:91.60.127",
             program_on(1, 1, 0, 7, 94));
    CHECK_STR(midi, expected);
    CHECK_INT(midi_side, 0);
    clear_logs();
    sound_slot_play(0, 7, 0, 1);
    CHECK(strstr(midi, "0:b1.10.34") != NULL);
    /* any other program, or program 7 of another bank, is in the middle and
     * leaves the side */
    clear_logs();
    sound_slot_play(1, 7, 0, 1);
    CHECK(strstr(midi, "0:b1.10.64") != NULL);
    sound_slot_play(0, 6, 0, 1);
    sound_slot_play(0, 8, 0, 1);
    CHECK_INT(count_of(midi, "0:b1.10.64"), 3);
    CHECK_INT(midi_side, 1);
}

TEST(a_sequence_slot_plays_on_its_port)
{
    int slot;
    char expected[32];

    setup();
    for (slot = SLOT_CHANNELS; slot < QUEUE_SLOTS; slot++) {
        clear_logs();
        sound_slot_play(4, 9, 3, slot);
        snprintf(expected, sizeof expected, "play%d:4.9.3",
                 slot - SLOT_CHANNELS + SEQUENCE_PORT_FIRST);
        CHECK_STR(calls, expected);
        CHECK_STR(midi, "");
        clear_logs();
        sound_slot_stop(slot);
        snprintf(expected, sizeof expected, "stop%d",
                 slot - SLOT_CHANNELS + SEQUENCE_PORT_FIRST);
        CHECK_STR(calls, expected);
        CHECK_STR(midi, "");
    }
}

TEST(a_channel_stops_the_key_it_played)
{
    setup();
    midi_keys[20] = 0;
    sound_slot_stop(20);
    CHECK_STR(midi, "1:84.0.0");
    clear_logs();
    sound_slot_play(0, 3, 0, 20);
    clear_logs();
    sound_slot_stop(20);
    CHECK_STR(midi, "1:84.60.0");
    CHECK_STR(calls, "");
}

/* ---- volume, pan and bend ------------------------------------------------- */

static const char *volume_sent(int volume, int slot)
{
    clear_logs();
    sound_slot_set_volume(volume, slot);
    return slot >= SLOT_CHANNELS ? calls : midi;
}

TEST(a_channels_volume)
{
    setup();
    CHECK_STR(volume_sent(0, 2), "0:b2.7.106");
    CHECK_STR(volume_sent(-1, 2), "0:b2.7.105");
    CHECK_STR(volume_sent(-106, 2), "0:b2.7.0");
    CHECK_STR(volume_sent(-107, 2), "0:b2.7.0");
    CHECK_STR(volume_sent(VOLUME_LEAST, 2), "0:b2.7.0");
    /* above 0, one step for each six */
    CHECK_STR(volume_sent(5, 2), "0:b2.7.106");
    CHECK_STR(volume_sent(6, 2), "0:b2.7.107");
    CHECK_STR(volume_sent(126, 2), "0:b2.7.127");
    CHECK_STR(volume_sent(127, 2), "0:b2.7.127");
    CHECK_STR(volume_sent(132, 2), "0:b2.7.127");
    CHECK_STR(volume_sent(1000, 2), "0:b2.7.127");
    CHECK_STR(volume_sent(0, 16), "1:b0.7.106");
    CHECK_STR(volume_sent(0, 31), "1:bf.7.106");
}

TEST(a_sequence_slots_volume_goes_as_it_is)
{
    setup();
    CHECK_STR(volume_sent(-50, 32), "vol2:-50.0");
    CHECK_STR(volume_sent(127, 36), "vol6:127.0");
    CHECK_STR(volume_sent(VOLUME_LEAST, SLOT_TEST), "vol7:-127.0");
    CHECK_STR(midi, "");
}

TEST(a_skip_sends_the_least_volume)
{
    setup();
    event_skipping = TRUE;
    CHECK_STR(volume_sent(64, 2), "0:b2.7.0");
    CHECK_STR(volume_sent(64, 33), "vol3:-127.0");
    event_skipping = FALSE;
    CHECK_STR(volume_sent(64, 2), "0:b2.7.116");
}

TEST(a_channels_pan)
{
    setup();
    sound_slot_set_pan(0, 5);
    sound_slot_set_pan(-128, 5);
    sound_slot_set_pan(127, 5);
    sound_slot_set_pan(-1, 5);
    sound_slot_set_pan(3, 21);
    CHECK_STR(midi, "0:b5.10.64 0:b5.10.0 0:b5.10.127 0:b5.10.64 1:b5.10.65");
    /* a sequence slot has no pan */
    clear_logs();
    sound_slot_set_pan(20, 32);
    sound_slot_set_pan(20, SLOT_TEST);
    CHECK_STR(midi, "");
    CHECK_STR(calls, "");
}

TEST(a_channels_bend)
{
    setup();
    sound_slot_set_pitch(0, 6);
    sound_slot_set_pitch(-8192, 6);
    sound_slot_set_pitch(8191, 6);
    sound_slot_set_pitch(1, 6);
    sound_slot_set_pitch(-129, 22);
    CHECK_STR(midi, "0:e6.0.64 0:e6.0.0 0:e6.127.127 0:e6.1.64 1:e6.127.62");
    clear_logs();
    sound_slot_set_pitch(100, 32);
    CHECK_STR(midi, "");
    CHECK_STR(calls, "");
}

TEST(qsound_places_go_to_the_library)
{
    static Sint8 places[QSOUND_CHANNELS] = {1, 2, 3, 4, 5, 6, 7, 8};

    setup();
    sound_set_qsound(places);
    CHECK_INT(qsound_sends, 1);
    CHECK_MEM(qsound_given, places, sizeof places);
}

/* ---- finding a slot ------------------------------------------------------- */

static const int sequence_ses[] = {0,    66,   67,   124,  160,  161,  239,
                                   553,  554,  667,  777,  779,  781,  1027,
                                   1029, 1039, 1059, 1080, 1215, 1218, 1222,
                                   1264, 1267, 1271, 1273};
static const int channel_ses[] = {1,    65,   68,   123,  125,  159,  162,
                                  238,  240,  552,  555,  666,  668,  776,
                                  782,  1026, 1028, 1030, 1038, 1040, 1058,
                                  1060, 1079, 1081, 1214, 1223, 1263, 1272,
                                  1274, 1275, -1};

TEST(sequences_take_sequence_slots_and_the_rest_channels)
{
    size_t i;
    int slot;

    for (i = 0; i < sizeof sequence_ses / sizeof sequence_ses[0]; i++) {
        setup();
        slot = sound_slot_alloc(0, sequence_ses[i]);
        CHECK_INT(slot, SLOT_CHANNELS);
    }
    for (i = 0; i < sizeof channel_ses / sizeof channel_ses[0]; i++) {
        setup();
        slot = sound_slot_alloc(0, channel_ses[i]);
        CHECK_INT(slot, 0);
    }
}

TEST(the_search_goes_on_from_the_last_slot)
{
    setup();
    CHECK_INT(sound_play(10, 1, 0, 0), 0);
    CHECK_INT(sound_next_channel, 1);
    CHECK_INT(sound_play(10, 1, 0, 0), 1);
    CHECK_INT(sound_play(0, 1, 0, 0), 32);
    CHECK_INT(sound_next_sequence, 33);
    CHECK_INT(sound_play(0, 1, 0, 0), 33);
}

TEST(the_channels_wrap)
{
    int i;

    setup();
    hold_all(5);
    sound_next_channel = 30;
    sound_slots[31].time = 0;
    sound_slots[2].time = 0;
    CHECK_INT(sound_slot_alloc(0, 10), 31);
    CHECK_INT(sound_next_channel, 0);
    sound_slots[31].time = -1;
    CHECK_INT(sound_slot_alloc(0, 10), 2);
    CHECK_INT(sound_next_channel, 3);
    /* all 32 are looked at */
    sound_slots[2].time = -1;
    sound_slots[1].time = 0;
    CHECK_INT(sound_slot_alloc(0, 10), 1);
    for (i = 0; i < SLOT_CHANNELS; i++) {
        CHECK_INT(sound_slots[i].time, i == 1 ? 0 : -1);
    }
}

TEST(the_sequence_slots_wrap_below_the_test)
{
    setup();
    hold_all(5);
    sound_next_sequence = 36;
    sound_slots[36].time = 0;
    sound_slots[33].time = 0;
    CHECK_INT(sound_slot_alloc(0, 0), 36);
    CHECK_INT(sound_next_sequence, SLOT_CHANNELS);
    sound_slots[36].time = -1;
    CHECK_INT(sound_slot_alloc(0, 0), 33);
    CHECK_INT(sound_next_sequence, 34);
    /* the test's slot is never taken */
    sound_slots[33].time = -1;
    sound_slots[SLOT_TEST].time = 0;
    sound_slots[SLOT_TEST].priority = -100;
    sound_next_sequence = 34;
    CHECK_INT(sound_slot_alloc(0, 0), -1);
}

TEST(a_request_steals_a_slot_of_its_priority_or_less)
{
    setup();
    hold_all(5);
    CHECK_INT(sound_slot_alloc(4, 10), -1);
    sound_slots[7].priority = 4;
    sound_next_channel = 0;
    CHECK_INT(sound_slot_alloc(4, 10), 7);
    sound_slots[9].priority = 3;
    CHECK_INT(sound_slot_alloc(4, 10), 9);
    /* a free slot is taken whatever its priority */
    sound_slots[12].time = 0;
    sound_slots[12].priority = 100;
    CHECK_INT(sound_slot_alloc(-50, 10), 12);
    /* the sequences too */
    sound_slots[34].priority = 5;
    sound_slots[32].priority = sound_slots[33].priority = 6;
    sound_next_sequence = SLOT_CHANNELS;
    CHECK_INT(sound_slot_alloc(5, 0), 34);
}

TEST(a_one_shot_effect_is_stolen_by_any_request)
{
    setup();
    hold_all(5);
    sound_slots[6].time = 0;
    CHECK_INT(sound_play(10, 1, 0, 0), 6);
    CHECK_INT(sound_slots[6].priority, -1);
    /* sound_play leaves priority -1, so a request of priority -1 takes it */
    CHECK_INT(sound_slot_alloc(-1, 10), 6);
    CHECK_INT(sound_slot_alloc(-2, 10), -1);
}

TEST(no_channel_starts_the_next_search_at_0)
{
    setup();
    hold_all(5);
    sound_next_channel = 17;
    CHECK_INT(sound_slot_alloc(0, 10), -1);
    CHECK_INT(sound_next_channel, 0);
}

TEST(no_sequence_slot_sends_the_next_sequence_to_the_channels)
{
    setup();
    hold_all(5);
    sound_next_sequence = 34;
    CHECK_INT(sound_slot_alloc(0, 0), -1);
    /* the bug: found + 1 is 0 */
    CHECK_INT(sound_next_sequence, 0);
    /* and the next sequence search looks at channels 0 to 4 */
    sound_slots[3].time = 0;
    CHECK_INT(sound_slot_alloc(0, 0), 3);
    CHECK_INT(sound_next_sequence, 4);
    sound_slots[3].time = -1;
    sound_slots[5].time = 0;
    sound_next_sequence = 0;
    CHECK_INT(sound_slot_alloc(0, 0), -1);
}

TEST(the_split_frames_second_picture_plays_nothing)
{
    setup();
    frame_redrawing = 1;
    CHECK_INT(sound_slot_alloc(0, 10), -1);
    CHECK_INT(sound_slot_alloc(0, 0), -1);
    CHECK_INT(sound_play(10, 1, 0, 0), -1);
    CHECK_INT(sound_slot_find(10, 1), -1);
    CHECK_INT(sound_next_channel, 0);
    frame_redrawing = 0;
    CHECK_INT(sound_slot_find(10, 1), -1);
    CHECK_INT(sound_play(10, 1, 0, 0), 0);
    CHECK_INT(sound_slot_find(10, 1), 0);
}

/* ---- the requests --------------------------------------------------------- */

TEST(play_once)
{
    struct sound_slot *slot;

    setup();
    sound_slots[0].pos.x = 9.0F;
    sound_slots[0].pan = 4;
    sound_slots[0].pitch = 4;
    sound_slots[0].loudest = 4;
    CHECK_INT(sound_play(200, 77, 3, -20), 0);
    slot = &sound_slots[0];
    CHECK_INT(slot->time, ONCE_UPDATES);
    CHECK_INT(slot->priority, -1);
    CHECK_INT(slot->id, 77);
    CHECK_INT(slot->flags, SLOT_STOP | SLOT_START);
    CHECK_INT(slot->se, 200);
    CHECK_INT(slot->pan, 0);
    CHECK_INT(slot->volume, -20);
    CHECK_INT(slot->loudest, 0);
    CHECK_INT(slot->pitch, 0);
    CHECK_FLOAT(slot->pos.x, 0.0F);
    CHECK_FLOAT(slot->pos.y, 0.0F);
    CHECK_FLOAT(slot->pos.z, 0.0F);
    hold_all(5);
    CHECK_INT(sound_play(200, 77, 3, -20), -1);
}

TEST(play_held)
{
    struct sound_slot *slot;

    setup();
    CHECK_INT(sound_play_held(300, 5, 4, 10), 0);
    slot = &sound_slots[0];
    CHECK_INT(slot->time, -1);
    CHECK_INT(slot->priority, 4);
    CHECK_INT(slot->id, 5);
    CHECK_INT(slot->flags, SLOT_STOP | SLOT_START);
    CHECK_INT(slot->se, 300);
    CHECK_INT(slot->volume, 10);
    CHECK_INT(slot->loudest, 0);
    hold_all(5);
    CHECK_INT(sound_play_held(300, 5, 4, 10), -1);
}

TEST(play_at_a_place)
{
    struct sound_slot *slot;

    setup();
    CHECK_INT(sound_play_at(200, 8, 2, -5, 1.0F, 2.0F, 3.0F), 0);
    slot = &sound_slots[0];
    CHECK_INT(slot->time, ONCE_UPDATES);
    CHECK_INT(slot->priority, -1);
    CHECK_INT(slot->id, 8);
    CHECK_INT(slot->flags, SLOT_DISTANCE | SLOT_STOP | SLOT_START);
    CHECK_INT(slot->volume, -5);
    CHECK_INT(slot->loudest, -5);
    CHECK_INT(slot->pan, 0);
    CHECK_INT(slot->pitch, 0);
    CHECK_FLOAT(slot->pos.x, 1.0F);
    CHECK_FLOAT(slot->pos.y, 2.0F);
    CHECK_FLOAT(slot->pos.z, 3.0F);
    /* an effect qsound doesn't place plays at any distance */
    CHECK_INT(sound_play_at(200, 8, 2, -5, 1e6F, 0.0F, 0.0F), 1);
    hold_all(5);
    CHECK_INT(sound_play_at(200, 8, 2, -5, 1.0F, 2.0F, 3.0F), -1);
}

TEST(a_qsound_effect_plays_within_its_range_squared)
{
    setup();
    camera.pos.x = 10.0F;
    camera.pos.y = 20.0F;
    camera.pos.z = 30.0F;
    /* effect 47's range is 200, so the reach is 40000 from the camera */
    CHECK_INT(sound_play_at(47, 1, 0, 0, 40010.0F, 20.0F, 30.0F), 0);
    CHECK_INT(sound_slots[0].flags,
              SLOT_QSOUND | SLOT_DISTANCE | SLOT_STOP | SLOT_START);
    CHECK_INT(sound_play_at(47, 1, 0, 0, 10.0F, 40020.0F, 30.0F), 1);
    CHECK_INT(sound_play_at(47, 1, 0, 0, 10.0F, 20.0F, -39970.0F), 2);
    CHECK_INT(sound_play_at(47, 1, 0, 0, 40020.0F, 20.0F, 30.0F), -1);
    CHECK_INT(sound_play_at(47, 1, 0, 0, 10.0F, -39990.0F, 30.0F), -1);
    CHECK_INT(sound_play_at(47, 1, 0, 0, 10.0F, 20.0F, 40040.0F), -1);
    /* effect 107's range is 100: a reach of 10000 */
    CHECK_INT(sound_play_at(107, 1, 0, 0, 10010.0F, 20.0F, 30.0F), 3);
    CHECK_INT(sound_play_at(107, 1, 0, 0, 10020.0F, 20.0F, 30.0F), -1);
    /* a refused request takes no slot */
    CHECK_INT(sound_next_channel, 4);
    CHECK_INT(sound_slots[4].time, 0);
    camera.pos.x = camera.pos.y = camera.pos.z = 0.0F;
}

TEST(qsounds_ranges)
{
    setup();
    CHECK_INT(qsound_range(47), 200);
    CHECK_INT(qsound_range(107), 100);
    CHECK_INT(qsound_range(540), 100);
    CHECK_INT(qsound_range(813), 100);
    CHECK_INT(qsound_range(1105), 200);
    CHECK_INT(qsound_range(46), -1);
    CHECK_INT(qsound_range(48), -1);
    CHECK_INT(qsound_range(106), -1);
    CHECK_INT(qsound_range(1106), -1);
    CHECK_INT(qsound_range(-1), -1);
    CHECK_INT(qsound_range(0), -1);
}

TEST(play_for_a_while_starts_once)
{
    struct sound_slot *slot;

    setup();
    CHECK_INT(sound_play_for(400, 9, 3, 12, 10), 0);
    slot = &sound_slots[0];
    CHECK_INT(slot->time, 11);
    CHECK_INT(slot->priority, 3);
    CHECK_INT(slot->id, 9);
    CHECK_INT(slot->flags, SLOT_START | SLOT_STOP);
    CHECK_INT(slot->se, 400);
    CHECK_INT(slot->volume, 12);
    CHECK_INT(slot->loudest, 0);
    /* asked again, the same slot runs on without a new start */
    slot->flags = SLOT_STOP | SLOT_PAN;
    slot->pan = 9;
    slot->pos.y = 5.0F;
    CHECK_INT(sound_play_for(400, 9, 1, 20, 3), 0);
    CHECK_INT(slot->time, 4);
    CHECK_INT(slot->priority, 1);
    CHECK_INT(slot->flags, SLOT_STOP);
    CHECK_INT(slot->volume, 20);
    CHECK_INT(slot->pan, 0);
    CHECK_FLOAT(slot->pos.y, 0.0F);
    CHECK_INT(sound_next_channel, 1);
    /* another id, or another effect, is another slot */
    CHECK_INT(sound_play_for(400, 8, 1, 20, 3), 1);
    CHECK_INT(sound_play_for(401, 9, 1, 20, 3), 2);
    hold_all(5);
    CHECK_INT(sound_play_for(402, 9, 1, 20, 3), -1);
    /* a held slot that matches is found even when no slot is free */
    CHECK_INT(sound_play_for(401, 9, 1, 20, 3), 2);
}

TEST(the_highest_matching_slot_below_the_test_is_found)
{
    setup();
    sound_slots[3].id = 4;
    sound_slots[3].se = 50;
    sound_slots[20].id = 4;
    sound_slots[20].se = 50;
    sound_slots[36].id = 4;
    sound_slots[36].se = 51;
    sound_slots[SLOT_TEST].id = 4;
    sound_slots[SLOT_TEST].se = 50;
    CHECK_INT(sound_slot_find(50, 4), 20);
    CHECK_INT(sound_slot_find(51, 4), 36);
    CHECK_INT(sound_slot_find(50, 5), -1);
    CHECK_INT(sound_slot_find(52, 4), -1);
    sound_slots[SLOT_TEST].se = 52;
    CHECK_INT(sound_slot_find(52, 4), -1);
}

TEST(play_at_a_place_for_a_while)
{
    struct sound_slot *slot;

    setup();
    CHECK_INT(sound_play_at_for(400, 3, 2, -8, 4.0F, 5.0F, 6.0F, 7), 0);
    slot = &sound_slots[0];
    CHECK_INT(slot->time, 8);
    CHECK_INT(slot->priority, 2);
    CHECK_INT(slot->flags,
              SLOT_START | SLOT_DISTANCE | SLOT_FOLLOW | SLOT_STOP);
    CHECK_INT(slot->loudest, -8);
    CHECK_FLOAT(slot->pos.z, 6.0F);
    /* again: no start */
    CHECK_INT(sound_play_at_for(400, 3, 2, -9, 1.0F, 1.0F, 1.0F, 2), 0);
    CHECK_INT(slot->time, 3);
    CHECK_INT(slot->flags, SLOT_DISTANCE | SLOT_FOLLOW | SLOT_STOP);
    CHECK_INT(slot->loudest, -9);
    CHECK_FLOAT(slot->pos.x, 1.0F);
    /* a qsound effect is placed, and refused beyond its reach */
    CHECK_INT(sound_play_at_for(47, 3, 2, 0, 0.0F, 0.0F, 40000.0F, 2), 1);
    CHECK_INT(sound_slots[1].flags, SLOT_QSOUND | SLOT_START | SLOT_DISTANCE |
                                        SLOT_FOLLOW | SLOT_STOP);
    CHECK_INT(sound_play_at_for(47, 3, 2, 0, 0.0F, 0.0F, 40001.0F, 2), -1);
    CHECK_INT(sound_play_at_for(47, 4, 2, 0, 40008.0F, 0.0F, 0.0F, 2), -1);
    hold_all(5);
    CHECK_INT(sound_play_at_for(500, 3, 2, 0, 0.0F, 0.0F, 0.0F, 2), -1);
}

TEST(play_around_within_a_radius)
{
    struct sound_slot *slot;

    setup();
    camera.pos.y = 100.0F;
    sound_slots[0].qsound = 3;
    CHECK_INT(sound_play_around(400, 6, 2, -4, 0.0F, 150.0F, 0.0F, 50.0F, 5),
              0);
    slot = &sound_slots[0];
    CHECK_INT(slot->time, 6);
    CHECK_INT(slot->priority, 2);
    CHECK_INT(slot->qsound, -1);
    CHECK_INT(slot->flags, SLOT_START | SLOT_QSOUND | SLOT_DISTANCE |
                               SLOT_FOLLOW | SLOT_STOP);
    CHECK_INT(slot->volume, -4);
    CHECK_INT(slot->loudest, -4);
    CHECK_FLOAT(slot->pos.y, 150.0F);
    /* again: the slot keeps its qsound channel and doesn't start */
    slot->qsound = 2;
    CHECK_INT(sound_play_around(400, 6, 2, -4, 0.0F, 60.0F, 0.0F, 50.0F, 1),
              0);
    CHECK_INT(slot->qsound, 2);
    CHECK_INT(slot->time, 2);
    CHECK_INT(slot->flags,
              SLOT_QSOUND | SLOT_DISTANCE | SLOT_FOLLOW | SLOT_STOP);
    /* beyond the radius, nothing */
    CHECK_INT(sound_play_around(400, 6, 2, -4, 0.0F, 151.0F, 0.0F, 50.0F, 1),
              -1);
    CHECK_INT(sound_play_around(401, 6, 2, -4, 30.0F, 100.0F, 40.1F, 50.0F,
                                1),
              -1);
    CHECK_INT(sound_play_around(401, 6, 2, -4, 30.0F, 100.0F, 40.0F, 50.0F,
                                1),
              1);
    hold_all(5);
    CHECK_INT(sound_play_around(402, 6, 2, -4, 0.0F, 100.0F, 0.0F, 50.0F, 1),
              -1);
    camera.pos.y = 0.0F;
}

/* ---- the controls --------------------------------------------------------- */

TEST(stop_by_effect_and_by_id)
{
    int slot;

    setup();
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        sound_slots[slot].se = 100;
        sound_slots[slot].id = 100;
        sound_slots[slot].time = 9;
        sound_slots[slot].flags = SLOT_PAN;
    }
    sound_slots[0].se = 101;
    sound_slots[SLOT_TEST].se = 50;
    sound_slots[SLOT_TEST].id = 7;
    sound_slots[5].id = 7;
    sound_stop(50);
    CHECK_INT(sound_slots[SLOT_TEST].time, 0);
    CHECK_INT(sound_slots[SLOT_TEST].flags, SLOT_PAN | SLOT_STOP);
    CHECK_INT(sound_slots[5].time, 9);
    sound_stop_id(7);
    CHECK_INT(sound_slots[5].time, 0);
    CHECK_INT(sound_slots[5].flags, SLOT_PAN | SLOT_STOP);
    sound_stop(100);
    CHECK_INT(sound_slots[0].time, 9);
    CHECK_INT(sound_slots[0].flags, SLOT_PAN);
    for (slot = 1; slot < SLOT_TEST; slot++) {
        CHECK_INT(sound_slots[slot].time, 0);
    }
    /* stopping sends nothing until the update */
    CHECK_STR(midi, "");
    CHECK_STR(calls, "");
}

TEST(set_the_volume_pan_and_pitch_by_id)
{
    int slot;

    setup();
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        sound_slots[slot].id = 1;
        sound_slots[slot].flags = SLOT_DISTANCE | SLOT_UNK_400 | SLOT_STOP;
    }
    sound_slots[0].id = 3;
    sound_slots[SLOT_TEST].id = 3;
#ifdef SA_US
    CHECK_INT(sound_set_volume(3, -30), 0);
#else
    sound_set_volume(3, -30);
#endif
    CHECK_INT(sound_slots[0].volume, -30);
    CHECK_INT(sound_slots[0].flags, SLOT_VOLUME | SLOT_UNK_400 | SLOT_STOP);
    CHECK_INT(sound_slots[SLOT_TEST].flags,
              SLOT_VOLUME | SLOT_UNK_400 | SLOT_STOP);
    CHECK_INT(sound_slots[1].flags, SLOT_DISTANCE | SLOT_UNK_400 | SLOT_STOP);
#ifdef SA_US
    CHECK_INT(sound_set_pan(3, -40), 0);
#else
    sound_set_pan(3, -40);
#endif
    CHECK_INT(sound_slots[0].pan, -40);
    CHECK_INT(sound_slots[0].flags, SLOT_VOLUME | SLOT_PAN | SLOT_STOP);
    CHECK_INT(sound_slots[SLOT_TEST].pan, -40);
#ifdef SA_US
    CHECK_INT(sound_set_pitch(3, 500), 0);
#else
    sound_set_pitch(3, 500);
#endif
    CHECK_INT(sound_slots[0].pitch, 500);
    CHECK_INT(sound_slots[0].flags,
              SLOT_VOLUME | SLOT_PAN | SLOT_PITCH | SLOT_STOP);
    CHECK_INT(sound_slots[1].pitch, 0);
    CHECK_INT(sound_slots[1].flags, SLOT_DISTANCE | SLOT_UNK_400 | SLOT_STOP);
    CHECK_STR(midi, "");
}

TEST(mute_and_unmute)
{
    int slot;

    setup();
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        sound_volumes[slot] = slot - 20;
    }
#ifdef SA_US
    CHECK_INT(sound_mute(), 0);
#else
    sound_mute();
#endif
    CHECK_INT(sound_muted, -1);
    CHECK_STR(streams, "mute");
    CHECK_INT(count_of(midi, ".7.0"), SLOT_CHANNELS);
    CHECK_STR(calls, "vol2:-127.0 vol3:-127.0 vol4:-127.0 vol5:-127.0 "
                     "vol6:-127.0 vol7:-127.0");
    clear_logs();
#ifdef SA_US
    CHECK_INT(sound_unmute(), 0);
#else
    sound_unmute();
#endif
    CHECK_INT(sound_muted, 0);
    CHECK_STR(streams, "mute unmute");
    CHECK(strncmp(midi, "0:b0.7.86 0:b1.7.87", 19) == 0);
    CHECK(strstr(midi, "1:bf.7.107") != NULL);
    CHECK_STR(calls, "vol2:12.0 vol3:13.0 vol4:14.0 vol5:15.0 vol6:16.0 "
                     "vol7:17.0");
}

TEST(kill_all)
{
    int slot;

    setup();
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        sound_slots[slot].time = -1;
        sound_slots[slot].flags = SLOT_PAN;
    }
#ifdef SA_US
    CHECK_INT(sound_kill_all(), 0);
#else
    sound_kill_all();
#endif
    for (slot = 0; slot < QUEUE_SLOTS; slot++) {
        CHECK_INT(sound_slots[slot].time, 0);
        CHECK_INT(sound_slots[slot].flags, SLOT_PAN | SLOT_STOP);
    }
    CHECK_INT(count_of(midi, ":8"), SLOT_CHANNELS);
    CHECK_STR(calls, "stop2 stop3 stop4 stop5 stop6 stop7");
}

TEST(a_request_in_the_update_of_a_kill_doesnt_restart)
{
    setup();
    sound_play_for(10, 4, 0, 0, 50);
    sound_send_queue();
    sound_kill_all();
    clear_logs();
    /* the killed slot keeps its effect and id until the next update, so the
     * request finds it and asks for no start: the effect stays silent */
    CHECK_INT(sound_play_for(10, 4, 0, 0, 50), 0);
    CHECK_INT(sound_slots[0].flags, SLOT_STOP);
    sound_send_queue();
    /* the other channels stop; slot 0 neither stops nor starts */
    CHECK_INT(count_of(midi, ":8"), SLOT_CHANNELS - 1);
    CHECK(strstr(midi, "0:80.") == NULL);
    CHECK(strstr(midi, "0:90.") == NULL);
    CHECK_INT(sound_slots[0].time, 50);
}

TEST(the_empty_controls)
{
    setup();
#ifdef SA_US
    CHECK_INT(fun_8c09a47e(), 0);
    CHECK_INT(sound_end_act(), 0);
    CHECK_INT(sound_pause(), 0);
    CHECK_INT(sound_resume(3), 0);
#else
    fun_8c09a47e();
    sound_end_act();
    sound_pause();
    sound_resume(3);
#endif
    CHECK_STR(midi, "");
    CHECK_STR(calls, "");
    CHECK_STR(streams, "");
}

/* ---- the falloff ---------------------------------------------------------- */

static int falloff(Float distance, int volume, int loudest)
{
    sound_slots[0].pos.x = camera.pos.x + distance;
    sound_slots[0].pos.y = camera.pos.y;
    sound_slots[0].pos.z = camera.pos.z;
    sound_slots[0].volume = volume;
    sound_slots[0].loudest = loudest;
    return sound_distance_volume(0);
}

TEST(no_falloff_near_the_camera)
{
    setup();
    CHECK_INT(falloff(0.0F, -10, 0), -10);
    CHECK_INT(falloff(19.9F, -10, 0), -10);
    CHECK_INT(falloff(20.0F, -10, 0), -10);
    CHECK_INT(falloff(-19.0F, 0, 0), 0);
}

TEST(the_falloff_rises_evenly_to_600)
{
    setup();
    camera.pos.z = 50.0F;
    CHECK_INT(falloff(310.0F, 0, 0), -63);
    CHECK_INT(falloff(-310.0F, 0, 0), -63);
    CHECK_INT(falloff(600.0F, 0, 0), -127);
    CHECK_INT(falloff(165.0F, 10, 127), -21);
    CHECK_INT(falloff(24.6F, 0, 0), -1);
    CHECK_INT(falloff(24.5F, 0, 0), 0);
    /* past 600 the falloff goes on, and the volume stops at the least */
    CHECK_INT(falloff(600.0F, 50, 127), -77);
    CHECK_INT(falloff(1200.0F, 50, 127), -127);
    CHECK_INT(falloff(5000.0F, 0, 0), VOLUME_LEAST);
    camera.pos.z = 0.0F;
}

TEST(the_falloff_is_clamped_to_the_loudest)
{
    setup();
    CHECK_INT(falloff(0.0F, 50, 20), 20);
    CHECK_INT(falloff(0.0F, 20, 20), 20);
    CHECK_INT(falloff(0.0F, 19, 20), 19);
    CHECK_INT(falloff(0.0F, -200, 20), VOLUME_LEAST);
    CHECK_INT(falloff(0.0F, -200, -150), -150);
}

TEST(no_camera_no_falloff)
{
    setup();
    camera_work = NULL;
    CHECK_INT(falloff(0.0F, -10, 0), -10);
    sound_slots[0].pos.x = 5000.0F;
    CHECK_INT(sound_distance_volume(0), -10);
    camera_work = &camera;
}

/* ---- qsound --------------------------------------------------------------- */

TEST(qsound_gives_out_copies)
{
    setup();
    /* effect 96 has two copies on channels 2 and 3; copy 1 plays 122 */
    sound_slots[0].se = 96;
    sound_slots[0].id = 10;
    CHECK_INT(qsound_alloc(0), 0);
    CHECK_INT(sound_slots[0].qsound, 2);
    CHECK_INT(qsound_owners[3][0], 11);
    sound_slots[1].se = 96;
    sound_slots[1].id = 20;
    CHECK_INT(qsound_alloc(1), 122 - 96);
    CHECK_INT(sound_slots[1].qsound, 3);
    CHECK_INT(qsound_owners[3][1], 21);
    sound_slots[2].se = 96;
    sound_slots[2].id = 30;
    sound_slots[2].qsound = 5;
    CHECK_INT(qsound_alloc(2), -1);
    CHECK_INT(sound_slots[2].qsound, -1);
    /* a free copy is given again */
    qsound_free(0);
    CHECK_INT(qsound_owners[3][0], 0);
    CHECK_INT(qsound_alloc(2), 0);
    CHECK_INT(qsound_owners[3][0], 31);
}

TEST(qsound_four_copies)
{
    int copy;

    setup();
    /* effect 540: four copies on channels 0 to 3, then effects 549 to 551 */
    for (copy = 0; copy < 4; copy++) {
        sound_slots[copy].se = 540;
        sound_slots[copy].id = copy + 1;
    }
    CHECK_INT(qsound_alloc(0), 0);
    CHECK_INT(qsound_alloc(1), 549 - 540);
    CHECK_INT(qsound_alloc(2), 550 - 540);
    CHECK_INT(qsound_alloc(3), 551 - 540);
    for (copy = 0; copy < 4; copy++) {
        CHECK_INT(sound_slots[copy].qsound, copy);
    }
    sound_slots[4].se = 540;
    CHECK_INT(qsound_alloc(4), -1);
    /* effect 47 has one copy, on channel 1 */
    sound_slots[5].se = 47;
    CHECK_INT(qsound_alloc(5), 0);
    CHECK_INT(sound_slots[5].qsound, 1);
    sound_slots[6].se = 47;
    CHECK_INT(qsound_alloc(6), -1);
}

TEST(an_effect_qsound_doesnt_place_gets_no_channel)
{
    setup();
    sound_slots[0].se = 48;
    sound_slots[0].qsound = 2;
    CHECK_INT(qsound_alloc(0), -1);
    CHECK_INT(sound_slots[0].qsound, -1);
    /* and freeing it does nothing */
    qsound_owners[0][0] = 1;
    sound_slots[0].id = 0;
    qsound_free(0);
    CHECK_INT(qsound_owners[0][0], 1);
}

TEST(qsound_frees_the_first_copy_its_id_holds)
{
    setup();
    sound_slots[0].se = 540;
    sound_slots[0].id = 5;
    qsound_owners[26][0] = 9;
    qsound_owners[26][1] = 6;
    qsound_owners[26][2] = 6;
    qsound_free(0);
    CHECK_INT(qsound_owners[26][0], 9);
    CHECK_INT(qsound_owners[26][1], 0);
    CHECK_INT(qsound_owners[26][2], 6);
    /* an id with no copy frees nothing */
    sound_slots[0].id = 50;
    qsound_free(0);
    CHECK_INT(qsound_owners[26][0], 9);
    CHECK_INT(qsound_owners[26][2], 6);
    /* only within the effect's copies */
    qsound_owners[0][1] = 51;
    sound_slots[0].se = 47;
    qsound_free(0);
    CHECK_INT(qsound_owners[0][1], 51);
}

TEST(an_id_of_minus_1_owns_no_copy)
{
    setup();
    /* the owner is id + 1, so id -1 leaves its copy free */
    sound_slots[0].se = 47;
    sound_slots[0].id = -1;
    CHECK_INT(qsound_alloc(0), 0);
    CHECK_INT(qsound_owners[0][0], 0);
    sound_slots[1].se = 47;
    sound_slots[1].id = 3;
    CHECK_INT(qsound_alloc(1), 0);
    CHECK_INT(sound_slots[1].qsound, 1);
}

TEST(qsound_places_by_the_side)
{
    setup();
    sound_slots[0].pos.x = -10.0F;
    CHECK_INT(qsound_place(0), 0);
    sound_slots[0].pos.x = 10.0F;
    CHECK_INT(qsound_place(0), 124);
    sound_slots[0].pos.x = 0.0F;
    sound_slots[0].pos.z = 10.0F;
    CHECK_INT(qsound_place(0), 60);
    /* the height is left out */
    sound_slots[0].pos.x = 1.0F;
    sound_slots[0].pos.y = 1000.0F;
    sound_slots[0].pos.z = 1.0F;
    CHECK_INT(qsound_place(0), 104);
    /* straight above, or at the camera, is the middle */
    sound_slots[0].pos.x = 0.0F;
    sound_slots[0].pos.z = 0.0F;
    CHECK_INT(qsound_place(0), 60);
    /* the place is the view's, not the world's */
    turned = TRUE;
    sound_slots[0].pos.x = 0.0F;
    sound_slots[0].pos.y = 0.0F;
    sound_slots[0].pos.z = 5.0F;
    CHECK_INT(qsound_place(0), 124);
    CHECK_FLOAT(sound_slots[0].pos.z, 5.0F);
    turned = FALSE;
}

/* ---- the update ----------------------------------------------------------- */

TEST(a_muted_queue_sends_nothing)
{
    setup();
    sound_play(10, 1, 0, 0);
    sound_request_fx(3);
    sound_muted = -1;
    sound_send_queue();
    CHECK_STR(midi, "");
    CHECK_STR(calls, "");
    CHECK_INT(qsound_sends, 0);
    CHECK_INT(sound_slots[0].flags, SLOT_STOP | SLOT_START);
    CHECK_INT(sound_slots[0].time, ONCE_UPDATES);
}

TEST(a_start_plays_from_the_effects_bank)
{
    char expected[512];

    setup();
    sound_play(926, 1, 0, 0);
    sound_send_queue();
    snprintf(expected, sizeof expected, "%s 0:90.60.127 0:b0.7.106",
             program_on(0, 0, 5, 0, 64));
    CHECK_STR(midi, expected);
    CHECK_INT(sound_slots[0].flags, SLOT_STOP);
    CHECK_INT(sound_slots[0].time, ONCE_UPDATES);
    CHECK_INT(sound_volumes[0], 0);
}

static void bank_of(int se, int *bank, int *number)
{
    char *at;

    setup();
    sound_play(se, 1, 0, 0);
    sound_send_queue();
    at = strstr(midi, ".32.");
    *bank = at != NULL ? atoi(at + 4) : -1;
    at = strstr(midi, ":c");
    *number = at != NULL ? atoi(at + 4) : -1;
}

TEST(the_bank_table)
{
    static const struct {
        int se, bank, number;
    } table[] = {
        {1, 0, 1},       {38, 0, 38},     {39, 0, 39},     {40, 1, 0},
        {53, 1, 13},     {54, 1, 0},      {698, 1, 8},     {699, 2, 0},
        {722, 2, 23},    {723, 3, 0},     {837, 4, 25},    {838, 4, 0},
        {925, 4, 87},    {926, 5, 0},     {1106, 5, 10},   {1107, 5, 0},    {1111, 5, 4},    {1112, 6, 0},
        {1263, 6, 48},    {1272, 7, 8},    {1274, 8, 1},
    };
    size_t i;
    int bank;
    int number;

    for (i = 0; i < sizeof table / sizeof table[0]; i++) {
        bank_of(table[i].se, &bank, &number);
        CHECK_INT(bank, table[i].bank);
        CHECK_INT(number, table[i].number);
    }
}

TEST(a_sequence_effect_plays_from_its_bank)
{
    setup();
    sound_play(1273, 1, 0, 0);
    sound_play(66, 1, 0, 0);
    sound_send_queue();
    CHECK_STR(calls, "play2:8.0.0 vol2:0.0 play3:1.0.0 vol3:0.0");
}

TEST(a_voice_streams_and_frees_the_slot)
{
    char expected[32];

    setup();
    sound_play(SE_LAST + 1, 5, 0, 0);
    sound_play(SE_LAST + 3, 5, 0, 0);
    sound_send_queue();
    snprintf(expected, sizeof expected, "voice%d voice%d", VOICES_START,
             VOICES_START + 2);
    CHECK_STR(streams, expected);
    CHECK_STR(midi, "");
    CHECK_INT(sound_slots[0].time, 0);
    CHECK_INT(sound_slots[0].flags, 0);
    CHECK_INT(sound_slots[0].id, 5);
    /* the next update frees the slot without a stop */
    sound_send_queue();
    CHECK_STR(midi, "");
    CHECK_INT(sound_slots[0].id, 0);
    CHECK_INT(sound_slots[0].se, -1);
    CHECK_STR(streams, expected);
}

TEST(the_alt_characters_banks)
{
    static const struct {
        int rival, se, bank;
    } table[] = {
        {CHARACTER_SONIC, 723, 4},     {CHARACTER_SONIC, 735, 4},
        {CHARACTER_SONIC, 722, 2},     {CHARACTER_SONIC, 736, 3},
        {CHARACTER_SONIC, 1112, 1},    {CHARACTER_SONIC, 1143, 1},
        {CHARACTER_SONIC, 1111, 5},    {CHARACTER_SONIC, 1144, 6},
        {CHARACTER_KNUCKLES, 737, 4},  {CHARACTER_KNUCKLES, 750, 4},
        {CHARACTER_KNUCKLES, 736, 3},  {CHARACTER_KNUCKLES, 751, 3},
        {CHARACTER_KNUCKLES, 1145, 1}, {CHARACTER_KNUCKLES, 1167, 1},
        {CHARACTER_KNUCKLES, 1144, 6}, {CHARACTER_KNUCKLES, 1168, 6},
        {CHARACTER_E102, 782, 4},      {CHARACTER_E102, 794, 4},
        {CHARACTER_E102, 776, 3},      {CHARACTER_E102, 795, 3},
        {CHARACTER_E102, 1187, 1},     {CHARACTER_E102, 1198, 1},
        {CHARACTER_E102, 1186, 6},     {CHARACTER_E102, 1199, 6},
        {CHARACTER_TAILS, 723, 3},     {CHARACTER_TAILS, 1112, 6},
        {CHARACTER_AMY, 737, 3},
    };
    size_t i;
    char *at;

    for (i = 0; i < sizeof table / sizeof table[0]; i++) {
        setup();
        battle_rival = table[i].rival;
        player_work[1] = &rival;
        sound_play(table[i].se, 1, 0, 0);
        sound_send_queue();
        at = strstr(midi, ".32.");
        CHECK(at != NULL);
        CHECK_INT(atoi(at + 4), table[i].bank);
    }
}

TEST(no_alt_banks_without_the_rival)
{
    setup();
    battle_rival = CHARACTER_SONIC;
    player_work[1] = NULL;
    sound_play(723, 1, 0, 0);
    sound_send_queue();
    CHECK(strstr(midi, "0:b0.32.3 ") != NULL);
    setup();
    battle_rival = -1;
    player_work[1] = &rival;
    sound_play(723, 1, 0, 0);
    sound_send_queue();
    CHECK(strstr(midi, "0:b0.32.3 ") != NULL);
    CHECK(!se_is_alt(723));
    battle_rival = CHARACTER_SONIC;
    CHECK(se_is_alt(723));
    player_work[1] = NULL;
}

TEST(an_alt_sequence_effect)
{
    setup();
    /* E-102's 777 is a sequence, which the alt bank moves to bank 4 */
    battle_rival = CHARACTER_E102;
    player_work[1] = &rival;
    sound_play(777, 1, 0, 0);
    sound_send_queue();
    CHECK_STR(calls, "play2:4.0.0 vol2:0.0");
    player_work[1] = NULL;
}

TEST(the_start_volume)
{
    setup();
    /* none: 0 */
    sound_play(10, 1, 0, 50);
    /* set: its own */
    sound_play_held(10, 2, 0, 0);
    sound_set_volume(2, -60);
    /* by distance: the falloff */
    sound_play_at(10, 3, 0, 0, 310.0F, 0.0F, 0.0F);
    /* by distance wins over set */
    sound_play_at(10, 4, 0, -30, 0.0F, 0.0F, 0.0F);
    sound_slots[3].flags |= SLOT_VOLUME;
    sound_slots[3].volume = -10;
    sound_send_queue();
    CHECK_INT(sound_volumes[0], 0);
    CHECK_INT(sound_volumes[1], -60);
    CHECK_INT(sound_volumes[2], -63);
    CHECK_INT(sound_volumes[3], -30);
    CHECK(strstr(midi, "0:b0.7.106") != NULL);
    CHECK(strstr(midi, "0:b1.7.46") != NULL);
    CHECK(strstr(midi, "0:b2.7.43") != NULL);
    CHECK(strstr(midi, "0:b3.7.76") != NULL);
}

TEST(the_start_sends_pan_and_pitch_and_keeps_asking)
{
    setup();
    sound_play_for(10, 2, 0, 0, 100);
    sound_set_pan(2, 20);
    sound_set_pitch(2, 100);
    sound_send_queue();
    CHECK(strstr(midi, "0:b0.7.106 0:b0.10.74 0:e0.100.64") != NULL);
    CHECK_INT(sound_slots[0].flags, SLOT_STOP | SLOT_PAN | SLOT_PITCH);
    /* the next update sends them again, and is done */
    clear_logs();
    sound_send_queue();
    CHECK_STR(midi, "0:b0.10.74 0:e0.100.64");
    CHECK_INT(sound_slots[0].flags, SLOT_STOP);
    clear_logs();
    sound_send_queue();
    CHECK_STR(midi, "");
}

TEST(a_held_slot_takes_no_change_after_its_start)
{
    setup();
    sound_play_held(10, 2, 0, 0);
    sound_send_queue();
    /* a held slot's time is -1, never above 0, so the update sends no
     * volume, pan or pitch after the start, and the flags stay up */
    clear_logs();
    sound_set_volume(2, -60);
    sound_set_pan(2, 20);
    sound_set_pitch(2, 100);
    sound_send_queue();
    sound_send_queue();
    CHECK_STR(midi, "");
    CHECK_INT(sound_slots[0].flags,
              SLOT_STOP | SLOT_VOLUME | SLOT_PAN | SLOT_PITCH);
    CHECK_INT(sound_volumes[0], 0);
}

TEST(a_slot_counts_down_and_stops)
{
    int i;

    setup();
    sound_play_for(10, 4, 0, 0, 2);
    sound_send_queue();
    CHECK_INT(sound_slots[0].time, 3);
    clear_logs();
    sound_send_queue();
    sound_send_queue();
    CHECK_INT(sound_slots[0].time, 1);
    CHECK_STR(midi, "");
    sound_send_queue();
    CHECK_STR(midi, "0:80.60.0");
    CHECK_INT(sound_slots[0].time, 0);
    CHECK_INT(sound_slots[0].flags, 0);
    CHECK_INT(sound_slots[0].id, 0);
    CHECK_INT(sound_slots[0].se, -1);
    /* a free slot stays quiet */
    clear_logs();
    for (i = 0; i < 3; i++) {
        sound_send_queue();
    }
    CHECK_STR(midi, "");
}

TEST(a_once_effect_stops_after_120_updates)
{
    int i;

    setup();
    sound_play(10, 4, 0, 0);
    for (i = 0; i < ONCE_UPDATES; i++) {
        sound_send_queue();
    }
    CHECK_INT(sound_slots[0].time, 1);
    clear_logs();
    sound_send_queue();
    CHECK_STR(midi, "0:80.60.0");
}

TEST(a_slot_without_stop_ends_unheard)
{
    setup();
    sound_play_for(10, 4, 0, 0, 0);
    sound_slots[0].flags &= ~SLOT_STOP;
    sound_send_queue();
    clear_logs();
    sound_send_queue();
    CHECK_STR(midi, "");
    CHECK_INT(sound_slots[0].se, -1);
}

TEST(a_held_slot_plays_until_stopped)
{
    int i;

    setup();
    sound_play_held(1000, 4, 2, 0);
    for (i = 0; i < 300; i++) {
        sound_send_queue();
    }
    CHECK_INT(sound_slots[0].time, -1);
    CHECK_INT(sound_slots[0].se, 1000);
    clear_logs();
    sound_stop(1000);
    sound_send_queue();
    CHECK_STR(midi, "0:80.60.0");
    CHECK_INT(sound_slots[0].se, -1);
}

TEST(a_stopped_sequence_slot_stops_its_port)
{
    setup();
    sound_play_held(0, 4, 2, 0);
    sound_send_queue();
    clear_logs();
    sound_stop_id(4);
    sound_send_queue();
    CHECK_STR(calls, "stop2");
}

TEST(following_by_distance_sends_only_changes)
{
    setup();
    sound_play_at_for(10, 4, 0, 0, 0.0F, 0.0F, 0.0F, 50);
    sound_send_queue();
    CHECK_INT(sound_volumes[0], 0);
    clear_logs();
    sound_send_queue();
    CHECK_STR(midi, "");
    sound_slots[0].pos.x = 310.0F;
    sound_send_queue();
    CHECK_STR(midi, "0:b0.7.43");
    CHECK_INT(sound_volumes[0], -63);
    /* a falloff without follow is worked out at the start only */
    clear_logs();
    sound_slots[0].flags &= ~SLOT_FOLLOW;
    sound_slots[0].pos.x = 0.0F;
    sound_send_queue();
    CHECK_STR(midi, "");
    /* follow once does the same for one update */
    sound_slots[0].flags |= SLOT_FOLLOW_ONCE;
    sound_send_queue();
    CHECK_STR(midi, "0:b0.7.106");
    CHECK_INT(sound_slots[0].flags & SLOT_FOLLOW_ONCE, 0);
    /* follow without distance sends nothing */
    clear_logs();
    sound_slots[0].flags = SLOT_FOLLOW | SLOT_STOP;
    sound_slots[0].pos.x = 310.0F;
    sound_send_queue();
    CHECK_STR(midi, "");
}

TEST(a_set_volume_is_sent_when_it_changes)
{
    setup();
    sound_play_for(10, 4, 0, 0, 100);
    sound_send_queue();
    clear_logs();
    sound_set_volume(4, 6);
    sound_send_queue();
    CHECK_STR(midi, "0:b0.7.107");
    CHECK_INT(sound_volumes[0], 6);
    clear_logs();
    sound_send_queue();
    CHECK_STR(midi, "");
    sound_set_volume(4, 0);
    sound_send_queue();
    CHECK_STR(midi, "0:b0.7.106");
}

TEST(qsound_at_the_start_and_along)
{
    setup();
    /* effect 47's only copy is on channel 1 */
    sound_play_around(47, 4, 0, 0, -50.0F, 0.0F, 0.0F, 200.0F, 5);
    sound_send_queue();
    CHECK_INT(sound_slots[0].qsound, 1);
    CHECK_INT(qsound_owners[0][0], 5);
    CHECK_INT(qsound_sends, 1);
    CHECK_INT(qsound_given[0], (Sint8)(QSOUND_RESET_PLACE | QSOUND_CHANGED));
    /* place 0, far left, is the place sent last at the reset, so it isn't
     * sent */
    CHECK_INT(qsound_given[1], 0);
    CHECK_INT(qsound_given[2], (Sint8)(QSOUND_RESET_PLACE | QSOUND_CHANGED));
    CHECK_INT(qsound_given[3], (Sint8)(QSOUND_RESET_PLACE | QSOUND_CHANGED));
    CHECK_INT(qsound_given[4], QSOUND_RESET_PLACE);
    CHECK_INT(qsound_pos[0], QSOUND_RESET_PLACE);
    CHECK_INT(qsound_sent[1], 0);
    /* nothing moved, nothing sent */
    sound_send_queue();
    CHECK_INT(qsound_sends, 1);
    /* moved to the right */
    sound_slots[0].pos.x = 50.0F;
    sound_send_queue();
    CHECK_INT(qsound_sends, 2);
    CHECK_INT(qsound_given[1], (Sint8)(124 | QSOUND_CHANGED));
    CHECK_INT(qsound_given[0], QSOUND_RESET_PLACE);
    CHECK_INT(qsound_pos[1], 124);
    CHECK_INT(qsound_sent[1], 124);
}

TEST(qsound_plays_the_copy_and_frees_it_at_the_end)
{
    setup();
    sound_play_around(96, 1, 0, 0, 0.0F, 0.0F, 0.0F, 200.0F, 1);
    sound_play_around(96, 2, 0, 0, 0.0F, 0.0F, 0.0F, 200.0F, 1);
    sound_play_around(96, 3, 0, 0, 0.0F, 0.0F, 0.0F, 200.0F, 1);
    sound_send_queue();
    /* 96 is bank 1's 4 (base 91), its copy plays 122, bank 1's 30, and
     * the third, with no copy, plays 96 itself */
    CHECK(strstr(midi, "0:c0.4.0") != NULL);
    CHECK(strstr(midi, "0:c1.30.0") != NULL);
    CHECK(strstr(midi, "0:c2.4.0") != NULL);
    CHECK_INT(sound_slots[0].qsound, 2);
    CHECK_INT(sound_slots[1].qsound, 3);
    CHECK_INT(sound_slots[2].qsound, -1);
    CHECK_INT(qsound_owners[3][0], 2);
    CHECK_INT(qsound_owners[3][1], 3);
    sound_send_queue();
    sound_send_queue();
    CHECK_INT(qsound_owners[3][0], 0);
    CHECK_INT(qsound_owners[3][1], 0);
}

TEST(a_qsound_copy_of_bank_0)
{
    setup();
    /* effect 47 is below bank 1's base 53 only by bank 0's 39: base 39 */
    sound_play_around(47, 1, 0, 0, 0.0F, 0.0F, 0.0F, 200.0F, 1);
    sound_send_queue();
    CHECK(strstr(midi, "0:b0.32.1 0:c0.7.0") != NULL);
    /* an effect of bank 0, below every base, plays as itself */
    setup();
    sound_play_around(30, 1, 0, 0, 0.0F, 0.0F, 0.0F, 200.0F, 1);
    sound_send_queue();
    CHECK(strstr(midi, "0:b0.32.0 0:c0.30.0") != NULL);
    CHECK_INT(sound_slots[0].qsound, -1);
    /* with a copy of its own, the copy's number is added */
    setup();
    qsound_ses[0] = 30;
    sound_slots[1].se = 30;
    sound_slots[1].id = 9;
    qsound_alloc(1);
    sound_play_around(30, 2, 0, 0, 0.0F, 0.0F, 0.0F, 200.0F, 1);
    qsound_info[0].copies = 2;
    qsound_info[0].next = 40;
    sound_send_queue();
    CHECK(strstr(midi, "0:b0.32.0 0:c0.40.0") != NULL);
    qsound_ses[0] = 47;
    qsound_info[0].copies = 1;
    qsound_info[0].next = 0;
}

TEST(the_fx_level_request)
{
    setup();
    sound_send_queue();
    CHECK_STR(calls, "");
    sound_request_fx(3);
    sound_send_queue();
    CHECK_STR(calls, "fx0:0.24 fx1:0.24");
    CHECK_INT(sound_fx_request, FX_RESET);
    clear_logs();
    sound_send_queue();
    CHECK_STR(calls, "");
    sound_request_fx_max();
    sound_send_queue();
    CHECK_STR(calls, "fx0:0.120 fx1:0.120");
    clear_logs();
    sound_request_fx(0);
    sound_send_queue();
    CHECK_STR(calls, "fx0:0.0 fx1:0.0");
    /* the reset level itself can't be asked for */
    clear_logs();
    sound_request_fx(FX_RESET);
    sound_send_queue();
    CHECK_STR(calls, "");
    /* a level past the most wraps in the library's byte */
    clear_logs();
    sound_request_fx(16);
    sound_send_queue();
    CHECK_STR(calls, "fx0:0.-128 fx1:0.-128");
}

TEST(the_debug_page_lists_the_queue)
{
    char expected[128];

    setup();
    debug_page = DEBUG_SLOTS;
    sound_play_held(10, 0x1234, 2, 0);
    sound_set_volume(0x1234, -1);
    sound_send_queue();
    CHECK(strncmp(prints, "2,6:PR TIME SE VOL ID 1,7:*", 27) == 0);
    snprintf(expected, sizeof expected,
             "2,7:d2/1 5,7:d-1/3 9,7:d10/2 14,7:hffffffff/2 17,7:h1234/6");
    CHECK(strstr(prints, expected) != NULL);
    CHECK(strstr(prints, "2,44:d") != NULL);
    CHECK(strstr(prints, "17,44:h0/6") != NULL);
    CHECK_INT(count_of(prints, ":*"), 1);
    CHECK_INT(count_of(prints, ":d"), QUEUE_SLOTS * 3);
    /* the next update lists the volume it sent, which is none */
    prints[0] = '\0';
    sound_send_queue();
    CHECK(strstr(prints, "14,7:h0/2") != NULL);
    CHECK_INT(count_of(prints, ":*"), 0);
    /* another page lists nothing */
    prints[0] = '\0';
    debug_page = DEBUG_SLOTS + 1;
    sound_play(10, 1, 0, 0);
    sound_send_queue();
    CHECK_STR(prints, "");
    debug_page = 0;
}

/* ---- the sound test ------------------------------------------------------- */

static void press(Uint32 port0, Uint32 port3, Uint32 released)
{
    memset(pad_records, 0, sizeof pad_records[0] * 4);
    pad_records[0].press = port0;
    pad_records[3].press = port3;
    pad_records[0].release = released;
    prints[0] = '\0';
    sound_test();
}

TEST(the_sound_test_shows_the_bank_and_number)
{
    setup();
    sound_test_bank = 3;
    sound_test_number = 42;
    press(0, 0, 0);
    CHECK_STR(prints, "10,11:SOUND TEST:B[  ] N[  ] 23,11:d3/2 29,11:d42/2");
}

TEST(the_sound_test_steps_and_wraps)
{
    setup();
    sound_test_bank = 0;
    sound_test_number = 0;
    press(PDD_DGT_KU, 0, 0);
    CHECK_INT(sound_test_number, 1);
    press(0, PDD_DGT_KU, 0);
    CHECK_INT(sound_test_number, 2);
    press(PDD_DGT_KD, PDD_DGT_KD, 0);
    CHECK_INT(sound_test_number, 1);
    press(PDD_DGT_KD, 0, 0);
    press(0, PDD_DGT_KD, 0);
    CHECK_INT(sound_test_number, 99);
    press(PDD_DGT_KU, 0, 0);
    CHECK_INT(sound_test_number, 0);
    /* up and down at once, from 99: up wraps to 0, down back to 99 */
    sound_test_number = 99;
    press(PDD_DGT_KU | PDD_DGT_KD, 0, 0);
    CHECK_INT(sound_test_number, 99);
    sound_test_number = 0;
    press(PDD_DGT_KU, PDD_DGT_KD, 0);
    CHECK_INT(sound_test_number, 0);
    /* the banks run 0 to 15 */
    press(PDD_DGT_KL, 0, 0);
    CHECK_INT(sound_test_bank, TEST_VOICES);
    press(0, PDD_DGT_KR, 0);
    CHECK_INT(sound_test_bank, 0);
    press(PDD_DGT_KR, 0, 0);
    CHECK_INT(sound_test_bank, 1);
    press(0, PDD_DGT_KL, 0);
    CHECK_INT(sound_test_bank, 0);
    sound_test_bank = 14;
    press(PDD_DGT_KR, 0, 0);
    CHECK_INT(sound_test_bank, 15);
    press(PDD_DGT_KL | PDD_DGT_KR, 0, 0);
    CHECK_INT(sound_test_bank, 15);
    /* other buttons, and other ports, do nothing */
    pad_records[1].press = PDD_DGT_KU;
    press(PDD_DGT_TA | PDD_DGT_TB, PDD_DGT_TX, 0);
    CHECK_INT(sound_test_number, 0);
    CHECK_INT(sound_test_bank, 15);
}

TEST(the_sound_test_plays_and_stops)
{
    char expected[32];

    setup();
    sound_test_bank = 4;
    sound_test_number = 12;
    press(PDD_DGT_TY, 0, 0);
    CHECK_STR(calls, "play7:4.12.0 vol7:64.0");
    clear_logs();
    press(0, 0, PDD_DGT_TY);
    CHECK_STR(calls, "stop7");
    clear_logs();
    memset(pad_records, 0, sizeof pad_records[0] * 4);
    pad_records[3].release = PDD_DGT_TY;
    sound_test();
    CHECK_STR(calls, "stop7");
    clear_logs();
    press(0, PDD_DGT_TY, 0);
    CHECK_STR(calls, "play7:4.12.0 vol7:64.0");
    /* the last bank streams the voices */
    clear_logs();
    sound_test_bank = TEST_VOICES;
    sound_test_number = 7;
    press(PDD_DGT_TY, 0, 0);
    CHECK_STR(calls, "");
    snprintf(expected, sizeof expected, "voice%d", VOICES_START + 7);
    CHECK_STR(streams, expected);
}

/* ---- the bank requests ---------------------------------------------------- */

TEST(play_from_a_bank)
{
    setup();
    sound_play_bank(BANK_MUSIC, 20);
    CHECK_STR(streams, "music20");
    sound_play_bank(BANK_VOICES, 7);
    sound_play_bank(BANK_VOICES + 1, 7);
    sound_play_bank(BANK_VOICES + 15, 7);
    sound_play_bank(BANK_VOICES + 16, 7);
    sound_play_bank(BANK_VOICES + 0x21, 255);
    sound_play_bank(255, 0);
    /* only the high half of bank - 16 counts, as 256 voices each */
    CHECK_STR(streams, "music20 voice7 voice7 voice7 voice263 voice767 "
                       "voice3584");
    CHECK_STR(calls, "");
    sound_play_bank(0, 3);
    sound_play_bank(14, 99);
    CHECK_STR(calls, "play7:0.3.0 vol7:127.0 play7:14.99.0 vol7:127.0");
}

/* ---- the fx zones --------------------------------------------------------- */

static struct task zone;
static struct task_work zone_work;

static void zone_at(Float x, Float y, Float z, Float radius, Float level)
{
    memset(&zone_work, 0, sizeof zone_work);
    zone.work = &zone_work;
    zone_work.pos.x = x;
    zone_work.pos.y = y;
    zone_work.pos.z = z;
    zone_work.scl.x = radius;
    zone_work.scl.y = level;
}

TEST(a_zone_asks_for_its_level_within_its_radius)
{
    setup();
    camera.pos.x = 100.0F;
    zone_at(100.0F, 30.0F, 40.0F, 50.1F, 7.0F);
    sound_fx_zone_step(&zone);
    CHECK_INT(sound_fx_request, 7);
    /* on the edge, not */
    sound_fx_request = FX_RESET;
    zone_at(100.0F, 30.0F, 40.0F, 50.0F, 7.0F);
    sound_fx_zone_step(&zone);
    CHECK_INT(sound_fx_request, FX_RESET);
    /* the level is cut to a whole number */
    zone_at(100.0F, 0.0F, 0.0F, 1.0F, 9.9F);
    sound_fx_zone_step(&zone);
    CHECK_INT(sound_fx_request, 9);
    CHECK_STR(draws, "");
    camera.pos.x = 0.0F;
}

TEST(a_zone_that_leaves_does_nothing)
{
    setup();
    leaving = TRUE;
    editing = TRUE;
    edit_mode = 1;
    zone_at(0.0F, 0.0F, 0.0F, 10.0F, 7.0F);
    sound_fx_zone_step(&zone);
    CHECK_INT(sound_fx_request, FX_RESET);
    CHECK_STR(draws, "");
    leaving = FALSE;
    editing = FALSE;
    edit_mode = 0;
}

TEST(a_zone_shows_its_marker_while_editing)
{
    setup();
    editing = TRUE;
    edit_mode = 1;
    zone_at(1.0F, 2.0F, 3.0F, 20.0F, 7.0F);
    sound_fx_zone_step(&zone);
    CHECK_STR(draws, "push at1,2,3 scale2,2,2 marker pop1");
    CHECK_INT(sound_fx_request, 7);
    editing = FALSE;
    edit_mode = 0;
}

TEST(a_zone_shows_a_shadow_in_edit_mode_1)
{
    setup();
    edit_mode = 1;
    zone_at(1.0F, 2.0F, 3.0F, 20.0F, 7.0F);
    sound_fx_zone_step(&zone);
    CHECK_STR(draws, "alpha-0.6,0,0,0 push at1,2,3 scale2,2,2 marker pop1 "
                     "alpha0,0,0,0");
    clear_logs();
    edit_mode = 2;
    sound_fx_zone_step(&zone);
    CHECK_STR(draws, "");
    edit_mode = 0;
}

/* ---- the orbits ----------------------------------------------------------- */

TEST(an_orbit_turns_and_plays_around_its_center)
{
    struct sound_slot *slot;

    setup();
    zone_at(10.0F, 20.0F, 30.0F, 50.0F, -12.0F);
    camera.pos.x = 10.0F;
    camera.pos.y = 20.0F;
    camera.pos.z = 30.0F;
    zone_work.ang.x = 500;
    zone_work.ang.y = 0x4000;
    zone_work.ang.z = 0xc000;
    sound_orbit_step(&zone);
    CHECK_INT(zone_work.ang.z, 0x10000);
    slot = &sound_slots[0];
    CHECK_INT(slot->se, 500);
    CHECK_INT(slot->id, (int)(intptr_t)&zone);
    CHECK_INT(slot->priority, 1);
    CHECK_INT(slot->volume, -12);
    CHECK_INT(slot->time, 3);
    CHECK_NEAR(slot->pos.x, 60.0F, 0.001F);
    CHECK_FLOAT(slot->pos.y, 20.0F);
    CHECK_NEAR(slot->pos.z, 30.0F, 0.001F);
    /* a quarter on */
    sound_orbit_step(&zone);
    CHECK_INT(zone_work.ang.z, 0x14000);
    CHECK_INT(sound_slot_find(500, (int)(intptr_t)&zone), 0);
    CHECK_NEAR(slot->pos.x, 10.0F, 0.001F);
    CHECK_NEAR(slot->pos.z, 80.0F, 0.001F);
    CHECK_STR(draws, "");
    camera.pos.x = camera.pos.y = camera.pos.z = 0.0F;
}

TEST(an_orbit_beyond_reach_plays_nothing)
{
    setup();
    zone_at(0.0F, 0.0F, 0.0F, 201.0F, 0.0F);
    zone_work.ang.x = 500;
    sound_orbit_step(&zone);
    CHECK_INT(sound_slot_find(500, (int)(intptr_t)&zone), -1);
    zone_at(0.0F, 0.0F, 0.0F, 199.0F, 0.0F);
    zone_work.ang.x = 500;
    sound_orbit_step(&zone);
    CHECK_INT(sound_slot_find(500, (int)(intptr_t)&zone), 0);
}

TEST(an_orbit_shows_its_center)
{
    setup();
    editing = TRUE;
    zone_at(1.0F, 2.0F, 3.0F, 5000.0F, 0.0F);
    sound_orbit_step(&zone);
    CHECK_STR(draws, "push at1,2,3 scale1,1,1 marker pop1");
    clear_logs();
    editing = FALSE;
    edit_mode = 1;
    sound_orbit_step(&zone);
    CHECK_STR(draws, "alpha-0.6,0,0,0 push at1,2,3 scale1,1,1 marker pop1 "
                     "alpha0,0,0,0");
    clear_logs();
    edit_mode = 3;
    sound_orbit_step(&zone);
    CHECK_STR(draws, "");
    edit_mode = 0;
}
