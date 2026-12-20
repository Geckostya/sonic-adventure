/* frame pacing, src/system/frame.c: the vsyncs and steps of a frame, the
 * order of a frame's ending, a dropped frame, the waits between steps, and
 * the vsync callback that runs each act's fog hook at a frame's last vsync,
 * in the US release only in play */
#include "check.h"

#include <string.h>

#include "system/frame.c"
#ifndef SA_US
#include "main.h"
#endif

/* ---- collaborators: each records its turn ------------------------------- */

static char calls[512];

static void called(const char *name)
{
    strcat(calls, name);
    strcat(calls, " ");
}

static void (*vsync_function)(void);
static Uint32 timer_count = 1000;
static Uint32 frame_end_wait;
static int frame_end_late = -1;
static int frame_end_countdown;
static int hold;
static Uint16 stage_act;
static Uint32 fog_colors[4];
static const Float *fog_tables[4];
static int fog_colors_set;
static int fog_tables_set;

Bool draw_off;
int frame_split;
Bool demo_playing;
#ifdef SA_US
enum game_mode game_mode = GAME_MODE_ACTION;
#endif
Uint32 windy_fog_shown = 0x11223344;
NJS_FOG_TABLE windy_fog_table;
Uint32 sky_deck_fog_color = 0x55667788;
NJS_FOG_TABLE sky_deck_fog_table;
Uint32 ruin_fog_color = 0x99aabbcc;
NJS_FOG_TABLE ruin_fog;
NJS_FOG_TABLE jungle_fog_table;
Uint32 jungle_fog_shown = 0xddeeff00;

void njSetVSyncFunction(void (*func)(void))
{
    called("vsync_fn");
    vsync_function = func;
}

void bitmap_clear_queue(void)
{
    called("bitmap_clear");
}

void bitmap_flush_queue(void)
{
    called("bitmap_flush");
}

Uint32 syTmrGetCount(void)
{
    called("timer");
    return timer_count++;
}

void frame_end(Uint32 wait, int late)
{
    called("frame_end");
    frame_end_wait = wait;
    frame_end_late = late;
    frame_end_countdown = frame_countdown;
}

int present_hold(void)
{
    called("hold");
    return hold;
}

void kmResetPointer(void)
{
    called("reset");
}

KMSTATUS kmRender(void)
{
    called("render");
    return KMSTATUS_SUCCESS;
}

KMSTATUS kmFlipFrameBuffer(void)
{
    called("flip");
    return KMSTATUS_SUCCESS;
}

void pdExecPeripheralServer(void)
{
    called("pads");
}

void overlay_pad(void)
{
    called("overlay_pad");
}

