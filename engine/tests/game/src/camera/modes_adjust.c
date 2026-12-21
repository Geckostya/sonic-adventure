/* src/camera/modes.c's adjust modes, which ease the camera from where it was
 * to where the mode put it: NONE, NORMAL (the turn's quarter, its bounds and
 * the distance from where player 0 was), SLOW (its own bounds and the move
 * that settles), TIME (120 steps, swept), and the THREE and RELATIVE eases
 * (their table, the start, the lead and its blend, the ease about player
 * 0, the turn and the bounds off the aim). also the mode list, and the
 * empty steps */
/* the US side of camera_step_board hands njPushMatrix _unit_matrix_ itself,
 * an array where the matrix's address is wanted (src/camera/modes.c:1076).
 * it decays to the same address, which SHC takes without a word; clang
 * makes the mismatch an error */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#include "camera/modes.c"
#pragma clang diagnostic pop

#include "modes_fakes.h"

static struct task_work work;
static struct task_work last;
static struct camera_adjust_work adj;

static void adjust_setup(void)
{
    setup();
    memset(&work, 0, sizeof work);
    memset(&last, 0, sizeof last);
    memset(&adj, 0, sizeof adj);
}

/* ---- NONE ------------------------------------------------------------------ */

TEST(none_leaves_all_as_the_mode_put_it)
{
    adjust_setup();
    set_pos(&work.pos, 3.0F, 4.0F, 12.0F);
    work.ang.y = 0x1234;
    camera_state_record.ang_y = 0x55;
    camera_adjust_none(&work, &last, &adj);
    CHECK_POINT(work.pos, 3.0F, 4.0F, 12.0F);
    CHECK_INT(work.ang.y, 0x1234);
    CHECK_INT(camera_state_record.ang_y, 0x55);
    CHECK_STR(trace, "");
    camera_step_none(NULL);
    fun_8c02548c();
    CHECK_STR(trace, "");
}

/* ---- NORMAL ---------------------------------------------------------------- */

/* NORMAL with the angles alike, so only the distance and the target change */
static void normal_distance(Float work_z, Float last_z, Float past_z)
{
    adjust_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 0.0F);
    set_pos(&work.pos, 1.0F, 2.0F, work_z);
    set_pos(&last.pos, 1.0F, 2.0F, last_z);
    set_pos(&history[2], 1.0F, 2.0F, past_z);
    camera_adjust_normal(&work, &last, &adj);
}

TEST(normal_eases_the_distance_a_third_of_the_way_out)
{
    normal_distance(100.0F, 50.0F, 0.0F);
    CHECK(traced("history:2"));
    CHECK_FLOAT(camera_state_record.distance, 65.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 17.0F, 0.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_from_target, 1);
    /* camera_place_from_target placed the work */
    CHECK_POINT(work.pos, 1.0F, 17.0F, 65.0F);
}

TEST(normal_eases_the_distance_in)
{
    normal_distance(10.0F, 50.0F, 0.0F);
    CHECK_NEAR(camera_state_record.distance, 38.0F, 0.0001);
}

TEST(normal_measures_from_where_player_0_was)
{
    /* the work is 30 from him, and last 50 from where he was */
    normal_distance(30.0F, 60.0F, 10.0F);
    CHECK_NEAR(camera_state_record.distance, 44.0F, 0.0001);
}

TEST(normal_keeps_at_least_20)
{
    normal_distance(5.0F, 5.0F, 0.0F);
    CHECK_FLOAT(camera_state_record.distance, 20.0F);
    normal_distance(19.0F, 21.0F, 0.0F);
    CHECK_NEAR(camera_state_record.distance, 20.4F, 0.0001);
}

TEST(normal_keeps_its_ang_z_level)
{
    adjust_setup();
    camera_state_record.ang_z = 0x300;
    work.ang.z = 0x200;
    camera_adjust_normal(&work, &last, &adj);
    CHECK_INT(camera_state_record.ang_z, 0);
}

/* NORMAL's y turn from last's angle to work's, with adj's last turn */
static void normal_y(int from, int to, int turn)
{
    adjust_setup();
    last.ang.y = from;
    work.ang.y = to;
    adj.turn_y = turn;
    adj.flags = 0x7f;
    camera_state_record.ang_y = 0x7777;
    camera_adjust_normal(&work, &last, &adj);
}

TEST(normal_takes_a_y_angle_within_64_whole)
{
    normal_y(37, 100, 50);
    CHECK_INT(camera_state_record.ang_y, 100);
    CHECK_INT(adj.turn_y, 0);
    /* 0x40 cleared; the x angles agree, which clears 0x20 */
    CHECK_INT(adj.flags, 0x1f);
    normal_y(100, 37, 50);
    CHECK_INT(camera_state_record.ang_y, 37);
    CHECK_INT(adj.turn_y, 0);
}

TEST(normal_turns_y_a_quarter_from_64)
{
    normal_y(1000, 1064, 0);
    CHECK_INT(camera_state_record.ang_y, 1016);
    CHECK_INT(adj.turn_y, 16);
    CHECK_INT(adj.flags, 0x5f);
    normal_y(1000, 936, 0);
    CHECK_INT(camera_state_record.ang_y, 984);
    CHECK_INT(adj.turn_y, -16);
}

TEST(normal_turns_y_no_more_than_64_past_its_last_turn)
{
    normal_y(0, 0x1000, 0);
    CHECK_INT(camera_state_record.ang_y, 64);
    CHECK_INT(adj.turn_y, 64);
    normal_y(0x2000, 0x1000, 0);
    CHECK_INT(camera_state_record.ang_y, 0x2000 - 64);
    CHECK_INT(adj.turn_y, -64);
    normal_y(0, 0x100, 0x40);
    CHECK_INT(adj.turn_y, 0x40);
    normal_y(0x1000, 0xf00, -0x40);
    CHECK_INT(adj.turn_y, -0x40);
}

