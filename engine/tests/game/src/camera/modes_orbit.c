/* src/camera/modes.c's steps from the gravity roll to BUILDING: the roll on
 * Sky Deck's act 2, LR's orbit, POINT's trigger orbit, the two sweeps of a
 * mode's move (and the US slow ease under L or R), FOLLOW, ADVERTISE, the
 * editor's orbit and preview, GURIGURI, MAGONOTE, TORNADE, PATHCAM and
 * BUILDING */
/* the US side of camera_step_board hands njPushMatrix _unit_matrix_ itself,
 * an array where the matrix's address is wanted (src/camera/modes.c:1076).
 * it decays to the same address, which SHC takes without a word; clang
 * makes the mismatch an error */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#include "camera/modes.c"
#pragma clang diagnostic pop

#include "modes_fakes.h"

static struct camera_view view;

struct task_work *camera_take_work;

static void orbit_setup(void)
{
    setup();
    memset(&view, 0, sizeof view);
    record.consts.eye_height = 10.0F;
    camera_take_work = NULL;
    trigger_orbit_active = 0;
}

/* world_sweep_all_hit answers from the same queue as camera_sweep_hits */
Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    add("all");
    return camera_sweep_hits(pos, speed, ang, radius);
}

/* ---- the roll -------------------------------------------------------------- */

/* the camera looking at the origin from x, z, with gravity leaning the
 * world's up by ang_x and ang_z */
static void roll_with(Float x, Float z, Angle ang_x, Angle ang_z)
{
    orbit_setup();
    stage_act = STAGE_ACT(STAGE_SKY_DECK, 2);
    set_pos(&camera_state_record.pos, x, 7.0F, z);
    camera_state_record.ang_z = 0x1234;
    world_gravity_ang_x = ang_x;
    world_gravity_ang_z = ang_z;
    camera_roll_with_gravity(&view);
}

TEST(the_roll_levels_the_camera_off_sky_deck_2)
{
    int act;

    for (act = 0; act <= 3; act++) {
        orbit_setup();
        stage_act = STAGE_ACT(STAGE_SKY_DECK, act);
        if (act == 2) {
            stage_act = STAGE_ACT(STAGE_SKY_DECK - 1, 2);
        }
        camera_state_record.ang_z = 0x1234;
        world_gravity_ang_z = 0x1000;
        camera_roll_with_gravity(&view);
        CHECK_INT(camera_state_record.ang_z, 0);
    }
}

TEST(the_roll_is_the_lean_across_the_line_of_sight)
{
    /* a lean about z tips up toward -x: across a sight along z it rolls
     * the whole lean, one way from either side */
    roll_with(0.0F, 10.0F, 0, 0x1000);
    CHECK_NEAR(camera_state_record.ang_z, 0x10000 - 0x1000, 2);
    roll_with(0.0F, -10.0F, 0, 0x1000);
    CHECK_NEAR(camera_state_record.ang_z, 0x1000, 2);
    roll_with(0.0F, 10.0F, 0, 0x2000);
    CHECK_NEAR(camera_state_record.ang_z, 0x10000 - 0x2000, 2);
}

TEST(the_roll_shrinks_as_the_sight_turns_along_the_lean)
{
    roll_with(10.0F, 0.0F, 0, 0x1000);
    CHECK_NEAR(camera_state_record.ang_z, 0, 1);
    roll_with(-10.0F, 0.0F, 0, 0x1000);
    CHECK_NEAR(camera_state_record.ang_z, 0, 1);
    roll_with(10.0F, 10.0F, 0, 0x1000);
    CHECK_NEAR(camera_state_record.ang_z, 0x10000 - 0x800, 2);
    roll_with(-10.0F, -10.0F, 0, 0x1000);
    CHECK_NEAR(camera_state_record.ang_z, 0x800, 2);
}

TEST(the_roll_takes_a_lean_about_x_too)
{
    /* a lean about x tips up toward z, across a sight along x */
    roll_with(10.0F, 0.0F, 0x1000, 0);
    CHECK_NEAR(camera_state_record.ang_z, 0x10000 - 0x1000, 2);
    roll_with(-10.0F, 0.0F, 0x1000, 0);
    CHECK_NEAR(camera_state_record.ang_z, 0x1000, 2);
    roll_with(0.0F, 10.0F, 0x1000, 0);
    CHECK_NEAR(camera_state_record.ang_z, 0, 1);
}

/* a matrix on the stack's second level, unlike the unit matrix below it,
 * to show a step pops no more than it pushed */
static NJS_MATRIX marked;

static void push_marked_matrix(void)
{
    njPushMatrix(NULL);
    njRotateY(NULL, 0x1234);
    njGetMatrix(&marked);
}

static void check_marked_matrix(void)
{
    NJS_MATRIX now;
    int i;

    njGetMatrix(&now);
    for (i = 0; i < 16; i++) {
        CHECK_FLOAT(((Float *)now)[i], ((Float *)marked)[i]);
    }
}

TEST(the_roll_of_a_lean_both_ways_across_a_slanted_sight)
{
    /* up leans to -cos(x) sin(z), cos(x) cos(z), sin(x); the roll is its
     * lean, an odd angle here, by 1 less the squared dot of the sight and the
     * lean across the ground, signed by their cross */
    Float ax = njSin(0x600);
    Float cx = njCos(0x600);
    Float ux = -cx * njSin(0x700);
    Float uz = ax;
    Float flat = sqrtf((ux * ux) + (uz * uz));
    int angle = (Angle)(asinf(flat) * ANGLE_PER_RADIAN);
    Float lx = 3.0F / 5.0F;
    Float lz = -4.0F / 5.0F;
    Float dot = ((lx * ux) + (lz * uz)) / flat;
    Float cross = ((lz * ux) - (lx * uz)) / flat;

    CHECK(angle & 1);
    orbit_setup();
    stage_act = STAGE_ACT(STAGE_SKY_DECK, 2);
    /* the sight 3, 7, -4 from a target off the origin */
    set_pos(&camera_state_record.target, 1.0F, 2.0F, -1.0F);
    set_pos(&camera_state_record.pos, 4.0F, 9.0F, -5.0F);
    world_gravity_ang_x = 0x600;
    world_gravity_ang_z = 0x700;
    push_marked_matrix();
    camera_roll_with_gravity(&view);
    check_marked_matrix();
    CHECK_NEAR((Uint16)camera_state_record.ang_z,
               (Uint16)(Angle)(cross >= 0.0F ? (float)angle * (1.0F - dot * dot)
                                             : -((float)angle *
                                                 (1.0F - dot * dot))),
               2);
}

TEST(no_lean_no_roll)
{
    roll_with(3.0F, 10.0F, 0, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
}

/* ---- LR's orbit ------------------------------------------------------------ */

static void lr_setup(int steps, int l, int r)
{
    orbit_setup();
    view.steps = steps;
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.pos, 1.0F, 7.0F, 13.0F);
    pad_records[0].l = l;
    pad_records[0].r = r;
}

