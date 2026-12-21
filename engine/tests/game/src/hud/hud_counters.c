/* src/hud/hud.c's counters and their draws: the digits, the rings and the
 * lives with the extra life each hundred rings gives and the show tasks of
 * a field, the combo's window, the score, the time as it counts up, or down
 * for E-102 with his beeps, its getters and setters and its bonus, the hud's
 * draws of the rings, the lives and the time, a score screen's clock, its
 * number and its panel, the save's record index, the missions' checks on an
 * action stage and a minigame, and the trial's times */
#include "hud/hud.c"

#include "hud_fakes.h"

static struct task_work player;

static void counters_setup(void)
{
    hud_setup();
    memset(&player, 0, sizeof player);
    player_work[0] = &player;
    hints_used = 0;
    bonus_points = 0;
    biggest_fish = 0;
    trial_count = 0;
    play_time = 0;
    time_steps = 0;
    frame_step_count = 0;
    game_mode = 0;
}

/* ---- the digits ------------------------------------------------------------ */

static NJS_SPRITE digits_sprite;

static void digits_at(int value, Uint8 digits)
{
    counters_setup();
    memset(&digits_sprite, 0, sizeof digits_sprite);
    digits_sprite.p.x = 10.0F;
    digits_sprite.p.y = 20.0F;
    digits_sprite.sx = digits_sprite.sy = 1.0F;
    draw_digits(&digits_sprite, value, digits);
}

TEST(digits_draw_each_place_16_apart_from_the_left)
{
    digits_at(12345, 5);
    CHECK_STR(trace, "spr:1@10,20*1,1/-1.5c spr:2@26,20*1,1/-1.501c "
                     "spr:3@42,20*1,1/-1.502c spr:4@58,20*1,1/-1.503c "
                     "spr:5@74,20*1,1/-1.504c");
    CHECK_FLOAT(digits_sprite.p.x, 74.0F);
}

TEST(digits_keep_their_leading_zeros)
{
    digits_at(7, 3);
    CHECK_STR(trace, "spr:0@10,20*1,1/-1.502c spr:0@26,20*1,1/-1.503c "
                     "spr:7@42,20*1,1/-1.504c");
    digits_at(0, 1);
    CHECK_STR(trace, "spr:0@10,20*1,1/-1.504c");
    CHECK_FLOAT(digits_sprite.p.x, 10.0F);
}

TEST(digits_hold_a_value_to_what_fits)
{
    digits_at(1234, 3);
    CHECK_STR(trace, "spr:9@10,20*1,1/-1.502c spr:9@26,20*1,1/-1.503c "
                     "spr:9@42,20*1,1/-1.504c");
    digits_at(1000, 3);
    CHECK(traced("spr:9@42"));
    digits_at(999, 3);
    CHECK(traced("spr:9@10") && traced("spr:9@42"));
    digits_at(100, 2);
    CHECK_STR(trace, "spr:9@10,20*1,1/-1.503c spr:9@26,20*1,1/-1.504c");
    digits_at(99, 2);
    CHECK_STR(trace, "spr:9@10,20*1,1/-1.503c spr:9@26,20*1,1/-1.504c");
    digits_at(10, 1);
    CHECK_STR(trace, "spr:9@10,20*1,1/-1.504c");
}

TEST(digits_draw_no_more_than_five_places)
{
    digits_at(100000, 5);
    CHECK_STR(trace, "spr:9@10,20*1,1/-1.5c spr:9@26,20*1,1/-1.501c "
                     "spr:9@42,20*1,1/-1.502c spr:9@58,20*1,1/-1.503c "
                     "spr:9@74,20*1,1/-1.504c");
    digits_at(99999, 5);
    CHECK(traced("spr:9@10") && traced("spr:9@74"));
    /* six places draw five, as 99999 at most */
    digits_at(123456, 6);
    CHECK_INT(count_traced("spr:"), 5);
    CHECK(traced("spr:9@10"));
    digits_at(12345, 6);
    CHECK_STR(trace, "spr:1@10,20*1,1/-1.5c spr:2@26,20*1,1/-1.501c "
                     "spr:3@42,20*1,1/-1.502c spr:4@58,20*1,1/-1.503c "
                     "spr:5@74,20*1,1/-1.504c");
    digits_at(5, 0);
    CHECK_STR(trace, "");
}

TEST(digits_of_a_value_below_0_draw_negative_pictures)
{
    /* lives of -1, which the US release can reach, draw picture -1 */
    digits_at(-1, 2);
    CHECK_STR(trace, "spr:0@10,20*1,1/-1.503c spr:-1@26,20*1,1/-1.504c");
}

TEST(digits_draw_nothing_while_the_hud_hides)
{
    counters_setup();
    hud_hidden = -1;
    memset(&digits_sprite, 0, sizeof digits_sprite);
    draw_digits(&digits_sprite, 5, 3);
    CHECK_STR(trace, "");
    hud_hidden = 1;
    draw_digits(&digits_sprite, 5, 1);
    CHECK_STR(trace, "spr:5@0,0*0,0/-1.504c");
}

/* ---- resets, rings, lives and the score -------------------------------------- */

TEST(the_resets)
{
    counters_setup();
    rings = 5;
    lives = 0;
    trial_count = 3;
    score = 9;
    hud_reset();
    CHECK_INT(rings, 0);
    CHECK_INT(lives, LIVES_START);
    CHECK_INT(trial_count, 0);
    CHECK_INT(score, 9);
    score = 5;
    bonus_points = 6;
    combo = 7;
    combo_timer = 8;
    hints_used = 9;
    score_reset();
    CHECK_INT(score, 0);
    CHECK_INT(bonus_points, 0);
    CHECK_INT(combo, 0);
    CHECK_INT(combo_timer, 0);
    CHECK_INT(hints_used, 0);
    rings = 3;
    ring_reset();
    CHECK_INT(rings, 0);
    lives = 9;
    lives_reset();
    CHECK_INT(lives, 4);
}

TEST(a_life_plays_its_sound_and_a_field_shows_the_lives)
{
    counters_setup();
    lives = 1;
    lives_add(1);
    CHECK_INT(lives, 2);
    CHECK_STR(trace, "play:704");
    counters_setup();
    group = STAGE_GROUP_FIELD;
    lives = 1;
    lives_add(1);
    CHECK_STR(trace, "play:704 task:8:6");
    CHECK(tasks[0].step == lives_show_step);
    counters_setup();
    group = STAGE_GROUP_FIELD;
    lives = 3;
    lives_add(0);
    CHECK_INT(lives, 3);
    CHECK_STR(trace, "task:8:6");
    counters_setup();
    lives = 3;
    lives_add(-1);
    CHECK_INT(lives, 2);
    CHECK_STR(trace, "");
}

TEST(lives_past_127_wrap_to_127)
{
    counters_setup();
    lives = 127;
    lives_add(1);
    CHECK_INT(lives, 127);
    counters_setup();
    lives = 100;
    lives_add(100);
    CHECK_INT(lives, 127);
    /* the gain is a Sint8: 300 adds 44 */
    counters_setup();
    lives = 1;
    lives_add(300);
    CHECK_INT(lives, 45);
    /* and 200 takes 56 away, though its sound plays */
    counters_setup();
    lives = 100;
    lives_add(200);
    CHECK_INT(lives, 44);
    CHECK_STR(trace, "play:704");
    counters_setup();
    lives = 10;
    lives_add(200);
    CHECK_INT(lives, 127);
}