TEST(normal_turns_y_no_more_than_0x100)
{
    normal_y(0, 0x1000, 0xff);
    CHECK_INT(adj.turn_y, 0x100);
    CHECK_INT(camera_state_record.ang_y, 0x100);
    normal_y(0x2000, 0x1000, -0xff);
    CHECK_INT(adj.turn_y, -0x100);
    CHECK_INT(camera_state_record.ang_y, 0x1f00);
    normal_y(0, 0x1000, 0xc0);
    CHECK_INT(adj.turn_y, 0x100);
    normal_y(0, 0x1000, 0xbf);
    CHECK_INT(adj.turn_y, 0xff);
    normal_y(0x2000, 0x1000, -0xbf);
    CHECK_INT(adj.turn_y, -0xff);
}

TEST(normal_bounds_y_at_0x100_itself)
{
    normal_y(0, 0x1000, 0xc1);
    CHECK_INT(adj.turn_y, 0x100);
    normal_y(0x2000, 0x1000, -0xc1);
    CHECK_INT(adj.turn_y, -0x100);
}

TEST(normal_takes_y_the_short_way_round)
{
    normal_y(0xfff0, 0x10, 0);
    CHECK_INT(camera_state_record.ang_y, 0x10);
    normal_y(0x100, 0xff00, 0);
    CHECK_INT(adj.turn_y, -64);
    CHECK_INT(camera_state_record.ang_y, 0xc0);
    normal_y(0xff00, 0x100, 0);
    CHECK_INT(adj.turn_y, 64);
    CHECK_INT(camera_state_record.ang_y, 0xff40);
}

TEST(normal_leaves_a_turned_y_as_the_mode_set_it)
{
    adjust_setup();
    last.ang.y = 0;
    work.ang.y = 0x1000;
    adj.turn_y = 33;
    adj.flags = 0x40;
    camera_state_record.flags = CAMERA_TURNED | 0x10;
    camera_state_record.ang_y = 0x777;
    camera_adjust_normal(&work, &last, &adj);
    CHECK_INT(camera_state_record.flags, 0x10);
    CHECK_INT(camera_state_record.ang_y, 0x777);
    CHECK_INT(adj.turn_y, 33);
    /* the x angles agree, which clears 0x20 only */
    CHECK_INT(adj.flags, 0x40);
}

/* NORMAL's x turn, as normal_y's */
static void normal_x(int from, int to, int turn)
{
    adjust_setup();
    last.ang.x = from;
    work.ang.x = to;
    adj.turn_x = turn;
    adj.flags = 0x7f;
    camera_adjust_normal(&work, &last, &adj);
}

TEST(normal_takes_an_x_angle_within_128_whole)
{
    normal_x(10, 137, 9);
    CHECK_INT(camera_state_record.ang_x, 137);
    CHECK_INT(adj.turn_x, 0);
    CHECK_INT(adj.flags, 0x1f);
    normal_x(137, 10, 9);
    CHECK_INT(camera_state_record.ang_x, 10);
}

TEST(normal_turns_x_a_quarter_from_128)
{
    normal_x(1000, 1128, 0);
    CHECK_INT(camera_state_record.ang_x, 1032);
    CHECK_INT(adj.turn_x, 32);
    /* the y angles agree, which clears 0x40 */
    CHECK_INT(adj.flags, 0x3f);
    normal_x(1000, 872, 0);
    CHECK_INT(camera_state_record.ang_x, 968);
    CHECK_INT(adj.turn_x, -32);
}

TEST(normal_turns_x_no_more_than_128_past_its_last_turn)
{
    normal_x(0, 0x1000, 0);
    CHECK_INT(adj.turn_x, 128);
    CHECK_INT(camera_state_record.ang_x, 128);
    normal_x(0x2000, 0x1000, 0);
    CHECK_INT(adj.turn_x, -128);
    CHECK_INT(camera_state_record.ang_x, 0x2000 - 128);
    normal_x(0, 0x200, 0x60);
    CHECK_INT(adj.turn_x, 0x80);
    normal_x(0x1000, 0xe00, -0x60);
    CHECK_INT(adj.turn_x, -0x80);
}

TEST(normal_turns_x_no_more_than_0x200)
{
    normal_x(0, 0x2000, 0x1ff);
    CHECK_INT(adj.turn_x, 0x200);
    normal_x(0x4000, 0x2000, -0x1ff);
    CHECK_INT(adj.turn_x, -0x200);
    CHECK_INT(camera_state_record.ang_x, 0x3e00);
    normal_x(0, 0x2000, 0x17f);
    CHECK_INT(adj.turn_x, 0x1ff);
    normal_x(0x4000, 0x2000, -0x17f);
    CHECK_INT(adj.turn_x, -0x1ff);
}

TEST(normal_bounds_x_at_0x200_itself)
{
    normal_x(0, 0x2000, 0x181);
    CHECK_INT(adj.turn_x, 0x200);
    normal_x(0x4000, 0x2000, -0x181);
    CHECK_INT(adj.turn_x, -0x200);
}

TEST(normal_takes_x_the_short_way_round)
{
    normal_x(0xffc0, 0x30, 0);
    CHECK_INT(camera_state_record.ang_x, 0x30);
    normal_x(0x200, 0xfe00, 0);
    CHECK_INT(adj.turn_x, -128);
}

/* ---- SLOW ------------------------------------------------------------------ */