TEST(lr_orbit_starts_where_the_camera_is)
{
    lr_setup(0, 0, 0);
    camera_step_trigger_orbit(&view);
    CHECK_FLOAT(trigger_orbit_distance, 10.0F);
    CHECK_FLOAT(trigger_orbit_height, 5.0F);
    CHECK_INT((Uint16)trigger_orbit_angle, 0);
    CHECK_POINT(camera_state_record.pos, 1.0F, 7.0F, 13.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
    CHECK_INT(placed_look_at, 1);
    CHECK_STR(trace, "sweep:8@1,7,13+0,0,0 look_at");
    lr_setup(0, 0, 0);
    set_pos(&camera_state_record.pos, 9.0F, -4.0F, 3.0F);
    camera_step_trigger_orbit(&view);
    CHECK_FLOAT(trigger_orbit_distance, 8.0F);
    CHECK_FLOAT(trigger_orbit_height, -6.0F);
    CHECK_INT((Uint16)trigger_orbit_angle, 0x4000);
    CHECK_POINT(camera_state_record.pos, 9.0F, -4.0F, 3.0F);
}

TEST(lr_orbit_turns_by_l_less_r)
{
    lr_setup(0, 0x80, 0);
    camera_step_trigger_orbit(&view);
    CHECK_INT((Uint16)trigger_orbit_angle, 186);
    lr_setup(0, 0, 0x80);
    camera_step_trigger_orbit(&view);
    CHECK_INT((Uint16)trigger_orbit_angle, 0x10000 - 186);
    lr_setup(0, 0xff, 0xff);
    camera_step_trigger_orbit(&view);
    CHECK_INT((Uint16)trigger_orbit_angle, 0);
    lr_setup(0, 0xff, 0);
    camera_step_trigger_orbit(&view);
    CHECK_INT((Uint16)trigger_orbit_angle, 371);
}

TEST(lr_orbit_keeps_its_circle_after_the_first_step)
{
    lr_setup(1, 0, 0);
    trigger_orbit_distance = 4.0F;
    trigger_orbit_height = 1.0F;
    trigger_orbit_angle = 0x4000;
    camera_step_trigger_orbit(&view);
    CHECK_POINT(camera_state_record.pos, 5.0F, 3.0F, 3.0F);
    CHECK(traced("sweep:8@1,7,13+4,-4,-10"));
}

TEST(lr_orbit_stays_put_when_its_sweep_hits)
{
    lr_setup(1, 0, 0);
    trigger_orbit_distance = 4.0F;
    trigger_orbit_angle = 0x4000;
    queue_sweep(TRUE, 0.5F);
    camera_step_trigger_orbit(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 7.0F, 13.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
    CHECK_INT(placed_look_at, 1);
}

/* ---- POINT's trigger orbit ------------------------------------------------- */

static void point_setup(int l, int r)
{
    orbit_setup();
    camera_player_still = TRUE;
    pad_records[0].l = l;
    pad_records[0].r = r;
    set_pos(&camera_state_record.target, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.pos, 1.0F, 6.0F, 13.0F);
}

TEST(a_trigger_starts_the_orbit_at_adjust_none)
{
    point_setup(1, 0);
    CHECK_INT(camera_trigger_orbit(), 1);
    CHECK_INT(trigger_orbit_active, 1);
    CHECK_POINT(camera_state_record.pos, 1.0F, 6.0F, 13.0F);
    point_setup(0, 1);
    CHECK_INT(camera_trigger_orbit(), 1);
    point_setup(0, 0);
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_INT(trigger_orbit_active, 0);
    point_setup(1, 0);
    adjust_mode = CAMERA_ADJUST_THREE2;
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_STR(trace, "");
}

TEST(the_orbit_runs_on_without_a_trigger)
{
    point_setup(0, 0);
    trigger_orbit_active = 1;
    CHECK_INT(camera_trigger_orbit(), 1);
    CHECK_POINT(camera_state_record.pos, 1.0F, 6.0F, 13.0F);
    point_setup(0, 0);
    trigger_orbit_active = 5;
    CHECK_INT(camera_trigger_orbit(), 5);
}

TEST(the_orbit_turns_the_camera_about_its_target)
{
    point_setup(0xff, 0);
    trigger_orbit_active = 1;
    adjust_mode = 3;
    camera_trigger_orbit();
    CHECK_NEAR(camera_state_record.pos.x, 1.0F + 10.0F * njSin(371), 0.001);
    CHECK_NEAR(camera_state_record.pos.z, 3.0F + 10.0F * njCos(371), 0.001);
    CHECK_FLOAT(camera_state_record.pos.y, 6.0F);
    point_setup(0, 0x80);
    set_pos(&camera_state_record.pos, -4.0F, 0.0F, 3.0F);
    camera_trigger_orbit();
    CHECK_NEAR(camera_state_record.pos.x,
               1.0F + 5.0F * njSin(0xc000 - 186), 0.001);
    CHECK_NEAR(camera_state_record.pos.z, 3.0F + 5.0F * njCos(0xc000 - 186),
               0.001);
    CHECK_FLOAT(camera_state_record.pos.y, 0.0F);
}

TEST(the_stick_the_d_pad_or_a_moving_player_stop_the_orbit)
{
    static const Uint32 directions[] = {PDD_DGT_KU, PDD_DGT_KD, PDD_DGT_KL,
                                        PDD_DGT_KR};
    int i;

    point_setup(1, 0);
    trigger_orbit_active = 1;
    pad_records[0].x1 = 1;
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_INT(trigger_orbit_active, 0);
    CHECK_STR(trace, "adjust:8");
    CHECK_POINT(camera_state_record.pos, 1.0F, 6.0F, 13.0F);
    point_setup(1, 0);
    trigger_orbit_active = 1;
    pad_records[0].y1 = -1;
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_STR(trace, "adjust:8");
    for (i = 0; i < 4; i++) {
        point_setup(1, 0);
        trigger_orbit_active = 1;
        pads[0].on = directions[i];
        CHECK_INT(camera_trigger_orbit(), 0);
        CHECK_STR(trace, "adjust:8");
    }
    point_setup(1, 0);
    trigger_orbit_active = 1;
    pad_records[0].on = PAD_DIRECTIONS;
    CHECK_INT(camera_trigger_orbit(), 1);
    point_setup(1, 0);
    trigger_orbit_active = 1;
    camera_player_still = FALSE;
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_STR(trace, "adjust:8");
}

TEST(the_least_stick_stops_the_orbit)
{
    point_setup(1, 0);
    trigger_orbit_active = 1;
    pad_records[0].x1 = 1;
    CHECK_INT(camera_trigger_orbit(), 0);
    point_setup(1, 0);
    trigger_orbit_active = 1;
    pad_records[0].y1 = 1;
    CHECK_INT(camera_trigger_orbit(), 0);
}

TEST(stopping_an_orbit_that_isnt_running_keeps_the_adjust_mode)
{
    point_setup(0, 0);
    camera_player_still = FALSE;
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_STR(trace, "");
    point_setup(0, 0);
    trigger_orbit_active = 2;
    camera_player_still = FALSE;
    CHECK_INT(camera_trigger_orbit(), 0);
    CHECK_STR(trace, "");
    CHECK_INT(trigger_orbit_active, 0);
}

/* ---- the sweeps of a move -------------------------------------------------- */

static NJS_POINT3 last;
static NJS_POINT3 pos;

/* a move from 0, 0, 10 to 0, 0, 20, away from player 0 at the origin, or
 * toward him from 20 to 10 */
static void move_setup(Bool away)
{
    orbit_setup();
    set_pos(&last, 0.0F, 0.0F, away ? 10.0F : 20.0F);
    set_pos(&pos, 0.0F, 0.0F, away ? 20.0F : 10.0F);
}

TEST(a_move_away_sweeps_8_and_one_toward_4)
{
    move_setup(TRUE);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:8@0,0,10+0,0,10");
    CHECK_POINT(pos, 0.0F, 0.0F, 20.0F);
    move_setup(FALSE);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:4@0,0,20+0,0,-10");
    CHECK_POINT(pos, 0.0F, 0.0F, 10.0F);
    move_setup(TRUE);
    set_pos(&pos, 0.0F, 0.0F, -10.0F);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:4@0,0,10+0,0,-20");
}

TEST(a_move_that_hits_stops_where_the_sweep_does)
{
    move_setup(TRUE);
    queue_sweep(TRUE, 0.25F);
    camera_sweep_move(&last, &pos);
    CHECK_POINT(pos, 0.0F, 0.0F, 12.5F);
    move_setup(FALSE);
    queue_sweep(TRUE, 0.5F);
    camera_sweep_move(&last, &pos);
    CHECK_POINT(pos, 0.0F, 0.0F, 15.0F);
    move_setup(FALSE);
    set_pos(&player.pos, 3.0F, 4.0F, 0.0F);
    set_pos(&last, 0.0F, 0.0F, 0.0F);
    set_pos(&pos, 6.0F, 8.0F, 0.0F);
    queue_sweep_to(1.0F, 2.0F, 3.0F);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:4@0,0,0+6,8,0");
    CHECK_POINT(pos, 1.0F, 2.0F, 3.0F);
}

TEST(sweep_unless_c_sweeps_as_the_move_does)
{
    move_setup(TRUE);
    queue_sweep(TRUE, 0.25F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_STR(trace, "sweep:8@0,0,10+0,0,10");
    CHECK_POINT(pos, 0.0F, 0.0F, 12.5F);
    CHECK_POINT(last, 0.0F, 0.0F, 10.0F);
    move_setup(FALSE);
    queue_sweep(TRUE, 0.5F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_STR(trace, "sweep:4@0,0,20+0,0,-10");
    CHECK_POINT(pos, 0.0F, 0.0F, 15.0F);
    move_setup(FALSE);
    camera_sweep_unless_c(&last, &pos);
    CHECK_POINT(pos, 0.0F, 0.0F, 10.0F);
}

/* a move from 1, 2, 3 to 4, 8, 15, with player 0 at 0, 1, 2: away from
 * him */
static void move_3d_setup(void)
{
    orbit_setup();
    set_pos(&player.pos, 0.0F, 1.0F, 2.0F);
    set_pos(&last, 1.0F, 2.0F, 3.0F);
    set_pos(&pos, 4.0F, 8.0F, 15.0F);
}

TEST(the_sweeps_of_a_move_in_3d)
{
    move_3d_setup();
    queue_sweep(TRUE, 0.5F);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:8@1,2,3+3,6,12");
    CHECK_POINT(pos, 2.5F, 5.0F, 9.0F);
    move_3d_setup();
    queue_sweep(TRUE, 0.5F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_STR(trace, "sweep:8@1,2,3+3,6,12");
    CHECK_POINT(pos, 2.5F, 5.0F, 9.0F);
    /* back toward him */
    move_3d_setup();
    set_pos(&last, 4.0F, 8.0F, 15.0F);
    set_pos(&pos, 1.0F, 2.0F, 3.0F);
    queue_sweep(TRUE, 0.5F);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:4@4,8,15+-3,-6,-12");
    CHECK_POINT(pos, 2.5F, 5.0F, 9.0F);
    move_3d_setup();
    set_pos(&last, 4.0F, 8.0F, 15.0F);
    set_pos(&pos, 1.0F, 2.0F, 3.0F);
    queue_sweep(TRUE, 0.5F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_STR(trace, "sweep:4@4,8,15+-3,-6,-12");
    CHECK_POINT(pos, 2.5F, 5.0F, 9.0F);
}

/* along one axis, player 0 at 100, a move from 90 to 120 and back: from
 * 10 away to 20, then from 20 to 10 */
static void axis_move(int axis, Float from, Float to)
{
    orbit_setup();
    set_pos(&player.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&last, 0.0F, 0.0F, 0.0F);
    set_pos(&pos, 0.0F, 0.0F, 0.0F);
    (&player.pos.x)[axis] = 100.0F;
    (&last.x)[axis] = from;
    (&pos.x)[axis] = to;
}

TEST(a_move_off_the_origin_sweeps_by_which_end_is_nearer)
{
    int axis;

    for (axis = 0; axis < 3; axis++) {
        axis_move(axis, 90.0F, 120.0F);
        camera_sweep_move(&last, &pos);
        CHECK(strncmp(trace, "sweep:8@", 8) == 0);
        axis_move(axis, 120.0F, 90.0F);
        camera_sweep_move(&last, &pos);
        CHECK(strncmp(trace, "sweep:4@", 8) == 0);
        axis_move(axis, 90.0F, 120.0F);
        camera_sweep_unless_c(&last, &pos);
        CHECK(strncmp(trace, "sweep:8@", 8) == 0);
        axis_move(axis, 120.0F, 90.0F);
        camera_sweep_unless_c(&last, &pos);
        CHECK(strncmp(trace, "sweep:4@", 8) == 0);
    }
}

TEST(a_move_as_far_from_player_0_sweeps_4)
{
    /* 5 from him at either end: not nearer at last, so 4 */
    move_3d_setup();
    set_pos(&player.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&last, 3.0F, 4.0F, 0.0F);
    set_pos(&pos, 0.0F, 4.0F, 3.0F);
    camera_sweep_move(&last, &pos);
    CHECK_STR(trace, "sweep:4@3,4,0+-3,0,3");
    move_3d_setup();
    set_pos(&player.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&last, 3.0F, 4.0F, 0.0F);
    set_pos(&pos, 0.0F, 4.0F, 3.0F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_STR(trace, "sweep:4@3,4,0+-3,0,3");
}

#ifdef SA_US
TEST(us_l_eases_a_hit_a_tenth_of_the_way_in_3d)
{
    move_3d_setup();
    pad_records[0].on = PDD_DGT_TL;
    queue_sweep(TRUE, 0.5F);
    camera_sweep_move(&last, &pos);
    CHECK_POINT(pos, 1.3F, 2.6F, 4.2F);
    move_3d_setup();
    pad_records[0].on = PDD_DGT_TL;
    queue_sweep(TRUE, 0.5F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_POINT(pos, 1.3F, 2.6F, 4.2F);
}
#endif

TEST(sweep_unless_c_under_c_moves_last_to_pos)
{
    move_setup(TRUE);
    adjust_c = TRUE;
    queue_sweep(TRUE, 0.25F);
    camera_sweep_unless_c(&last, &pos);
    CHECK_STR(trace, "");
    CHECK_POINT(last, 0.0F, 0.0F, 20.0F);
    CHECK_POINT(pos, 0.0F, 0.0F, 20.0F);
}

#ifdef SA_US
TEST(us_l_or_r_eases_a_hit_a_tenth_of_the_way)
{
    static const Uint32 held[] = {PDD_DGT_TL, PDD_DGT_TR};
    int i;

    for (i = 0; i < 2; i++) {
        move_setup(TRUE);
        pad_records[0].on = held[i];
        queue_sweep(TRUE, 0.25F);
        camera_sweep_move(&last, &pos);
        CHECK_POINT(pos, 0.0F, 0.0F, 11.0F);
        move_setup(FALSE);
        pad_records[0].on = held[i];
        queue_sweep(TRUE, 0.25F);
        camera_sweep_move(&last, &pos);
        CHECK_POINT(pos, 0.0F, 0.0F, 19.0F);
        move_setup(TRUE);
        pad_records[0].on = held[i];
        queue_sweep(TRUE, 0.25F);
        camera_sweep_unless_c(&last, &pos);
        CHECK_POINT(pos, 0.0F, 0.0F, 11.0F);
        move_setup(FALSE);
        pad_records[0].on = held[i];
        queue_sweep(TRUE, 0.25F);
        camera_sweep_unless_c(&last, &pos);
        CHECK_POINT(pos, 0.0F, 0.0F, 19.0F);
    }
}

TEST(us_l_or_r_leaves_a_miss_alone)
{
    move_setup(TRUE);
    pad_records[0].on = PDD_DGT_TL;
    camera_sweep_move(&last, &pos);
    CHECK_POINT(pos, 0.0F, 0.0F, 20.0F);
    move_setup(FALSE);
    pad_records[0].on = PDD_DGT_TR;
    camera_sweep_unless_c(&last, &pos);
    CHECK_POINT(pos, 0.0F, 0.0F, 10.0F);
    move_setup(TRUE);
    pad_records[0].on = PDD_DGT_TY;
    queue_sweep(TRUE, 0.25F);
    camera_sweep_move(&last, &pos);
    CHECK_POINT(pos, 0.0F, 0.0F, 12.5F);
}
#endif

/* ---- FOLLOW ---------------------------------------------------------------- */

static void manual_setup(void)
{
    orbit_setup();
    manual_distance = 50.0F;
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    camera_state_record.distance = 100.0F;
    camera_state_record.ang_x = 5;
    camera_state_record.ang_y = 0x1000;
    camera_state_record.ang_z = 7;
}

TEST(follow_looks_above_player_0s_eyes_from_its_distance)
{
    manual_setup();
    camera_step_manual(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F + 10.0F + 6.0F, 3.0F);
    CHECK_FLOAT(camera_state_record.distance, 50.0F);
    CHECK_INT(camera_state_record.ang_x, -0x800);
    CHECK_INT(camera_state_record.ang_y, 0x1000);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(camera_state_record.flags, 0);
    camera_step_manual(&view);
    CHECK_FLOAT(camera_state_record.target.y, 15.0F);
}

TEST(follow_turns_0x200_by_l_or_r)
{
    manual_setup();
    pad_records[0].on = PDD_DGT_TL;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0xe00);
    CHECK_INT(camera_state_record.flags, CAMERA_TURNED);
    manual_setup();
    pad_records[0].on = PDD_DGT_TR;
    camera_state_record.flags = 0x10;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1200);
    CHECK_INT(camera_state_record.flags, 0x10 | CAMERA_TURNED);
    manual_setup();
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TR;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0xe00);
    CHECK_FLOAT(manual_distance, 50.0F);
}

TEST(follow_with_y_held_changes_its_distance)
{
    manual_setup();
    pad_records[0].on = PDD_DGT_TY | PDD_DGT_TL;
    camera_step_manual(&view);
    CHECK_FLOAT(manual_distance, 52.0F);
    CHECK_FLOAT(camera_state_record.distance, 50.0F);
    CHECK_INT(camera_state_record.ang_y, 0x1000);
    CHECK_INT(camera_state_record.flags, 0);
    camera_step_manual(&view);
    CHECK_FLOAT(camera_state_record.distance, 52.0F);
    manual_setup();
    pad_records[0].on = PDD_DGT_TY | PDD_DGT_TR;
    camera_step_manual(&view);
    CHECK_FLOAT(manual_distance, 48.0F);
    manual_setup();
    pad_records[0].on = PDD_DGT_TY | PDD_DGT_TL | PDD_DGT_TR;
    camera_step_manual(&view);
    CHECK_FLOAT(manual_distance, 52.0F);
    manual_setup();
    pad_records[0].on = PDD_DGT_TY;
    camera_step_manual(&view);
    CHECK_FLOAT(manual_distance, 50.0F);
    CHECK_INT(camera_state_record.ang_y, 0x1000);
}

TEST(follow_turns_behind_knuckles_while_he_pushes)
{
    manual_setup();
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    player.ang.y = 0x4000;
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TY;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1000 + 0x7000 / 4);
    CHECK_FLOAT(manual_distance, 50.0F);
    CHECK_INT(camera_state_record.flags, 0);
    manual_setup();
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    player.ang.y = 0xc000;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1000 - 0x1000 / 4);
    manual_setup();
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    player.ang.y = 0xc000 - 0x1003;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1000);
    manual_setup();
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    player.ang.y = 0xc000 - 0x0ffc;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1000 - 1);
}

TEST(follow_turns_by_the_triggers_for_others)
{
    manual_setup();
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH + 1;
    pad_records[0].on = PDD_DGT_TL;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0xe00);
    manual_setup();
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES - 1;
    player.mode = KNUCKLES_PUSH;
    pad_records[0].on = PDD_DGT_TL;
    camera_step_manual(&view);
    CHECK_INT(camera_state_record.ang_y, 0xe00);
}

