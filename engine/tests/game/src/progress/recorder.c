/* the demos' recorder, src/progress/recorder.c: recording pad 0 into the
 * memory at DEMO_RECORDING until X or the room ends, saving it under the
 * character's name, playing it back over pad 0 with its presses and
 * releases, and the end of a playback */
#include "check.h"

#include <string.h>

#include "progress/recorder.c"

static PDS_PERIPHERAL pad0;
PDS_PERIPHERAL *per_info[4] = {&pad0, &pad0, &pad0, &pad0};
int demo_event = -1;

static int character;

int get_character(void)
{
    return character;
}

static char saved_name[32];
static void *saved_src;
static int saved_size;
static int saves;

void host_save_file(const char *name, void *src, int size)
{
    strcpy(saved_name, name);
    saved_src = src;
    saved_size = size;
    saves++;
}

static Sint16 ended = -1;

void stage_end(Sint16 end)
{
    ended = end;
}

static Sint32 printed_at = -1;
static Uint32 printed;
static Sint32 printed_digits;

void njPrintH(Int loc, Uint32 val, Int digit)
{
    printed_at = loc;
    printed = val;
    printed_digits = digit;
}

/* the recording's memory, to PLAY_LAST's sample and one past */
static struct pad_sample *memory(void)
{
    return host_map(0x0cbe0000UL, 0x0cd60000UL - 0x0cbe0000UL + 64);
}

static void recording_start(enum recorder_mode mode)
{
    recording_on = TRUE;
    recording_mode = mode;
    recording_next = DEMO_RECORDING;
}

static void pad_set(Uint32 on, Uint16 l, Uint16 r, Sint16 x, Sint16 y)
{
    pad0.on = on;
    pad0.l = l;
    pad0.r = r;
    pad0.x1 = x;
    pad0.y1 = y;
}

TEST(defaults)
{
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(recording_mode, RECORDER_RECORD);
    CHECK_INT(recording_kind, RECORDING_OFF);
    CHECK_INT(demo_next, 0);
    CHECK_PTR(recording_next, DEMO_RECORDING);
    CHECK_INT(sizeof(struct pad_sample), 12);
}

TEST(off_does_nothing)
{
    struct pad_sample *samples = memory();

    recording_start(RECORDER_RECORD);
    recording_on = FALSE;
    pad_set(PDD_DGT_TA, 1, 2, 3, 4);
    recording_update();
    CHECK_PTR(recording_next, DEMO_RECORDING);
    CHECK_INT(samples[0].on, 0);
}

TEST(an_events_demo_does_nothing)
{
    static const int events[] = {0, 1, 100};
    struct pad_sample *samples = memory();
    int i;

    for (i = 0; i < 3; i++) {
        recording_start(RECORDER_RECORD);
        demo_event = events[i];
        pad_set(PDD_DGT_TA, 1, 2, 3, 4);
        recording_update();
        CHECK_PTR(recording_next, DEMO_RECORDING);
        CHECK_INT(samples[0].on, 0);
    }
    demo_event = -2;
    recording_update();
    CHECK_PTR(recording_next, DEMO_RECORDING + 1);
}

TEST(record_copies_pad_0_a_scan_at_a_time)
{
    struct pad_sample *samples = memory();

    recording_start(RECORDER_RECORD);
    pad_set(PDD_DGT_TA | PDD_DGT_KU, 10, 255, -128, 127);
    recording_update();
    pad_set(0, 0, 0, 0, 0);
    recording_update();
    pad_set(0xfffffffe & ~PDD_DGT_TX, 0xffff, 1, -32768, 32767);
    recording_update();
    CHECK_PTR(recording_next, DEMO_RECORDING + 3);
    CHECK_INT(samples[0].on, PDD_DGT_TA | PDD_DGT_KU);
    CHECK_INT(samples[0].l, 10);
    CHECK_INT(samples[0].r, 255);
    CHECK_INT(samples[0].x1, -128);
    CHECK_INT(samples[0].y1, 127);
    CHECK_INT(samples[1].on, 0);
    CHECK_INT(samples[2].on, 0xfffffffe & ~PDD_DGT_TX);
    CHECK_INT(samples[2].l, 0xffff);
    CHECK_INT(samples[2].x1, -32768);
    CHECK_INT(samples[2].y1, 32767);
    CHECK_INT(recording_mode, RECORDER_RECORD);
    CHECK_INT(saves, 0);
}

