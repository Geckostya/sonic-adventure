/* src/stage/stage.c: stage_step_action, a frame of an action stage in each
 * of its modes */
#include <stdlib.h>

#include "stage/stage.c"

#include "world.h"

/* runs a frame, and checks what it returned, its calls and its new mode */
#define STEP(result, expected, mode)                                           \
    do {                                                                       \
        CHECK_INT(stage_step_action(), result);                                \
        CHECK_NOTES(expected);                                                 \
        CHECK_INT(stage_mode, mode);                                           \
    } while (0)

static void enter(int mode)
{
    world_setup();
    stage_mode = mode;
}

#ifdef SA_US
#define PAD_OFF "padoff "
/* US runs no step in the frame a fade out ends, and JP does */
#define FADED "out "
#else
#define PAD_OFF ""
#define FADED "out " RUN_ACTION
#endif

/* coming in */

TEST(the_title_card_loads_then_shows)
{
    enter(STAGE_TITLE_CARD);
    covered.color = 0x12345678;
    STEP(0, PAD_OFF "cover card:5 ", STAGE_TITLE_CARD_SHOW);
    CHECK_INT(covered.color, 0);
    STEP(0, "carddraw ", STAGE_TITLE_CARD_SHOW);
    /* the fade's hold on black passes at once */
    draw_off = TRUE;
    card_done = 1;
    fade_ins[0] = fade_ins[1] = -1;
    STEP(0, "carddraw " LOAD BEGIN "fadein mission in in in ", STAGE_FADE_IN);
    CHECK_INT(draw_off, FALSE);
}

TEST(a_card_that_fails_to_load_is_skipped)
{
    enter(STAGE_TITLE_CARD);
    card_loaded = -1;
    STEP(0, PAD_OFF "cover card:5 ", STAGE_ENTER);
}

TEST(a_demo_has_no_title_card)
{
    enter(STAGE_TITLE_CARD);
    demo_playing = TRUE;
    STEP(0, PAD_OFF, STAGE_ENTER);
}

TEST(a_stage_enters_as_the_black_lifts)
{
    enter(STAGE_ENTER);
    draw_off = TRUE;
    fade_ins[0] = fade_ins[1] = -1;
    STEP(0, PAD_OFF "fadein in ", STAGE_ENTER_WAIT);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(made_count, 0);
    STEP(0, "in ", STAGE_ENTER_WAIT);
    STEP(0, "in " LOAD BEGIN "mission ", STAGE_FADE_IN);
}

TEST(an_entry_event_starts_with_its_stage)
{
    enter(STAGE_ENTER_WAIT);
    stage_current = STAGE_CHAOS0;
    stage_step_action();
    CHECK(made_with(event_task_start) != NULL);
    CHECK_INT(stage_mode, STAGE_FADE_IN);

    made_count = 0;
    stage_mode = STAGE_TITLE_CARD_SHOW;
    card_done = 1;
    stage_step_action();
    CHECK(made_with(event_task_start) != NULL);
    CHECK_INT(stage_mode, STAGE_FADE_IN);
}

TEST(an_act_again_starts_without_loading)
{
    enter(STAGE_AGAIN);
    fade_ins[0] = -1;
    STEP(0, PAD_OFF "fadein in ", STAGE_AGAIN_WAIT);
    STEP(0, "in " BEGIN, STAGE_FADE_IN);
}

TEST(play_begins_as_the_fade_ends)
{
    enter(STAGE_FADE_IN);
    pause_enabled = 0;
    STEP(0, "in " RUN_ACTION, STAGE_FADE_IN);
    CHECK_INT(pause_enabled, 0);
    fade_ins[1] = -1;
    STEP(0, "in " RUN_ACTION "padon tstart ", STAGE_PLAY);
    CHECK_INT(pause_enabled, 1);
}

TEST(an_event_holds_the_pads_as_play_begins)
{
    enter(STAGE_FADE_IN);
    pause_enabled = 0;
    fade_ins[0] = fade_ins[1] = -1;
    event_on = TRUE;
    STEP(0, "in " RUN_ACTION, STAGE_PLAY);
    CHECK_INT(pause_enabled, 0);
    /* a recording has no pause */
    event_on = FALSE;
    recording_kind = RECORDING_PLAY;
    stage_mode = STAGE_FADE_IN;
    STEP(0, "in " RUN_ACTION "padon tstart ", STAGE_PLAY);
    CHECK_INT(pause_enabled, 0);
}

TEST(a_wait_ends_with_the_black)
{
    enter(STAGE_WAIT);
    fade_ins[0] = -1;
    STEP(0, "in ", STAGE_WAIT);
    STEP(0, "in ", STAGE_FADE_IN);
}

/* how play ends */