/* ---- ADVERTISE, the editor's orbit and preview ----------------------------- */

TEST(advertise_looks_at_the_origin_from_50)
{
    orbit_setup();
    set_pos(&camera_state_record.target, 1.0F, 2.0F, 3.0F);
    camera_state_record.ang_x = 1;
    camera_state_record.ang_y = 2;
    camera_state_record.ang_z = 3;
    camera_step_origin(&view);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(camera_state_record.distance, 50.0F);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_STR(trace, "");
}

static struct task_work taken;

static void editor_setup(Uint32 on, int x1, int y1)
{
    orbit_setup();
    memset(&taken, 0, sizeof taken);
    set_pos(&taken.pos, 1.0F, 2.0F, 3.0F);
    camera_take_work = &taken;
    camera_state_record.distance = 20.0F;
    camera_state_record.ang_z = 9;
    pads[0].on = on;
    pads[0].x1 = x1;
    pads[0].y1 = y1;
}

TEST(the_editors_orbit_looks_at_the_taken_work)
{
    editor_setup(0, 100, 100);
    pads[0].on = PDD_DGT_TL;
    camera_orbit(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 3.0F);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_FLOAT(camera_state_record.distance, 20.0F);
    CHECK_INT(placed_from_target, 1);
}

TEST(the_editors_orbit_turns_by_the_stick_while_start_is_held)
{
    editor_setup(PDD_DGT_ST, 20, -20);
    camera_orbit(&view);
    CHECK_INT(camera_state_record.ang_y, 80);
    CHECK_INT(camera_state_record.ang_x, -80);
    CHECK_FLOAT(camera_state_record.distance, 20.0F);
    editor_setup(PDD_DGT_ST, 19, -19);
    camera_orbit(&view);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_INT(camera_state_record.ang_x, 0);
    editor_setup(PDD_DGT_ST, -20, 127);
    camera_orbit(&view);
    CHECK_INT(camera_state_record.ang_y, -80);
    CHECK_INT(camera_state_record.ang_x, 508);
    editor_setup(PDD_DGT_ST, -128, 0);
    camera_orbit(&view);
    CHECK_INT(camera_state_record.ang_y, -512);
}

