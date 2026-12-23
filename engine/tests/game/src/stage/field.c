/* src/stage/stage.c: stage_step_field, a frame of an adventure field or a
 * Chao stage in each of its modes */
#include <stdlib.h>

#include "stage/stage.c"

#include "world.h"

#define STEP(result, expected, mode)                                           \
    do {                                                                       \
        CHECK_INT(stage_step_field(), result);                                 \
        CHECK_NOTES(expected);                                                 \
        CHECK_INT(stage_mode, mode);                                           \
    } while (0)

/* Sonic in the mystic ruins' second act, whose return point Station Square
 * is */
static void enter(int mode)
{
    world_setup();
    stage_current = STAGE_MYSTIC_RUINS;
    act_current = 1;
    stage_mode = mode;
}

#ifdef SA_US
#define FADED "out "
#define FADED_STORY "out storystep "
#else
#define FADED "out " RUN_FIELD
#define FADED_STORY "out storystep " RUN_FIELD
#endif

/* coming in */

TEST(a_field_shows_its_title_card)
{
    enter(STAGE_TITLE_CARD);
    covered.color = 0x12345678;
    STEP(0, "cover card:5 ", STAGE_TITLE_CARD_SHOW);
    CHECK_INT(covered.color, 0);
    STEP(0, "carddraw ", STAGE_TITLE_CARD_SHOW);
    draw_off = TRUE;
    card_done = 1;
    fade_ins[0] = -1;
    STEP(0,
         "carddraw " LOAD_FIELD "storyact " BEGIN_FIELD "fadein mission in in ",
         STAGE_FADE_IN);
    CHECK_INT(draw_off, FALSE);
    stage_mode = STAGE_TITLE_CARD;
    card_loaded = -1;
    STEP(0, "cover card:5 ", STAGE_ENTER);
}

static void card(int character, int stage, int act, int shown)
{
    character_current = character;
    stage_current = stage;
    act_current = act;
    stage_mode = STAGE_TITLE_CARD;
    if (shown) {
        STEP(0, "cover card:5 ", STAGE_TITLE_CARD_SHOW);
    } else {
        STEP(0, "", STAGE_ENTER);
    }
}

TEST(some_fields_have_no_title_card)
{
    world_setup();
    card(CHARACTER_SONIC, STAGE_PAST, 0, 0);
    card(CHARACTER_SONIC, STAGE_MYSTIC_RUINS, 2, 1);
    card(CHARACTER_SONIC, STAGE_MYSTIC_RUINS, 3, 0);
    card(CHARACTER_SONIC, STAGE_STATION_SQUARE, 3, 1);
    card(CHARACTER_KNUCKLES, STAGE_STATION_SQUARE, 0, 0);
    events_seen[events_seen_count++] = 128;
    card(CHARACTER_KNUCKLES, STAGE_STATION_SQUARE, 0, 1);
    demo_playing = TRUE;
    card(CHARACTER_SONIC, STAGE_STATION_SQUARE, 3, 0);
}

TEST(a_field_enters_once_the_save_is_written)
{
    enter(STAGE_ENTER);
    draw_off = TRUE;
    card_saving = 1;
    STEP(0, "fadein ", STAGE_ENTER_WAIT);
    CHECK_INT(draw_off, FALSE);
    card_saving = 0;
    fade_ins[0] = fade_ins[2] = -1;
    STEP(0, "in ", STAGE_ENTER_WAIT);
    STEP(0, "in " LOAD_FIELD "storyact " BEGIN_FIELD "in in ", STAGE_FADE_IN);
}

TEST(a_field_starts_its_demos_event)
{
    enter(STAGE_ENTER_WAIT);
    demo_playing = TRUE;
    demo_event = 3;
    stage_step_field();
    CHECK(made_with(demo_event_start) != NULL);
    made_count = 0;
    stage_mode = STAGE_TITLE_CARD_SHOW;
    card_done = 1;
    stage_step_field();
    CHECK(made_with(demo_event_start) != NULL);
}

TEST(a_field_again)
{
    enter(STAGE_AGAIN);
    fade_ins[0] = -1;
    STEP(0, "fadein in ", STAGE_AGAIN_WAIT);
    STEP(0, "in storyact " BEGIN_FIELD, STAGE_FADE_IN);
}