TEST(a_loss_at_0_lives)
{
    counters_setup();
    lives = 0;
    lives_add(-1);
#ifdef SA_US
    /* the US release wraps a gain alone */
    CHECK_INT(lives, -1);
#else
    CHECK_INT(lives, 127);
#endif
}

TEST(a_show_task_shows_for_181_steps)
{
    struct task task;
    struct show_extra extra = {0};
    int i;

    counters_setup();
    memset(&task, 0, sizeof task);
    task.extra = &extra;
    for (i = 0; i < 181; i++) {
        lives_shown = -1;
        rings_shown = -1;
        lives_show_step(&task);
        CHECK_INT(lives_shown, 0);
        CHECK_INT(rings_shown, -1);
        CHECK_PTR(killed, NULL);
    }
    lives_shown = -1;
    lives_show_step(&task);
    CHECK_INT(lives_shown, -1);
    CHECK_PTR(killed, &task);
    extra.steps = 0;
    killed = NULL;
    for (i = 0; i < 181; i++) {
        rings_shown = -1;
        lives_shown = -1;
        rings_show_step(&task);
        CHECK_INT(rings_shown, 0);
        CHECK_INT(lives_shown, -1);
    }
    CHECK_PTR(killed, NULL);
    rings_shown = -1;
    rings_show_step(&task);
    CHECK_INT(rings_shown, -1);
    CHECK_PTR(killed, &task);
}

TEST(each_hundred_rings_gives_a_life)
{
    counters_setup();
    rings = 99;
    lives = 1;
    ring_add(1);
    CHECK_INT(rings, 100);
    CHECK_INT(lives, 2);
    CHECK_STR(trace, "play:704");
    counters_setup();
    rings = 98;
    lives = 1;
    ring_add(1);
    CHECK_INT(lives, 1);
    CHECK_STR(trace, "");
    counters_setup();
    rings = 150;
    lives = 1;
    ring_add(100);
    CHECK_INT(rings, 250);
    CHECK_INT(lives, 2);
    counters_setup();
    rings = 50;
    lives = 1;
    ring_add(250);
    CHECK_INT(lives, 4);
    CHECK_INT(count_traced("play:704"), 1);
}

TEST(losing_rings_takes_no_life)
{
    counters_setup();
    rings = 120;
    lives = 5;
    ring_add(-30);
    CHECK_INT(rings, 90);
    CHECK_INT(lives, 5);
    counters_setup();
    rings = 0;
    lives = 5;
    ring_add(-5);
    CHECK_INT(rings, -5);
    CHECK_INT(lives, 5);
    /* past 32767 the rings wrap below 0, and give nothing */
    counters_setup();
    rings = 32767;
    lives = 5;
    ring_add(1);
    CHECK_INT(rings, -32768);
    CHECK_INT(lives, 5);
}

TEST(a_field_shows_the_rings_and_any_lives)
{
    counters_setup();
    group = STAGE_GROUP_FIELD;
    rings = 99;
    lives = 1;
    ring_add(1);
    CHECK_STR(trace, "play:704 task:8:6 task:8:6");
    CHECK(tasks[0].step == lives_show_step);
    CHECK(tasks[1].step == rings_show_step);
    counters_setup();
    group = STAGE_GROUP_FIELD;
    ring_add(1);
    CHECK_STR(trace, "task:8:6");
    CHECK(tasks[0].step == rings_show_step);
    CHECK_INT(ring_count(), 1);
}

TEST(points_add_to_the_score_and_bonuses_to_the_combo)
{
    counters_setup();
    score = 10;
    score_add(5);
    CHECK_INT(score, 15);
    score_add(-20);
    CHECK_INT(score, -5);
    counters_setup();
    score_add_bonus(100);
    CHECK_INT(bonus_points, 100);
    CHECK_INT(score, 0);
    /* the window was shut: the combo starts at 0 */
    CHECK_INT(combo, 0);
    CHECK_INT(combo_timer, COMBO_WAIT);
    score_add_bonus(100);
    CHECK_INT(combo, 100);
    CHECK_INT(bonus_points, 200);
    score_add_bonus(50);
    CHECK_INT(combo, 150);
}

TEST(a_combo_holds_at_most_500)
{
    counters_setup();
    combo_timer = 1;
    combo = 499;
    combo_add(1);
    CHECK_INT(combo, 500);
    combo_add(1);
    CHECK_INT(combo, 500);
    combo = 400;
    combo_add(200);
    CHECK_INT(combo, 500);
    /* a shut window, or one counted below 0, sets the combo to 0 */
    combo_timer = 0;
    combo = 300;
    combo_add(5);
    CHECK_INT(combo, 0);
    combo_timer = -1;
    combo = 300;
    combo_add(5);
    CHECK_INT(combo, 0);
    CHECK_INT(combo_timer, 120);
}

TEST(the_combo_holds_open_in_the_air_and_clears_on_landing)
{
    struct task task;
    struct task_work work;

    counters_setup();
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    combo = 40;
    combo_timer = 3;
    combo_air_step(&task);
    CHECK_INT(combo_timer, COMBO_WAIT);
    CHECK_INT(work.mode, COMBO_AIR);
    CHECK_INT(combo, 40);
    player.flags = PLAYER_ON_TASK;
    combo_air_step(&task);
    CHECK_INT(work.mode, COMBO_LANDED);
    CHECK_INT(combo, 0);
    CHECK_INT(combo_timer, 0);
    CHECK_PTR(killed, NULL);
    combo_air_step(&task);
    CHECK_PTR(killed, &task);
    counters_setup();
    work.mode = COMBO_AIR;
    player.flags = PLAYER_ON_LAND;
    combo_air_step(&task);
    CHECK_INT(work.mode, COMBO_LANDED);
    /* a mode past the two does nothing */
    counters_setup();
    work.mode = 2;
    combo_timer = 3;
    combo_air_step(&task);
    CHECK_INT(combo_timer, 3);
    CHECK_PTR(killed, NULL);
}

TEST(the_unused_kill)
{
    struct task task;

    counters_setup();
    fun_8c08f1b2(&task);
    CHECK_PTR(killed, &task);
}

TEST(the_counts)
{
    counters_setup();
    rings = -3;
    lives = -2;
    CHECK_INT(ring_count(), -3);
    CHECK_INT(lives_count(), -2);
}

/* ---- the time --------------------------------------------------------------- */

TEST(the_time_resets_to_0_or_e102s_three_minutes)
{
    counters_setup();
    time_minutes = 4;
    time_seconds = 5;
    time_frames = 6;
    time_steps = 7;
    play_time = 8;
    time_reset();
    CHECK_INT(time_minutes, 0);
    CHECK_INT(time_seconds, 0);
    CHECK_INT(time_frames, 0);
    CHECK_INT(time_steps, 0);
    CHECK_INT(play_time, 8);
    character = CHARACTER_E102;
    time_seconds = 5;
    time_frames = 6;
    play_time_reset();
    CHECK_INT(time_minutes, 3);
    CHECK_INT(time_seconds, 0);
    CHECK_INT(time_frames, 0);
    CHECK_INT(play_time, 0);
}

TEST(the_play_time_counts_the_frames_steps)
{
    counters_setup();
    frame_step_count = 2;
    play_time_count();
    play_time_count();
    CHECK_INT(play_time_get(), 4);
}

static void time_at(int minutes, int seconds, int frames)
{
    time_minutes = minutes;
    time_seconds = seconds;
    time_frames = frames;
}

static void check_time(int minutes, int seconds, int frames)
{
    CHECK_INT(time_minutes, minutes);
    CHECK_INT(time_seconds, seconds);
    CHECK_INT(time_frames, frames);
}