static void slow_y(int from, int to, int turn)
{
    adjust_setup();
    last.ang.y = from;
    work.ang.y = to;
    adj.turn_y = turn;
    adj.flags = 0x7f;
    camera_adjust_slow(&work, &last, &adj);
}

static void slow_x(int from, int to, int turn)
{
    adjust_setup();
    last.ang.x = from;
    work.ang.x = to;
    adj.turn_x = turn;
    adj.flags = 0x7f;
    camera_adjust_slow(&work, &last, &adj);
}

TEST(slow_takes_a_y_angle_within_0x180_whole)
{
    slow_y(0, 0x17f, 5);
    CHECK_INT(camera_state_record.ang_y, 0x17f);
    CHECK_INT(adj.turn_y, 0);
    CHECK_INT(adj.flags, 0x1f);
    slow_y(0x17f, 0, 5);
    CHECK_INT(camera_state_record.ang_y, 0);
}

TEST(slow_turns_y_a_quarter_from_0x180)
{
    slow_y(0, 0x180, 0);
    CHECK_INT(adj.turn_y, 0x60);
    CHECK_INT(camera_state_record.ang_y, 0x60);
    CHECK_INT(adj.flags, 0x5f);
    slow_y(0x180, 0, 0);
    CHECK_INT(adj.turn_y, -0x60);
    CHECK_INT(camera_state_record.ang_y, 0x120);
}

TEST(slow_turns_y_no_more_than_0x180_past_its_last_turn_and_no_further_bound)
{
    slow_y(0, 0x2000, 0);
    CHECK_INT(adj.turn_y, 0x180);
    slow_y(0, 0x2000, 0x400);
    CHECK_INT(adj.turn_y, 0x580);
    CHECK_INT(camera_state_record.ang_y, 0x580);
    slow_y(0x4000, 0x2000, -0x400);
    CHECK_INT(adj.turn_y, -0x580);
    CHECK_INT(camera_state_record.ang_y, 0x4000 - 0x580);
    slow_y(0x4000, 0x2000, 0);
    CHECK_INT(adj.turn_y, -0x180);
    slow_y(0x1000, 0x800, -0x200);
    CHECK_INT(adj.turn_y, -0x200);
}

TEST(slow_turns_from_lasts_angles)
{
    slow_y(0x1000, 0x3000, 0x400);
    CHECK_INT(camera_state_record.ang_y, 0x1580);
    slow_x(0x1000, 0x1100, 0);
    CHECK_INT(camera_state_record.ang_x, 0x1020);
    slow_x(0x1000, 0x3000, 0x1e1);
    CHECK_INT(adj.turn_x, 0x200);
    CHECK_INT(camera_state_record.ang_x, 0x1200);
    slow_x(0x3000, 0x1000, -0x1e1);
    CHECK_INT(adj.turn_x, -0x200);
}

TEST(slow_leaves_a_turned_y)
{
    adjust_setup();
    work.ang.y = 0x2000;
    camera_state_record.flags = CAMERA_TURNED;
    camera_state_record.ang_y = 0x99;
    adj.turn_y = 7;
    camera_adjust_slow(&work, &last, &adj);
    CHECK_INT(camera_state_record.flags, 0);
    CHECK_INT(camera_state_record.ang_y, 0x99);
    CHECK_INT(adj.turn_y, 7);
}

TEST(slow_takes_an_x_angle_within_32_whole)
{
    slow_x(0, 31, 3);
    CHECK_INT(camera_state_record.ang_x, 31);
    CHECK_INT(adj.turn_x, 0);
    CHECK_INT(adj.flags, 0x1f);
    slow_x(31, 0, 3);
    CHECK_INT(camera_state_record.ang_x, 0);
}

TEST(slow_turns_x_a_quarter_from_32)
{
    slow_x(0, 32, 0);
    CHECK_INT(adj.turn_x, 8);
    CHECK_INT(camera_state_record.ang_x, 8);
    CHECK_INT(adj.flags, 0x3f);
    slow_x(32, 0, 0);
    CHECK_INT(adj.turn_x, -8);
    CHECK_INT(camera_state_record.ang_x, 24);
}

TEST(slow_turns_x_no_more_than_32_past_its_last_turn)
{
    slow_x(0, 0x1000, 0);
    CHECK_INT(adj.turn_x, 32);
    slow_x(0x1000, 0, 0);
    CHECK_INT(adj.turn_x, -32);
    slow_x(0, 0x100, 0x30);
    CHECK_INT(adj.turn_x, 0x40);
    slow_x(0x100, 0, -0x30);
    CHECK_INT(adj.turn_x, -0x40);
}

TEST(slow_turns_x_no_more_than_0x200)
{
    slow_x(0, 0x2000, 0x1f0);
    CHECK_INT(adj.turn_x, 0x200);
    CHECK_INT(camera_state_record.ang_x, 0x200);
    slow_x(0x4000, 0x2000, -0x1f0);
    CHECK_INT(adj.turn_x, -0x200);
    CHECK_INT(camera_state_record.ang_x, 0x3e00);
    slow_x(0, 0x2000, 0x1df);
    CHECK_INT(adj.turn_x, 0x1ff);
    slow_x(0x4000, 0x2000, -0x1df);
    CHECK_INT(adj.turn_x, -0x1ff);
}

/* SLOW's move from last at the origin to work 10 along x */
static void slow_move(Float distance, Float move)
{
    adjust_setup();
    set_pos(&work.pos, distance, 0.0F, 0.0F);
    adj.move = move;
    camera_state_record.ang_z = 9;
    camera_adjust_slow(&work, &last, &adj);
}