TEST(the_editors_orbit_moves_out_by_l_and_in_by_r)
{
    editor_setup(PDD_DGT_ST | PDD_DGT_TL, 0, 0);
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 22.0F);
    editor_setup(PDD_DGT_ST | PDD_DGT_TR, 0, 0);
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 18.0F);
    editor_setup(PDD_DGT_ST | PDD_DGT_TL | PDD_DGT_TR, 0, 0);
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 22.0F);
}

TEST(the_editors_orbit_keeps_at_least_5_out)
{
    editor_setup(PDD_DGT_ST | PDD_DGT_TR, 0, 0);
    camera_state_record.distance = 6.0F;
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.0F);
    editor_setup(0, 0, 0);
    camera_state_record.distance = 4.9F;
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.0F);
    editor_setup(0, 0, 0);
    camera_state_record.distance = 5.0F;
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.0F);
    editor_setup(0, 0, 0);
    camera_state_record.distance = 5.01F;
    camera_orbit(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.01F);
}

TEST(the_preview_takes_the_view)
{
    orbit_setup();
    set_pos(&view.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&view.target, 4.0F, 5.0F, 6.0F);
    camera_state_record.ang_z = 3;
    camera_preview_view(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 4.0F, 5.0F, 6.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_look_at, 1);
}