TEST(record_ends_at_x_held_on_the_recorded_pad)
{
    struct pad_sample *samples = memory();

    character = CHARACTER_SONIC;
    recording_start(RECORDER_RECORD);
    pad_set(PDD_DGT_TA, 0, 0, 0, 0);
    recording_update();
    recording_update();
    /* X on the live pad is recorded: the end reads pad_records */
    pad_set(PDD_DGT_TX, 0, 0, 0, 0);
    recording_update();
    CHECK_INT(recording_mode, RECORDER_RECORD);
    pad_records[0].on = PDD_DGT_TX;
    recording_update();
    CHECK_INT(recording_mode, RECORDER_DONE);
    CHECK_INT(samples[2].on, PDD_DGT_TX);
    CHECK_INT(samples[3].on, PAD_SAMPLE_END);
    /* a sample past the end: two past the end sample */
    CHECK_PTR(recording_next, DEMO_RECORDING + 5);
    CHECK_INT(saves, 1);
    CHECK_STR(saved_name, "K_SONIC.BIN");
    CHECK_PTR(saved_src, DEMO_RECORDING);
    CHECK_INT(saved_size, 4 * 12);
}

TEST(record_ends_with_x_among_other_buttons)
{
    memory();
    character = CHARACTER_SONIC;
    recording_start(RECORDER_RECORD);
    pad_records[0].on = PDD_DGT_TA | PDD_DGT_TX | PDD_DGT_ST;
    recording_update();
    CHECK_INT(recording_mode, RECORDER_DONE);
    CHECK_INT(saved_size, 12);
    pad_records[0].on = ~PDD_DGT_TX;
    recording_start(RECORDER_RECORD);
    recording_update();
    CHECK_INT(recording_mode, RECORDER_RECORD);
}

TEST(saves_under_each_characters_name)
{
    static const struct {
        int character;
        const char *name;
    } names[] = {
        {CHARACTER_SONIC, "K_SONIC.BIN"},   {CHARACTER_TAILS, "K_MILES.BIN"},
        {CHARACTER_KNUCKLES, "K_KNUCKLES.BIN"}, {CHARACTER_AMY, "K_AMY.BIN"},
        {CHARACTER_E102, "K_E102.BIN"},     {CHARACTER_BIG, "K_BIG.BIN"},
    };
    int i;

    memory();
    pad_records[0].on = PDD_DGT_TX;
    for (i = 0; i < 6; i++) {
        character = names[i].character;
        recording_start(RECORDER_RECORD);
        recording_update();
        CHECK_STR(saved_name, names[i].name);
    }
    CHECK_INT(saves, 6);
}

TEST(other_characters_save_nothing)
{
    static const int others[] = {-1, CHARACTER_EGGMAN, CHARACTER_TIKAL, CHARACTER_COUNT, 100, 0x10000};
    int i;

    memory();
    pad_records[0].on = PDD_DGT_TX;
    for (i = 0; i < 6; i++) {
        character = others[i];
        recording_start(RECORDER_RECORD);
        recording_update();
        CHECK_INT(recording_mode, RECORDER_DONE);
        CHECK_INT(saves, 0);
    }
}

TEST(record_fills_the_room_to_its_last_sample)
{
    struct pad_sample *samples = memory();
    struct pad_sample *last = (struct pad_sample *)0x0cbfffe8;

    character = CHARACTER_AMY;
    pad_set(PDD_DGT_TB, 0, 0, 0, 0);
    recording_start(RECORDER_RECORD);
    recording_next = last - 1;
    recording_update();
    recording_update();
    /* at the bound itself it still records */
    CHECK_INT(recording_mode, RECORDER_RECORD);
    CHECK_INT(last->on, PDD_DGT_TB);
    CHECK_PTR(recording_next, last + 1);
    recording_update();
    CHECK_INT(recording_mode, RECORDER_DONE);
    CHECK_INT((last + 1)->on, PAD_SAMPLE_END);
    CHECK_INT(saved_size, (int)((Uint8 *)(last + 2) - (Uint8 *)samples));
    CHECK_INT(saved_size, 0x20000 - 0x18 + 24 + 12 - 12);
    /* the end sample fits within the 128 KB */
    CHECK((Uint8 *)(last + 2) <= (Uint8 *)samples + 0x20000);
}

TEST(done_prints_where_the_recording_got_to)
{
    memory();
    recording_start(RECORDER_DONE);
    recording_next = DEMO_RECORDING + 7;
    recording_update();
    CHECK_INT(printed_at, NJM_LOCATION(28, 12));
    CHECK_INT(printed, 0x0cbe0000U + 7 * 12);
    CHECK_INT(printed_digits, 8);
    CHECK_PTR(recording_next, DEMO_RECORDING + 7);
}