TEST(slow_settles_on_the_work_within_0_7)
{
    slow_move(10.0F, 9.5F);
    CHECK_POINT(camera_state_record.pos, 10.0F, 0.0F, 0.0F);
    CHECK_FLOAT(adj.move, 0.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_at_angles, 1);
    CHECK_POINT(work.pos, 10.0F, 0.0F, 0.0F);
    slow_move(10.0F, 10.5F);
    CHECK_POINT(camera_state_record.pos, 10.0F, 0.0F, 0.0F);
    CHECK_FLOAT(adj.move, 0.0F);
}

TEST(slow_gathers_speed_0_7_a_step)
{
    slow_move(100.0F, 0.0F);
    CHECK_NEAR(adj.move, 0.7F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 0.7F, 0.0F, 0.0F);
    slow_move(100.0F, 10.0F);
    CHECK_NEAR(adj.move, 10.7F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 10.7F, 0.0F, 0.0F);
}

TEST(slow_moves_no_more_than_a_quarter_of_the_gap)
{
    slow_move(10.0F, 9.25F);
    CHECK_NEAR(adj.move, 0.1875F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 0.1875F, 0.0F, 0.0F);
}

TEST(slow_moves_no_more_than_80)
{
    slow_move(1000.0F, 79.9F);
    CHECK_FLOAT(adj.move, 80.0F);
    CHECK_POINT(camera_state_record.pos, 80.0F, 0.0F, 0.0F);
}

TEST(slow_past_the_work_slows_0_7_and_overshoots)
{
    slow_move(10.0F, 50.0F);
    CHECK_NEAR(adj.move, 49.3F, 0.0001);
    CHECK_POINT(camera_state_record.pos, 49.3F, 0.0F, 0.0F);
}

TEST(slow_settles_only_inside_0_7)
{
    /* 1 less 0.3F is 0.7F to the bit, and so is 0.25 less 0.95F */
    slow_move(1.0F, 0.3F);
    CHECK_NEAR(adj.move, 0.175F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 0.175F, 0.0F, 0.0F);
    slow_move(0.25F, 0.95F);
    CHECK_NEAR(adj.move, 0.25F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 0.25F, 0.0F, 0.0F);
}

TEST(slow_with_no_way_to_go_stays_at_last)
{
    adjust_setup();
    set_pos(&last.pos, 4.0F, 5.0F, 6.0F);
    work.pos = last.pos;
    adj.move = 5.0F;
    camera_adjust_slow(&work, &last, &adj);
    CHECK_NEAR(adj.move, 4.3F, 0.0001);
    CHECK_POINT(camera_state_record.pos, 4.0F, 5.0F, 6.0F);
}

TEST(slow_moves_along_the_way_in_3d)
{
    adjust_setup();
    set_pos(&last.pos, 1.0F, 1.0F, 1.0F);
    set_pos(&work.pos, 4.0F, 5.0F, 1.0F);
    adj.move = 1.3F;
    camera_adjust_slow(&work, &last, &adj);
    CHECK_NEAR(adj.move, 0.925F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 1.555F, 1.74F, 1.0F);
    adjust_setup();
    set_pos(&last.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&work.pos, 3.0F, 6.0F, 7.0F);
    camera_adjust_slow(&work, &last, &adj);
    CHECK_NEAR(adj.move, 0.7F, 0.00001);
    CHECK_POINT(camera_state_record.pos, 1.0F + 0.7F / 3.0F,
                2.0F + 1.4F / 3.0F, 3.0F + 1.4F / 3.0F);
}

/* ---- TIME ------------------------------------------------------------------ */

static void time_at(int steps)
{
    adjust_setup();
    set_pos(&player.pos, 0.0F, 0.0F, -100.0F);
    set_pos(&last.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&work.pos, 40.0F, 20.0F, 0.0F);
    last.ang.x = 0;
    work.ang.x = 0x1000;
    last.ang.y = 0xf000;
    work.ang.y = 0x1000;
    last.ang.z = 0x400;
    work.ang.z = 0x200;
    adj.steps = steps;
    adjust_mode = CAMERA_ADJUST_TIME;
}

TEST(time_goes_a_share_of_the_way_by_its_steps)
{
    time_at(60);
    camera_adjust_time(&work, &last, &adj);
    CHECK_POINT(work.pos, 20.0F, 10.0F, 50.0F);
    CHECK_INT(work.ang.x, 0x800);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(work.ang.z, 0x300);
    CHECK_INT(adjust_mode, CAMERA_ADJUST_TIME);
    CHECK(!traced("adjust:"));
}

TEST(time_goes_from_last_in_3d)
{
    time_at(30);
    set_pos(&last.pos, 2.0F, 4.0F, 6.0F);
    set_pos(&work.pos, 10.0F, 20.0F, 30.0F);
    set_pos(&player.pos, 0.0F, 0.0F, -1000.0F);
    camera_adjust_time(&work, &last, &adj);
    CHECK(traced("sweep:8@2,4,6+2,4,6"));
    CHECK_POINT(work.pos, 4.0F, 8.0F, 12.0F);
}

TEST(time_starts_where_the_camera_was)
{
    time_at(0);
    camera_adjust_time(&work, &last, &adj);
    CHECK_POINT(work.pos, 0.0F, 0.0F, 100.0F);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.y, 0xf000);
    CHECK_INT(work.ang.z, 0x400);
}

TEST(time_arrives_at_120_steps_and_ends)
{
    time_at(119);
    camera_adjust_time(&work, &last, &adj);
    CHECK(!traced("adjust:"));
    time_at(120);
    camera_adjust_time(&work, &last, &adj);
    CHECK_STR(strstr(trace, "adjust"), "adjust:0 sweep:4@0,0,100+40,20,-100");
    CHECK_POINT(work.pos, 40.0F, 20.0F, 0.0F);
    CHECK_INT(work.ang.y, 0x1000);
    time_at(500);
    camera_adjust_time(&work, &last, &adj);
    CHECK(traced("adjust:0"));
    CHECK_POINT(work.pos, 40.0F, 20.0F, 0.0F);
}