TEST(the_time_counts_up_60_steps_a_second)
{
    counters_setup();
    time_step();
    check_time(0, 0, 1);
    CHECK_INT(time_steps, 1);
    time_at(0, 0, 58);
    time_step();
    check_time(0, 0, 59);
    time_step();
    check_time(0, 1, 0);
    time_at(0, 59, 59);
    time_step();
    check_time(1, 0, 0);
    time_at(98, 59, 59);
    time_step();
    check_time(99, 0, 0);
    /* and holds at 99:59 and 59 steps */
    time_at(99, 59, 59);
    time_step();
    check_time(99, 59, 59);
    CHECK_STR(trace, "");
}

TEST(a_stopped_time_counts_only_its_steps)
{
    counters_setup();
    time_stop();
    time_at(1, 2, 3);
    combo_timer = 5;
    time_step();
    check_time(1, 2, 3);
    CHECK_INT(combo_timer, 5);
    CHECK_INT(time_steps, 1);
    time_start();
    time_step();
    check_time(1, 2, 4);
    CHECK_INT(time_steps, 2);
}

TEST(e102s_time_counts_down_to_0)
{
    counters_setup();
    character = CHARACTER_E102;
    time_at(3, 0, 0);
    time_step();
    check_time(2, 59, 59);
    time_at(1, 0, 1);
    time_step();
    check_time(1, 0, 0);
    time_at(0, 0, 0);
    time_step();
    check_time(0, 0, 0);
    time_at(0, 30, 0);
    time_step();
    check_time(0, 29, 59);
    CHECK_STR(trace, "");
}

TEST(e102_beeps_every_two_seconds_then_every_second)
{
    int i;

    counters_setup();
    character = CHARACTER_E102;
    time_at(0, 9, 0);
    time_step();
    CHECK_STR(trace, "play:779");
    CHECK_INT(beep_timer, 120);
    for (i = 0; i < 119; i++) {
        time_step();
    }
    CHECK_INT(count_traced("play:779"), 1);
    time_step();
    CHECK_INT(count_traced("play:779"), 2);
    CHECK_INT(time_seconds, 6);
    CHECK_INT(beep_timer, 120);
    /* at 5 seconds or fewer, each second */
    counters_setup();
    character = CHARACTER_E102;
    time_at(0, 5, 30);
    time_step();
    CHECK_STR(trace, "play:779");
    CHECK_INT(beep_timer, 60);
    counters_setup();
    character = CHARACTER_E102;
    time_at(0, 6, 0);
    time_step();
    CHECK_INT(beep_timer, 60);
    /* none from 10 seconds, or at 0 */
    counters_setup();
    character = CHARACTER_E102;
    time_at(0, 10, 1);
    time_step();
    CHECK_STR(trace, "");
    CHECK_INT(beep_timer, 0);
    time_at(0, 10, 0);
    time_step();
    CHECK_STR(trace, "play:779");
    counters_setup();
    character = CHARACTER_E102;
    time_at(0, 0, 1);
    time_step();
    CHECK_STR(trace, "");
    counters_setup();
    character = CHARACTER_E102;
    time_at(1, 5, 0);
    time_step();
    CHECK_STR(trace, "");
    /* a timer counted below 0 beeps too */
    counters_setup();
    character = CHARACTER_E102;
    beep_timer = -5;
    time_at(0, 3, 30);
    time_step();
    CHECK_STR(trace, "play:779");
    counters_setup();
    character = CHARACTER_E102;
    beep_timer = 2;
    time_at(0, 3, 30);
    time_step();
    CHECK_STR(trace, "");
    CHECK_INT(beep_timer, 1);
}

TEST(a_running_time_counts_the_combos_window_down)
{
    counters_setup();
    combo_timer = 5;
    time_step();
    CHECK_INT(combo_timer, 4);
    /* from 0 the window reaches -1, and from -1 goes back to 0 */
    combo_timer = 0;
    time_step();
    CHECK_INT(combo_timer, -1);
    time_step();
    CHECK_INT(combo_timer, 0);
    character = CHARACTER_E102;
    time_at(2, 0, 0);
    combo_timer = 9;
    time_step();
    CHECK_INT(combo_timer, 8);
}

TEST(the_times_getters_and_setters)
{
    Uint8 minutes;
    Uint8 seconds;
    Uint8 frames;

    counters_setup();
    time_set(1, 2, 3);
    check_time(1, 2, 3);
    time_get(&minutes, &seconds, &frames);
    CHECK_INT(minutes, 1);
    CHECK_INT(seconds, 2);
    CHECK_INT(frames, 3);
    time_set_whole(4, 5);
    check_time(4, 5, 0);
    minutes = seconds = 0;
    time_get_whole(&minutes, &seconds);
    CHECK_INT(minutes, 4);
    CHECK_INT(seconds, 5);
}

TEST(added_seconds_carry_into_minutes)
{
    counters_setup();
    time_at(1, 50, 7);
    time_add_seconds(25);
    check_time(2, 15, 7);
    time_at(0, 0, 0);
    time_add_seconds(125);
    check_time(2, 5, 0);
    time_at(0, 30, 0);
    time_add_seconds(30);
    check_time(1, 0, 0);
    time_at(0, 30, 0);
    time_add_seconds(29);
    check_time(0, 59, 0);
    /* seconds taken away borrow nothing */
    time_at(1, 5, 0);
    time_add_seconds(-10);
    check_time(1, -5, 0);
}

TEST(the_time_is_zero_only_at_0_0_0)
{
    counters_setup();
    CHECK(time_is_zero());
    time_at(0, 0, 1);
    CHECK(!time_is_zero());
    time_at(0, 1, 0);
    CHECK(!time_is_zero());
    time_at(1, 0, 0);
    CHECK(!time_is_zero());
}

TEST(the_time_bonus)
{
    counters_setup();
    time_at(0, 59, 59);
    CHECK_FLOAT(time_bonus(), 5000.0F);
    time_at(1, 0, 0);
    CHECK_FLOAT(time_bonus(), 4400.0F);
    time_at(2, 30, 0);
    CHECK_FLOAT(time_bonus(), 3500.0F);
    time_at(8, 19, 0);
    CHECK_FLOAT(time_bonus(), 10.0F);
    time_at(8, 20, 0);
    CHECK_FLOAT(time_bonus(), 0.0F);
    time_at(8, 21, 0);
    CHECK_FLOAT(time_bonus(), 0.0F);
    time_at(99, 59, 59);
    CHECK_FLOAT(time_bonus(), 0.0F);
}

TEST(e102s_time_bonus_is_25_a_second_left)
{
    counters_setup();
    character = CHARACTER_E102;
    time_at(2, 30, 0);
    CHECK_FLOAT(time_bonus(), 3750.0F);
    time_at(2, 59, 59);
    CHECK_FLOAT(time_bonus(), 4475.0F);
    time_at(0, 0, 0);
    CHECK_FLOAT(time_bonus(), 0.0F);
    time_at(3, 0, 0);
    CHECK_FLOAT(time_bonus(), 5000.0F);
    time_at(5, 0, 0);
    CHECK_FLOAT(time_bonus(), 5000.0F);
}

/* ---- the hud's draws -------------------------------------------------------- */

static void draw_setup(void)
{
    counters_setup();
    memset(&hud_sprite, 0, sizeof hud_sprite);
    stage_act = STAGE_ACT(STAGE_ICECAP, 0);
    rings = 12;
    lives = 3;
    port_wide_anchor = WIDE_MIDDLE;
}