/* ---- GURIGURI -------------------------------------------------------------- */

static void guriguri_setup(void)
{
    orbit_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    camera_state_record.distance = 20.0F;
    camera_state_record.ang_z = 5;
}

TEST(guriguri_looks_at_player_0)
{
    guriguri_setup();
    camera_step_guriguri(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 3.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    /* the triggers let go each add, and take off, 3.2768 */
    CHECK_NEAR(camera_state_record.distance, 20.0F, 0.0001);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_STR(trace, "");
}

TEST(guriguri_turns_by_pad_0s_stick)
{
    guriguri_setup();
    pad_records[0].x1 = 20;
    pad_records[0].y1 = -20;
    camera_step_guriguri(&view);
    CHECK_INT(camera_state_record.ang_y, 80);
    CHECK_INT(camera_state_record.ang_x, -80);
    guriguri_setup();
    pad_records[0].x1 = -19;
    pad_records[0].y1 = 19;
    camera_step_guriguri(&view);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_INT(camera_state_record.ang_x, 0);
    guriguri_setup();
    pad_records[0].x1 = -20;
    pad_records[0].y1 = 20;
    camera_step_guriguri(&view);
    CHECK_INT(camera_state_record.ang_y, -80);
    CHECK_INT(camera_state_record.ang_x, 80);
    guriguri_setup();
    pad_records[1].x1 = 100;
    camera_step_guriguri(&view);
    CHECK_INT(camera_state_record.ang_y, 0);
}

TEST(guriguri_moves_by_the_triggers_up_to_half_pulled)
{
    guriguri_setup();
    pad_records[0].r = 0x40;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 20.0F + 0x4000 * 0.0001F, 0.001);
    guriguri_setup();
    pad_records[0].l = 0x7f;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 20.0F - 0x7f00 * 0.0001F, 0.001);
    /* past half pulled the trigger's byte wraps: a full pull reads less
     * than none */
    guriguri_setup();
    pad_records[0].r = 0x80;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 20.0F - 3.2768F, 0.001);
    guriguri_setup();
    pad_records[0].r = 0xff;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 20.0F - 0x100 * 0.0001F, 0.001);
}

TEST(guriguri_moves_out_by_c_and_in_by_z)
{
    guriguri_setup();
    pad_records[0].on = PDD_DGT_TC;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 22.0F, 0.0001);
    guriguri_setup();
    pad_records[0].on = PDD_DGT_TZ;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 18.0F, 0.0001);
    guriguri_setup();
    pad_records[0].on = PDD_DGT_TC | PDD_DGT_TZ;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 22.0F, 0.0001);
    guriguri_setup();
    pad_records[0].on = PDD_DGT_TZ;
    camera_state_record.distance = 6.0F;
    camera_step_guriguri(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.0F);
    guriguri_setup();
    camera_state_record.distance = 5.0F;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 5.0F, 0.0001);
}

TEST(pad_1s_b_puts_guriguri_back)
{
    guriguri_setup();
    pad_records[1].press = PDD_DGT_TB;
    camera_state_record.ang_x = 0x1234;
    camera_state_record.ang_y = 0x10;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 50.0F, 0.0001);
    CHECK_INT(camera_state_record.ang_x, -0x800);
    CHECK_INT(camera_state_record.ang_y, 0x10);
    guriguri_setup();
    pad_records[1].press = PDD_DGT_TB;
    pad_records[0].on = PDD_DGT_TC;
    pad_records[0].y1 = 20;
    camera_step_guriguri(&view);
    CHECK_NEAR(camera_state_record.distance, 52.0F, 0.0001);
    CHECK_INT(camera_state_record.ang_x, -0x800 + 80);
    guriguri_setup();
    pad_records[1].on = PDD_DGT_TB;
    pad_records[0].press = PDD_DGT_TB;
    camera_state_record.ang_x = 0x1234;
    camera_step_guriguri(&view);
    CHECK_INT(camera_state_record.ang_x, 0x1234);
}