TEST(time_sweeps_its_move_and_stops_at_a_hit)
{
    time_at(120);
    queue_sweep(TRUE, 0.25F);
    camera_adjust_time(&work, &last, &adj);
    CHECK_POINT(work.pos, 10.0F, 5.0F, 75.0F);
}

TEST(time_sweeps_wider_moving_away_from_player_0)
{
    time_at(120);
    set_pos(&player.pos, 0.0F, 0.0F, 120.0F);
    queue_sweep(TRUE, 0.5F);
    camera_adjust_time(&work, &last, &adj);
    CHECK(traced("sweep:8@0,0,100"));
    CHECK_POINT(work.pos, 20.0F, 10.0F, 50.0F);
}

#ifdef SA_US
TEST(us_time_eases_through_a_hit_while_a_trigger_is_held)
{
    time_at(120);
    pad_records[0].on = PDD_DGT_TL;
    queue_sweep(TRUE, 0.25F);
    camera_adjust_time(&work, &last, &adj);
    CHECK_POINT(work.pos, 4.0F, 2.0F, 90.0F);
    time_at(120);
    set_pos(&player.pos, 0.0F, 0.0F, 120.0F);
    pad_records[0].on = PDD_DGT_TR;
    queue_sweep(TRUE, 0.25F);
    camera_adjust_time(&work, &last, &adj);
    CHECK(traced("sweep:8@"));
    CHECK_POINT(work.pos, 4.0F, 2.0F, 90.0F);
}

TEST(us_time_with_a_trigger_and_no_hit_goes_all_the_way)
{
    time_at(120);
    pad_records[0].on = PDD_DGT_TL;
    camera_adjust_time(&work, &last, &adj);
    CHECK_POINT(work.pos, 40.0F, 20.0F, 0.0F);
}
#endif

/* ---- the THREE and RELATIVE eases ----------------------------------------- */

TEST(the_eases_by_adjust_mode)
{
    static const struct {
        int adjust;
        Bool sweeps;
        Float steps;
        int blend;
    } want[] = {
        {CAMERA_ADJUST_THREE1, 0, 60.0F, 0},
        {CAMERA_ADJUST_THREE1C, 1, 60.0F, 0},
        {CAMERA_ADJUST_THREE2, 0, 180.0F, 3},
        {CAMERA_ADJUST_THREE2C, 1, 180.0F, 3},
        {CAMERA_ADJUST_THREE3, 0, 600.0F, 10},
        {CAMERA_ADJUST_THREE3C, 1, 600.0F, 10},
        {CAMERA_ADJUST_THREE4, 0, 1800.0F, 30},
        {CAMERA_ADJUST_THREE4C, 1, 1800.0F, 30},
        {CAMERA_ADJUST_THREE5, 0, 3600.0F, 60},
        {CAMERA_ADJUST_THREE5C, 1, 3600.0F, 60},
        {CAMERA_ADJUST_RELATIVE1, 0, 60.0F, 0},
        {CAMERA_ADJUST_RELATIVE1C, 1, 60.0F, 0},
        {CAMERA_ADJUST_RELATIVE2, 0, 180.0F, 3},
        {CAMERA_ADJUST_RELATIVE2C, 1, 180.0F, 3},
        {CAMERA_ADJUST_RELATIVE3, 0, 600.0F, 10},
        {CAMERA_ADJUST_RELATIVE3C, 1, 600.0F, 10},
        {CAMERA_ADJUST_RELATIVE4, 0, 1800.0F, 30},
        {CAMERA_ADJUST_RELATIVE4C, 1, 1800.0F, 30},
        {CAMERA_ADJUST_RELATIVE5, 0, 3600.0F, 60},
        {CAMERA_ADJUST_RELATIVE5C, 1, 3600.0F, 60},
        {CAMERA_ADJUST_RELATIVE6C, 1, 30000.0F, 60},
    };
    int i;

    for (i = 0; i < (int)(sizeof want / sizeof want[0]); i++) {
        adjust_setup();
        set_pos(&last.pos, 0.0F, 0.0F, 100.0F);
        set_pos(&work.pos, 0.0F, 0.0F, 100.0F);
        adjust_mode = want[i].adjust;
        dat_8c6c0e68 = 5;
        camera_adjust_ease(&work, &last, &adj);
        CHECK_INT(ease_sweeps, want[i].sweeps);
        CHECK_FLOAT(ease_steps, want[i].steps);
        CHECK_INT(ease_blend, want[i].blend);
        CHECK_INT(dat_8c6c0e68, 0);
        CHECK_INT(traced("sweep:"), want[i].sweeps);
        CHECK_INT(adjust_mode, want[i].adjust);
    }
}

TEST(the_ease_aims_from_where_the_camera_was_to_player_0)
{
    adjust_setup();
    set_pos(&player.pos, 1.0F, 50.0F, 2.0F);
    set_pos(&last.pos, 101.0F, 0.0F, 2.0F);
    adj.steps = 1;
    ease_steps = 10.0F;
    adjust_mode = CAMERA_ADJUST_THREE1;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(ease_aim.y, 0x4000);
    CHECK_NEAR(ease_aim.x, 4836, 1);
    set_pos(&last.pos, 1.0F, 100.0F, -98.0F);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT((Uint16)ease_aim.y, 0x8000);
    CHECK_NEAR(ease_aim.x, -4836, 1);
}