TEST(the_hud_draws_the_labels_rings_head_and_lives)
{
    draw_setup();
    character = CHARACTER_KNUCKLES;
    hud_draw();
    CHECK_STR(trace,
              "filter:0 spr:11@16,32*1,1/-2 mat:1,1,1,1 "
              "spr:0@46,52*1,1/-1.502c spr:1@62,52*1,1/-1.503c "
              "spr:2@78,52*1,1/-1.504c mat:0,0,0,0 "
              "spr:15@16,400*1,1/-2 mat:1,1,1,1 spr:0@49,416*1,1/-1.503c "
              "spr:3@65,416*1,1/-1.504c mat:0,0,0,0 filter:1");
    CHECK_FLOAT(port_wide_anchor, WIDE_MIDDLE);
    CHECK_INT(rings_shown, 0);
    CHECK_INT(lives_shown, 0);
}

TEST(a_field_draws_its_own_label_and_hides_the_counts_after)
{
    static const int fields[] = {
        STAGE_STATION_SQUARE, STAGE_STATION_SQUARE_2, STAGE_STATION_SQUARE_3,
        STAGE_EGG_CARRIER,    STAGE_EGG_CARRIER_2,    STAGE_EGG_CARRIER_3,
        STAGE_EGG_CARRIER_INSIDE, STAGE_MYSTIC_RUINS, STAGE_PAST};
    int i;

    for (i = 0; i < 9; i++) {
        draw_setup();
        group = STAGE_GROUP_FIELD;
        stage_act = STAGE_ACT(fields[i], 1);
        hud_draw();
        CHECK(sprite_drawn != NULL);
        CHECK(!traced("spr:11@"));
        CHECK(strncmp(trace, "filter:0 spr:0@", 15) == 0);
        CHECK_INT(rings_shown, -1);
        CHECK_INT(lives_shown, -1);
    }
    draw_setup();
    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, 1);
    hud_hidden = 0;
    hud_draw();
    CHECK_INT(rings_shown, 0);
}

TEST(an_action_stage_shows_the_counts_as_the_hud_is)
{
    draw_setup();
    hud_hidden = 5;
    rings_shown = -1;
    lives_shown = -1;
    hud_draw();
    CHECK(!traced("spr:"));
    CHECK_INT(rings_shown, 5);
    CHECK_INT(lives_shown, 5);
}

TEST(a_minigame_board_draws_its_own_labels)
{
    draw_setup();
    board_on = TRUE;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    hud_draw();
    CHECK(strncmp(trace, "filter:0 labels mat:1,1,1,1 spr:0@46,52", 39) ==
          0);
    draw_setup();
    board_on = TRUE;
    menu_state.trial[0] = 0;
    hud_draw();
    CHECK(traced("spr:11@16,32"));
    draw_setup();
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    hud_draw();
    CHECK(traced("spr:11@16,32"));
}

TEST(the_ring_count_blinks_at_0)
{
    Float sine = njSin(0x400);

    draw_setup();
    rings = 0;
    hud_draw();
    CHECK_INT(ring_blink, 0x400);
    {
        char expected[64];

        snprintf(expected, sizeof expected, "mat:1,1,%g,%g",
                 1.0F - (sine * sine), 1.0F - (sine * sine));
        CHECK(traced(expected));
    }
    hud_draw();
    CHECK_INT(ring_blink, 0x800);
    /* at the peak of the blink the count goes dark */
    draw_setup();
    rings = 0;
    ring_blink = 0x3c00;
    hud_draw();
    CHECK(traced("mat:1,1,0,0") || traced("mat:1,1,-0,-0") ||
          traced("mat:1,1,5.96046e-08,5.96046e-08"));
    draw_setup();
    rings = 1;
    ring_blink = 0x1234;
    hud_draw();
    CHECK_INT(ring_blink, 0x1234);
}

TEST(the_blink_holds_while_the_game_pauses)
{
    draw_setup();
    rings = 0;
    paused = TRUE;
    hud_draw();
#ifdef SA_US
    CHECK_INT(ring_blink, 0);
    CHECK(traced("mat:1,1,1,1 spr:0@46"));
#else
    CHECK_INT(ring_blink, 0x400);
#endif
}

TEST(the_hud_hides_the_rings_or_the_lives_alone)
{
    draw_setup();
    rings_shown = -1;
    hud_draw();
    CHECK(!traced("spr:11@") && !traced("@46,52"));
    CHECK(traced("spr:12@16,400"));
    draw_setup();
    lives_shown = -1;
    hud_draw();
    CHECK(traced("spr:11@") && traced("@46,52"));
    CHECK(!traced("@16,400") && !traced("@49,416"));
}

TEST(the_hud_draws_nothing_hidden_on_a_cart_or_as_big)
{
    draw_setup();
    hud_hidden = -1;
    rings_shown = 7;
    hud_draw();
    CHECK_STR(trace, "");
    CHECK_INT(rings_shown, 7);
    draw_setup();
    cart_on = TRUE;
    hud_draw();
    CHECK_STR(trace, "");
    draw_setup();
    character = CHARACTER_BIG;
    hud_draw();
    CHECK_STR(trace, "");
}

TEST(the_timer_draws_the_time_at_64_33)
{
    draw_setup();
    time_at(12, 34, 30);
    hud_draw_timer();
    CHECK(traced("spr:1@64,33*1,1/-2.001c spr:2@80,33*1,1/-2c "
                 "spr:10@96,33*1,1/-2.001c spr:3@112,33*1,1/-2c "
                 "spr:4@128,33*1,1/-2.001c spr:10@144,33*1,1/-2.001c "
                 "spr:5@160,33*1,1/-2c spr:0@176,33*1,1/-2.001c"));
    CHECK(traced("mat:1,1,1,1"));
    CHECK_PTR(texture_set, &hud_texlist);
    CHECK_INT(filter, NJD_TEXTUREFILTER_BILINEAR);
    CHECK_FLOAT(port_wide_anchor, WIDE_MIDDLE);
}

TEST(the_time_draws_its_hundredths_from_its_steps)
{
    draw_setup();
    time_at(0, 0, 59);
    hud_draw_timer();
    CHECK(traced("spr:9@160,33*1,1/-2c spr:8@176,33*1,1/-2.001c"));
    draw_setup();
    time_at(0, 0, 1);
    hud_draw_timer();
    CHECK(traced("spr:0@160,33*1,1/-2c spr:1@176,33*1,1/-2.001c"));
}

TEST(past_99_minutes_the_time_reads_99_59_99)
{
    draw_setup();
    time_at(100, 0, 0);
    hud_draw_timer();
    CHECK(traced("spr:9@64,33*1,1/-2.001 spr:9@80,33*1,1/-2 "
                 "spr:10@96,33*1,1/-2.001 spr:5@112,33*1,1/-2 "
                 "spr:9@128,33*1,1/-2.001 spr:10@144,33*1,1/-2.001 "
                 "spr:9@160,33*1,1/-2 spr:9@176,33*1,1/-2.001 filter:1"));
    CHECK(!traced("mat:"));
    draw_setup();
    time_at(99, 0, 0);
    hud_draw_timer();
    CHECK(traced("spr:9@64,33*1,1/-2.001c spr:9@80,33*1,1/-2c"));
}

static char *material_of_time(int character_now, int minutes, int seconds,
                              int frames)
{
    draw_setup();
    character = character_now;
    time_at(minutes, seconds, frames);
    hud_draw_timer();
    return strstr(trace, "mat:");
}