/* play with end, in a stage: the calls after the frame's, and the mode */
static void ends(int end, const char *expected, int mode)
{
    char all[256];

    stage_mode = STAGE_PLAY;
    stage_end_kind = end;
    pause_enabled = 1;
    notes_clear();
    CHECK_INT(stage_step_action(), 0);
    snprintf(all, sizeof(all), RUN_ACTION "%s", expected);
    CHECK_NOTES(all);
    CHECK_INT(stage_mode, mode);
    CHECK_INT(pause_enabled, end == STAGE_END_NONE);
#ifdef SA_US
    /* the restart's fade forgets it, once it stops the act */
    CHECK_INT(stage_end_kind, end == STAGE_END_RESTART ? end : STAGE_END_NONE);
#else
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
#endif
}

#define FADE "fadeout padoff tstop "
#define OVER "overstart padoff tstop "

TEST(play_goes_on)
{
    world_setup();
    ends(STAGE_END_NONE, "", STAGE_PLAY);
}

TEST(a_quit_leads_a_level_back_to_its_field)
{
    static const struct {
        int stage;
        int mode;
    } stages[] = {{STAGE_ACTION_LAST, STAGE_GO_TO_FADE},
                  {STAGE_CART, STAGE_GO_TO_FADE},
                  {STAGE_SUNABOARD, STAGE_GO_TO_FADE},
                  {STAGE_CHAOS0, STAGE_QUIT_FADE},
                  {STAGE_SHOOTING1, STAGE_QUIT_FADE}};
    int i;

    world_setup();
    for (i = 0; i < 5; i++) {
        stage_current = stages[i].stage;
        stage_next = -1;
        ends(STAGE_END_QUIT, FADE, stages[i].mode);
        CHECK_INT(stage_next, stages[i].mode == STAGE_GO_TO_FADE
                                  ? STAGE_STATION_SQUARE
                                  : -1);
    }
    stage_current = STAGE_BEACH;
    demo_playing = TRUE;
    ends(STAGE_END_QUIT, FADE, STAGE_QUIT_FADE);
}

TEST(a_clear_fades_out)
{
    world_setup();
    ends(STAGE_END_CLEAR, FADE, STAGE_CLEAR_FADE);
    CHECK_INT(draw_off, FALSE);
    stage_current = STAGE_CHAOS7;
    ends(STAGE_END_CLEAR, FADE, STAGE_ENDING);
    CHECK_INT(draw_off, TRUE);
}

TEST(a_clear_after_an_event_leaves_at_once)
{
    enter(STAGE_PLAY);
    event_ending = -1;
    stage_end_kind = STAGE_END_CLEAR;
    stage_current = STAGE_CHAOS0;
    STEP(0, RUN_ACTION STOP "cleared:15 ", STAGE_LEAVE);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_CHAOS0], 1);
    CHECK_INT(stage_get_next_stage_act(), STAGE_ACT(STAGE_STATION_SQUARE, 4));
    CHECK_INT(stage_end_kind, STAGE_END_NONE);

    game_mode = GAME_MODE_TRIAL;
    stage_mode = STAGE_PLAY;
    stage_end_kind = STAGE_END_CLEAR;
    STEP(0, RUN_ACTION STOP "cleared:15 ", STAGE_LEAVE);
    CHECK_INT(stage_get_next_stage_act(), STAGE_ACT(STAGE_EGGMOBILE1, 0));
}

TEST(a_miss_ends_the_game_on_the_last_life)
{
    int stage;

    world_setup();
    lives_left = 1;
    ends(STAGE_END_MISS, FADE, STAGE_MISS_FADE);
    lives_left = 0;
    ends(STAGE_END_MISS, OVER, STAGE_GAME_OVER_FADE);
    stage = stage_current;
    stage_current = STAGE_CHAOS0; /* a boss of the story too */
    ends(STAGE_END_MISS, OVER, STAGE_GAME_OVER_FADE);
    stage_current = stage;
    game_mode = GAME_MODE_TRIAL;
    ends(STAGE_END_MISS, FADE, STAGE_MISS_FADE);
    stage_current = STAGE_CHAOS0;
    ends(STAGE_END_MISS, FADE, STAGE_MISS_FADE);
}

TEST(a_way_to_another_act_fades)
{
    world_setup();
    ends(STAGE_END_GO_TO, FADE, STAGE_GO_TO_FADE);
}