TEST(the_ease_starts_from_how_far_last_lies_off_the_aim)
{
    adjust_setup();
    set_pos(&last.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&work.pos, 0.0F, 0.0F, 100.0F);
    last.ang.x = 0x1000;
    last.ang.y = 0xf000;
    work.ang = last.ang;
    camera_moved.x = 1.0F;
    camera_moved.y = 2.0F;
    camera_moved.z = 3.0F;
    adjust_mode = CAMERA_ADJUST_THREE2;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(ease_off_aim.x, 0x1000);
    CHECK_INT(ease_off_aim.y, 0x1000);
    CHECK_POINT(ease_start_move, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(ease_part, 0.0F);
    CHECK_INT(ease_limit.x, 0x1000);
    CHECK_INT(ease_limit.y, 0x1000);
    /* at its first step the camera carries on its move from before */
    CHECK_POINT(work.pos, 1.0F, 2.0F, 103.0F);
    CHECK_INT(work.ang.x, 0x1000);
    CHECK_INT((Uint16)work.ang.y, 0xf000);
}

TEST(a_later_step_keeps_the_start)
{
    adjust_setup();
    adjust_mode = CAMERA_ADJUST_THREE2;
    ease_steps = 7.0F;
    ease_blend = 2;
    ease_sweeps = 0;
    ease_off_aim.x = 11;
    adj.steps = 3;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_FLOAT(ease_steps, 7.0F);
    CHECK_INT(ease_off_aim.x, 11);
}

/* an ease of 4 steps from last at z 100 toward work at z 60, player 0 at the
 * origin, a blend of 2, and a move of -10 along z before it */
static void ease_at(int adjust, int steps)
{
    adjust_setup();
    set_pos(&last.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&work.pos, 0.0F, 0.0F, 60.0F);
    adjust_mode = adjust;
    ease_steps = 4.0F;
    ease_blend = 2;
    ease_sweeps = 0;
    ease_off_aim.x = 0;
    ease_off_aim.y = 0;
    set_pos(&ease_start_move, 0.0F, 0.0F, -10.0F);
    adj.steps = steps;
}

TEST(the_three_eases_blend_out_the_move_before)
{
    ease_at(CAMERA_ADJUST_THREE2, 1);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_FLOAT(ease_part, 0.25F);
    CHECK_POINT(work.pos, 0.0F, 0.0F, 91.875F);
}

TEST(the_three_eases_lead_by_a_fifth_of_the_offset)
{
    ease_at(CAMERA_ADJUST_THREE2, 2);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_FLOAT(ease_part, 0.5F);
    CHECK_POINT(work.pos, 0.0F, 0.0F, 85.0F);
    ease_at(CAMERA_ADJUST_THREE5C, 3);
    set_pos(&player.pos, 0.0F, 20.0F, 0.0F);
    set_pos(&work.pos, 8.0F, 20.0F, 60.0F);
    camera_adjust_ease(&work, &last, &adj);
    /* the lead's a twentieth of last's offset: 0, -1, 5 */
    CHECK_POINT(work.pos, 6.0F, 14.25F, 73.75F);
}

/* an ease in 3d: player 0 at 1, 2, 3, last 10 off him each way, the work
 * at 21, 32, 43 and a move of 4, 8, 12 before */
static void ease_3d(int adjust, int steps)
{
    ease_at(adjust, steps);
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&last.pos, 11.0F, 12.0F, 13.0F);
    set_pos(&work.pos, 21.0F, 32.0F, 43.0F);
    set_pos(&ease_start_move, 4.0F, 8.0F, 12.0F);
    set_pos(&history[1], 0.0F, 1.0F, 2.0F);
}

TEST(the_eases_in_3d)
{
    ease_3d(CAMERA_ADJUST_THREE3, 1);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_POINT(work.pos, 14.4375F, 18.6875F, 22.9375F);
    ease_3d(CAMERA_ADJUST_THREE3, 2);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_POINT(work.pos, 16.5F, 22.5F, 28.5F);
    ease_3d(CAMERA_ADJUST_RELATIVE3, 2);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_POINT(work.pos, 16.5F, 22.5F, 28.5F);
    ease_3d(CAMERA_ADJUST_RELATIVE3, 1);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_POINT(work.pos, 14.25F, 17.75F, 21.25F);
}

TEST(the_relative_eases_go_about_player_0)
{
    ease_at(CAMERA_ADJUST_RELATIVE1, 2);
    set_pos(&history[1], 0.0F, 0.0F, -5.0F);
    camera_adjust_ease(&work, &last, &adj);
    CHECK(traced("history:1"));
    CHECK_POINT(work.pos, 0.0F, 0.0F, 82.5F);
    ease_at(CAMERA_ADJUST_RELATIVE6C, 1);
    set_pos(&player.pos, 10.0F, 0.0F, 0.0F);
    set_pos(&history[1], 0.0F, 4.0F, 0.0F);
    set_pos(&work.pos, 10.0F, 0.0F, 60.0F);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_POINT(work.pos, 10.0F, -3.0F, 90.0F);
    ease_at(CAMERA_ADJUST_RELATIVE6C, 1);
    set_pos(&player.pos, 10.0F, 0.0F, 0.0F);
    set_pos(&history[1], 3.0F, 4.0F, 0.0F);
    set_pos(&work.pos, 10.0F, 0.0F, 60.0F);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_POINT(work.pos, 7.75F, -3.0F, 90.0F);
}