TEST(play_sets_pad_0_from_each_sample)
{
    struct pad_sample *samples = memory();

    samples[0].on = PDD_DGT_TA;
    samples[0].l = 200;
    samples[0].r = 100;
    samples[0].x1 = -5;
    samples[0].y1 = 6;
    samples[1].on = PDD_DGT_TA | PDD_DGT_TB;
    samples[2].on = PDD_DGT_TB;
    samples[3].on = PAD_SAMPLE_END;
    recording_buttons = 0;
    recording_start(RECORDER_PLAY);
    pad_set(0, 0, 0, 0, 0);
    recording_update();
    CHECK_INT(pad0.on, PDD_DGT_TA);
    CHECK_INT(pad0.l, 200);
    CHECK_INT(pad0.r, 100);
    CHECK_INT(pad0.x1, -5);
    CHECK_INT(pad0.y1, 6);
    CHECK_INT(pad0.press, PDD_DGT_TA);
    CHECK_INT(pad0.release, 0);
    CHECK_INT(pad0.off, (Uint32)~PDD_DGT_TA);
    recording_update();
    CHECK_INT(pad0.on, PDD_DGT_TA | PDD_DGT_TB);
    CHECK_INT(pad0.press, PDD_DGT_TB);
    CHECK_INT(pad0.release, 0);
    CHECK_INT(pad0.l, 0);
    recording_update();
    CHECK_INT(pad0.on, PDD_DGT_TB);
    CHECK_INT(pad0.press, 0);
    CHECK_INT(pad0.release, PDD_DGT_TA);
    CHECK_INT(pad0.off, (Uint32)~PDD_DGT_TB);
    CHECK_INT(recording_buttons, PDD_DGT_TB);
    CHECK_PTR(recording_next, DEMO_RECORDING + 3);
    CHECK_INT(ended, -1);
}

TEST(play_keeps_the_live_start_button)
{
    struct pad_sample *samples = memory();

    samples[0].on = PDD_DGT_TA;
    samples[1].on = PDD_DGT_ST;
    recording_buttons = 0;
    recording_start(RECORDER_PLAY);
    /* the live pad's start stays, its other buttons go */
    pad0.on = PDD_DGT_ST | PDD_DGT_TX;
    pad0.press = PDD_DGT_ST | PDD_DGT_TY;
    recording_update();
    CHECK_INT(pad0.on, PDD_DGT_ST | PDD_DGT_TA);
    CHECK_INT(pad0.press, PDD_DGT_ST | PDD_DGT_TA);
    pad0.on = 0;
    pad0.press = 0;
    recording_update();
    CHECK_INT(pad0.on, PDD_DGT_ST);
    CHECK_INT(pad0.press, PDD_DGT_ST);
    CHECK_INT(pad0.release, PDD_DGT_TA);
}

TEST(play_press_and_release_property)
{
    struct pad_sample *samples = memory();
    unsigned seed = 7;
    Uint32 old = 0;
    int i;

    for (i = 0; i < 200; i++) {
        seed = seed * 1103515245 + 12345;
        samples[i].on = (seed >> 8) & 0x0fff;
    }
    samples[200].on = PAD_SAMPLE_END;
    recording_buttons = 0;
    recording_start(RECORDER_PLAY);
    for (i = 0; i < 200; i++) {
        Uint32 on = samples[i].on;

        pad0.on = pad0.press = 0;
        recording_update();
        CHECK_INT(pad0.on, on);
        CHECK_INT(pad0.press, on & ~old);
        CHECK_INT(pad0.release, old & ~on);
        CHECK_INT(pad0.off, (Uint32)~on);
        old = on;
    }
    recording_update();
    CHECK_INT(ended, STAGE_END_QUIT);
}

TEST(play_ends_at_the_end_sample)
{
    struct pad_sample *samples = memory();

    samples[0].on = PAD_SAMPLE_END;
    pad_set(PDD_DGT_TA, 1, 1, 1, 1);
    recording_start(RECORDER_PLAY);
    recording_update();
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(ended, STAGE_END_QUIT);
    CHECK_PTR(recording_next, DEMO_RECORDING + 1);
    /* the pad is left as it was */
    CHECK_INT(pad0.on, PDD_DGT_TA);
    CHECK_INT(pad0.l, 1);
    /* then nothing more */
    ended = -1;
    recording_update();
    CHECK_INT(ended, -1);
}

TEST(play_ends_past_its_last_sample)
{
    struct pad_sample *last = (struct pad_sample *)0x0cd60000;

    memory();
    (last - 1)->on = PDD_DGT_TA;
    last->on = PDD_DGT_TB;
    (last + 1)->on = PDD_DGT_TY;
    recording_buttons = 0;
    recording_start(RECORDER_PLAY);
    recording_next = last - 1;
    recording_update();
    recording_update();
    /* the bound's own sample plays */
    CHECK_INT(pad0.on, PDD_DGT_TB);
    CHECK_INT(ended, -1);
    recording_update();
    CHECK_INT(ended, STAGE_END_QUIT);
    CHECK_INT(pad0.on, PDD_DGT_TB);
    CHECK_INT(recording_on, FALSE);
}