TEST(a_restart)
{
    world_setup();
    stage_current = STAGE_CART;
    ends(STAGE_END_RESTART, FADE, STAGE_RESTART_FADE);
    stage_current = STAGE_BEACH;
#ifdef SA_US
    ends(STAGE_END_RESTART, FADE, STAGE_RESTART_FADE);
    lives_left = 0;
    ends(STAGE_END_RESTART, FADE, STAGE_RESTART_FADE);
#else
    lives_left = 1;
    ends(STAGE_END_RESTART, FADE, STAGE_MISS_FADE);
    lives_left = 0;
    ends(STAGE_END_RESTART, OVER, STAGE_GAME_OVER_FADE);
    game_mode = GAME_MODE_TRIAL;
    ends(STAGE_END_RESTART, FADE, STAGE_MISS_FADE);
#endif
}

TEST(a_retry_needs_a_life)
{
    world_setup();
    lives_left = 1;
    ends(STAGE_END_RETRY, FADE, STAGE_RETRY_FADE);
    lives_left = 0;
    ends(STAGE_END_RETRY, OVER, STAGE_GAME_OVER_FADE);
    game_mode = GAME_MODE_TRIAL;
    ends(STAGE_END_RETRY, OVER, STAGE_GAME_OVER_FADE);
}

/* the pads in play */

TEST(start_opens_the_pause_menu)
{
    enter(STAGE_PLAY);
    pads[0].press = PDD_DGT_ST;
    pause_choice = PAUSE_QUIT;
    /* a start that player 0's own pad doesn't hold */
    STEP(0, RUN_ACTION, STAGE_PLAY);
    pad_records[0].on = PDD_DGT_ST;
    pause_enabled = 0;
    STEP(0, RUN_ACTION, STAGE_PLAY);
    pause_enabled = 1;
    event_on = TRUE;
    STEP(0, RUN_ACTION, STAGE_PLAY);
    event_on = FALSE;
    CHECK_INT(pause_choice, PAUSE_QUIT);
    STEP(0, RUN_ACTION "se:3 pausesound mute ", STAGE_PAUSE);
    CHECK_INT(pause_choice, PAUSE_CONTINUE);
}

TEST(start_ends_a_demo)
{
    enter(STAGE_PLAY);
    recording_kind = RECORDING_PLAY;
    pads[0].press = PDD_DGT_ST;
    STEP(0, RUN_ACTION, STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_QUIT);
    CHECK_INT(recording_kind, RECORDING_OFF);
}

TEST(a_demo_ends_with_its_event)
{
    enter(STAGE_PLAY);
    recording_kind = RECORDING_PLAY;
    demo_event_ended = -1;
    demo_event = 0;
    STEP(0, RUN_ACTION STOP, STAGE_QUIT);
    CHECK_INT(recording_kind, RECORDING_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);

    /* with no event of its own, it quits */
    demo_event = -1;
    stage_mode = STAGE_PLAY;
    STEP(0, RUN_ACTION, STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_QUIT);
    CHECK_INT(recording_kind, RECORDING_PLAY);
}

static void chord(Uint32 press, Uint32 on, const char *more, int hidden)
{
    char all[64];

    pads[0].press = press;
    pads[0].on = on;
    notes_clear();
    stage_step_action();
    snprintf(all, sizeof(all), RUN_ACTION "%s", more);
    CHECK_NOTES(all);
    CHECK_INT(hud_hidden, hidden);
    CHECK_INT(stage_mode, STAGE_PLAY);
}

TEST(four_buttons_hide_the_hud)
{
    enter(STAGE_PLAY);
    chord(PDD_DGT_TA, HUD_BUTTONS, "", -1);
    chord(0, HUD_BUTTONS, "", 0);
    chord(PDD_DGT_TA, HUD_BUTTONS & ~PDD_DGT_TY, "", 0);
    chord(PDD_DGT_TY, HUD_BUTTONS | PDD_DGT_KU, "", -1);
    chord(PDD_DGT_KU, HUD_BUTTONS | PDD_DGT_KU, "", 0);
}

TEST(both_triggers_name_a_frame_in_japan)
{
#ifdef SA_US
    const char *named = "";
#else
    const char *named = "nameframe ";
#endif

    enter(STAGE_PLAY);
    chord(PDD_DGT_TL, PDD_DGT_TL | PDD_DGT_TR, named, 0);
    chord(PDD_DGT_TR, PDD_DGT_TL | PDD_DGT_TR, named, 0);
    chord(0, PDD_DGT_TL | PDD_DGT_TR, "", 0);
    chord(PDD_DGT_TL, PDD_DGT_TL, "", 0);
    chord(PDD_DGT_TR, PDD_DGT_TR, "", 0);
}

/* the pause menu's choices */

#define PAUSED "draw hud pause:%d timer "

static void chooses(int choice, const char *expected, int mode)
{
    char all[256];

    stage_mode = STAGE_PAUSE;
    pause_choice = choice;
    pads[0].press = PDD_DGT_ST;
    notes_clear();
    CHECK_INT(stage_step_action(), 0);
    snprintf(all, sizeof(all), PAUSED "se:3 %s", choice, expected);
    CHECK_NOTES(all);
    CHECK_INT(stage_mode, mode);
}