void sound_send_queue(void)
{
    called("sound_queue");
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

SDE_ERR sdSysServer(void)
{
    called("sound_server");
    return 0;
}

void buExecServer(void)
{
    called("cards");
}

void loader_poll_drive(void)
{
    called("drive");
}

void njSetFogColor(Uint32 c)
{
    called("fog_color");
    fog_colors[fog_colors_set++ & 3] = c;
}

void njSetFogTable(NJS_FOG_TABLE fog)
{
    called("fog_table");
    fog_tables[fog_tables_set++ & 3] = fog;
}

/* ---- frame_pacing_init and frame_set_interval -------------------------- */

TEST(pacing_init_sets_the_frame_and_installs_the_callback)
{
    frame_step = 5;
    frame_pacing_init(2, 3);
    CHECK_INT(frame_interval, 2);
    CHECK_INT(frame_countdown, 2);
    CHECK_INT(frame_step_count, 3);
    CHECK_INT(frame_step, 0);
    CHECK(vsync_function == frame_vsync);
    CHECK_STR(calls, "vsync_fn bitmap_clear ");
}

TEST(set_interval_starts_a_frame_and_leaves_the_steps)
{
    frame_pacing_init(2, 3);
    frame_step = 1;
    frame_countdown = -4;
    frame_set_interval(1);
    CHECK_INT(frame_interval, 1);
    CHECK_INT(frame_countdown, 1);
    CHECK_INT(frame_step_count, 3);
    CHECK_INT(frame_step, 1);
}

/* ---- frame_wait --------------------------------------------------------- */

TEST(wait_renders_and_flips_in_order)
{
    frame_interval = 2;
    frame_countdown = 0;
    _nj_vsync_count_ = 7;
    _nj_calc_vertex_ = 1;
    _nj_calc_polygon_ = 2;
    _nj_draw_polygon_ = 3;
    frame_wait();
    CHECK_STR(calls, "timer frame_end hold bitmap_flush timer render flip "
                     "pads overlay_pad timer ");
    CHECK_INT(frame_countdown, 2);
    CHECK_INT(_nj_vsync_count_, 8);
    CHECK_INT(_nj_calc_vertex_, 0);
    CHECK_INT(_nj_calc_polygon_, 0);
    CHECK_INT(_nj_draw_polygon_, 0);
    /* the timer's reads: the wait's start, before render, and the end */
    CHECK_INT(frame_end_wait, 1000);
    CHECK_INT(_nj_wait_vsync_in_, 1001);
    CHECK_INT(_nj_wait_vsync_out_, 1002);
}

TEST(wait_measures_how_late_the_frame_is)
{
    frame_interval = 2;
    frame_countdown = 0;
    frame_wait();
    CHECK_INT(frame_end_late, 0);
    /* the countdown is reset before frame_end */
    CHECK_INT(frame_end_countdown, 2);
    frame_countdown = -3;
    frame_wait();
    CHECK_INT(frame_end_late, 3);
    frame_countdown = -1;
    frame_wait();
    CHECK_INT(frame_end_late, 1);
}

TEST(wait_with_draw_off_drops_the_frame)
{
    frame_countdown = 0;
    draw_off = TRUE;
    _nj_vsync_count_ = 7;
    frame_wait();
    CHECK_STR(calls, "timer frame_end reset pads overlay_pad timer ");
    CHECK_INT(_nj_vsync_count_, 7);
}

TEST(wait_holding_a_split_frame_drops_its_second_picture)
{
    frame_countdown = 0;
    hold = 1;
    frame_wait();
    CHECK_STR(calls, "timer frame_end hold reset pads overlay_pad timer ");
}

TEST(wait_with_draw_off_not_quite_true_draws)
{
    /* draw_off is compared with TRUE: another nonzero value draws */
    frame_countdown = 0;
    draw_off = 2;
    frame_wait();
    CHECK(strstr(calls, "render flip") != NULL);
}

TEST(wait_at_interval_0_starts_frames_at_0)
{
    frame_interval = 0;
    frame_countdown = 0;
    frame_wait();
    CHECK_INT(frame_countdown, 0);
    frame_wait();
    CHECK_INT(frame_end_late, 0);
}

/* ---- frame_wait_step ---------------------------------------------------- */

TEST(wait_step_serves_the_pads_and_the_sound)
{
    frame_countdown = 1;
    frame_wait_step(1);
    CHECK_STR(calls, "pads overlay_pad sound_queue ");
    frame_countdown = -5;
    frame_wait_step(0);
    CHECK_INT(frame_countdown, -5);
}

/* ---- frame_vsync -------------------------------------------------------- */

TEST(vsync_counts_down_and_serves_the_cards_and_drive)
{
    frame_interval = 2;
    frame_countdown = 2;
    stage_act = STAGE_ACT(STAGE_WINDY, 1);
    frame_vsync();
    CHECK_INT(frame_countdown, 1);
    CHECK_STR(calls, "cards drive ");
}

TEST(vsync_at_the_frames_last_runs_the_hook_and_the_sound_server)
{
    frame_interval = 2;
    frame_countdown = 1;
    stage_act = STAGE_ACT(STAGE_SKY_DECK, 2);
    frame_vsync();
    CHECK_INT(frame_countdown, 0);
    CHECK_STR(calls, "fog_color fog_table sound_server cards drive ");
    CHECK_INT(fog_colors[0], 0x55667788);
    CHECK_PTR(fog_tables[0], sky_deck_fog_table);
    /* a late frame's vsyncs past 0 run nothing */
    calls[0] = '\0';
    frame_vsync();
    CHECK_INT(frame_countdown, -1);
    CHECK_STR(calls, "cards drive ");
}

TEST(vsync_at_interval_0_or_split_runs_the_hook_every_vsync)
{
    stage_act = STAGE_ACT(STAGE_RUIN, 1);
    frame_interval = 0;
    frame_countdown = 0;
    frame_vsync();
    frame_vsync();
    CHECK_INT(fog_colors_set, 2);
    CHECK_INT(fog_colors[0], 0x99aabbcc);
    CHECK_PTR(fog_tables[1], ruin_fog);
    frame_interval = 2;
    frame_countdown = 5;
    frame_split = 1;
    frame_vsync();
    CHECK_INT(fog_colors_set, 3);
}

TEST(vsync_each_hooked_act)
{
    static const struct {
        Uint16 stage_act;
        Uint32 color;
        const Float *table;
        const char *order;
    } hooks[] = {
        {STAGE_ACT(STAGE_WINDY, 0), 0x11223344, windy_fog_table,
         "fog_color fog_table "},
        {STAGE_ACT(STAGE_SKY_DECK, 0), 0x55667788, sky_deck_fog_table,
         "fog_color fog_table "},
        {STAGE_ACT(STAGE_SKY_DECK, 1), 0x55667788, sky_deck_fog_table,
         "fog_color fog_table "},
        {STAGE_ACT(STAGE_RUIN, 1), 0x99aabbcc, ruin_fog,
         "fog_color fog_table "},
        /* the Mystic Ruins' jungle sets its table first */
        {STAGE_ACT(STAGE_MYSTIC_RUINS, 2), 0xddeeff00, jungle_fog_table,
         "fog_table fog_color "},
    };
    int i;

    for (i = 0; i < (int)(sizeof hooks / sizeof hooks[0]); i++) {
        char expected[128];

        calls[0] = '\0';
        fog_colors_set = fog_tables_set = 0;
        stage_act = hooks[i].stage_act;
        frame_countdown = 1;
        frame_vsync();
        CHECK_INT(fog_colors[0], hooks[i].color);
        CHECK_PTR(fog_tables[0], hooks[i].table);
        strcpy(expected, hooks[i].order);
        strcat(expected, "sound_server cards drive ");
        CHECK_STR(calls, expected);
    }
}

TEST(vsync_acts_without_a_hook_run_idle)
{
    static const Uint16 idle_acts[] = {
        STAGE_ACT(0, 0),           STAGE_ACT(STAGE_WINDY, 1),
        STAGE_ACT(STAGE_WINDY, 4), STAGE_ACT(STAGE_SKY_DECK, 3),
        STAGE_ACT(STAGE_RUIN, 0),  STAGE_ACT(STAGE_RUIN, 2),
        STAGE_ACT(STAGE_MYSTIC_RUINS, 1),
        STAGE_ACT(STAGE_MYSTIC_RUINS, 3),
        STAGE_ACT(STAGE_COUNT, 5),
    };
    int i;

    for (i = 0; i < (int)(sizeof idle_acts / sizeof idle_acts[0]); i++) {
        calls[0] = '\0';
        stage_act = idle_acts[i];
        frame_countdown = 1;
        frame_vsync();
        CHECK_STR(calls, "sound_server cards drive ");
    }
}

TEST(vsync_hook_table_is_full)
{
    /* every stage row's acts the table names run a hook, act_idle or a
     * fog's; none is null */
    int stage;
    int act;
    int hooks = 0;

    for (stage = 0; stage < STAGE_ROWS; stage++) {
        for (act = 0; act < 5; act++) {
            CHECK(act_hooks[stage][act] != NULL);
            if (act_hooks[stage][act] != act_idle) {
                hooks++;
            }
        }
    }
    CHECK_INT(hooks, 6);
}

TEST(windy_fog_during_a_demo_only_when_white)
{
    stage_act = STAGE_ACT(STAGE_WINDY, 0);
    demo_playing = TRUE;
    frame_countdown = 1;
    frame_vsync();
    CHECK_STR(calls, "sound_server cards drive ");
    windy_fog_shown = 0xffffffff;
    frame_countdown = 1;
    frame_vsync();
    CHECK_INT(fog_colors[0], 0xffffffff);
    CHECK_PTR(fog_tables[0], windy_fog_table);
}

TEST(vsync_hook_by_game_mode)
{
    static const struct {
        int mode;
        Bool runs;
    } modes[] = {
        {GAME_MODE_TITLE, FALSE},  {GAME_MODE_ACTION, TRUE},
        {GAME_MODE_FIELD, TRUE},   {GAME_MODE_MOVIE, FALSE},
        {GAME_MODE_TRIAL, TRUE},   {GAME_MODE_MENU, FALSE},
    };
    int i;

    stage_act = STAGE_ACT(STAGE_SKY_DECK, 0);
    for (i = 0; i < (int)(sizeof modes / sizeof modes[0]); i++) {
        fog_colors_set = 0;
#ifdef SA_US
        game_mode = (enum game_mode)modes[i].mode;
#endif
        frame_countdown = 1;
        frame_vsync();
#ifdef SA_US
        CHECK_INT(fog_colors_set, modes[i].runs ? 1 : 0);
#else
        /* the reference runs the hook in every mode */
        CHECK_INT(fog_colors_set, 1);
#endif
    }
}

TEST(stubs_return_at_once)
{
    fun_8c054be0();
    fun_8c054be4();
    act_idle();
    CHECK_STR(calls, "");
}