TEST(the_ease_ends_at_its_steps)
{
    ease_at(CAMERA_ADJUST_RELATIVE2, 3);
    camera_adjust_ease(&work, &last, &adj);
    CHECK(!traced("adjust:"));
    ease_at(CAMERA_ADJUST_RELATIVE2, 4);
    camera_adjust_ease(&work, &last, &adj);
    CHECK(traced("adjust:0"));
    CHECK_FLOAT(ease_part, 1.0F);
    CHECK_POINT(work.pos, 0.0F, 0.0F, 60.0F);
    ease_at(CAMERA_ADJUST_THREE1, 9);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_FLOAT(ease_part, 1.0F);
    CHECK_POINT(work.pos, 0.0F, 0.0F, 60.0F);
}

TEST(the_ease_turns_a_share_of_the_way)
{
    ease_at(CAMERA_ADJUST_THREE1, 2);
    last.ang.x = 0;
    work.ang.x = 0x1000;
    last.ang.y = 0;
    work.ang.y = -0x600;
    last.ang.z = 0xff00;
    work.ang.z = 0x100;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(work.ang.x, 0x800);
    CHECK_INT((Uint16)work.ang.y, 0xfd00);
    CHECK_INT(work.ang.z, 0);
}

TEST(the_ease_keeps_the_angles_near_the_aim)
{
    ease_at(CAMERA_ADJUST_THREE1, 2);
    work.ang.x = 0x4000;
    work.ang.y = 0x2000;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(ease_limit.x, EASE_LIMIT_X / 2);
    CHECK_INT(ease_limit.y, EASE_LIMIT_Y / 2);
    CHECK_INT(work.ang.x, EASE_LIMIT_X / 2);
    CHECK_INT(work.ang.y, EASE_LIMIT_Y / 2);
    ease_at(CAMERA_ADJUST_THREE1, 2);
    work.ang.x = -0x4000;
    work.ang.y = -0x2000;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT((Uint16)work.ang.x, (Uint16)(-(EASE_LIMIT_X / 2)));
    CHECK_INT((Uint16)work.ang.y, (Uint16)(-(EASE_LIMIT_Y / 2)));
}

TEST(the_ease_leaves_angles_within_the_bounds)
{
    ease_at(CAMERA_ADJUST_THREE1, 2);
    work.ang.x = 2 * (EASE_LIMIT_X / 2);
    work.ang.y = 2 * (EASE_LIMIT_Y / 2);
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(work.ang.x, EASE_LIMIT_X / 2);
    CHECK_INT(work.ang.y, EASE_LIMIT_Y / 2);
    ease_at(CAMERA_ADJUST_THREE1, 2);
    work.ang.x = 2 * (EASE_LIMIT_X / 2) + 2;
    work.ang.y = 2 * (EASE_LIMIT_Y / 2) + 2;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(work.ang.x, EASE_LIMIT_X / 2);
    CHECK_INT(work.ang.y, EASE_LIMIT_Y / 2);
}

TEST(the_bounds_widen_from_where_last_lay)
{
    ease_at(CAMERA_ADJUST_THREE1, 1);
    ease_off_aim.x = 1000;
    ease_off_aim.y = 9000;
    camera_adjust_ease(&work, &last, &adj);
    CHECK_INT(ease_limit.x, (int)((EASE_LIMIT_X - 1000) * 0.25F + 1000));
    CHECK_INT(ease_limit.y, (int)((EASE_LIMIT_Y - 9000) * 0.25F + 9000));
}

TEST(a_c_ease_sweeps_its_move)
{
    ease_at(CAMERA_ADJUST_THREE1C, 4);
    ease_sweeps = 1;
    queue_sweep(TRUE, 0.5F);
    camera_adjust_ease(&work, &last, &adj);
    CHECK(traced("sweep:4@0,0,100+0,0,-40"));
    CHECK_POINT(work.pos, 0.0F, 0.0F, 80.0F);
}

/* ---- the mode list --------------------------------------------------------- */

static void check_mode(int mode, void (*step)(struct camera_view *view),
                       int level, int type, Bool pickable,
                       void (*editor)(struct camera_view *view))
{
    CHECK_PTR(camera_mode_list[mode].step, step);
    CHECK_INT(camera_mode_list[mode].level, level);
    CHECK_INT(camera_mode_list[mode].type, type);
    CHECK_INT(camera_mode_list[mode].pickable, pickable);
    CHECK_PTR(camera_mode_list[mode].editor, editor);
}

/* a group of four, at NORMAL, AREA, COMP and COLI, the first pickable */
static void check_four(int mode, void (*step)(struct camera_view *view),
                       int type)
{
    check_mode(mode, step, CAMERA_LEVEL_NORMAL, type, TRUE, NULL);
    check_mode(mode + 1, step, CAMERA_LEVEL_AREA, type, FALSE, NULL);
    check_mode(mode + 2, step, CAMERA_LEVEL_COMP, type, FALSE, NULL);
    check_mode(mode + 3, step, CAMERA_LEVEL_COLI, type, FALSE, NULL);
}

/* a group of three, at NORMAL, AREA and COMP */
static void check_three(int mode, void (*step)(struct camera_view *view),
                        int type, void (*editor)(struct camera_view *view))
{
    check_mode(mode, step, CAMERA_LEVEL_NORMAL, type, FALSE, editor);
    check_mode(mode + 1, step, CAMERA_LEVEL_AREA, type, FALSE, editor);
    check_mode(mode + 2, step, CAMERA_LEVEL_COMP, type, FALSE, editor);
}