TEST(a_pause_waits_for_start)
{
    enter(STAGE_PAUSE);
    pads[0].press = PDD_DGT_TA;
    STEP(0, "draw hud pause:0 timer ", STAGE_PAUSE);
}

TEST(a_pause_goes_on)
{
    world_setup();
    recording_on = TRUE;
    chooses(PAUSE_CONTINUE, "resume:15 unmute ", STAGE_PLAY);
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

TEST(a_paused_recording_starts_over_at_no_cost)
{
    world_setup();
    recording_kind = RECORDING_RECORD;
    recording_on = TRUE;
    chooses(PAUSE_CONTINUE, "lives:1 resume:15 unmute ", STAGE_PLAY);
    CHECK_INT(recording_on, TRUE);
    CHECK_INT(stage_end_kind, STAGE_END_MISS);
}

TEST(a_pauses_restart)
{
    world_setup();
#ifdef SA_US
    pause_enabled = 1;
    chooses(PAUSE_RESTART, FADE "endsound unmute ", STAGE_PAUSE_RESTART_FADE);
    CHECK_INT(pause_enabled, 0);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    lives_left = 1;
    chooses(PAUSE_RESTART, FADE "endsound unmute ", STAGE_PAUSE_RESTART_FADE);
    stage_current = STAGE_CART;
    chooses(PAUSE_RESTART, FADE "endsound unmute ", STAGE_RESTART_FADE);
#else
    chooses(PAUSE_RESTART, "endsound unmute ", STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_RESTART);
#endif
}

TEST(a_pauses_quit_leads_by_the_stage)
{
    static const struct {
        int stage;
        int act;
        int back; /* to the field, and otherwise to the menus */
    } stages[] = {{STAGE_BEACH, 2, 1},     {STAGE_ACTION_LAST, 0, 1},
                  {STAGE_CART, 0, 1},      {STAGE_CART, 1, 0},
                  {STAGE_SUNABOARD, 1, 1}, {STAGE_CHAOS0, 0, 0},
                  {STAGE_SHOOTING1, 0, 0}};
    int i;

    world_setup();
    for (i = 0; i < 7; i++) {
        stage_current = stages[i].stage;
        act_current = stages[i].act;
        stage_end_kind = STAGE_END_NONE;
        if (stages[i].back) {
            chooses(PAUSE_QUIT, HISTORY "dlreset endsound unmute ", STAGE_PLAY);
            CHECK_INT(stage_end_kind, STAGE_END_GO_TO);
            CHECK_INT(stage_get_next_stage_act(),
                      STAGE_ACT(STAGE_STATION_SQUARE, 3));
        } else {
            chooses(PAUSE_QUIT, HISTORY STOP "endsound unmute ", STAGE_QUIT);
            CHECK_INT(stage_end_kind, STAGE_END_NONE);
        }
    }
    game_mode = GAME_MODE_TRIAL;
    stage_current = STAGE_BEACH;
    chooses(PAUSE_QUIT, HISTORY STOP "endsound unmute ", STAGE_TRIAL_END);
}

/* the fades out */

TEST(a_clear_goes_on_to_its_exit)
{
    enter(STAGE_CLEAR_FADE);
    stage_end_kind = STAGE_END_QUIT;
    STEP(0, "out " RUN_ACTION, STAGE_CLEAR_FADE);
    fade_outs[1] = -1;
    STEP(0, "out " RUN_ACTION HISTORY STOP "cleared:1 update ", STAGE_LEAVE);
    CHECK_INT(stage_get_next_stage_act(), STAGE_ACT(STAGE_STATION_SQUARE, 4));
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

TEST(the_carts_later_acts_go_to_the_menus)
{
    int act;

    for (act = 0; act < 2; act++) {
        enter(STAGE_CLEAR_FADE);
        fade_out_next = 0;
        fade_outs[0] = -1;
        stage_current = STAGE_CART;
        act_current = act;
        STEP(0, "out " RUN_ACTION HISTORY STOP "cleared:35 update ",
             act == 0 ? STAGE_LEAVE : STAGE_QUIT);
    }
    enter(STAGE_CLEAR_FADE);
    fade_out_next = 0;
    act_current = 1;
    STEP(0, "out " RUN_ACTION HISTORY STOP "cleared:1 update ", STAGE_LEAVE);
}

TEST(a_boss_trial_goes_on_to_the_next_boss)
{
    enter(STAGE_CLEAR_FADE);
    game_mode = GAME_MODE_TRIAL;
    stage_current = STAGE_CHAOS6;
    fade_outs[0] = fade_outs[1] = -1;
    STEP(0, "out " RUN_ACTION HISTORY STOP "cleared:18 update ", STAGE_LEAVE);
    CHECK_INT(stage_next, STAGE_EGGMOBILE3);
    stage_mode = STAGE_CLEAR_FADE;
    stage_current = STAGE_EGGMOBILE3;
    STEP(0, "out " RUN_ACTION HISTORY STOP "cleared:22 update ",
         STAGE_TRIAL_END);
}

static void misses(int fade, const char *expected, int mode)
{
    char all[256];

    stage_mode = fade;
    fade_outs[fade_out_next & 7] = -1;
    stage_retries = 2;
    notes_clear();
    CHECK_INT(stage_step_action(), 0);
#ifdef SA_US
    snprintf(all, sizeof(all), "%s" STOP "%s",
             fade == STAGE_PAUSE_RESTART_FADE ? "out out " : "out ", expected);
#else
    snprintf(all, sizeof(all), "out " RUN_ACTION STOP "%s", expected);
#endif
    CHECK_NOTES(all);
    CHECK_INT(stage_mode, mode);
    CHECK_INT(stage_retries, 3);
}

static void check_misses(int fade)
{
    world_setup();
    misses(fade, "lives:-1 rings ", STAGE_AGAIN);
    game_mode = GAME_MODE_TRIAL;
    misses(fade, "lives:-1 rings ", STAGE_AGAIN);
    lives_left = 0;
    misses(fade, "rings ", STAGE_TRIAL_END);
    /* a boss trial takes no lives */
    stage_current = STAGE_CHAOS0;
    misses(fade, "rings ", STAGE_AGAIN);
    stage_current = STAGE_BOSS_LAST;
    misses(fade, "rings ", STAGE_AGAIN);
    stage_current = STAGE_ACTION_LAST;
    misses(fade, "rings ", STAGE_TRIAL_END);
    stage_current = STAGE_CART;
    misses(fade, "rings ", STAGE_TRIAL_END);
}

TEST(a_miss_takes_a_life)
{
    check_misses(STAGE_MISS_FADE);
    enter(STAGE_MISS_FADE);
    memset(fade_outs, 0, sizeof(fade_outs));
    STEP(0, "out " RUN_ACTION, STAGE_MISS_FADE);
}

#ifdef SA_US
TEST(a_pauses_restart_fades_twice_as_fast)
{
    check_misses(STAGE_PAUSE_RESTART_FADE);
    enter(STAGE_PAUSE_RESTART_FADE);
    memset(fade_outs, 0, sizeof(fade_outs));
    STEP(0, "out out " RUN_STILL, STAGE_PAUSE_RESTART_FADE);
    /* either of its steps may end it */
    fade_out_next = 0;
    fade_outs[1] = -1;
    STEP(0, "out out " STOP "lives:-1 rings ", STAGE_AGAIN);
}

TEST(a_pauses_restart_on_the_last_life_ends_the_game)
{
    world_setup();
    lives_left = 0;
    /* with no lives the menu has no restart, so it only turns the choice */
    stage_mode = STAGE_PAUSE;
    pause_choice = PAUSE_RESTART;
    pads[0].press = PDD_DGT_ST;
    STEP(0, "draw hud pausequit:1 timer se:3 " OVER "endsound unmute ",
         STAGE_GAME_OVER_FADE);
    game_mode = GAME_MODE_TRIAL;
    stage_mode = STAGE_PAUSE;
    STEP(0, "draw hud pausequit:1 timer se:3 " FADE "endsound unmute ",
         STAGE_PAUSE_RESTART_FADE);
}
#endif

static int count_made(void (*step)(struct task *task))
{
    int count = 0;
    int i;

    for (i = 0; i < made_count; i++) {
        count += made[i].step == step;
    }
    return count;
}

TEST(a_retry_starts_over_in_place)
{
    enter(STAGE_RETRY_FADE);
    detail = 0;
    stage_retries = 1;
    STEP(0, "out " RUN_ACTION, STAGE_RETRY_FADE);
    fade_outs[1] = -1;
    fade_ins[0] = -1;
    STEP(0,
         FADED STOP "lives:-1 destroy tstop heap rings " BEGIN "fadein in in ",
         STAGE_FADE_IN);
    CHECK_INT(stage_retries, 2);
    check_made(placement_manager_step, TASK_WORK, TASK_LEVEL_FIRST);
    /* the retry makes the stage's task and its sky, and so does its start of
     * play: both run twice */
    CHECK_INT(count_made(beach_step), 2);
    CHECK_INT(count_made(beach_sky_step), 2);
}

static void retries(int character, const char *more)
{
    enter(STAGE_RETRY_FADE);
    character_current = character;
    stage_current = STAGE_ICECAP;
    game_mode = GAME_MODE_TRIAL;
    made_count = 0;
    fade_outs[fade_out_next & 7] = -1;
    stage_step_action();
    CHECK(strstr(notes, more) != NULL);
    CHECK_INT(stage_mode, STAGE_TRIAL_END);
}

TEST(a_retry_readies_the_hunts)
{
    retries(CHARACTER_KNUCKLES, "destroy tstop pieces heap ");
    retries(CHARACTER_BIG, "destroy tstop fishing heap ");
    retries(CHARACTER_TAILS, "destroy tstop heap ");
}

TEST(the_game_over_fades)
{
    enter(STAGE_GAME_OVER_FADE);
    continue_choice = 1;
    STEP(0, "over:1 " RUN_ACTION, STAGE_GAME_OVER_FADE);
    over_result = -1;
    STEP(0, "over:1 " RUN_ACTION STOP "rings ", STAGE_GAME_OVER);
}

TEST(a_restarts_fade)
{
    enter(STAGE_RESTART_FADE);
    stage_retries = 2;
#ifdef SA_US
    STEP(0, "out " RUN_STILL, STAGE_RESTART_FADE);
#else
    STEP(0, "out " RUN_ACTION, STAGE_RESTART_FADE);
#endif
    fade_outs[1] = fade_outs[2] = fade_outs[3] = -1;
    casino_rings_deposited = 7;
    STEP(0, FADED STOP "lives:-1 rings ", STAGE_AGAIN);
    CHECK_INT(stage_retries, 3);
    CHECK_INT(casino_rings_deposited, 7);
    /* the cart's costs nothing */
    stage_mode = STAGE_RESTART_FADE;
    stage_current = STAGE_CART;
    STEP(0, FADED STOP "rings ", STAGE_AGAIN);
    CHECK_INT(stage_retries, 3);
    stage_mode = STAGE_RESTART_FADE;
    stage_current = STAGE_CASINO;
    STEP(0, FADED STOP "lives:-1 rings ", STAGE_AGAIN);
    CHECK_INT(casino_rings_deposited, 0);
}

TEST(a_way_goes_to_another_act)
{
    enter(STAGE_GO_TO_FADE);
    act_current = 2;
    stage_end_kind = STAGE_END_GO_TO;
    stage_set_next_stage_act(STAGE_BEACH, 0);
    STEP(0, "out " RUN_ACTION, STAGE_GO_TO_FADE);
    fade_outs[1] = fade_outs[2] = -1;
    fade_ins[0] = -1;
    PLAYER_VARS(&player)->character = CHARACTER_SONIC;
    STEP(0,
         FADED "nostream world-2 placements-2 camera-2 place:0:-9:16:4 "
               "keep:-9:6000 mode:0:24 fadein in in ",
         STAGE_FADE_IN);
    CHECK_INT(act_current, 0);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    CHECK_INT(stage_previous, STAGE_STATION_SQUARE);

    stage_mode = STAGE_GO_TO_FADE;
    stage_set_next_stage_act(STAGE_PAST, 1);
    STEP(0, FADED "nostream " STOP, STAGE_LEAVE);
}

TEST(a_quits_fade)
{
    enter(STAGE_QUIT_FADE);
    STEP(0, "out " RUN_ACTION, STAGE_QUIT_FADE);
    fade_outs[1] = fade_outs[2] = -1;
    STEP(0, "out " RUN_ACTION STOP, STAGE_GAME_OVER);
    stage_mode = STAGE_QUIT_FADE;
    demo_playing = TRUE;
    STEP(0, "out " RUN_ACTION STOP, STAGE_QUIT);
}

/* leaving */

TEST(the_last_boss_ends_the_story)
{
    static struct story_record record;

    enter(STAGE_ENDING);
    stage_current = STAGE_CHAOS7;
    STEP(STAGE_STEP_STAFF_ROLL, STOP UNLOAD, STAGE_TITLE_CARD);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_CHAOS7], 1);
    player_record = &record;
    record.section = 6;
    stage_mode = STAGE_ENDING;
    STEP(STAGE_STEP_STAFF_ROLL, STOP UNLOAD "flag:78 write ", STAGE_TITLE_CARD);
    CHECK_INT(record.section, -1);
}