TEST(e102s_last_30_seconds_pulse_yellow_then_red)
{
    char expected[64];
    Float pulse = njAbs(njSin(15 * (65536.0F / 60.0F)));

    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 30, 15), "mat:1,1,1,1 ",
                  12) == 0);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 1, 0, 15), "mat:1,1,1,1 ",
                  12) == 0);
    snprintf(expected, sizeof expected, "mat:1,1,1,%g ", pulse);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 29, 15), expected,
                  strlen(expected)) == 0);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 15, 15), expected,
                  strlen(expected)) == 0);
    snprintf(expected, sizeof expected, "mat:1,1,%g,0 ", pulse);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 14, 15), expected,
                  strlen(expected)) == 0);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 0, 15), expected,
                  strlen(expected)) == 0);
    /* others stay white */
    CHECK(strncmp(material_of_time(CHARACTER_SONIC, 0, 14, 15), "mat:1,1,1,1 ",
                  12) == 0);
}

TEST(the_timer_hides_with_the_hud_or_the_rings_and_for_some)
{
    draw_setup();
    hud_hidden = -1;
    hud_draw_timer();
    CHECK_STR(trace, "");
    draw_setup();
    rings_shown = -1;
    hud_draw_timer();
    CHECK_STR(trace, "");
    draw_setup();
    character = CHARACTER_BIG;
    hud_draw_timer();
    CHECK_STR(trace, "");
    draw_setup();
    stage_act = STAGE_ACT(STAGE_SHOOTING1, 0);
    hud_draw_timer();
    CHECK_STR(trace, "");
    draw_setup();
    stage_act = STAGE_ACT(STAGE_SHOOTING2, 1);
    hud_draw_timer();
    CHECK_STR(trace, "");
    draw_setup();
    cart_on = TRUE;
    hud_draw_timer();
    CHECK_STR(trace, "");
    draw_setup();
    stage_act = STAGE_ACT(STAGE_CART, 0);
    hud_draw_timer();
    CHECK(traced("spr:"));
}

TEST(a_minigame_boards_timer_is_its_score)
{
    draw_setup();
    board_on = TRUE;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    score = 1234;
    hud_draw_timer();
    CHECK_STR(trace, "bscore:1234");
    draw_setup();
    board_on = TRUE;
    hud_draw_timer();
    CHECK(traced("spr:"));
}

static Sint8 shown_in_draw;
static Angle blink_in_draw;

static void redrawn(void)
{
    shown_in_draw = rings_shown;
    blink_in_draw = ring_blink;
    rings_shown = -1;
    lives_shown = -1;
    ring_blink += 0x400;
    add("draw");
}

TEST(a_redraw_puts_the_counts_back_and_blinks_half_a_step_back)
{
    counters_setup();
    rings_shown = 3;
    lives_shown = 4;
    ring_blink = 0x1000;
    hud_redraw(redrawn);
    CHECK_STR(trace, "draw");
    CHECK_INT(shown_in_draw, 3);
    CHECK_INT(blink_in_draw, 0xe00);
    CHECK_INT(rings_shown, 3);
    CHECK_INT(lives_shown, 4);
    CHECK_INT(ring_blink, 0x1000);
}

TEST(both_draws)
{
    draw_setup();
    hud_draw_both();
    CHECK(traced("spr:11@16,32"));
    CHECK(traced("@64,33"));
    /* a field's draw hides the counts, and the timer with them */
    draw_setup();
    group = STAGE_GROUP_FIELD;
    hud_draw_both();
    CHECK(!traced("@64,33"));
}

/* ---- a score screen's number, clock and panel ----------------------------- */

static struct hud_number number;

static void number_setup(Uint8 flags, Uint8 place, Uint32 max, Uint32 value)
{
    counters_setup();
    memset(&hud_sprite, 0, sizeof hud_sprite);
    memset(&number, 0, sizeof number);
    number.flags = flags;
    number.place = place;
    number.max = max;
    number.value = value;
    number.pos.x = 100.0F;
    number.pos.y = 200.0F;
    number.scale = 2.0F;
    number.color = 0xffffffff;
}

TEST(a_number_draws_from_its_last_digit_leftward)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 999, 105);
    hud_draw_number(&number);
    CHECK_STR(trace, "filter:0 mat:1,1,1,1 spr:5@132,192*1,1/-1.1c "
                     "spr:0@116,192*1,1/-1.1c spr:1@100,192*1,1/-1.1c "
                     "mat:0,0,0,0 filter:1");
}

TEST(a_number_leaves_its_leading_zeros_out_unless_asked)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 999, 5);
    hud_draw_number(&number);
    CHECK_INT(count_traced("spr:"), 1);
    CHECK(traced("spr:5@132,192"));
    number_setup(NUMBER_CLAMPED | NUMBER_ZEROS, NUMBER_LEFT, 999, 5);
    hud_draw_number(&number);
    CHECK(traced("spr:5@132,192*1,1/-1.1c spr:0@116,192*1,1/-1.1c "
                 "spr:0@100,192*1,1/-1.1c"));
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 999, 0);
    hud_draw_number(&number);
    CHECK_INT(count_traced("spr:"), 1);
    CHECK(traced("spr:0@132,192"));
}

TEST(a_clamped_number_holds_to_its_max_and_takes_its_places)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 99, 1234);
    hud_draw_number(&number);
    CHECK(traced("spr:9@116,192*1,1/-1.1c spr:9@100,192*1,1/-1.1c"));
    CHECK_INT(count_traced("spr:"), 2);
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 10, 10);
    hud_draw_number(&number);
    CHECK(traced("spr:0@116,192*1,1/-1.1c spr:1@100,192*1,1/-1.1c"));
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 9, 10);
    hud_draw_number(&number);
    CHECK_STR(trace, "filter:0 mat:1,1,1,1 spr:9@100,192*1,1/-1.1c "
                     "mat:0,0,0,0 filter:1");
}

TEST(an_unclamped_number_takes_its_places_from_its_value)
{
    number_setup(0, NUMBER_LEFT, 9, 1234);
    hud_draw_number(&number);
    CHECK(traced("spr:4@148,192*1,1/-1.1c spr:3@132,192*1,1/-1.1c "
                 "spr:2@116,192*1,1/-1.1c spr:1@100,192*1,1/-1.1c"));
    number_setup(0, NUMBER_LEFT, 9, 0);
    hud_draw_number(&number);
    CHECK(traced("spr:0@100,192"));
    CHECK_INT(count_traced("spr:"), 1);
}

TEST(a_numbers_scale)
{
    number_setup(NUMBER_SCALED | NUMBER_CLAMPED, NUMBER_LEFT, 99, 42);
    hud_draw_number(&number);
    CHECK_STR(trace, "filter:1 mat:1,1,1,1 spr:2@132,184*2,2/-1.1c "
                     "spr:4@100,184*2,2/-1.1c mat:0,0,0,0 filter:1");
    number_setup(NUMBER_SCALED | NUMBER_CLAMPED, NUMBER_LEFT, 9, 4);
    number.scale = 0.5F;
    hud_draw_number(&number);
    CHECK_STR(trace, "filter:0 mat:1,1,1,1 spr:4@100,196*0.5,0.5/-1.1c "
                     "mat:0,0,0,0 filter:1");
    number_setup(NUMBER_SCALED | NUMBER_CLAMPED, NUMBER_LEFT, 9, 4);
    number.scale = 1.0F;
    hud_draw_number(&number);
    CHECK(strncmp(trace, "filter:0 ", 9) == 0);
}