/* an event keeps the pads, but the time and the pause go on */
TEST(field_play_begins)
{
    enter(STAGE_FADE_IN);
    pause_enabled = 0;
    fade_ins[1] = fade_ins[2] = -1;
    STEP(0, "in storystep " RUN_FIELD, STAGE_FADE_IN);
    CHECK_INT(pause_enabled, 0);
    STEP(0, "in storystep " RUN_FIELD "padon tstart ", STAGE_PLAY);
    CHECK_INT(pause_enabled, 1);
    stage_mode = STAGE_FADE_IN;
    pause_enabled = 0;
    event_on = TRUE;
    STEP(0, "in storystep " RUN_FIELD "tstart ", STAGE_PLAY);
    CHECK_INT(pause_enabled, 1);
}

/* how play ends */

static void ends(int end, const char *expected, int mode)
{
    char all[256];

    stage_mode = STAGE_PLAY;
    stage_end_kind = end;
    pause_enabled = 1;
    notes_clear();
    CHECK_INT(stage_step_field(), 0);
    snprintf(all, sizeof(all), "storystep " RUN_FIELD "%s", expected);
    CHECK_NOTES(all);
    CHECK_INT(stage_mode, mode);
    CHECK_INT(pause_enabled, end == STAGE_END_NONE);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

TEST(a_field_ends)
{
    enter(STAGE_PLAY);
    ends(STAGE_END_NONE, "", STAGE_PLAY);
    ends(STAGE_END_QUIT, "fadeout padoff tstop ", STAGE_QUIT_FADE);
    ends(STAGE_END_CLEAR, "fadeout padoff tstop ", STAGE_CLEAR_FADE);
    ends(STAGE_END_GO_TO, "fadeout padoff tstop ", STAGE_GO_TO_FADE);
    lives_left = 1;
    ends(STAGE_END_MISS, "fadeout padoff tstop ", STAGE_MISS_FADE);
    lives_left = 0;
    ends(STAGE_END_MISS, "overstart padoff tstop ", STAGE_GAME_OVER_FADE);
    CHECK_INT(draw_off, FALSE);
}

TEST(a_field_leaves_an_event_at_once)
{
    enter(STAGE_PLAY);
    event_ending = -1;
    ends(STAGE_END_CLEAR, STOP "padoff tstop ", STAGE_LEAVE);
    stage_set_next_stage_act(STAGE_PAST, 0);
    ends(STAGE_END_GO_TO, "nostream " STOP HISTORY "padoff tstop ",
         STAGE_LEAVE);
}

TEST(a_storys_end_ends_the_field)
{
    enter(STAGE_PLAY);
    story_ended = TRUE;
    STEP(0, "storystep " RUN_FIELD "padoff tstop ", STAGE_ENDING);
    CHECK_INT(draw_off, TRUE);
    covered.color = 0x12345678;
    STEP(STAGE_STEP_STAFF_ROLL, STOP UNLOAD "cover ", STAGE_TITLE_CARD);
    CHECK_INT(covered.color, 0);
}

/* only the Chao race can restart */
TEST(a_restart_is_the_races)
{
    enter(STAGE_PLAY);
    stage_end_kind = STAGE_END_RESTART;
    STEP(0, "storystep " RUN_FIELD, STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_RESTART);
    stage_current = STAGE_ALIFE_RACE;
    ends(STAGE_END_RESTART, "fadeout padoff tstop ", STAGE_RESTART_FADE);
}

/* the pads in play */

#define PLAYED "storystep " RUN_FIELD

TEST(start_opens_a_fields_pause_menu)
{
    enter(STAGE_PLAY);
    pads[0].press = PDD_DGT_ST;
    pause_choice = PAUSE_QUIT;
    STEP(0, PLAYED, STAGE_PLAY);
    pad_records[0].on = PDD_DGT_ST;
    pause_enabled = 0;
    STEP(0, PLAYED, STAGE_PLAY);
    pause_enabled = 1;
    event_on = TRUE;
    STEP(0, PLAYED, STAGE_PLAY);
    event_on = FALSE;
    STEP(0, PLAYED "se:3 pausesound mute ", STAGE_PAUSE);
    CHECK_INT(pause_choice, PAUSE_CONTINUE);
}

TEST(a_fields_demo_ends)
{
    enter(STAGE_PLAY);
    recording_kind = RECORDING_PLAY;
    pads[0].press = PDD_DGT_ST;
    STEP(0, PLAYED, STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_QUIT);
    CHECK_INT(recording_kind, RECORDING_OFF);

    recording_kind = RECORDING_PLAY;
    stage_end_kind = STAGE_END_NONE;
    pads[0].press = 0;
    demo_event_ended = -1;
    STEP(0, PLAYED, STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_QUIT);
    CHECK_INT(recording_kind, RECORDING_PLAY);

    stage_end_kind = STAGE_END_NONE;
    demo_event = 0;
    STEP(0, PLAYED STOP, STAGE_QUIT);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

static void chord(Uint32 press, Uint32 on, const char *more, int hidden)
{
    char all[64];

    pads[0].press = press;
    pads[0].on = on;
    notes_clear();
    stage_step_field();
    snprintf(all, sizeof(all), PLAYED "%s", more);
    CHECK_NOTES(all);
    CHECK_INT(hud_hidden, hidden);
    CHECK_INT(stage_mode, STAGE_PLAY);
}

TEST(a_fields_chords)
{
#ifdef SA_US
    const char *named = "";
#else
    const char *named = "nameframe ";
#endif

    enter(STAGE_PLAY);
    chord(PDD_DGT_TA, HUD_BUTTONS, "", -1);
    chord(0, HUD_BUTTONS, "", 0);
    chord(PDD_DGT_TA, HUD_BUTTONS & ~PDD_DGT_TY, "", 0);
    chord(PDD_DGT_KU, HUD_BUTTONS | PDD_DGT_KU, "", 0);
    chord(PDD_DGT_TL, PDD_DGT_TL | PDD_DGT_TR, named, 0);
    chord(PDD_DGT_TR, PDD_DGT_TL | PDD_DGT_TR, named, 0);
    chord(0, PDD_DGT_TL | PDD_DGT_TR, "", 0);
    chord(PDD_DGT_TL, PDD_DGT_TL, "", 0);
    chord(PDD_DGT_TR, PDD_DGT_TR, "", 0);
}

/* the pause menu */

static void chooses(int choice, const char *expected, int mode)
{
    stage_mode = STAGE_PAUSE;
    pause_choice = choice;
    pads[0].press = PDD_DGT_ST;
    notes_clear();
    CHECK_INT(stage_step_field(), 0);
    CHECK_STR(strstr(notes, "timer ") + strlen("timer "), expected);
    CHECK_INT(stage_mode, mode);
}

TEST(a_fields_pause)
{
    enter(STAGE_PAUSE);
    pads[0].press = PDD_DGT_TA;
    STEP(0, "draw hud pausequit:0 timer ", STAGE_PAUSE);
    recording_on = TRUE;
    chooses(PAUSE_CONTINUE, "se:3 resume:15 unmute ", STAGE_PLAY);
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    chooses(PAUSE_QUIT, "se:3 " HISTORY STOP "endsound unmute ", STAGE_QUIT);
    CHECK_INT(stub_calls("alife_save_wait"), 0);
    recording_kind = RECORDING_PLAY;
    chooses(PAUSE_CONTINUE, "se:3 lives:1 resume:15 unmute ", STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_MISS);
}

TEST(a_chao_stages_quit_saves_the_chao)
{
    static const int stages[] = {STAGE_ALIFE_SS, STAGE_ALIFE_RACE,
                                 STAGE_ALIFE_SS - 1, STAGE_ALIFE_RACE + 1};
    int i;

    enter(STAGE_PAUSE);
    for (i = 0; i < 4; i++) {
        stub_reset();
        stage_current = stages[i];
        chooses(PAUSE_QUIT, "se:3 " HISTORY STOP "endsound unmute ",
                STAGE_QUIT);
        CHECK_INT(stub_calls("alife_save_wait"), i < 2);
    }
}

TEST(the_races_pause_restarts_it)
{
    enter(STAGE_PAUSE);
    stage_current = STAGE_ALIFE_RACE;
    chooses(PAUSE_RESTART, "se:3 endsound unmute ", STAGE_PLAY);
    CHECK_INT(stage_end_kind, STAGE_END_RESTART);
}

/* the fades out */

TEST(a_fields_fades_lead_on)
{
    enter(STAGE_CLEAR_FADE);
    STEP(0, "out storystep " RUN_FIELD, STAGE_CLEAR_FADE);
    fade_outs[1] = -1;
    stage_end_kind = STAGE_END_CLEAR;
    STEP(0, "out storystep " RUN_FIELD HISTORY STOP, STAGE_LEAVE);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_MYSTIC_RUINS], 0);

    stage_mode = STAGE_QUIT_FADE;
    STEP(0, "out " RUN_FIELD, STAGE_QUIT_FADE);
    fade_outs[3] = -1;
    stage_end_kind = STAGE_END_CLEAR;
    STEP(0, "out " RUN_FIELD STOP, STAGE_QUIT);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);

    stage_mode = STAGE_MISS_FADE;
    stage_retries = 2;
    STEP(0, "out " RUN_FIELD, STAGE_MISS_FADE);
    fade_outs[5] = -1;
    stage_end_kind = STAGE_END_CLEAR;
    STEP(0, FADED STOP "lives:-1 rings ", STAGE_AGAIN);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    CHECK_INT(stage_retries, 2);
}