static void goes(int from, int to, int result, int mode)
{
    stage_current = from;
    stage_next = STAGE_OF(to);
    act_next = to & 0xff;
    stage_mode = STAGE_LEAVE;
    CHECK_INT(stage_step_action(), result);
    CHECK_INT(stage_mode, mode);
    CHECK_INT(stage_get_stage_act(), to);
    CHECK_INT(stage_previous, from);
}

TEST(only_some_ways_show_a_title_card)
{
    world_setup();
    goes(STAGE_BEACH, STAGE_ACT(STAGE_WINDY, 0), STAGE_GROUP_ACTION,
         STAGE_TITLE_CARD);
    CHECK_NOTES(UNLOAD);
    goes(STAGE_ACTION_LAST, STAGE_ACT(STAGE_STATION_SQUARE, 0),
         STAGE_GROUP_FIELD, STAGE_TITLE_CARD);
    goes(STAGE_BOSS_LAST + 1, STAGE_ACT(STAGE_WINDY, 0), STAGE_GROUP_ACTION,
         STAGE_TITLE_CARD);
    goes(STAGE_PAST, STAGE_ACT(STAGE_WINDY, 0), STAGE_GROUP_ACTION,
         STAGE_ENTER);
    goes(STAGE_CHAOS0, STAGE_ACT(STAGE_STATION_SQUARE, 0), STAGE_GROUP_FIELD,
         STAGE_ENTER);
    goes(STAGE_BOSS_LAST, STAGE_ACT(STAGE_STATION_SQUARE, 0), STAGE_GROUP_FIELD,
         STAGE_ENTER);
    /* the base has none */
    goes(STAGE_FINAL, STAGE_ACT(STAGE_MYSTIC_RUINS, 3), STAGE_GROUP_FIELD,
         STAGE_ENTER);
    goes(STAGE_FINAL, STAGE_ACT(STAGE_MYSTIC_RUINS, 2), STAGE_GROUP_FIELD,
         STAGE_TITLE_CARD);
    goes(STAGE_FINAL, STAGE_ACT(STAGE_PAST, 3), STAGE_GROUP_FIELD,
         STAGE_TITLE_CARD);
}