TEST(the_mode_list)
{
    check_four(CAMERA_MODE_FOLLOW, camera_step_manual, CAMERA_FROM_TARGET);
    check_four(CAMERA_MODE_KNUCKLES, camera_step_follow, CAMERA_LOOK_AT);
    check_four(CAMERA_MODE_KNUCKLES2, camera_step_follow, CAMERA_LOOK_AT);
    check_four(12, camera_step_magonote, CAMERA_LOOK_AT);
    check_four(16, camera_step_sonic, CAMERA_LOOK_AT);
    check_three(CAMERA_MODE_ASHLAND, camera_step_ashland, CAMERA_LOOK_AT,
                camera_preview_view);
    check_three(CAMERA_MODE_ASHLAND_I, camera_step_ashland, CAMERA_LOOK_AT,
                camera_preview_view);
    check_mode(26, camera_step_fishing_point, CAMERA_LEVEL_NORMAL,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(27, camera_step_fishing_point, CAMERA_LEVEL_AREA,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_three(CAMERA_MODE_FIXED, camera_step_fixed_rolled, CAMERA_LOOK_AT,
                camera_preview_view);
    check_three(31, camera_step_klamath, CAMERA_LOOK_AT, camera_preview_view);
    check_mode(34, camera_step_line, CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT,
               FALSE, camera_preview_view);
    check_mode(35, camera_step_line, CAMERA_LEVEL_AREA, CAMERA_LOOK_AT, FALSE,
               camera_preview_view);
    check_three(36, camera_step_newfollow, CAMERA_AT_ANGLES, NULL);
    check_three(39, camera_step_point, CAMERA_LOOK_AT, camera_preview_view);
    check_three(42, camera_step_sonic_p, CAMERA_LOOK_AT, NULL);
    check_mode(CAMERA_MODE_ADVERTISE, camera_step_origin, CAMERA_LEVEL_EVENT,
               CAMERA_FROM_TARGET, FALSE, NULL);
    check_mode(46, shooting_camera_swing, CAMERA_LEVEL_EVENT, CAMERA_AT_ANGLES,
               FALSE, NULL);
    check_mode(47, shooting_camera_follow, CAMERA_LEVEL_EVENT, CAMERA_LOOK_AT,
               FALSE, NULL);
    check_mode(48, camera_step_building, CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT,
               FALSE, NULL);
    check_mode(CAMERA_MODE_CART, camera_step_cart, CAMERA_LEVEL_NORMAL,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(CAMERA_MODE_CHAOS, camera_step_chaos, CAMERA_LEVEL_EVENT,
               CAMERA_AT_ANGLES, FALSE, NULL);
    check_mode(CAMERA_MODE_CHAOS_P, camera_step_chaos_p, CAMERA_LEVEL_NORMAL,
               CAMERA_AT_ANGLES, FALSE, NULL);
    check_mode(CAMERA_MODE_CHAOS_STINIT, camera_step_chaos_stinit,
               CAMERA_LEVEL_NORMAL, CAMERA_AT_ANGLES, FALSE, NULL);
    check_mode(CAMERA_MODE_CHAOS_STD, camera_step_chaos_std,
               CAMERA_LEVEL_NORMAL, CAMERA_AT_ANGLES, FALSE, NULL);
    check_mode(CAMERA_MODE_CHAOS_W, camera_step_chaos_w, CAMERA_LEVEL_NORMAL,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(CAMERA_MODE_E101R, e101_r_camera_step, CAMERA_LEVEL_AREA,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(CAMERA_MODE_E103, camera_step_e103, CAMERA_LEVEL_AREA,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(CAMERA_MODE_EGM3, eggmobile3_camera_step, CAMERA_LEVEL_NORMAL,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(58, camera_step_follow_g, CAMERA_LEVEL_NORMAL,
               CAMERA_FROM_TARGET, TRUE, NULL);
    check_mode(59, camera_step_follow_g, CAMERA_LEVEL_AREA, CAMERA_FROM_TARGET,
               FALSE, NULL);
    check_mode(60, camera_step_trigger_orbit, CAMERA_LEVEL_EVENT,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(CAMERA_MODE_COLLI, camera_step_none, CAMERA_LEVEL_COLI,
               CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(CAMERA_MODE_RUIN_WAKA1, camera_step_work_view,
               CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT, FALSE, NULL);
    check_mode(63, camera_step_board, CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT,
               FALSE, NULL);
    check_mode(CAMERA_MODE_SURVEY, camera_step_survey, CAMERA_LEVEL_COLI,
               CAMERA_AT_ANGLES, FALSE, NULL);
    check_mode(CAMERA_MODE_TAIHO, camera_step_taiho, CAMERA_LEVEL_NORMAL,
               CAMERA_AT_ANGLES, FALSE, NULL);
    check_mode(66, camera_step_tornade, CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT,
               FALSE, NULL);
    check_mode(67, camera_step_two_hares, CAMERA_LEVEL_NORMAL, CAMERA_LOOK_AT,
               FALSE, NULL);
    check_mode(CAMERA_MODE_LEAVE, camera_step_leave, CAMERA_LEVEL_NORMAL,
               CAMERA_LOOK_AT, FALSE, NULL);
#ifdef SA_US
    check_four(69, camera_step_trail, CAMERA_LOOK_AT);
#endif
    check_mode(CAMERA_MODES - 3, camera_orbit, CAMERA_LEVEL_DEBUG,
               CAMERA_FROM_TARGET, FALSE, NULL);
    check_mode(CAMERA_MODES - 2, camera_step_guriguri, CAMERA_LEVEL_DEBUG,
               CAMERA_FROM_TARGET, FALSE, NULL);
    check_mode(CAMERA_MODES - 1, camera_step_pathcam, CAMERA_LEVEL_EVENT,
               CAMERA_AT_ANGLES, FALSE, NULL);
}

TEST(every_mode_has_a_step)
{
    int i;

    for (i = 0; i < CAMERA_MODES; i++) {
        CHECK(camera_mode_list[i].step != NULL);
        CHECK_INT(camera_mode_list[i].unk_06[0], 0);
        CHECK_INT(camera_mode_list[i].unk_06[1], 0);
    }
}