TEST(a_fields_game_over_fades)
{
    enter(STAGE_GAME_OVER_FADE);
    continue_choice = 1;
    STEP(0, "over:1 " RUN_FIELD, STAGE_GAME_OVER_FADE);
    over_result = -1;
    stage_end_kind = STAGE_END_CLEAR;
    STEP(0, "over:1 " RUN_FIELD STOP "rings ", STAGE_GAME_OVER);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

TEST(a_field_changes_act_in_place)
{
    enter(STAGE_GO_TO_FADE);
    stage_set_next_stage_act(STAGE_MYSTIC_RUINS, 2);
    stage_end_kind = STAGE_END_GO_TO;
    STEP(0, "out storystep " RUN_FIELD, STAGE_GO_TO_FADE);
    fade_outs[1] = fade_outs[2] = -1;
    fade_ins[0] = -1;
    STEP(0,
         FADED_STORY "nostream world+1 placements+1 camera+1 ruins "
                     "place:0:0:0:0 mode:0:24 fadein in in ",
         STAGE_FADE_IN);
    CHECK_INT(act_current, 2);
    CHECK_INT(stage_get_previous_stage_act(), STAGE_ACT(STAGE_MYSTIC_RUINS, 1));
    CHECK_INT(stage_end_kind, STAGE_END_NONE);

    stage_mode = STAGE_GO_TO_FADE;
    stage_end_kind = STAGE_END_GO_TO;
    stage_set_next_stage_act(STAGE_PAST, 1);
    STEP(0, FADED_STORY "nostream " STOP HISTORY, STAGE_LEAVE);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

TEST(the_race_starts_over_from_its_first_act)
{
    enter(STAGE_RESTART_FADE);
    stage_current = STAGE_ALIFE_RACE;
    act_current = 3;
    act_loaded = 1;
#ifdef SA_US
    STEP(0, "out " RUN_STILL, STAGE_RESTART_FADE);
#else
    STEP(0, "out " RUN_FIELD, STAGE_RESTART_FADE);
#endif
    fade_outs[1] = -1;
    stage_end_kind = STAGE_END_CLEAR;
    STEP(0, FADED STOP "placements-2 ", STAGE_AGAIN);
    CHECK_INT(act_current, 1);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

/* leaving */

static void goes(int from, int to, int result, int mode)
{
    stage_current = from;
    stage_next = STAGE_OF(to);
    act_next = to & 0xff;
    stage_mode = STAGE_LEAVE;
    CHECK_INT(stage_step_field(), result);
    CHECK_INT(stage_mode, mode);
    CHECK_INT(stage_get_stage_act(), to);
}

TEST(only_some_ways_from_a_field_show_a_title_card)
{
    world_setup();
    goes(STAGE_STATION_SQUARE, STAGE_ACT(STAGE_BEACH, 0), STAGE_GROUP_ACTION,
         STAGE_TITLE_CARD);
    CHECK_NOTES(UNLOAD);
    goes(STAGE_PAST, STAGE_ACT(STAGE_MYSTIC_RUINS, 1), STAGE_GROUP_FIELD,
         STAGE_ENTER);
    goes(STAGE_STATION_SQUARE, STAGE_ACT(STAGE_MYSTIC_RUINS, 3),
         STAGE_GROUP_FIELD, STAGE_ENTER);
    goes(STAGE_STATION_SQUARE, STAGE_ACT(STAGE_MYSTIC_RUINS, 1),
         STAGE_GROUP_FIELD, STAGE_TITLE_CARD);
    goes(STAGE_STATION_SQUARE, STAGE_ACT(STAGE_EGG_CARRIER, 3),
         STAGE_GROUP_FIELD, STAGE_TITLE_CARD);
}

TEST(a_movie_plays_as_a_field_leaves)
{
    enter(STAGE_LEAVE);
    movie_request = MOVIE_SA8;
    STEP(STAGE_GROUP_ACTION, UNLOAD "movie:8 ", STAGE_ENTER);
    movie_result = -1;
    stage_mode = STAGE_LEAVE;
    stage_end_kind = STAGE_END_MISS;
    STEP(STAGE_STEP_RESET, UNLOAD "movie:8 ", STAGE_TITLE_CARD);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

/* the continue screen */

#define DONE "killsound destroy overend "

TEST(a_fields_game_over_offers_to_go_on)
{
    char all[256];

    enter(STAGE_GAME_OVER);
    continue_choice = 1;
    frame_step = 3;
    snprintf(all, sizeof(all),
             UNLOAD "heap " HISTORY
                    "vmu:3 resetstream interlude:%d over:0 step ",
             MUSIC_CONTINUE);
    STEP(0, all, STAGE_CONTINUE);
    CHECK_INT(continue_timer, 1199);
    CHECK_INT(frame_step, 0);
}

TEST(going_on_reads_the_story_from_the_save)
{
    static struct story_record record;

    enter(STAGE_CONTINUE);
    player_record = &record;
    record.section = 9;
    continue_timer = 100;
    pad_press_repeat[0] = PDD_DGT_ST;
    STEP(0, DONE "hudreset progress loadsave story storycharacter:0 section:9 ",
         STAGE_TITLE_CARD);
    file_there = TRUE;
    lives_left = 3;
    stage_mode = STAGE_CONTINUE;
    STEP(0,
         DONE "hudreset progress read loadsave livesreset story "
              "storycharacter:0 section:9 ",
         STAGE_TITLE_CARD);
    continue_choice = 1;
    stage_mode = STAGE_CONTINUE;
    STEP(STAGE_STEP_QUIT, DONE, STAGE_TITLE_CARD);
}

TEST(a_fields_continue_screen)
{
    static const Uint32 turns[] = {PDD_DGT_TL, PDD_DGT_TR, PDD_DGT_KR,
                                   PDD_DGT_KL};
    int i;

    enter(STAGE_CONTINUE);
    continue_timer = 6;
    for (i = 0; i < 4; i++) {
        pad_press_repeat[0] = turns[i];
        STEP(0, i % 2 ? "over:0 step " : "over:1 step ", STAGE_CONTINUE);
    }
    pad_press_repeat[0] = PDD_DGT_KU;
    STEP(0, "over:0 step ", STAGE_CONTINUE);
    STEP(0, "over:0 step ", STAGE_CONTINUE);
    STEP(STAGE_STEP_QUIT, DONE, STAGE_TITLE_CARD);
}

TEST(a_field_quits)
{
    enter(STAGE_QUIT);
    continue_choice = 1;
    STEP(STAGE_STEP_QUIT, UNLOAD, STAGE_TITLE_CARD);
    CHECK_INT(continue_choice, 0);
    stage_mode = 99;
    STEP(0, "", STAGE_LEAVE);
}

#ifndef SA_US
static void lose_the_card(void)
{
    stage_mode = STAGE_CARD_ERROR;
}

TEST(a_card_error_pauses_a_field)
{
    enter(STAGE_PLAY);
    pause_choice = PAUSE_QUIT;
    stage_end_kind = STAGE_END_MISS;
    on_step = lose_the_card;
    STEP(0, PLAYED "se:3 pausesound mute ", STAGE_CARD_ERROR);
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
    CHECK_INT(stage_step_field(), STAGE_STEP_RESET);
    CHECK_NOTES(expected);
    CHECK_INT(stage_mode, STAGE_TITLE_CARD);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
}

TEST(a_quit_from_the_pads_stops_a_field)
{
    int i;

    scan_scripted = 1;
    for (i = 0; i < 8; i++) {
        scan_quit[i] = TRUE;
    }
    quits(STAGE_AGAIN_WAIT, "in " STOP UNLOAD);
    quits(STAGE_FADE_IN, "in storystep " RUN_FIELD "padon tstart " STOP UNLOAD);
    quits(STAGE_PLAY, PLAYED STOP UNLOAD);
    quits(STAGE_PAUSE, "draw hud pausequit:0 timer " STOP UNLOAD);
    quits(STAGE_CLEAR_FADE, "out storystep " RUN_FIELD STOP UNLOAD);
    quits(STAGE_MISS_FADE, "out " RUN_FIELD STOP UNLOAD);
    quits(STAGE_GO_TO_FADE, "out storystep " RUN_FIELD STOP UNLOAD);
    quits(STAGE_QUIT_FADE, "out " RUN_FIELD STOP UNLOAD);
    quits(STAGE_GAME_OVER_FADE, "over:0 " RUN_FIELD STOP UNLOAD);
    quits(STAGE_CONTINUE, "over:0 step overend ");
    quits(99, UNLOAD);
    quits(STAGE_ENTER_WAIT, "in ");
}