TEST(a_movie_comes_before_the_next_stage)
{
    enter(STAGE_LEAVE);
    movie_request = MOVIE_SA6;
    STEP(STAGE_GROUP_ACTION, UNLOAD "movie:6 ", STAGE_ENTER);
    movie_result = -1;
    stage_mode = STAGE_LEAVE;
    stage_end_kind = STAGE_END_MISS;
    STEP(STAGE_STEP_RESET, UNLOAD "movie:6 ", STAGE_TITLE_CARD);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

/* the continue screen */

#define TIMED_OUT "killsound destroy overend "

TEST(a_game_over_offers_to_go_on)
{
    char all[256];

    enter(STAGE_GAME_OVER);
    continue_choice = 1;
    frame_step = 3;
    snprintf(all, sizeof(all),
             UNLOAD "hudreset heap " HISTORY
                    "vmu:3 resetstream interlude:%d over:0 step ",
             MUSIC_CONTINUE);
    STEP(0, all, STAGE_CONTINUE);
    CHECK_INT(continue_timer, 1199);
    CHECK_INT(frame_step, 0);
}

TEST(going_on_starts_from_the_act_first_loaded)
{
    enter(STAGE_CONTINUE);
    continue_timer = 100;
    stage_loaded = STAGE_WINDY;
    act_loaded = 1;
    pad_press_repeat[0] = PDD_DGT_TA;
    STEP(0, TIMED_OUT, STAGE_TITLE_CARD);
    CHECK_INT(stage_get_stage_act(), STAGE_ACT(STAGE_WINDY, 1));

    stage_mode = STAGE_CONTINUE;
    continue_choice = 1;
    stage_current = STAGE_BEACH;
    STEP(STAGE_STEP_QUIT, TIMED_OUT, STAGE_TITLE_CARD);
    CHECK_INT(stage_current, STAGE_BEACH);
}

TEST(the_continue_screens_choice_turns)
{
    static const Uint32 turns[] = {PDD_DGT_TL, PDD_DGT_TR, PDD_DGT_KR,
                                   PDD_DGT_KL};
    int i;

    enter(STAGE_CONTINUE);
    continue_timer = 100;
    for (i = 0; i < 4; i++) {
        pad_press_repeat[0] = turns[i];
        STEP(0, i % 2 ? "over:0 step " : "over:1 step ", STAGE_CONTINUE);
    }
    pad_press_repeat[0] = PDD_DGT_KU;
    STEP(0, "over:0 step ", STAGE_CONTINUE);
    CHECK_INT(continue_timer, 95);
}

TEST(the_continue_screen_runs_out)
{
    enter(STAGE_CONTINUE);
    continue_timer = 1;
    STEP(0, "over:0 step ", STAGE_CONTINUE);
    STEP(STAGE_STEP_QUIT, TIMED_OUT, STAGE_TITLE_CARD);
}

TEST(the_other_ends)
{
    enter(STAGE_QUIT);
    continue_choice = 1;
    STEP(STAGE_STEP_QUIT, UNLOAD, STAGE_TITLE_CARD);
    CHECK_INT(continue_choice, 0);
    stage_mode = STAGE_TRIAL_END;
    STEP(STAGE_STEP_QUIT, UNLOAD, STAGE_TITLE_CARD);
    stage_mode = 99;
    STEP(0, "", STAGE_LEAVE);
}

#ifndef SA_US
TEST(coming_soon_waits_then_quits)
{
    enter(STAGE_COMING_SOON);
    STEP(0, "soon ", STAGE_COMING_SOON);
    soon_done = -1;
    stage_set_next_stage_act(STAGE_WINDY, 2);
    STEP(STAGE_STEP_QUIT, "soon destroy ", STAGE_TITLE_CARD);
    CHECK_INT(stage_get_stage_act(), STAGE_ACT(STAGE_WINDY, 2));
}

static void lose_the_card(void)
{
    stage_mode = STAGE_CARD_ERROR;
}

TEST(a_card_error_pauses_play)
{
    enter(STAGE_PLAY);
    pause_choice = PAUSE_QUIT;
    stage_end_kind = STAGE_END_MISS;
    on_step = lose_the_card;
    STEP(0, RUN_ACTION "se:3 pausesound mute ", STAGE_CARD_ERROR);
    CHECK_INT(pause_choice, PAUSE_CONTINUE);
    CHECK_INT(stage_end_kind, STAGE_END_MISS);
    play_time = 1;
    STEP(0, "draw hud pausebare 14,15:text5 17,17:text6 timer ",
         STAGE_CARD_ERROR);
}
#endif

/* the pads' quit */

static void quits(int mode, const char *expected)
{
    enter(mode);
    quit_now = TRUE;
    fade_in_next = fade_out_next = 0;
    fade_ins[0] = -1;
    continue_timer = 100;
    made_count = 0;
    on_step = NULL;
    stage_end_kind = STAGE_END_NONE;
    pads[0].press = 0;
    CHECK_INT(stage_step_action(), STAGE_STEP_RESET);
    CHECK_NOTES(expected);
    CHECK_INT(stage_mode, STAGE_TITLE_CARD);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

/* the frame's steps scan the quit again, so keep it held */
static void hold_quit(void)
{
    int i;

    scan_scripted = 1;
    for (i = 0; i < 8; i++) {
        scan_quit[i] = TRUE;
    }
}

TEST(a_quit_from_the_pads_stops_what_runs)
{
    hold_quit();
    quits(STAGE_AGAIN_WAIT, "in " STOP UNLOAD);
    quits(STAGE_FADE_IN, "in " RUN_ACTION "padon tstart " STOP UNLOAD);
    quits(STAGE_PLAY, RUN_ACTION STOP UNLOAD);
    quits(STAGE_PAUSE, "draw hud pause:0 timer " STOP UNLOAD);
    quits(STAGE_CLEAR_FADE, "out " RUN_ACTION STOP UNLOAD);
    quits(STAGE_MISS_FADE, "out " RUN_ACTION STOP UNLOAD);
    quits(STAGE_GO_TO_FADE, "out " RUN_ACTION STOP UNLOAD);
    quits(STAGE_QUIT_FADE, "out " RUN_ACTION STOP UNLOAD);
#ifdef SA_US
    quits(STAGE_PAUSE_RESTART_FADE, "out out " RUN_STILL STOP UNLOAD);
#endif
    quits(STAGE_GAME_OVER_FADE, "over:0 " RUN_ACTION STOP UNLOAD);
    quits(STAGE_CONTINUE, "over:0 step overend ");
    /* an unknown mode has become STAGE_LEAVE */
    quits(99, UNLOAD);
    /* nothing runs yet */
    quits(STAGE_ENTER_WAIT, "in ");
}

TEST(a_quit_as_the_act_ends_unloads_it_only)
{
    hold_quit();
    enter(STAGE_QUIT_FADE);
    quit_now = TRUE;
    fade_outs[0] = -1;
    demo_playing = TRUE;
    CHECK_INT(stage_step_action(), STAGE_STEP_RESET);
    CHECK_NOTES("out " RUN_ACTION STOP UNLOAD);
    demo_playing = FALSE;
    fade_out_next = 0;
    stage_mode = STAGE_QUIT_FADE;
    CHECK_INT(stage_step_action(), STAGE_STEP_RESET);
    CHECK_NOTES("out " RUN_ACTION STOP UNLOAD);
    fade_out_next = 0;
    stage_mode = STAGE_MISS_FADE;
    CHECK_INT(stage_step_action(), STAGE_STEP_RESET);
    CHECK(strstr(notes, "rings " STOP UNLOAD) != NULL);
}