/* ---- MAGONOTE -------------------------------------------------------------- */

/* player 0 at the origin with his eyes 10 up, still and level; the camera
 * 30 out along z at his eyes' height, its pitch -0xa00 to match his */
static void magonote_setup(int steps)
{
    orbit_setup();
    view.steps = steps;
    set_pos(&cam.pos, 0.0F, 10.0F, 30.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 30.0F);
    cam.ang.x = -0xa00;
}

TEST(magonote_takes_its_lead_on_the_first_step)
{
    magonote_setup(0);
    set_pos(&motion.speed, 1.0F, 0.5F, -1.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.target, 8.0F, 14.0F, -8.0F);
    CHECK(traced("all sweep:8@0,10,30+"));
}

TEST(magonote_eases_a_tenth_of_the_way_to_its_lead)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 10.0F, 0.0F, -10.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.target, 9.0F, 1.0F, -9.0F);
}

TEST(magonote_eases_its_target_on_every_axis)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 10.0F, 20.0F, -10.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.target, 9.0F, 19.0F, -9.0F);
}

TEST(magonote_closes_in_off_the_axes)
{
    /* 50 from the lead, across x and down y: it closes to 49 */
    magonote_setup(0);
    set_pos(&cam.pos, 30.0F, 50.0F, 0.0F);
    set_pos(&camera_state_record.pos, 30.0F, 50.0F, 0.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 29.4F, 49.2F, 0.0F);
}

TEST(magonote_sweeps_its_whole_move)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    set_pos(&camera_state_record.pos, 5.0F, 14.0F, 36.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_magonote(&view);
    CHECK(traced("all sweep:8@0,10,30+5,4,6"));
    CHECK_POINT(camera_state_record.pos, 2.5F, 12.0F, 33.0F);
}

TEST(magonote_sweeps_from_where_it_was_off_the_axes)
{
    magonote_setup(1);
    set_pos(&cam.pos, 4.0F, 10.0F, 30.0F);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    set_pos(&camera_state_record.pos, 9.0F, 14.0F, 36.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_magonote(&view);
    CHECK(traced("all sweep:8@4,10,30+5,4,6"));
    CHECK_POINT(camera_state_record.pos, 6.5F, 12.0F, 33.0F);
}

TEST(magonote_holds_between_15_and_40)
{
    magonote_setup(0);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 30.0F);
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 40.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 30.0F);
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 15.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 30.0F);
}

TEST(magonote_closes_in_past_40)
{
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 50.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 30.0F - 50.0F + 49.0F);
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 60.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 60.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 58.0F);
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 80.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 80.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 70.0F);
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 100.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 100.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 70.0F);
}

TEST(magonote_backs_off_under_15)
{
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 10.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 10.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 10.6F);
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, -10.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, -10.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, -10.6F);
}

TEST(magonote_at_its_lead_backs_off_15_with_no_way)
{
    /* a camera at its lead has no way to back off along: the unit vector of
     * nothing is nothing, and it stays */
    magonote_setup(0);
    set_pos(&cam.pos, 0.0F, 10.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 0.0F);
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 0.0F);
}

/* the camera's pitch off player 0's heading less 0xa00, and the rise it
 * gives */
static Float magonote_rise(int off)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    cam.ang.x = -0xa00 - off;
    camera_step_magonote(&view);
    return camera_state_record.pos.y - 10.0F;
}

TEST(magonote_rises_or_falls_toward_the_pitch)
{
    CHECK_NEAR(magonote_rise(-0x1001), 2.0F, 0.0001);
    CHECK_NEAR(magonote_rise(-0x1000), 0.5F, 0.0001);
    CHECK_NEAR(magonote_rise(-0x801), 0.5F, 0.0001);
    CHECK_NEAR(magonote_rise(-0x800), 0.1F, 0.0001);
    CHECK_NEAR(magonote_rise(-0x401), 0.1F, 0.0001);
    CHECK_NEAR(magonote_rise(-0x400), 0.0F, 0.0001);
    CHECK_NEAR(magonote_rise(0), 0.0F, 0.0001);
    CHECK_NEAR(magonote_rise(0x400), 0.0F, 0.0001);
    CHECK_NEAR(magonote_rise(0x401), -0.1F, 0.0001);
    CHECK_NEAR(magonote_rise(0x800), -0.1F, 0.0001);
    CHECK_NEAR(magonote_rise(0x801), -0.5F, 0.0001);
    CHECK_NEAR(magonote_rise(0x1000), -0.5F, 0.0001);
    CHECK_NEAR(magonote_rise(0x1001), -2.0F, 0.0001);
}

TEST(magonote_takes_the_pitch_of_player_0s_heading)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    player.ang.z = 0x1000;
    cam.ang.x = 0x1000 - 0xa00;
    camera_step_magonote(&view);
    CHECK_NEAR(camera_state_record.pos.y, 10.0F, 0.0001);
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    player.ang.z = 0x1000;
    cam.ang.x = -0xa00;
    camera_step_magonote(&view);
    CHECK_NEAR(camera_state_record.pos.y, 9.5F, 0.0001);
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    player.ang.x = 0x1000;
    cam.ang.x = -0xa00;
    camera_step_magonote(&view);
    CHECK_NEAR(camera_state_record.pos.y, 10.0F, 0.0001);
    /* turned a quarter to face along z, his roll lifts nothing */
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    player.ang.y = 0x4000;
    player.ang.z = 0x1000;
    cam.ang.x = -0xa00;
    camera_step_magonote(&view);
    CHECK_NEAR(camera_state_record.pos.y, 10.0F, 0.0001);
    /* turned a quarter, his pitch lifts his heading */
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    player.ang.y = 0x4000;
    player.ang.x = 0x1000;
    cam.ang.x = -0xa00;
    camera_step_magonote(&view);
    CHECK(camera_state_record.pos.y != 10.0F);
}

TEST(magonote_moves_2_sideways_by_r_or_l)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TR;
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 2.0F, 10.0F, 30.0F);
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TL;
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, -2.0F, 10.0F, 30.0F);
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TR;
    cam.ang.y = 0x4000;
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 28.0F);
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TL;
    cam.ang.y = 0x4000;
    camera_step_magonote(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 32.0F);
}