TEST(a_numbers_place)
{
    /* right: the last digit a digit right of pos */
    number_setup(NUMBER_CLAMPED, NUMBER_RIGHT, 99, 42);
    hud_draw_number(&number);
    CHECK(traced("spr:2@116,192*1,1/-1.1c spr:4@100,192*1,1/-1.1c"));
    /* centered: half the digits either side */
    number_setup(NUMBER_CLAMPED, 0, 999, 123);
    hud_draw_number(&number);
    CHECK(traced("spr:3@116,192*1,1/-1.1c spr:2@100,192*1,1/-1.1c "
                 "spr:1@84,192*1,1/-1.1c"));
    /* top: its top at pos, bottom: its bottom */
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT | NUMBER_TOP, 9, 1);
    hud_draw_number(&number);
    CHECK(traced("spr:1@100,200*"));
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT | NUMBER_BOTTOM, 9, 1);
    hud_draw_number(&number);
    CHECK(traced("spr:1@100,184*"));
    number_setup(NUMBER_CLAMPED | NUMBER_SCALED,
                 NUMBER_LEFT | NUMBER_BOTTOM, 9, 1);
    hud_draw_number(&number);
    CHECK(traced("spr:1@100,168*"));
    number_setup(NUMBER_CLAMPED | NUMBER_SCALED, NUMBER_RIGHT | NUMBER_TOP,
                 99, 12);
    hud_draw_number(&number);
    CHECK(traced("spr:2@132,200*2,2/-1.1c spr:1@100,200*"));
    number_setup(NUMBER_CLAMPED | NUMBER_SCALED, 0, 99, 12);
    hud_draw_number(&number);
    CHECK(traced("spr:2@116,184*2,2/-1.1c spr:1@84,184*"));
    /* top takes the place of bottom, and left of right */
    number_setup(NUMBER_CLAMPED, NUMBER_TOP | NUMBER_BOTTOM | NUMBER_LEFT |
                                     NUMBER_RIGHT, 99, 12);
    hud_draw_number(&number);
    CHECK(traced("spr:2@116,200*"));
}

TEST(a_numbers_depth_puts_it_further_back)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT | 3, 9, 1);
    hud_draw_number(&number);
    CHECK(traced("spr:1@100,192*1,1/-1.4c"));
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT | 7, 9, 1);
    hud_draw_number(&number);
    CHECK(traced("/-1.8c"));
}

TEST(a_numbers_color)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 9, 1);
    number.color = 0x80402010;
    hud_draw_number(&number);
    {
        char expected[96];

        snprintf(expected, sizeof expected, "mat:%g,%g,%g,%g ",
                 128.0F * (1.0F / 255.0F), 64.0F * (1.0F / 255.0F),
                 32.0F * (1.0F / 255.0F), 16.0F * (1.0F / 255.0F));
        CHECK(traced(expected));
    }
}

TEST(a_colon_takes_each_digits_place)
{
    number_setup(NUMBER_CLAMPED | NUMBER_COLON, NUMBER_LEFT, 9, 7);
    hud_draw_number(&number);
    CHECK(traced("spr:10@100,192"));
    CHECK_INT(count_traced("spr:"), 1);
    /* the value, never divided, keeps every colon drawn while it is not 0,
     * and drops all but the first at 0 */
    number_setup(NUMBER_CLAMPED | NUMBER_COLON, NUMBER_LEFT, 99, 7);
    hud_draw_number(&number);
    CHECK_INT(count_traced("spr:10@"), 2);
    number_setup(NUMBER_CLAMPED | NUMBER_COLON, NUMBER_LEFT, 99, 0);
    hud_draw_number(&number);
    CHECK_INT(count_traced("spr:10@"), 1);
}

TEST(a_number_waits_out_the_frames_second_step)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 9, 1);
    frame_step = 1;
    hud_draw_number(&number);
    CHECK_STR(trace, "");
    number_setup(NUMBER_CLAMPED | NUMBER_LATER, NUMBER_LEFT, 9, 1);
    frame_step = 1;
    hud_draw_number(&number);
    CHECK(traced("spr:1@100,192"));
}

TEST(the_clock_draws_minutes_seconds_and_hundredths)
{
    counters_setup();
    memset(&hud_sprite, 0, sizeof hud_sprite);
    time_at(5, 7, 30);
    score_draw_clock(100.0F, 200.0F);
    CHECK_STR(trace,
              "filter:1 mat:1,1,1,1 spr:5@132,184*2,2/-1.1c mat:0,0,0,0 "
              "filter:1 "
              "filter:1 mat:1,1,1,1 spr:10@164,184*2,2/-1.1c mat:0,0,0,0 "
              "filter:1 "
              "filter:1 mat:1,1,1,1 spr:7@228,184*2,2/-1.1c "
              "spr:0@196,184*2,2/-1.1c mat:0,0,0,0 filter:1 "
              "filter:1 mat:1,1,1,1 spr:10@260,184*2,2/-1.1c mat:0,0,0,0 "
              "filter:1 "
              "filter:1 mat:1,1,1,1 spr:0@324,184*2,2/-1.1c "
              "spr:5@292,184*2,2/-1.1c mat:0,0,0,0 filter:1");
    CHECK_INT(time_number.flags, NUMBER_SCALED | NUMBER_CLAMPED);
    CHECK_INT(time_number.max, 99);
}

TEST(the_clocks_minutes_show_both_digits_from_10)
{
    counters_setup();
    memset(&hud_sprite, 0, sizeof hud_sprite);
    time_at(12, 0, 0);
    score_draw_clock(0.0F, 0.0F);
    CHECK(traced("spr:2@32,-16*2,2/-1.1c spr:1@0,-16*"));
    CHECK(traced("spr:0@128,-16*2,2/-1.1c spr:0@96,-16*"));
    CHECK(traced("spr:0@224,-16*2,2/-1.1c spr:0@192,-16*2,2/-1.1c mat:0"));
}

TEST(a_score_time_draws_as_the_clock_does)
{
    struct score_time time = {5, 7, 50, 100.0F, 200.0F};
    char clock[2048];

    counters_setup();
    memset(&hud_sprite, 0, sizeof hud_sprite);
    time_at(5, 7, 30);
    score_draw_clock(100.0F, 200.0F);
    strcpy(clock, trace);
    trace[0] = '\0';
    score_draw_time(time);
    CHECK_STR(trace, clock);
    CHECK_INT(time_number.flags, NUMBER_SCALED | NUMBER_CLAMPED);
    trace[0] = '\0';
    time.minutes = 123;
    time.seconds = 75;
    time.hundredths = 100;
    score_draw_time(time);
    CHECK(traced("spr:9@132,184*2,2/-1.1c spr:9@100,184"));
    CHECK(traced("spr:9@228,184*2,2/-1.1c spr:5@196,184"));
    CHECK(traced("spr:9@324,184*2,2/-1.1c spr:9@292,184"));
}

TEST(a_panel_is_a_fill_in_a_frame)
{
    counters_setup();
    score_draw_back(320.0F, 240.0F, 4.0F, 2.0F);
    CHECK_STR(trace,
              "const:-1,1,1,1 "
              "spr:0@320,240*16,8/-1.5 ^0 "
              "spr:1@400,288*1,1/-1.5 ^0 spr:1@240,288*1,1/-1.5 ^4000 "
              "spr:1@240,192*1,1/-1.5 ^8000 spr:1@400,192*1,1/-1.5 ^c000 "
              "spr:2@320,288*4,1/-1.5 ^0 spr:2@240,240*2,1/-1.5 ^4000 "
              "spr:2@320,192*4,1/-1.5 ^8000 spr:2@400,240*2,1/-1.5 ^c000 "
              "const:0,0,0,0");
    CHECK_PTR(sprite_drawn->tlist, &score_back_texlist);
}

