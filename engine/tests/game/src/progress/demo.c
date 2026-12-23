/* the Sega logo and the demos, src/progress/demo.c: the logo's start, its
 * frames, fades and end, the boot's start, the twelve demos in pairs, the
 * flags they play with, the recordings each reads (the US PAL ones too),
 * the menus' start, the mode after a stage quits and a demo's event task.
 *
 * the many calls each part makes are counted by the build's stubs; the
 * calls whose arguments or results matter are the case's own */
#include "check.h"

#include <setjmp.h>
#include <string.h>

#include "progress/demo.c"

/* ---- the fakes --------------------------------------------------------------- */

static jmp_buf exited;

void syBtExit(void)
{
    longjmp(exited, 1);
}

static Bool quit;

Bool pad_quit_pressed(int unused)
{
    (void)unused;
    return quit;
}

/* title_fade_step's result each call, and its steps */
static int fade_done;
static int fade_steps[8];
static int fade_step_count;

int title_fade_step(int step)
{
    fade_steps[fade_step_count++ & 7] = step;
    return fade_done;
}

static char pvm_name[32];
static NJS_TEXLIST *pvm_texlist;

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    strcpy(pvm_name, name);
    pvm_texlist = texlist;
}

static int pacing[2];

void frame_pacing_init(int interval, int steps)
{
    pacing[0] = interval;
    pacing[1] = steps;
}

static Uint32 cover = 0x12345678;
static int covers;

void fade_set_cover(NJS_COLOR *color)
{
    cover = color->color;
    covers++;
}

struct sprite_draw {
    NJS_SPRITE sprite;
    Int n;
    Float pri;
    Uint32 attr;
};
static struct sprite_draw sprites[16];
static int sprite_count;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    struct sprite_draw *draw = &sprites[sprite_count++ & 15];

    draw->sprite = *sp;
    draw->n = n;
    draw->pri = pri;
    draw->attr = attr;
}

static NJS_TEXLIST *texture_set;
static NJS_TEXLIST *released;
static int releases;

/* the SDK's own, which the link takes over a stub */
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released = texlist;
    releases++;
    return 1;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture_set = texlist;
    return 1;
}

static int flags_set[8];
static int flag_count;

void event_flag_set(int flag)
{
    flags_set[flag_count++ & 7] = flag;
}

static int stage_set[2] = {-1, -1};

void stage_set_stage_act(Uint8 stage, Uint8 act)
{
    stage_set[0] = stage;
    stage_set[1] = act;
}

static int character_set = -1;

void set_character(Sint16 character)
{
    character_set = character;
}

static char read_name[32];
static void *read_to;
static int reads;

int loader_must_read_file(char *name, void *dest)
{
    strcpy(read_name, name);
    read_to = dest;
    reads++;
    return 0;
}

static enum stage_group group = STAGE_GROUP_ACTION;

enum stage_group stage_begin(void)
{
    return group;
}

static Bool in_control;

Bool event_in_control(void)
{
    return in_control;
}

static struct task *killed;

void task_kill(struct task *task)
{
    killed = task;
}

static int event_loaded = -100;

void event_load(int number)
{
    event_loaded = number;
}

static int card_reads = 0;

int save_read(void)
{
    return card_reads;
}

#ifdef SA_US
int us_video_mode_8c754c04;
#endif

/* ---- the logo ------------------------------------------------------------------ */

TEST(logo_start_resets_and_loads_the_logo)
{
    logo_frames = 99;
    logo_mode = LOGO_IDLE;
    logo_start();
    CHECK_INT(stub_calls("heap_init"), 1);
    CHECK_INT(stub_calls("task_init"), 1);
    CHECK_INT(stub_calls("title_fade_set"), 1);
    CHECK_INT(stub_calls("njSetBackColor"), 1);
    CHECK_STR(pvm_name, "SEGALOGO");
    CHECK_PTR(pvm_texlist, &logo_texlist);
    CHECK_INT(logo_mode, LOGO_SHOW);
    CHECK_INT(logo_frames, 0);
    CHECK_INT(pacing[0], 1);
    CHECK_INT(pacing[1], 1);
    CHECK_INT(cover, 0);
}