TEST(magonote_stops_where_its_sweep_hits)
{
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TR;
    queue_sweep(TRUE, 0.25F);
    camera_step_magonote(&view);
    CHECK(traced("all sweep:8@0,10,30+2,0,0"));
    CHECK_POINT(camera_state_record.pos, 0.5F, 10.0F, 30.0F);
    /* the sweep runs from camera_work's pos, not camera_state's */
    magonote_setup(1);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    set_pos(&camera_state_record.pos, 5.0F, 10.0F, 30.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_magonote(&view);
    CHECK(traced("all sweep:8@0,10,30+5,0,0"));
    CHECK_POINT(camera_state_record.pos, 2.5F, 10.0F, 30.0F);
}

/* ---- TORNADE --------------------------------------------------------------- */

static void tornade_setup(void)
{
    orbit_setup();
    view.distance = 10.0F;
    set_pos(&view.pos, 0.0F, 4.0F, 0.0F);
    set_pos(&view.target, 7.0F, 8.0F, 9.0F);
    set_pos(&player.pos, 0.0F, 1.0F, 0.0F);
    set_pos(&camera_state_record.target, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 20.0F);
}

TEST(tornade_circles_its_old_target_and_takes_the_views)
{
    tornade_setup();
    camera_step_tornade(&view);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_POINT(camera_state_record.pos, 1.0F, 5.0F, 13.0F);
    CHECK_POINT(camera_state_record.target, 7.0F, 8.0F, 9.0F);
    CHECK_STR(trace, "");
}

TEST(tornade_heads_from_player_0_off_the_origin)
{
    /* 10 across x and 10 along z from him: an eighth of a turn, and it
     * turns 0xff toward it */
    tornade_setup();
    set_pos(&player.pos, -10.0F, 1.0F, 10.0F);
    camera_state_record.ang_y = 0x2000 - 0x100;
    camera_step_tornade(&view);
    CHECK_INT(camera_state_record.ang_y, 0x2000 - 1);
    CHECK_NEAR(camera_state_record.pos.x, 1.0F + 10.0F * njSin(0x1fff), 0.0001);
    CHECK_NEAR(camera_state_record.pos.z, 3.0F + 10.0F * njCos(0x1fff), 0.0001);
}

TEST(tornade_runs_on_player_0s_work_alone)
{
    tornade_setup();
    player_motion[0] = NULL;
    camera_step_tornade(&view);
    CHECK_STR(trace, "");
    CHECK_POINT(camera_state_record.pos, 1.0F, 5.0F, 13.0F);
}

TEST(tornade_turns_0xff_toward_its_heading_from_player_0)
{
    tornade_setup();
    set_pos(&camera_state_record.pos, 20.0F, 0.0F, 0.0F);
    camera_step_tornade(&view);
    CHECK_INT(camera_state_record.ang_y, 0xff);
    tornade_setup();
    set_pos(&camera_state_record.pos, -20.0F, 0.0F, 0.0F);
    camera_step_tornade(&view);
    CHECK_INT((Uint16)camera_state_record.ang_y, 0x10000 - 0xff);
    tornade_setup();
    set_pos(&camera_state_record.pos, 20.0F, 0.0F, 0.0F);
    camera_state_record.ang_y = 0x4000 - 0x80;
    camera_step_tornade(&view);
    CHECK_INT((Uint16)camera_state_record.ang_y, 0x4000);
}

TEST(tornade_turns_0xff_by_l_or_r)
{
    tornade_setup();
    set_pos(&camera_state_record.pos, 20.0F, 0.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TL;
    camera_state_record.ang_y = 0x100;
    camera_step_tornade(&view);
    CHECK_INT(camera_state_record.ang_y, 1);
    tornade_setup();
    pad_records[0].on = PDD_DGT_TR;
    camera_step_tornade(&view);
    CHECK_INT(camera_state_record.ang_y, 0xff);
    tornade_setup();
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TR;
    camera_step_tornade(&view);
    CHECK_INT(camera_state_record.ang_y, -0xff);
}

TEST(tornade_without_player_0_restores_the_camera)
{
    tornade_setup();
    player_work[0] = NULL;
    player_motion[0] = NULL;
    camera_step_tornade(&view);
    CHECK_STR(trace, "restore");
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 3.0F);
    tornade_setup();
    player_motion[0] = NULL;
    camera_step_tornade(&view);
    CHECK_STR(trace, "");
    CHECK_POINT(camera_state_record.target, 7.0F, 8.0F, 9.0F);
}

/* ---- PATHCAM --------------------------------------------------------------- */

struct pathcam_route pathcam_routes[3];

static struct pathcam_key keys_a[3];
static struct pathcam_key keys_b[2];
static struct pathcam_path path_a;
static struct pathcam_path path_b;
static struct pathcam_path *paths[2];

/* a route for stage-act 0x0102 of two paths: a, 2 long, whose keys lie
 * along x 10 apart, and b, 1 long, whose keys lie along z */
static void pathcam_setup(void)
{
    orbit_setup();
    memset(keys_a, 0, sizeof keys_a);
    memset(keys_b, 0, sizeof keys_b);
    set_pos(&keys_a[0].pos, 0.0F, 1.0F, 0.0F);
    set_pos(&keys_a[1].pos, 10.0F, 1.0F, 0.0F);
    set_pos(&keys_a[2].pos, 20.0F, 1.0F, 0.0F);
    keys_a[1].ang_x = 0x100;
    keys_a[1].ang_y = -0x200;
    keys_a[1].ang_z = 0x7f00;
    keys_a[2].ang_x = 0x300;
    keys_a[2].ang_y = 0x200;
    keys_a[2].ang_z = -0x7f00;
    set_pos(&keys_b[1].pos, 0.0F, 0.0F, 10.0F);
    path_a.length = 2.0F;
    path_a.keys = keys_a;
    path_b.length = 1.0F;
    path_b.keys = keys_b;
    paths[0] = &path_a;
    paths[1] = &path_b;
    memset(pathcam_routes, 0, sizeof pathcam_routes);
    pathcam_routes[0].stage_act = 0x0101;
    pathcam_routes[1].stage_act = 0x0102;
    pathcam_routes[1].count = 2;
    pathcam_routes[1].paths = paths;
    pathcam_routes[2].stage_act = PATHCAM_END;
    stage_act = 0x0102;
    cam.scl.x = 0.5F;
}

TEST(pathcam_plays_its_stages_path_at_its_speed)
{
    pathcam_setup();
    camera_step_pathcam(&view);
    CHECK_PTR(PATHCAM_VARS(&cam)->route, &pathcam_routes[1]);
    CHECK_INT(PATHCAM_VARS(&cam)->path, 0);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.5F);
    CHECK_POINT(camera_state_record.pos, 5.0F, 1.0F, 0.0F);
    CHECK_INT(camera_state_record.ang_x, 0x80);
    CHECK_INT(camera_state_record.ang_y, -0x100);
    CHECK_INT(camera_state_record.ang_z, 0x3f80);
    CHECK_STR(trace, "at_angles");
    camera_step_pathcam(&view);
    CHECK_POINT(camera_state_record.pos, 10.0F, 1.0F, 0.0F);
    CHECK_INT(camera_state_record.ang_x, 0x100);
    camera_step_pathcam(&view);
    CHECK_POINT(camera_state_record.pos, 15.0F, 1.0F, 0.0F);
    CHECK_INT(camera_state_record.ang_x, 0x200);
    CHECK_INT(camera_state_record.ang_y, 0);
    /* the roll turns the short way, across the half turn */
    CHECK_INT(camera_state_record.ang_z, 0x7f00 + 0x100);
}