TEST(a_panel_waits_out_the_frames_second_step)
{
    counters_setup();
    frame_step = 1;
    score_draw_back(320.0F, 240.0F, 4.0F, 2.0F);
#ifdef SA_US
    CHECK_STR(trace, "");
#else
    CHECK(traced("const:-1,1,1,1"));
#endif
}

/* ---- the save's record index -------------------------------------------- */

TEST(a_stages_record_index_counts_the_records_before_it)
{
    CHECK_INT(save_stage_index(CHARACTER_SONIC, 1), 0);
    CHECK_INT(save_stage_index(CHARACTER_SONIC, 2), 1);
    CHECK_INT(save_stage_index(CHARACTER_SONIC, 10), 9);
    /* Tails comes after Sonic's ten, and Eggman's none */
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 2), 10);
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 4), 11);
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 9), 14);
    CHECK_INT(save_stage_index(CHARACTER_KNUCKLES, 4), 15);
    CHECK_INT(save_stage_index(CHARACTER_AMY, 3), 20);
    CHECK_INT(save_stage_index(CHARACTER_E102, 1), 23);
    CHECK_INT(save_stage_index(CHARACTER_BIG, 1), 28);
    CHECK_INT(save_stage_index(CHARACTER_BIG, 12), 31);
    /* a stage without a record gives the last record before it */
    CHECK_INT(save_stage_index(CHARACTER_SONIC, 0), -1);
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 3), 10);
}

/* no character's records hold stage 0, the first bit: a table that did
 * would count it as any other */
TEST(a_records_first_bit_counts_as_any_other)
{
    record_stages[CHARACTER_SONIC] |= 1;
    CHECK_INT(save_stage_index(CHARACTER_SONIC, 0), 0);
    CHECK_INT(save_stage_index(CHARACTER_SONIC, 1), 1);
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 2), 11);
    record_stages[CHARACTER_SONIC] &= ~1;
    record_stages[CHARACTER_TAILS] |= 1;
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 0), 10);
    CHECK_INT(save_stage_index(CHARACTER_TAILS, 2), 11);
}

/* ---- the missions -------------------------------------------------------- */

static Bool action(int character_now, int stage, int mission, int minutes,
                   int seconds, int frames)
{
    time_at(minutes, seconds, frames);
    return mission_check_action(character_now, stage, mission);
}

TEST(mission_a_is_under_a_time)
{
    counters_setup();
    CHECK(action(CHARACTER_SONIC, 1, MISSION_A, 1, 59, 59));
    CHECK(!action(CHARACTER_SONIC, 1, MISSION_A, 2, 0, 0));
    CHECK(action(CHARACTER_SONIC, 6, MISSION_A, 4, 59, 59));
    CHECK(!action(CHARACTER_SONIC, 6, MISSION_A, 5, 0, 0));
    /* a stage without a time can't be cleared */
    CHECK(!action(CHARACTER_SONIC, 0, MISSION_A, 0, 0, 0));
    /* Eggman and Tikal take Sonic's times */
    CHECK(action(CHARACTER_EGGMAN, 1, MISSION_A, 1, 59, 59));
    CHECK(!action(CHARACTER_TIKAL, 1, MISSION_A, 2, 0, 0));
    /* Tails' is his race, won */
    CHECK(action(CHARACTER_TAILS, 1, MISSION_A, 99, 0, 0));
}

TEST(knuckles_and_amy_take_their_own_times)
{
    counters_setup();
    CHECK(action(CHARACTER_KNUCKLES, 4, MISSION_A, 0, 59, 59));
    CHECK(!action(CHARACTER_KNUCKLES, 4, MISSION_A, 1, 0, 1));
    CHECK(action(CHARACTER_AMY, 12, MISSION_A, 6, 29, 59));
    CHECK(!action(CHARACTER_AMY, 12, MISSION_A, 6, 30, 1));
    /* the US release clears the time itself, and so a stage without one
     * at a time of 0 */
#ifdef SA_US
    CHECK(action(CHARACTER_AMY, 1, MISSION_A, 0, 0, 0));
    CHECK(action(CHARACTER_KNUCKLES, 4, MISSION_A, 1, 0, 0));
    CHECK(action(CHARACTER_AMY, 12, MISSION_A, 6, 30, 0));
#else
    CHECK(!action(CHARACTER_AMY, 1, MISSION_A, 0, 0, 0));
    CHECK(!action(CHARACTER_KNUCKLES, 4, MISSION_A, 1, 0, 0));
    CHECK(!action(CHARACTER_AMY, 12, MISSION_A, 6, 30, 0));
#endif
}

TEST(e102s_mission_a_is_a_time_left)
{
    counters_setup();
    CHECK(action(CHARACTER_E102, 1, MISSION_A, 3, 0, 1));
    CHECK(!action(CHARACTER_E102, 1, MISSION_A, 2, 59, 59));
    /* on a stage without a time, any time left clears it, and in the US
     * release none at all fails */
#ifdef SA_US
    CHECK(!action(CHARACTER_E102, 1, MISSION_A, 3, 0, 0));
    CHECK(!action(CHARACTER_E102, 4, MISSION_A, 0, 0, 0));
    CHECK(action(CHARACTER_E102, 4, MISSION_A, 0, 0, 1));
#else
    CHECK(action(CHARACTER_E102, 1, MISSION_A, 3, 0, 0));
    CHECK(action(CHARACTER_E102, 4, MISSION_A, 0, 0, 0));
#endif
}

TEST(bigs_missions_are_his_fish)
{
    counters_setup();
    biggest_fish = 2001;
    CHECK(action(CHARACTER_BIG, 1, MISSION_A, 0, 0, 0));
    biggest_fish = 1999;
    CHECK(!action(CHARACTER_BIG, 1, MISSION_A, 0, 0, 0));
    biggest_fish = 1001;
    CHECK(action(CHARACTER_BIG, 1, MISSION_B, 0, 0, 0));
    biggest_fish = 999;
    CHECK(!action(CHARACTER_BIG, 1, MISSION_B, 0, 0, 0));
    /* the US release clears the weight itself */
    biggest_fish = 2000;
#ifdef SA_US
    CHECK(action(CHARACTER_BIG, 1, MISSION_A, 0, 0, 0));
#else
    CHECK(!action(CHARACTER_BIG, 1, MISSION_A, 0, 0, 0));
#endif
    biggest_fish = 1000;
#ifdef SA_US
    CHECK(action(CHARACTER_BIG, 1, MISSION_B, 0, 0, 0));
#else
    CHECK(!action(CHARACTER_BIG, 1, MISSION_B, 0, 0, 0));
#endif
}

TEST(mission_b_is_50_rings_or_for_knuckles_no_hint)
{
    counters_setup();
    rings = 50;
    CHECK(action(CHARACTER_SONIC, 1, MISSION_B, 0, 0, 0));
    CHECK(action(CHARACTER_AMY, 1, MISSION_B, 0, 0, 0));
    rings = 49;
    CHECK(!action(CHARACTER_SONIC, 1, MISSION_B, 0, 0, 0));
    CHECK(!action(CHARACTER_E102, 1, MISSION_B, 0, 0, 0));
    hints_used = 0;
    CHECK(action(CHARACTER_KNUCKLES, 1, MISSION_B, 0, 0, 0));
    hints_used = 1;
    rings = 99;
    CHECK(!action(CHARACTER_KNUCKLES, 1, MISSION_B, 0, 0, 0));
    hints_used = -1;
    CHECK(!action(CHARACTER_KNUCKLES, 1, MISSION_B, 0, 0, 0));
}