TEST(boot_init_starts_the_logo_and_the_first_demo)
{
    demo_next = 7;
    demo_playing = TRUE;
    demo_event = 40;
    save_slot = 2;
    boot_init();
    CHECK_INT(logo_mode, LOGO_SHOW);
    CHECK_INT(demo_next, 0);
    CHECK_INT(demo_playing, FALSE);
    CHECK_INT(demo_event, 0);
    CHECK_INT(save_slot, 0);
    CHECK_INT(stub_calls("save_reset_all"), 1);
}

TEST(logo_shows_152_frames_then_fades_out)
{
    int frame;

    logo_start();
    for (frame = 0; frame < 151; frame++) {
        CHECK_INT(logo_step(), 0);
        CHECK_INT(logo_mode, LOGO_SHOW);
    }
    CHECK_INT(logo_step(), 0);
    CHECK_INT(logo_mode, LOGO_FADE_OUT);
    CHECK_INT(fade_steps[0], 8);
    CHECK_INT(stub_calls("pad_enable"), 152);
    CHECK_INT(stub_calls("pad_scan"), 152);
    CHECK_INT(stub_calls("task_step_all"), 152);
    CHECK_INT(stub_calls("title_fade_draw"), 152);
}

TEST(logo_draws_its_six_pieces)
{
    int i;

    logo_start();
    logo_step();
    CHECK_INT(sprite_count, 6);
    CHECK_PTR(texture_set, &logo_texlist);
    for (i = 0; i < 6; i++) {
        CHECK_INT(sprites[i].n, i);
        CHECK_FLOAT(sprites[i].pri, -10.0F);
        CHECK_INT(sprites[i].attr, 0);
        CHECK_PTR(sprites[i].sprite.tlist, &logo_texlist);
        CHECK_PTR(sprites[i].sprite.tanim, logo_texanims);
        CHECK_FLOAT(sprites[i].sprite.sx, 1.0F);
        CHECK_FLOAT(sprites[i].sprite.sy, 1.0F);
        CHECK_FLOAT(sprites[i].sprite.p.x, SCREEN_MIDDLE_X);
        CHECK_FLOAT(sprites[i].sprite.p.y, 0.0F);
    }
}

TEST(logo_fades_out_until_the_fade_ends)
{
    logo_start();
    logo_mode = LOGO_FADE_OUT;
    fade_done = 0;
    CHECK_INT(logo_step(), 0);
    CHECK_INT(logo_step(), 0);
    CHECK_INT(logo_mode, LOGO_FADE_OUT);
    CHECK_INT(fade_steps[0], -8);
    CHECK_INT(sprite_count, 12);
    fade_done = 1;
    CHECK_INT(logo_step(), 0);
    CHECK_INT(logo_mode, LOGO_END);
    CHECK_INT(sprite_count, 18);
}

TEST(logo_ends_with_the_movie_before_the_first_and_fourth_pairs)
{
    static const struct {
        int next;
        int result;
    } ends[] = {{0, LOGO_MOVIE},     {6, LOGO_MOVIE},     {2, LOGO_ADVERTISE},
                {4, LOGO_ADVERTISE}, {8, LOGO_ADVERTISE}, {10, LOGO_ADVERTISE},
                {1, LOGO_ADVERTISE}, {7, LOGO_ADVERTISE}};
    int i;

    for (i = 0; i < 8; i++) {
        logo_mode = LOGO_END;
        demo_next = ends[i].next;
        CHECK_INT(logo_step(), ends[i].result);
        CHECK_INT(logo_mode, LOGO_IDLE);
        CHECK_INT(releases, i + 1);
        CHECK_PTR(released, &logo_texlist);
    }
    /* idle, it does nothing more */
    CHECK_INT(logo_step(), 0);
    CHECK_INT(sprite_count, 0);
    CHECK_INT(releases, 8);
}