TEST(pathcam_moves_between_its_keys_on_every_axis)
{
    pathcam_setup();
    set_pos(&keys_a[0].pos, 1.0F, 2.0F, 3.0F);
    set_pos(&keys_a[1].pos, 11.0F, 22.0F, 43.0F);
    camera_step_pathcam(&view);
    CHECK_POINT(camera_state_record.pos, 6.0F, 12.0F, 23.0F);
}

TEST(pathcam_starts_again_at_its_length)
{
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = 1.5F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 1.0F, 0.0F);
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = 1.4F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 1.9F);
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = -0.6F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.0F);
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = -0.5F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 1.0F, 0.0F);
}

TEST(pathcam_b_starts_the_path_again)
{
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = 1.0F;
    pads[0].press = PDD_DGT_TB;
    camera_step_pathcam(&view);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.0F);
    CHECK_INT(PATHCAM_VARS(&cam)->path, 0);
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = 1.0F;
    pads[0].on = PDD_DGT_TB;
    pad_records[0].press = PDD_DGT_TB;
    camera_step_pathcam(&view);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 1.5F);
}

TEST(pathcam_a_picks_the_next_path)
{
    pathcam_setup();
    PATHCAM_VARS(&cam)->place = 1.0F;
    pads[0].press = PDD_DGT_TA;
    camera_step_pathcam(&view);
    CHECK_INT(PATHCAM_VARS(&cam)->path, 1);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.5F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 5.0F);
    camera_step_pathcam(&view);
    CHECK_INT(PATHCAM_VARS(&cam)->path, 0);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.5F);
    pathcam_setup();
    PATHCAM_VARS(&cam)->path = 5;
    pads[0].press = PDD_DGT_TA;
    camera_step_pathcam(&view);
    CHECK_INT(PATHCAM_VARS(&cam)->path, 0);
}

TEST(pathcam_up_and_down_change_the_speed)
{
    pathcam_setup();
    pads[0].press = PDD_DGT_KU;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 0.55F);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 0.55F);
    pathcam_setup();
    pads[0].press = PDD_DGT_KD;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 0.45F);
    pathcam_setup();
    pads[0].press = PDD_DGT_KU | PDD_DGT_KD;
    camera_step_pathcam(&view);
    CHECK_NEAR(cam.scl.x, 0.5F, 0.00001);
}

TEST(pathcam_keeps_its_speed_from_0_05_to_1)
{
    pathcam_setup();
    cam.scl.x = 0.06F;
    pads[0].press = PDD_DGT_KD;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 0.05F);
    pathcam_setup();
    cam.scl.x = 0.05F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 0.05F);
    pathcam_setup();
    cam.scl.x = 0.98F;
    pads[0].press = PDD_DGT_KU;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 1.0F);
    CHECK_FLOAT(PATHCAM_VARS(&cam)->place, 1.0F);
    pathcam_setup();
    cam.scl.x = 1.0F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 1.0F);
    pathcam_setup();
    cam.scl.x = 0.0F;
    camera_step_pathcam(&view);
    CHECK_FLOAT(cam.scl.x, 0.05F);
}

TEST(pathcam_without_a_route_restores_the_camera)
{
    pathcam_setup();
    stage_act = 0x0103;
    camera_step_pathcam(&view);
    CHECK_STR(trace, "restore");
    CHECK_PTR(PATHCAM_VARS(&cam)->route, NULL);
    pathcam_setup();
    stage_act = 0x0101;
    pathcam_routes[0].count = 1;
    pathcam_routes[0].paths = &paths[1];
    camera_step_pathcam(&view);
    CHECK_PTR(PATHCAM_VARS(&cam)->route, &pathcam_routes[0]);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 5.0F);
}

/* ---- BUILDING -------------------------------------------------------------- */

static void building_at(Float y, Angle roll, Angle facing)
{
    orbit_setup();
    set_pos(&player.pos, 5.0F, y, 7.0F);
    player.ang.y = facing;
    set_pos(&camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.target, 4.0F, 5.0F, 6.0F);
    camera_state_record.ang_z = roll;
    camera_step_building(&view);
}

TEST(building_high_up_sits_at_x_35)
{
    building_at(-10199.0F, 0x1234, 0);
    CHECK_POINT(camera_state_record.target, 0.0F, -10289.0F, 7.0F);
    CHECK_POINT(camera_state_record.pos, 35.0F, -10159.0F, 7.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    building_at(0.0F, 0x1234, 0);
    CHECK_POINT(camera_state_record.pos, 35.0F, 40.0F, 7.0F);
}

TEST(building_lower_down_sits_at_x_20_and_rolls)
{
    building_at(-10200.0F, 0, 0xff00);
    CHECK_POINT(camera_state_record.target, 0.0F, -10300.0F, 7.0F);
    CHECK_POINT(camera_state_record.pos, 20.0F, -10170.0F, 7.0F);
    CHECK_INT(camera_state_record.ang_z, 0x800);
    building_at(-10200.0F, 0, 0x100);
    CHECK_INT(camera_state_record.ang_z, 0xf800);
    building_at(-18379.0F, 0x8000 - 0xc01, 0x100);
    CHECK_INT(camera_state_record.ang_z, 0x8000 - 0xc01 + 0x800);
    building_at(-18379.0F, 0x8000 - 0xc00, 0x100);
    CHECK_INT(camera_state_record.ang_z, 0x8000 - 0xc00 + 64);
    building_at(-18379.0F, 0x8000 + 0xc01, 0);
    CHECK_INT(camera_state_record.ang_z, 0x8000 + 0xc01 - 0x800);
    building_at(-18379.0F, 0x8000 + 0x20, 0x100);
    CHECK_INT(camera_state_record.ang_z, 0x8000 + 0x20 + 64);
    /* within a step of a half turn past him, it lands on it */
    building_at(-18379.0F, 0x8000 + 0xd00, 0x1000);
    CHECK_INT(camera_state_record.ang_z, 0x9000);
    building_at(-18379.0F, 0x8000 + 0x20, 0x10);
    CHECK_INT(camera_state_record.ang_z, 0x8000 + 0x10);
}

TEST(building_lowest_only_levels)
{
    building_at(-18380.0F, 0x1234, 0);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 4.0F, 5.0F, 6.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
}