TEST(mission_c_is_the_clear_and_no_other_is_won)
{
    counters_setup();
    CHECK(action(CHARACTER_SONIC, 0, MISSION_C, 99, 0, 0));
    CHECK(action(CHARACTER_BIG, 0, MISSION_C, 99, 0, 0));
    CHECK(!action(CHARACTER_SONIC, 1, 3, 0, 0, 0));
    CHECK(!action(CHARACTER_SONIC, 1, -1, 0, 0, 0));
}

TEST(a_minigames_missions_are_scores)
{
    static const struct {
        int stage;
        int needed;
    } stages[] = {{STAGE_PRACTICE, 3000},
                  {STAGE_SHOOTING1, 8000},
                  {STAGE_SHOOTING2, 20000},
                  {STAGE_ICECAP, 9000},
                  {1, 9000}};
    int i;

    for (i = 0; i < 5; i++) {
        counters_setup();
        score = stages[i].needed;
        CHECK(mission_check(CHARACTER_SONIC, stages[i].stage, MISSION_A));
        score = stages[i].needed - 1;
        CHECK(!mission_check(CHARACTER_SONIC, stages[i].stage, MISSION_A));
        score = 0;
        CHECK(mission_check(CHARACTER_SONIC, stages[i].stage, MISSION_B));
        score = -1;
        CHECK(!mission_check(CHARACTER_SONIC, stages[i].stage, MISSION_B));
        score = 999999;
        CHECK(mission_check(CHARACTER_SONIC, stages[i].stage, MISSION_C));
        score = 999998;
        CHECK(!mission_check(CHARACTER_SONIC, stages[i].stage, MISSION_C));
        CHECK(!mission_check(CHARACTER_SONIC, stages[i].stage, 3));
    }
}

/* ---- the trial's times and the screen's end ------------------------------ */

TEST(the_trials_times_clear_and_its_count_stays)
{
    int i;

    counters_setup();
    for (i = 0; i < TRIAL_TIMES; i++) {
        trial_times[i].minutes = i + 1;
        trial_times[i].seconds = i + 2;
        trial_times[i].frames = i + 3;
    }
    trial_count = 4;
    trial_times_clear();
    for (i = 0; i < TRIAL_TIMES; i++) {
        CHECK_INT(trial_times[i].minutes, 0);
        CHECK_INT(trial_times[i].seconds, 0);
        CHECK_INT(trial_times[i].frames, 0);
    }
    CHECK_INT(trial_count, 4);
}

TEST(a_score_screen_is_marked_ended_from_its_wait)
{
    struct task task;
    struct task_work work;

    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    work.mode = SCORE_WAIT - 1;
    work.submode = 3;
    CHECK(!score_mark_ended(&task));
    CHECK_INT(work.submode, 3);
    work.mode = SCORE_WAIT;
    CHECK(score_mark_ended(&task));
    CHECK_INT(work.submode, -1);
    work.mode = SCORE_END;
    work.submode = 3;
    CHECK(score_mark_ended(&task));
    CHECK_INT(work.submode, -1);
}

/* ---- each place's own digit --------------------------------------------------- */

/* the pictures drawn, in order, as "1 0 0" */
static const char *pictures(void)
{
    static char text[128];
    const char *at = trace;
    size_t used = 0;

    text[0] = '\0';
    while ((at = strstr(at, "spr:")) != NULL) {
        used += snprintf(text + used, sizeof text - used, "%s%d",
                         used != 0 ? " " : "", atoi(at + 4));
        at += 4;
    }
    return text;
}

TEST(each_place_draws_its_own_digit)
{
    digits_at(10, 2);
    CHECK_STR(pictures(), "1 0");
    digits_at(100, 3);
    CHECK_STR(pictures(), "1 0 0");
    digits_at(1000, 4);
    CHECK_STR(pictures(), "1 0 0 0");
    digits_at(1234, 4);
    CHECK_STR(trace, "spr:1@10,20*1,1/-1.501c spr:2@26,20*1,1/-1.502c "
                     "spr:3@42,20*1,1/-1.503c spr:4@58,20*1,1/-1.504c");
    digits_at(10000, 5);
    CHECK_STR(pictures(), "1 0 0 0 0");
    digits_at(11000, 5);
    CHECK_STR(pictures(), "1 1 0 0 0");
    /* six places hold 100000 to 99999 too */
    digits_at(100000, 6);
    CHECK_STR(pictures(), "9 9 9 9 9");
    digits_at(99999, 6);
    CHECK_STR(pictures(), "9 9 9 9 9");
}

TEST(lives_at_the_edges_of_0)
{
    counters_setup();
    lives = -1;
    lives_add(0);
#ifdef SA_US
    CHECK_INT(lives, -1);
#else
    CHECK_INT(lives, 127);
#endif
    counters_setup();
    lives = -1;
    lives_add(1);
    CHECK_INT(lives, 0);
    counters_setup();
    lives = 1;
    lives_add(-1);
    CHECK_INT(lives, 0);
}

TEST(rings_within_a_hundred_give_no_life)
{
    counters_setup();
    rings = 100;
    lives = 1;
    ring_add(10);
    CHECK_INT(lives, 1);
    CHECK_STR(trace, "");
    counters_setup();
    rings = 199;
    lives = 1;
    ring_add(1);
    CHECK_INT(lives, 2);
}

TEST(e102s_time_borrows_only_past_0)
{
    counters_setup();
    character = CHARACTER_E102;
    time_running = 1;
    time_at(0, 5, 1);
    time_step();
    check_time(0, 5, 0);
    time_at(0, 1, 0);
    time_step();
    check_time(0, 0, 59);
    time_at(1, 0, 0);
    time_step();
    check_time(0, 59, 59);
}

TEST(e102_beeps_down_to_his_last_second)
{
    counters_setup();
    character = CHARACTER_E102;
    time_running = 1;
    time_at(0, 1, 30);
    beep_timer = 1;
    time_step();
    CHECK_STR(trace, "play:779");
    /* a timer above 1 counts down first */
    counters_setup();
    character = CHARACTER_E102;
    time_running = 1;
    time_at(0, 8, 30);
    beep_timer = 2;
    time_step();
    CHECK_STR(trace, "");
    CHECK_INT(beep_timer, 1);
}

TEST(e102s_pulse_starts_under_a_minute_and_30_seconds)
{
    /* at frame 0 the pulse is dark: its blue 0 */
    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 30, 0), "mat:1,1,1,1 ",
                  12) == 0);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 1, 0, 0), "mat:1,1,1,1 ",
                  12) == 0);
    CHECK(strncmp(material_of_time(CHARACTER_E102, 0, 29, 0), "mat:1,1,1,0 ",
                  12) == 0);
}

TEST(the_timers_tens_are_their_own_digits)
{
    draw_setup();
    time_at(10, 10, 0);
    hud_draw_timer();
    CHECK(traced("spr:1@64,33*1,1/-2.001c spr:0@80,33*1,1/-2c "
                 "spr:10@96,33*1,1/-2.001c spr:1@112,33*1,1/-2c "
                 "spr:0@128,33*1,1/-2.001c"));
}

TEST(the_clocks_seconds_hold_to_59)
{
    counters_setup();
    memset(&hud_sprite, 0, sizeof hud_sprite);
    time_at(0, 60, 0);
    score_draw_clock(0.0F, 0.0F);
    CHECK(traced("spr:9@128,-16*2,2/-1.1c spr:5@96,-16*"));
}

TEST(a_clamped_numbers_places_come_from_its_max)
{
    number_setup(NUMBER_CLAMPED, NUMBER_LEFT, 100, 100);
    hud_draw_number(&number);
    CHECK_STR(pictures(), "0 0 1");
}