TEST(logo_quit_exits_to_the_boot_rom)
{
    logo_start();
    quit = TRUE;
    if (setjmp(exited) == 0) {
        logo_step();
        CHECK(FALSE);
    }
    CHECK_INT(stub_calls("sbExitSystem"), 1);
    CHECK_INT(stub_calls("task_step_all"), 0);
}

/* ---- the demos ---------------------------------------------------------------- */

TEST(demo_flags_for_an_event_and_for_recorded_pads)
{
    demo_event = 27;
    last_story = TRUE;
    demo_set_flags();
    CHECK_INT(flag_count, 3);
    CHECK_INT(flags_set[0], FLAG_SONIC_CLEAR_BEACH);
    CHECK_INT(flags_set[1], FLAG_KNUCKLES_SHOVEL_CLAWS);
    CHECK_INT(flags_set[2], FLAG_BIG_LIFE_BELT);
#ifdef SA_US
    CHECK_INT(last_story, FALSE);
#else
    CHECK_INT(last_story, TRUE);
#endif
    flag_count = 0;
    demo_event = DEMO_NO_EVENT;
    demo_set_flags();
    CHECK_INT(flag_count, 4);
    CHECK_INT(flags_set[2], FLAG_E102_BOOSTER);
    CHECK_INT(flags_set[3], FLAG_BIG_LIFE_BELT);
    /* event 0 is an event */
    flag_count = 0;
    demo_event = 0;
    demo_set_flags();
    CHECK_INT(flag_count, 3);
}

static const struct {
    int stage;
    int act;
    int character;
    int event;
    const char *recording;
} expected_demos[12] = {
    {STAGE_EGG_CARRIER, 2, CHARACTER_SONIC, 27, NULL},
    {STAGE_HIGHWAY, 0, CHARACTER_SONIC, -1, "K_SONIC.bin"},
    {STAGE_MYSTIC_RUINS, 0, CHARACTER_SONIC, 13, NULL},
    {STAGE_ICECAP, 2, CHARACTER_TAILS, -1, "K_MILES.bin"},
    {STAGE_MYSTIC_RUINS, 0, CHARACTER_SONIC, 40, NULL},
    {STAGE_MOUNTAIN, 2, CHARACTER_KNUCKLES, -1, "K_KNUCK.bin"},
    {STAGE_STATION_SQUARE, 1, CHARACTER_SONIC, 18, NULL},
    {STAGE_SHELTER, 0, CHARACTER_AMY, -1, "K_AMY.bin"},
    {STAGE_EGG_CARRIER_INSIDE, 1, CHARACTER_E102, 183, NULL},
    {STAGE_WINDY, 0, CHARACTER_E102, -1, "K_E102.bin"},
    {STAGE_BEACH, 2, CHARACTER_BIG, 212, NULL},
    {STAGE_BEACH, 2, CHARACTER_BIG, -1, "K_BIG.bin"},
};

TEST(the_twelve_demos_in_order_then_round_again)
{
    int round;
    int i;

    demo_next = 0;
    for (round = 0; round < 2; round++) {
        for (i = 0; i < 12; i++) {
            int before = reads;

            hud_hidden = 0;
            recording_kind = RECORDING_OFF;
            demo_playing = FALSE;
            demo_advance();
            CHECK_INT(stage_set[0], expected_demos[i].stage);
            CHECK_INT(stage_set[1], expected_demos[i].act);
            CHECK_INT(character_set, expected_demos[i].character);
            CHECK_INT(demo_event, expected_demos[i].event);
            CHECK_INT(demo_playing, TRUE);
            CHECK_INT(hud_hidden, -1);
            CHECK_INT(recording_kind, RECORDING_PLAY);
            CHECK_INT(demo_next, (i + 1) % 12);
            if (expected_demos[i].recording != NULL) {
                CHECK_INT(reads, before + 1);
                CHECK_STR(read_name, expected_demos[i].recording);
                CHECK_PTR(read_to, DEMO_RECORDING);
            } else {
                CHECK_INT(reads, before);
            }
            /* every second demo is of recorded pads */
            CHECK_INT(SECOND_OF_PAIR(i), expected_demos[i].event < 0);
        }
    }
    CHECK_INT(stub_calls("card_init"), 24);
    CHECK_INT(stub_calls("hud_reset"), 24);
    CHECK_INT(stub_calls("progress_init"), 24);
}

TEST(demo_past_the_last_goes_back_to_the_first)
{
    demo_next = 11;
    demo_advance();
    CHECK_INT(demo_next, 0);
    demo_next = 10;
    demo_advance();
    CHECK_INT(demo_next, 11);
}

#ifdef SA_US
TEST(us_pal_reads_sonics_and_bigs_pal_recordings)
{
    static const struct {
        int demo;
        int mode;
        const char *recording;
    } reads_by_mode[] = {
        {1, 1, "K_SONIC_PAL.bin"}, {11, 1, "K_BIG_PAL.bin"},
        {1, 0, "K_SONIC.bin"},     {11, 0, "K_BIG.bin"},
        {1, 2, "K_SONIC.bin"},     {11, 2, "K_BIG.bin"},
        {3, 1, "K_MILES.bin"},     {5, 1, "K_KNUCK.bin"},
        {7, 1, "K_AMY.bin"},       {9, 1, "K_E102.bin"},
    };
    int i;

    for (i = 0; i < 10; i++) {
        us_video_mode_8c754c04 = reads_by_mode[i].mode;
        demo_next = reads_by_mode[i].demo;
        demo_advance();
        CHECK_STR(read_name, reads_by_mode[i].recording);
    }
    CHECK_INT(reads, 10);
}
#endif

TEST(demo_of_recorded_pads_for_a_character_without_a_recording)
{
    /* no such row; a table changed to one reads nothing */
    demos[1].character = CHARACTER_TIKAL;
    demo_next = 1;
    demo_advance();
    CHECK_INT(reads, 0);
    CHECK_INT(character_set, CHARACTER_TIKAL);
}

/* ---- the menus ------------------------------------------------------------------ */

TEST(menu_begin_ends_any_demo)
{
    demo_playing = TRUE;
    demo_event = 13;
    demo_event_ended = -1;
    recording_on = TRUE;
    recording_kind = RECORDING_PLAY;
    hud_hidden = -1;
    draw_off = TRUE;
    story_event_delay = 50;
    card_reads = 0;
    menu_begin();
    CHECK_INT(demo_playing, FALSE);
    CHECK_INT(demo_event, 0);
    CHECK_INT(demo_event_ended, 0);
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(recording_kind, RECORDING_OFF);
    CHECK_INT(hud_hidden, 0);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(story_event_delay, 0);
    CHECK_INT(stub_calls("heap_init"), 1);
    CHECK_INT(stub_calls("task_init"), 1);
    CHECK_INT(stub_calls("text_style_init"), 1);
    CHECK_INT(stub_calls("download_reset"), 1);
    CHECK_INT(stub_calls("story_disable"), 1);
    CHECK_INT(stub_calls("save_load"), 0);
    CHECK_INT(cover, 0);
    CHECK_INT(covers, 1);
    CHECK_INT(stage_set[0], STAGE_PRACTICE);
    CHECK_INT(stage_set[1], 0);
}

TEST(menu_begin_loads_a_save_that_reads)
{
    static const int results[] = {1, -1, 2};
    int i;

    for (i = 0; i < 3; i++) {
        card_reads = results[i];
        menu_begin();
        CHECK_INT(stub_calls("save_load"), i + 1);
    }
}

/* ---- the mode after a stage ------------------------------------------------------ */

TEST(after_a_pairs_first_demo_its_second_plays)
{
    static const int firsts[] = {0, 2, 4, 6, 8, 10};
    int i;

    for (i = 0; i < 6; i++) {
        recording_kind = RECORDING_PLAY;
        draw_off = FALSE;
        demo_next = firsts[i] + 1;
        group = i & 1 ? STAGE_GROUP_FIELD : STAGE_GROUP_ACTION;
        CHECK_INT(demo_next_mode(),
                  i & 1 ? GAME_MODE_FIELD : GAME_MODE_ACTION);
        CHECK_INT(draw_off, TRUE);
        CHECK_INT(demo_event, DEMO_NO_EVENT);
        CHECK_INT(demo_next, (firsts[i] + 2) % 12);
    }
}

TEST(after_a_pairs_second_the_logo)
{
    static const int nexts[] = {0, 2, 4, 6, 8, 10};
    int i;

    for (i = 0; i < 6; i++) {
        recording_kind = RECORDING_PLAY;
        demo_next = nexts[i];
        logo_mode = LOGO_IDLE;
        CHECK_INT(demo_next_mode(), GAME_MODE_LOGO);
        CHECK_INT(logo_mode, LOGO_SHOW);
        CHECK_INT(demo_next, nexts[i]);
    }
}

TEST(a_first_demo_left_with_start_skips_its_second)
{
    static const struct {
        int next;
        int after;
    } skips[] = {{1, 2}, {3, 4}, {5, 6}, {7, 8}, {9, 10}, {11, 0},
                 {0, 0}, {2, 2}, {10, 10}};
    int i;

    for (i = 0; i < 9; i++) {
        recording_kind = RECORDING_OFF;
        demo_next = skips[i].next;
        CHECK_INT(demo_next_mode(), 0);
        CHECK_INT(demo_next, skips[i].after);
    }
    CHECK_INT(stub_calls("card_init"), 0);
}

TEST(other_recording_kinds_leave_the_demos)
{
    static const int kinds[] = {RECORDING_PLAY + 1, RECORDING_PLAY + 2, 100};
    int i;

    for (i = 0; i < 3; i++) {
        recording_kind = kinds[i];
        demo_next = 1;
        CHECK_INT(demo_next_mode(), 0);
        CHECK_INT(demo_next, 1);
    }
}

TEST(second_of_pair_for_every_index)
{
    int n;

    for (n = -2; n < 14; n++) {
        CHECK_INT(SECOND_OF_PAIR(n), n > 0 && n < 12 && (n & 1));
    }
}

/* ---- a demo's event ------------------------------------------------------------- */

TEST(the_event_task_starts_the_event_and_waits_for_it)
{
    struct task task;

    memset(&task, 0, sizeof task);
    demo_event = 183;
    demo_event_start(&task);
    CHECK(task.step == demo_event_wait);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(event_loaded, 183);
    CHECK_INT(stub_calls("event_start"), 1);
    in_control = TRUE;
    task.step(&task);
    task.step(&task);
    CHECK_PTR(killed, NULL);
    CHECK_INT(demo_event_ended, 0);
    in_control = FALSE;
    task.step(&task);
    CHECK_PTR(killed, &task);
    CHECK_INT(demo_event_ended, -1);
}

TEST(the_tables)
{
    int i;

    for (i = 0; i < 12; i++) {
        CHECK_INT(demos[i].stage, expected_demos[i].stage);
        CHECK_INT(demos[i].act, expected_demos[i].act);
        CHECK_INT(demos[i].character, expected_demos[i].character);
        CHECK_INT(demos[i].event, expected_demos[i].event);
    }
    CHECK_INT(logo_texlist.nbTexture == 6 || logo_texlist.nbTexture == 0, 1);
    CHECK_INT(demo_playing, FALSE);
    CHECK_INT(demo_event, 0);
    CHECK_INT(demo_event_ended, 0);
}
