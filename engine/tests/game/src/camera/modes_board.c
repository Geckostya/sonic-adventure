/* src/camera/modes.c's steps from Ice Cap's board run to the swing: the
 * board's lead, its distance, its fall back (JP by speed, US on land
 * along the camera's own heading), its sweep from along the ground's
 * normal, the fixed view on Ice Cap's act 2, the two tricks, POINT, the
 * boss camera's turn, its place from player 0, its move (z bounded by
 * x's limit), CHAOS and its kin, the boss defaults, and the swing (and
 * the US near swing) */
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

struct task_work *boss_work;
static struct task_work boss;
static struct collision_work collision;
static struct collision_shape shape;

static Bool turn_quarter;

static void board_setup(void)
{
    setup();
    memset(&view, 0, sizeof view);
    memset(&boss, 0, sizeof boss);
    memset(&collision, 0, sizeof collision);
    memset(&shape, 0, sizeof shape);
    boss_work = &boss;
    collision.shapes = &shape;
    player.collision = &collision;
    record.consts.eye_height = 10.0F;
    turn_quarter = FALSE;
}

/* ---- the game's other fakes ----------------------------------------------- */

Bool matrix_push_unit(void)
{
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    return TRUE;
}

/* the world turn of a player 0 who faces along x: the vector as it is, or
 * with turn_quarter, turned a quarter about y, x to -z and z to x */

void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    Float x = vector->x;

    CHECK_PTR(work, &player);
    add("turn:%g,%g,%g", vector->x, vector->y, vector->z);
    if (turn_quarter) {
        vector->x = vector->z;
        vector->z = -x;
    }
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

Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    add("all");
    return camera_sweep_hits(pos, speed, ang, radius);
}

void pad_enable(void)
{
    add("enable");
}

void pad_disable(void)
{
    add("disable");
}

void chaos7_camera_entry(struct camera_view *given)
{
    CHECK_PTR(given, &view);
    add("chaos7");
}

static Bool sample_ok;

/* a trick path's points are 10 apart, and its samples lie along z */
Bool path_get_distance(struct path *path, Uint32 index, Float *distance)
{
    add("get:%u", index);
    if (index >= path->count) {
        return FALSE;
    }
    *distance = 10.0F * index;
    return TRUE;
}

Bool path_sample(struct path *path, struct path_sample *sample)
{
    add("sample:%g", sample->distance);
    sample->pos.x = 0.0F;
    sample->pos.y = 1.0F;
    sample->pos.z = sample->distance;
    return sample_ok;
}

/* ---- the board ------------------------------------------------------------- */

/* player 0 at the origin on land, the camera 20 out along z, level, with
 * player 0 still */
static void ride_setup(int steps)
{
    board_setup();
    view.steps = steps;
    player.flags = PLAYER_ON_LAND;
    set_pos(&cam.pos, 0.0F, 0.0F, 20.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 20.0F);
    cam.submode = 7;
}

TEST(the_board_leads_16_steps_ahead)
{
    ride_setup(0);
    set_pos(&record.speed, 1.0F, 0.5F, -1.0F);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    camera_step_board(&view);
    CHECK_INT(cam.submode, 0);
    CHECK_POINT(camera_state_record.target, 16.0F, 8.0F, -16.0F);
    CHECK(traced("turn:1,0.5,-1"));
    ride_setup(1);
    set_pos(&record.speed, 1.0F, 0.0F, 0.0F);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.target, 0.0F, 10.0F, 0.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.target, 16.0F * 0.16F, 8.4F, 0.0F);
}

TEST(the_board_eases_its_target_on_every_axis)
{
    ride_setup(1);
    set_pos(&record.speed, 1.0F, 0.5F, -1.0F);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.target, 2.0F, 3.0F, 5.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.target, 2.0F + 14.0F * 0.16F,
                3.0F + 5.0F * 0.16F, 5.0F - 21.0F * 0.16F);
}

TEST(the_board_keeps_22_from_player_0_off_the_axes)
{
    /* 26 out, 6, 8 and 24 off him: 4 nearer along that way */
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&cam.pos, 7.0F, 10.0F, 27.0F);
    set_pos(&camera_state_record.pos, 7.0F, 10.0F, 27.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 7.0F - 6.0F * 4.0F / 26.0F,
                10.0F - 8.0F * 4.0F / 26.0F, 27.0F - 24.0F * 4.0F / 26.0F);
}

TEST(the_board_sweeps_its_move_in_3d)
{
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&record.ground_normal, 0.25F, 0.5F, 0.75F);
    set_pos(&cam.pos, 12.0F, 16.0F, 0.0F);
    set_pos(&camera_state_record.pos, 13.0F, 18.0F, 3.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_board(&view);
    CHECK(traced("all sweep:14@13,18,3+1,2,3"));
    CHECK_POINT(camera_state_record.pos, 12.5F, 17.0F, 1.5F);
}

TEST(the_board_keeps_18_to_22_from_player_0)
{
    static const Float from[] = {10.0F, 18.0F, 20.0F, 22.0F, 30.0F};
    static const Float to[] = {18.0F, 18.0F, 20.0F, 22.0F, 22.0F};
    int i;

    for (i = 0; i < 5; i++) {
        ride_setup(0);
        set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
        set_pos(&cam.pos, 0.0F, 0.0F, from[i]);
        set_pos(&camera_state_record.pos, 0.0F, 0.0F, from[i]);
        camera_step_board(&view);
        CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, to[i]);
    }
    /* the move goes on camera_state's pos, by camera_work's distance */
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&cam.pos, 0.0F, 30.0F, 0.0F);
    set_pos(&camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, -6.0F, 3.0F);
}

#ifdef SA_US
TEST(us_board_falls_back_along_its_heading_on_land)
{
    ride_setup(0);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 60.0F, 3.0F, 20.0F);
    CHECK(traced("push:60,3,20 all sweep:14@0,0,20+60,3,0"));
    ride_setup(0);
    set_pos(&motion.speed, 0.3F, 5.0F, 0.4F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 30.0F, 1.5F, 20.0F);
    ride_setup(0);
    set_pos(&motion.speed, 0.6F, 0.0F, 0.8F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
}

TEST(us_board_falls_back_along_the_cameras_heading)
{
    ride_setup(0);
    cam.ang.y = 0x4000;
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 3.0F, 20.0F + 60.0F);
    ride_setup(0);
    cam.ang.y = -0x4000;
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 3.0F, 20.0F - 60.0F);
    ride_setup(0);
    cam.ang.x = 0x4000;
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 60.0F, 0.0F, 17.0F);
}

TEST(us_board_in_the_air_only_pushes_out)
{
    ride_setup(0);
    player.flags = PLAYER_ON_TASK;
    push_by.y = 2.0F;
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 2.0F, 20.0F);
    CHECK(traced("push:0,0,20 all"));
}
#else
TEST(the_board_falls_back_and_rises_below_speed_3)
{
    ride_setup(0);
    camera_step_board(&view);
    CHECK(traced("turn:-40,3,0"));
    CHECK_POINT(camera_state_record.pos, -40.0F, 3.0F, 20.0F);
    CHECK(traced("all sweep:14@0,0,20+-40,3,0"));
    ride_setup(0);
    set_pos(&motion.speed, 0.0F, 1.5F, 0.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, -20.0F, 1.5F, 20.0F);
    ride_setup(0);
    set_pos(&motion.speed, 1.8F, 0.0F, 2.4F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
    ride_setup(0);
    set_pos(&motion.speed, 0.0F, 0.0F, 4.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
    CHECK(traced("turn:-0,0,0") || traced("turn:0,0,0"));
}

TEST(the_board_falls_back_the_way_player_0_faces)
{
    ride_setup(0);
    turn_quarter = TRUE;
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 3.0F, 60.0F);
}

TEST(the_board_falls_back_in_the_air_too)
{
    ride_setup(0);
    player.flags = 0;
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, -40.0F, 3.0F, 20.0F);
    CHECK(!traced("push"));
}
#endif

TEST(the_board_sweeps_from_4_out_along_the_ground)
{
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&record.ground_normal, 0.0F, 1.0F, 0.0F);
    set_pos(&cam.pos, 0.0F, 0.0F, 30.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 30.0F);
    camera_step_board(&view);
    CHECK(traced("all sweep:14@0,4,30+0,0,-8"));
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 22.0F);
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&record.ground_normal, 0.0F, 1.0F, 0.0F);
    set_pos(&cam.pos, 0.0F, 0.0F, 30.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 30.0F);
    queue_sweep(TRUE, 0.25F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 28.0F);
    ride_setup(0);
    set_pos(&motion.speed, 3.0F, 0.0F, 0.0F);
    set_pos(&record.ground_normal, 0.5F, 0.0F, 0.0F);
    set_pos(&cam.pos, 0.0F, 0.0F, 30.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 30.0F);
    queue_sweep_to(1.0F, 2.0F, 3.0F);
    camera_step_board(&view);
    CHECK(traced("all sweep:14@2,0,30+0,0,-8"));
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 33.0F);
}

TEST(the_board_leaves_the_matrix_stack_as_it_was)
{
    NJS_MATRIX before;

    ride_setup(0);
    njRotateY(NULL, 0x1234);
    njGetMatrix(&before);
    camera_step_board(&view);
    {
        NJS_MATRIX after;
        int i;

        njGetMatrix(&after);
        for (i = 0; i < 16; i++) {
            CHECK_FLOAT(((Float *)after)[i], ((Float *)before)[i]);
        }
    }
}

/* ---- the fixed view on Ice Cap's act 2 ------------------------------------- */

static void fixed_at(Float x, Float y)
{
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    set_pos(&player.pos, x, y, 0.0F);
    set_pos(&cam.pos, x, y, 0.0F);
    camera_step_board(&view);
}

TEST(ice_cap_2_high_up_fixes_the_view)
{
    fixed_at(-5399.0F, -3899.0F);
    CHECK_INT(cam.submode, 1);
    fixed_at(0.0F, 0.0F);
    CHECK_INT(cam.submode, 1);
    fixed_at(-5400.0F, 0.0F);
    CHECK_INT(cam.submode, 0);
    fixed_at(0.0F, -3900.0F);
    CHECK_INT(cam.submode, 0);
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP, 1);
    cam.submode = 1;
    camera_step_board(&view);
    CHECK_INT(cam.submode, 0);
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP + 1, 2);
    cam.submode = 1;
    camera_step_board(&view);
    CHECK_INT(cam.submode, 0);
}

TEST(the_fixed_view_sits_20_out_and_more_with_speed)
{
    Float d;
    NJS_VECTOR dir;

    dir.x = njCos(-0xccc) * njSin(-0x471c);
    dir.y = njSin(-0xccc);
    dir.z = njCos(-0xccc) * njCos(-0x471c);
    fixed_at(0.0F, 0.0F);
    CHECK_POINT(camera_state_record.pos, dir.x * 20.0F, dir.y * 20.0F,
                dir.z * 20.0F);
    CHECK_POINT(camera_state_record.target, -dir.x * 20.0F, -dir.y * 20.0F,
                -dir.z * 20.0F);
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&motion.speed, 0.0F, 3.0F, 4.0F);
    camera_step_board(&view);
    d = 50.0F;
    CHECK_POINT(camera_state_record.pos, 1.0F + dir.x * d, 2.0F + dir.y * d,
                3.0F + dir.z * d);
    CHECK_POINT(camera_state_record.target, 1.0F - dir.x * d,
                2.0F - dir.y * d, 3.0F - dir.z * d);
    /* the fixed view leaves the target alone otherwise */
    CHECK(!traced("turn"));
#ifdef SA_US
    CHECK(traced("push:"));
#else
    CHECK(!traced("push"));
#endif
}

TEST(the_fixed_view_far_out_keeps_its_direction)
{
    /* 1000 out, where a part in 0x10000 of a turn would show */
    NJS_VECTOR dir;

    dir.x = njCos(-0xccc) * njSin(-0x471c);
    dir.y = njSin(-0xccc);
    dir.z = njCos(-0xccc) * njCos(-0x471c);
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    set_pos(&motion.speed, 0.0F, 0.0F, 980.0F / 6.0F);
    camera_step_board(&view);
    CHECK_POINT(camera_state_record.pos, dir.x * 1000.0F, dir.y * 1000.0F,
                dir.z * 1000.0F);
}

TEST(the_fixed_views_move_is_swept_in_3d)
{
    NJS_VECTOR dir;

    dir.x = njCos(-0xccc) * njSin(-0x471c) * 20.0F;
    dir.y = njSin(-0xccc) * 20.0F;
    dir.z = njCos(-0xccc) * njCos(-0x471c) * 20.0F;
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    set_pos(&record.ground_normal, 0.25F, 0.5F, 0.75F);
    set_pos(&cam.pos, 5.0F, 6.0F, 7.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_board(&view);
    CHECK(traced("all sweep:14@6,8,10+"));
    CHECK_POINT(camera_state_record.pos, 5.0F + (dir.x - 5.0F) * 0.5F,
                6.0F + (dir.y - 6.0F) * 0.5F, 7.0F + (dir.z - 7.0F) * 0.5F);
}

TEST(the_fixed_views_move_is_swept)
{
    board_setup();
    stage_act = STAGE_ACT(STAGE_ICECAP, 2);
    set_pos(&record.ground_normal, 0.0F, 1.0F, 0.0F);
    queue_sweep(TRUE, 0.5F);
    set_pos(&cam.pos, 0.0F, 0.0F, 0.0F);
    camera_step_board(&view);
    CHECK(traced("all sweep:14@0,4,0+"));
    CHECK_POINT(camera_state_record.pos, 10.0F * njCos(-0xccc) *
                njSin(-0x471c), 10.0F * njSin(-0xccc),
                10.0F * njCos(-0xccc) * njCos(-0x471c));
}

/* ---- the tricks ------------------------------------------------------------ */

static void trick_setup(int steps)
{
    board_setup();
    view.steps = steps;
    sample_ok = TRUE;
    player.ang.y = 0x8000;
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&motion.speed, 0.5F, 0.25F, 0.125F);
    set_pos(&shape.center, 4.0F, 5.0F, 6.0F);
}

typedef void trick_step(struct camera_view *view);

TEST(a_trick_takes_its_paths_next_point)
{
    static trick_step *const tricks[] = {camera_step_trick_a,
                                         camera_step_trick_b};
    int i;

    for (i = 0; i < 2; i++) {
        trick_setup(2);
        tricks[i](&view);
        CHECK_STR(trace, "get:2 sample:20");
        CHECK_INT(view.steps, 3);
        CHECK_POINT(camera_state_record.pos, 1.5F, 3.25F, 23.125F);
        CHECK_POINT(camera_state_record.target, 4.5F, 5.25F, 6.125F);
    }
}

TEST(a_trick_leaves_the_matrix_stack_as_it_was)
{
    static trick_step *const tricks[] = {camera_step_trick_a,
                                         camera_step_trick_b};
    int i;

    for (i = 0; i < 2; i++) {
        trick_setup(2);
        push_marked_matrix();
        tricks[i](&view);
        check_marked_matrix();
    }
}

TEST(a_trick_turns_its_point_the_way_player_0_faces)
{
    trick_setup(1);
    player.ang.y = 0;
    camera_step_trick_a(&view);
    CHECK_POINT(camera_state_record.pos, 1.5F, 3.25F, 3.125F - 10.0F);
    trick_setup(1);
    player.ang.y = 0x4000;
    camera_step_trick_b(&view);
    CHECK_POINT(camera_state_record.pos, 1.5F + 10.0F, 3.25F, 3.125F);
    trick_setup(1);
    player.ang.y = 0xc000;
    camera_step_trick_a(&view);
    CHECK_POINT(camera_state_record.pos, 1.5F - 10.0F, 3.25F, 3.125F);
}

TEST(a_trick_plays_to_its_paths_end)
{
    trick_setup(55);
    camera_step_trick_a(&view);
    CHECK_STR(trace, "get:55 sample:550");
    trick_setup(56);
    camera_step_trick_a(&view);
    CHECK_STR(trace, "get:56 restore override:3:2");
    CHECK_INT(view.steps, 57);
    trick_setup(79);
    camera_step_trick_b(&view);
    CHECK_STR(trace, "get:79 sample:790");
    trick_setup(80);
    camera_step_trick_b(&view);
    CHECK_STR(trace, "get:80 restore override:3:2");
}

TEST(a_trick_ends_as_player_0_lands_or_its_sample_fails)
{
    trick_setup(0);
    player.flags = PLAYER_ON_LAND;
    camera_step_trick_a(&view);
    CHECK_STR(trace, "get:0 restore override:3:2");
    CHECK_INT(view.steps, 1);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 0.0F);
    trick_setup(0);
    player.flags = PLAYER_ON_TASK;
    camera_step_trick_b(&view);
    CHECK_STR(trace, "get:0 sample:0");
    trick_setup(0);
    sample_ok = FALSE;
    camera_step_trick_b(&view);
    CHECK_STR(trace, "get:0 sample:0 restore override:3:2");
    trick_setup(0);
    sample_ok = FALSE;
    camera_step_trick_a(&view);
    CHECK_STR(trace, "get:0 sample:0 restore override:3:2");
}

/* ---- POINT ----------------------------------------------------------------- */

/* player 0 at the origin, the view's target 10 behind him along z, the
 * camera 30 out */
static void point_setup(int steps)
{
    board_setup();
    view.steps = steps;
    view.distance = 20.0F;
    set_pos(&view.target, 0.0F, 0.0F, -10.0F);
    set_pos(&cam.pos, 0.0F, 7.5F, 30.0F);
    camera_state_record.ang_z = 5;
    trigger_orbit_active = 0;
    camera_point_follows = 0;
}

TEST(point_looks_above_player_0_from_beyond_him)
{
    point_setup(0);
    camera_point_follows = 1;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 0);
    CHECK_POINT(camera_state_record.target, 0.0F, 7.5F, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 7.5F, 20.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
#ifdef SA_US
    CHECK_STR(trace, "push:0,7.5,20 swept:0,7.5,30>0,7.5,20 "
                     "ease:0,7.5,30>0,7.5,20 sweep:4@0,7.5,30+0,0,-10");
#else
    CHECK_STR(trace, "push:0,7.5,20 ease:0,7.5,30>0,7.5,20 "
                     "sweep:4@0,7.5,30+0,0,-10");
#endif
}

TEST(point_sits_on_the_line_from_the_views_target)
{
    point_setup(1);
    set_pos(&player.pos, 3.0F, 4.0F, 0.0F);
    set_pos(&view.target, 0.0F, 0.0F, 0.0F);
    view.distance = 10.0F;
    camera_step_point(&view);
    CHECK_POINT(camera_state_record.pos, 9.0F, 19.5F, 0.0F);
    point_setup(1);
    push_by.y = 1.0F;
    camera_step_point(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 8.5F, 20.0F);
}

TEST(point_sits_on_the_line_in_3d)
{
    point_setup(1);
    set_pos(&view.target, 1.0F, 2.0F, 3.0F);
    set_pos(&player.pos, 4.0F, 6.0F, 15.0F);
    view.distance = 26.0F;
    camera_step_point(&view);
    CHECK_POINT(camera_state_record.pos, 10.0F, 21.5F, 39.0F);
}

TEST(point_sweeps_only_with_the_views_ang_x_0)
{
    point_setup(1);
    view.ang_x = 1;
    camera_step_point(&view);
    CHECK(!traced("sweep"));
    point_setup(1);
    view.ang_x = 0x10000;
    camera_step_point(&view);
    CHECK(traced("sweep"));
    point_setup(1);
    view.ang_x = 0x8000;
    camera_step_point(&view);
    CHECK(!traced("sweep"));
}

TEST(point_rolls_with_gravity_on_sky_deck_2)
{
    point_setup(1);
    stage_act = STAGE_ACT(STAGE_SKY_DECK, 2);
    world_gravity_ang_z = 0x1000;
    camera_step_point(&view);
    CHECK_NEAR(camera_state_record.ang_z, 0x10000 - 0x1000, 2);
}

TEST(a_trigger_hands_point_to_the_follow_from_the_next_step)
{
    point_setup(1);
    pad_records[0].l = 1;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 1);
    CHECK_POINT(camera_state_record.pos, 0.0F, 7.5F, 20.0F);
    point_setup(1);
    pad_records[0].r = 1;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 1);
    point_setup(1);
    pad_records[0].r = 1;
    pad_enabled = FALSE;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 0);
}

TEST(point_follows_till_the_triggers_and_player_0_move)
{
    point_setup(2);
    camera_point_follows = 1;
    pad_records[0].l = 1;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 1);
    CHECK(!traced("adjust"));
    CHECK(!traced("push:0,7.5,20"));
    pad_records[0].l = 0;
    camera_player_still = TRUE;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 1);
    camera_player_still = FALSE;
    trace[0] = '\0';
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 0);
    CHECK(traced("adjust:26"));
    point_setup(2);
    camera_point_follows = 1;
    pad_records[0].r = 1;
    camera_step_point(&view);
    CHECK_INT(camera_point_follows, 1);
}

TEST(point_lets_the_trigger_orbit_place_the_camera)
{
    point_setup(1);
    camera_player_still = TRUE;
    pad_records[0].l = 1;
    pad_enabled = FALSE;
    set_pos(&camera_state_record.pos, 0.0F, 9.0F, 40.0F);
    set_pos(&camera_state_record.target, 0.0F, 9.0F, 0.0F);
    camera_step_point(&view);
    CHECK_INT(trigger_orbit_active, 1);
    CHECK_POINT(camera_state_record.target, 0.0F, 9.0F, 0.0F);
    CHECK_NEAR(camera_state_record.pos.x, 40.0F * njSin(1),
               0.01);
    CHECK_FLOAT(camera_state_record.pos.y, 9.0F);
}

/* ---- the boss camera ------------------------------------------------------- */

static void boss_setup(void)
{
    board_setup();
    camera_set_boss_offsets(NULL, NULL);
    memset(&camera_boss_place, 0, sizeof camera_boss_place);
}

TEST(the_boss_defaults)
{
    NJS_POINT3 target = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 offset = {4.0F, 5.0F, 6.0F};
    struct angles step = {1, 2, 3};
    struct angles spin = {4, 5, 6};
    NJS_VECTOR move = {7.0F, 8.0F, 9.0F};

    boss_setup();
    CHECK_POINT(camera_boss_target_offset, 0.0F, 0.0F, 0.0F);
    CHECK_POINT(camera_boss_offset, 0.0F, 15.0F, 30.0F);
    CHECK_INT(camera_boss_turn_step.x, 72);
    CHECK_INT(camera_boss_turn_step.y, 72);
    CHECK_INT(camera_boss_turn_step.z, 72);
    CHECK_INT(camera_boss_spin_limit.x, 509);
    CHECK_INT(camera_boss_spin_limit.y, 509);
    CHECK_INT(camera_boss_spin_limit.z, 509);
    CHECK_POINT(camera_boss_move_limit, 2.5F, 1.5F, 0.0F);
    camera_set_boss_limits(&step, &spin, &move);
    CHECK_INT(camera_boss_turn_step.x, 1);
    CHECK_INT(camera_boss_turn_step.z, 3);
    CHECK_INT(camera_boss_spin_limit.y, 5);
    CHECK_POINT(camera_boss_move_limit, 7.0F, 8.0F, 9.0F);
    camera_set_boss_offsets(&target, &offset);
    CHECK_POINT(camera_boss_target_offset, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_boss_offset, 4.0F, 5.0F, 6.0F);
    CHECK_INT(camera_boss_turn_step.x, 72);
    CHECK_INT(camera_boss_spin_limit.y, 509);
    CHECK_POINT(camera_boss_move_limit, 2.5F, 1.5F, 0.0F);
    camera_set_boss_limits(NULL, &spin, NULL);
    CHECK_INT(camera_boss_turn_step.x, 72);
    CHECK_INT(camera_boss_spin_limit.x, 4);
    CHECK_POINT(camera_boss_move_limit, 2.5F, 1.5F, 0.0F);
    camera_set_boss_limits(&step, NULL, &move);
    CHECK_INT(camera_boss_turn_step.y, 2);
    CHECK_INT(camera_boss_spin_limit.x, 509);
    CHECK_POINT(camera_boss_move_limit, 7.0F, 8.0F, 9.0F);
    camera_set_boss_offsets(NULL, &offset);
    CHECK_POINT(camera_boss_target_offset, 0.0F, 0.0F, 0.0F);
    CHECK_POINT(camera_boss_offset, 4.0F, 5.0F, 6.0F);
    camera_set_boss_offsets(&target, NULL);
    CHECK_POINT(camera_boss_target_offset, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_boss_offset, 0.0F, 15.0F, 30.0F);
}

/* the camera 10 out along z from its target, level, turned by ang_y */
static void turn_setup(Angle ang_y)
{
    boss_setup();
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 10.0F);
    camera_state_record.ang_y = ang_y;
}

TEST(the_boss_turn_spins_a_quarter_of_the_way)
{
    turn_setup(-0x400);
    camera_boss_turn(1);
    CHECK_INT(camera_state_record.spin_y, 0x100);
    CHECK_INT(camera_state_record.ang_y, -0x300);
    CHECK_INT(camera_state_record.spin_x, 0);
    CHECK_INT(camera_state_record.ang_x, 0);
    turn_setup(5);
    camera_boss_turn(1);
    CHECK_INT(camera_state_record.spin_y, -1);
    CHECK_INT(camera_state_record.ang_y, 4);
    turn_setup(3);
    camera_boss_turn(1);
    CHECK_INT(camera_state_record.ang_y, 3);
    turn_setup(0);
    set_pos(&camera_state_record.pos, 10.0F, 0.0F, 0.0F);
    camera_boss_turn(1);
    CHECK_NEAR(camera_state_record.ang_y, 0x1000, 1);
}

TEST(the_boss_turn_in_3d_spins_on_from_its_spin)
{
    /* 6 across, 8 along and 8 up from the target, spinning already */
    Angle aim_y = (Angle)(atan2f(6.0F, 8.0F) * ANGLE_PER_RADIAN);
    Angle aim_x = -(Angle)(atan2f(8.0F, 10.0F) * ANGLE_PER_RADIAN);
    Angle turn_y;
    Angle turn_x;

    boss_setup();
    set_pos(&camera_state_record.target, 4.0F, 12.0F, 22.0F);
    set_pos(&camera_state_record.pos, 10.0F, 20.0F, 30.0F);
    camera_state_record.ang_x = 0x100;
    camera_state_record.ang_y = 0x200;
    camera_state_record.spin_x = 5;
    camera_state_record.spin_y = 7;
    camera_boss_turn(1);
    turn_x = angle_difference(0x100, aim_x) / 4;
    turn_y = angle_difference(0x200, aim_y) / 4;
    CHECK_INT(camera_state_record.spin_x, turn_x);
    CHECK_INT(camera_state_record.spin_y, turn_y);
    CHECK_INT(camera_state_record.ang_x, 0x100 + turn_x);
    CHECK_INT(camera_state_record.ang_y, 0x200 + turn_y);
}

TEST(the_boss_turn_steps_at_most_its_turn_step)
{
    turn_setup(-0x400);
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, 72);
    CHECK_INT(camera_state_record.ang_y, -0x400 + 72);
    turn_setup(0x400);
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, -72);
    turn_setup(-0x400);
    camera_state_record.spin_y = 200;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, 0x100);
    turn_setup(-0x400);
    camera_state_record.spin_y = 0x100 - 72;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, 0x100);
    turn_setup(-0x400);
    camera_state_record.spin_y = 0x100 - 73;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, 0x100 - 1);
}

TEST(the_boss_turn_spins_no_faster_than_its_limit)
{
    turn_setup(-0x1000);
    camera_state_record.spin_y = 500;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, 509);
    CHECK_INT(camera_state_record.ang_y, -0x1000 + 509);
    turn_setup(0x1000);
    camera_state_record.spin_y = -500;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, -509);
    turn_setup(-0x1000);
    camera_state_record.spin_y = 600;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, 509);
    turn_setup(-0x1000);
    camera_state_record.spin_y = 600;
    camera_boss_turn(1);
    CHECK_INT(camera_state_record.spin_y, 0x400);
    CHECK_INT(camera_state_record.ang_y, -0xc00);
}

TEST(the_boss_turn_pitches_toward_its_target)
{
    boss_setup();
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 10.0F);
    camera_boss_turn(1);
    CHECK_NEAR(camera_state_record.ang_x, -0x800, 1);
    boss_setup();
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 10.0F);
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.ang_x, -72);
    boss_setup();
    set_pos(&camera_state_record.pos, 0.0F, -10.0F, 10.0F);
    camera_state_record.spin_x = 70;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.ang_x, 142);
    boss_setup();
    set_pos(&camera_state_record.pos, 0.0F, -10.0F, 10.0F);
    camera_state_record.spin_x = 500;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_x, 509);
    boss_setup();
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 10.0F);
    camera_state_record.spin_x = -500;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_x, -509);
}

TEST(the_boss_turn_stops_its_roll_spinning)
{
    turn_setup(0);
    camera_state_record.ang_z = 0x100;
    camera_state_record.spin_z = 100;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_z, 28);
    CHECK_INT(camera_state_record.ang_z, 0x100 + 28);
    turn_setup(0);
    camera_state_record.spin_z = -100;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_z, -28);
    turn_setup(0);
    camera_state_record.spin_z = 600;
    camera_boss_turn(1);
    CHECK_INT(camera_state_record.spin_z, 0);
    turn_setup(0);
    camera_state_record.spin_z = 600;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_z, 509);
    turn_setup(0);
    camera_state_record.spin_z = -600;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_z, -509);
    turn_setup(0);
    camera_state_record.spin_x = -600;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_x, -509);
    turn_setup(0);
    camera_state_record.spin_x = 600;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_x, 509);
    turn_setup(0);
    camera_state_record.spin_y = -600;
    camera_boss_turn(0);
    CHECK_INT(camera_state_record.spin_y, -509);
}

/* player 0 at 1, 2, 3, the target 10 off him along z and dy up */
static void place_setup(Float dy, Bool land)
{
    boss_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    player.flags = land ? PLAYER_ON_LAND : 0;
    set_pos(&camera_state_record.target, 1.0F, 2.0F + dy, 13.0F);
}

TEST(the_boss_place_is_the_offset_turned_with_the_camera)
{
    place_setup(0.0F, TRUE);
    camera_boss_place_from_player(0);
    CHECK_POINT(camera_boss_place, 1.0F, 17.0F, 33.0F);
    place_setup(0.0F, TRUE);
    camera_state_record.ang_y = 0x4000;
    camera_boss_place_from_player(1);
    CHECK_POINT(camera_boss_place, 31.0F, 17.0F, 3.0F);
}

TEST(the_boss_place_pitches_toward_a_target_below)
{
    Float r = 0.70710678F;

    place_setup(-10.0F, TRUE);
    camera_boss_place_from_player(1);
    CHECK_POINT(camera_boss_place, 1.0F, 2.0F + 45.0F * r,
                3.0F + 15.0F * r);
    place_setup(-10.0F, TRUE);
    camera_boss_place_from_player(0);
    CHECK_POINT(camera_boss_place, 1.0F, 2.0F + 45.0F * r,
                3.0F + 15.0F * r);
    place_setup(-10.0F, FALSE);
    camera_boss_place_from_player(0);
    CHECK_POINT(camera_boss_place, 1.0F, 17.0F, 33.0F);
}

TEST(the_boss_place_far_out_keeps_level_above)
{
    /* 1000 out, where a pitch of 1 would show */
    NJS_POINT3 far = {0.0F, 0.0F, 1000.0F};

    place_setup(10.0F, TRUE);
    camera_set_boss_offsets(NULL, &far);
    push_marked_matrix();
    camera_boss_place_from_player(1);
    check_marked_matrix();
    CHECK_POINT(camera_boss_place, 1.0F, 2.0F, 1003.0F);
}

TEST(the_boss_place_pitches_above_only_when_asked)
{
    Float r = 0.70710678F;

    place_setup(10.0F, TRUE);
    camera_boss_place_from_player(0);
    CHECK_POINT(camera_boss_place, 1.0F, 2.0F - 15.0F * r,
                3.0F + 45.0F * r);
    place_setup(10.0F, TRUE);
    camera_boss_place_from_player(2);
    CHECK_POINT(camera_boss_place, 1.0F, 2.0F - 15.0F * r,
                3.0F + 45.0F * r);
    place_setup(10.0F, TRUE);
    camera_boss_place_from_player(1);
    CHECK_POINT(camera_boss_place, 1.0F, 17.0F, 33.0F);
}

TEST(the_boss_move_goes_within_its_limits)
{
    boss_setup();
    set_pos(&camera_boss_place, 1.0F, -1.0F, 2.0F);
    CHECK_INT(camera_boss_move(0), 0);
    CHECK_POINT(camera_state_record.move, 1.0F, -1.0F, 2.0F);
    CHECK_POINT(camera_state_record.pos, 1.0F, -1.0F, 2.0F);
    boss_setup();
    set_pos(&camera_boss_place, 10.0F, 10.0F, 10.0F);
    camera_boss_move(0);
    /* z is bounded by x's limit, not z's */
    CHECK_POINT(camera_state_record.move, 2.5F, 1.5F, 2.5F);
    CHECK_POINT(camera_state_record.pos, 2.5F, 1.5F, 2.5F);
    boss_setup();
    set_pos(&camera_boss_place, -10.0F, -10.0F, -10.0F);
    camera_boss_move(0);
    CHECK_POINT(camera_state_record.pos, -2.5F, -1.5F, -2.5F);
}

TEST(the_boss_move_from_the_anchor_keeps_30_from_player_0)
{
    boss_setup();
    set_pos(&player.pos, 270.0F, 5.0F, 362.0F);
    camera_boss_place.y = 7.0F;
    set_pos(&camera_state_record.pos, 270.0F, 7.0F, 333.0F);
    camera_boss_move(1);
    CHECK_POINT(camera_boss_place, 270.0F, 7.0F, 332.0F);
    CHECK_POINT(camera_state_record.pos, 270.0F, 7.0F, 332.0F);
    boss_setup();
    set_pos(&player.pos, 230.0F, 0.0F, 322.0F);
    camera_boss_move(1);
    CHECK_POINT(camera_boss_place, 260.0F, 0.0F, 322.0F);
}

TEST(the_unused_move_goes_from_where_the_camera_is)
{
    boss_setup();
    set_pos(&camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_boss_place, 4.0F, 7.0F, 11.0F);
    fun_8c0212b6(1);
    CHECK_POINT(camera_state_record.move, 3.0F, 5.0F, 8.0F);
    CHECK_POINT(camera_state_record.pos, 4.0F, 7.0F, 11.0F);
}

TEST(the_unused_move_may_go_unbounded)
{
    boss_setup();
    set_pos(&camera_boss_place, 10.0F, -10.0F, 10.0F);
    fun_8c0212b6(0);
    CHECK_POINT(camera_state_record.pos, 2.5F, -1.5F, 2.5F);
    boss_setup();
    set_pos(&camera_boss_place, -10.0F, 10.0F, -10.0F);
    fun_8c0212b6(0);
    CHECK_POINT(camera_state_record.pos, -2.5F, 1.5F, -2.5F);
    boss_setup();
    set_pos(&camera_boss_place, 10.0F, -10.0F, 10.0F);
    fun_8c0212b6(1);
    CHECK_POINT(camera_state_record.move, 10.0F, -10.0F, 10.0F);
    CHECK_POINT(camera_state_record.pos, 10.0F, -10.0F, 10.0F);
}

/* ---- CHAOS and its kin ----------------------------------------------------- */

TEST(chaos_starts_30_from_player_0)
{
    boss_setup();
    set_pos(&boss.pos, 100.0F, 0.0F, 0.0F);
    camera_state_record.ang_x = 1;
    camera_state_record.ang_z = 2;
    camera_step_chaos(&view);
    CHECK_INT(camera_state_record.phase, 1);
    /* the heading to the boss, mirrored: along x it falls back */
    CHECK_POINT(camera_state_record.pos, -30.0F, 15.0F, 0.0F);
    CHECK_POINT(camera_state_record.target, 100.0F, 0.0F, 0.0F);
    CHECK_NEAR((Uint16)camera_state_record.ang_y, 0xc000, 1);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
    /* along z the mirror leaves the camera between player 0 and the boss */
    boss_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&boss.pos, 1.0F, 0.0F, 103.0F);
    camera_step_chaos(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, 33.0F);
    CHECK_NEAR((Uint16)camera_state_record.ang_y, 0x8000, 1);
}

TEST(chaos_then_follows_the_boss_on_land_and_player_0_in_the_air)
{
    boss_setup();
    camera_state_record.phase = 1;
    set_pos(&boss.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&camera_boss_target_offset, 0.0F, 5.0F, 0.0F);
    player.flags = PLAYER_ON_LAND;
    camera_step_chaos(&view);
    CHECK_INT(camera_state_record.phase, 1);
    CHECK_POINT(camera_state_record.target, 0.0F, 5.0F, 100.0F);
    /* the place, 30 out and 15 up, isn't pitched for a target above */
    CHECK_POINT(camera_boss_place, 0.0F, 15.0F, 30.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 1.5F, 2.5F);
    CHECK_INT(camera_state_record.ang_y, -72);
    boss_setup();
    camera_state_record.phase = 1;
    set_pos(&boss.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_boss_target_offset, 0.0F, 5.0F, 0.0F);
    camera_step_chaos(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 7.0F, 3.0F);
    CHECK_POINT(camera_boss_place, 1.0F, 17.0F, 33.0F);
}

TEST(chaos_starts_off_the_boss_along_z)
{
    /* the boss 40 across and 30 back: the mirrored heading takes x's
     * sign, and z's */
    Angle angle = -(Angle)(atan2f(40.0F, -30.0F) * ANGLE_PER_RADIAN);

    boss_setup();
    set_pos(&boss.pos, 40.0F, 0.0F, -30.0F);
    camera_step_chaos(&view);
    CHECK_POINT(camera_state_record.pos, njSin(angle) * 30.0F, 15.0F,
                njCos(angle) * 30.0F);
}

TEST(chaos_starts_off_the_boss_from_player_0_off_the_origin)
{
    /* the same heading, with both 7, 2 and 50 along */
    Angle angle = -(Angle)(atan2f(40.0F, -30.0F) * ANGLE_PER_RADIAN);

    boss_setup();
    set_pos(&player.pos, 7.0F, 2.0F, 50.0F);
    set_pos(&boss.pos, 47.0F, 2.0F, 20.0F);
    camera_step_chaos(&view);
    CHECK_POINT(camera_state_record.pos, 7.0F + (njSin(angle) * 30.0F), 17.0F,
                50.0F + (njCos(angle) * 30.0F));
}

TEST(chaos_takes_its_target_offset_on_every_axis)
{
    boss_setup();
    camera_state_record.phase = 1;
    set_pos(&boss.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&camera_boss_target_offset, 2.0F, 5.0F, 3.0F);
    player.flags = PLAYER_ON_LAND;
    camera_step_chaos(&view);
    CHECK_POINT(camera_state_record.target, 2.0F, 5.0F, 103.0F);
}

TEST(chaos_past_its_phases_does_nothing)
{
    boss_setup();
    camera_state_record.phase = 2;
    set_pos(&boss.pos, 0.0F, 0.0F, 100.0F);
    camera_step_chaos(&view);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 0.0F);
    CHECK_INT(camera_state_record.phase, 2);
}

TEST(chaos_p_looks_at_the_boss_and_pitches_both_ways)
{
    boss_setup();
    player.flags = PLAYER_ON_LAND;
    set_pos(&boss.pos, 0.0F, 10.0F, 10.0F);
    set_pos(&camera_boss_target_offset, 0.0F, 50.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 10.0F);
    camera_step_chaos_p(&view);
    CHECK_POINT(camera_state_record.target, 0.0F, 10.0F, 10.0F);
    CHECK_INT(camera_state_record.spin_y, 0);
    CHECK_NEAR(camera_boss_place.y, 15.0F * 0.70710678F - 30.0F * 0.70710678F,
               0.001);
}

TEST(chaos_p_turns_and_moves_within_its_limits)
{
    /* the boss far off to the side: the turn steps at most 72, and the
     * camera moves toward the place behind it, not the anchor's */
    boss_setup();
    player.flags = PLAYER_ON_LAND;
    set_pos(&boss.pos, 50.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 10.0F);
    camera_step_chaos_p(&view);
    CHECK_INT(camera_state_record.spin_y, -72);
    CHECK_NEAR(camera_state_record.pos.x, 30.0F * njSin(-72), 0.001);
    CHECK_FLOAT(camera_state_record.pos.y, 1.5F);
    CHECK_FLOAT(camera_state_record.pos.z, 12.5F);
}

TEST(chaos_std_turns_within_its_limits_toward_an_offset_target)
{
    boss_setup();
    player.flags = PLAYER_ON_LAND;
    set_pos(&boss.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&camera_boss_target_offset, 50.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 10.0F);
    camera_step_chaos_std(&view);
    CHECK_POINT(camera_state_record.target, 50.0F, 0.0F, 0.0F);
    CHECK_INT(camera_state_record.spin_y, -72);
}

TEST(chaos_std_looks_off_the_boss_and_pitches_only_below)
{
    boss_setup();
    player.flags = PLAYER_ON_LAND;
    set_pos(&boss.pos, 0.0F, 10.0F, 10.0F);
    set_pos(&camera_boss_target_offset, 0.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.pos, 0.0F, 12.0F, 40.0F);
    camera_step_chaos_std(&view);
    CHECK_POINT(camera_state_record.target, 0.0F, 12.0F, 13.0F);
    CHECK_POINT(camera_boss_place, 0.0F, 15.0F, 30.0F);
    boss_setup();
    player.flags = PLAYER_ON_LAND;
    set_pos(&boss.pos, 0.0F, -10.0F, 10.0F);
    set_pos(&camera_state_record.pos, 0.0F, -10.0F, 40.0F);
    camera_step_chaos_std(&view);
    CHECK_NEAR(camera_boss_place.y, 45.0F * 0.70710678F, 0.001);
}

TEST(chaos_w_hands_the_view_to_chaos_7)
{
    boss_setup();
    camera_step_chaos_w(&view);
    CHECK_STR(trace, "chaos7");
}

/* ---- the swing ------------------------------------------------------------- */

static struct task_work swung;

static void swing_setup(void)
{
    board_setup();
    memset(&swung, 0, sizeof swung);
    set_pos(&swung.pos, 1.0F, 2.0F, 3.0F);
    swung.ang.y = 0x6000;
    camera_state_record.ang_x = 1;
    camera_state_record.ang_z = 2;
    camera_swing_done = 1;
    camera_swing_turned = 9;
    camera_swing_phase = SWING_ROUND;
}

TEST(a_swing_starts_four_times_out)
{
    swing_setup();
    camera_start_swing(&swung, 5.0F, 10.0F, 90);
    CHECK_STR(trace, "disable");
    CHECK_INT(camera_swing_done, 0);
    CHECK_PTR(camera_swing_work, &swung);
    CHECK_FLOAT(camera_swing_height, 5.0F);
    CHECK_FLOAT(camera_swing_near, 10.0F);
    CHECK_FLOAT(camera_swing_distance, 40.0F);
    CHECK_FLOAT(camera_swing_close_step, -0.5F);
    CHECK_POINT(camera_swing_target, 1.0F, 7.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 7.0F, 3.0F);
    CHECK_INT(camera_swing_turn, 182);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(camera_swing_heading, 0x10000);
    CHECK_INT(camera_state_record.ang_y, 0x10000);
    CHECK_INT(camera_swing_turned, 0);
    CHECK_INT(camera_swing_phase, SWING_CLOSING);
    CHECK_POINT(camera_state_record.pos, 1.0F, 7.0F, 43.0F);
}

TEST(a_swing_leaves_the_matrix_stack_as_it_was)
{
    int i;

    swing_setup();
    camera_start_swing(&swung, 5.0F, 10.0F, 90);
    push_marked_matrix();
    for (i = 0; i < 3; i++) {
        camera_step_chaos_stinit(&view);
    }
    check_marked_matrix();
}

TEST(a_swing_turns_its_quarter_over_its_steps)
{
    swing_setup();
    camera_start_swing(&swung, 0.0F, 10.0F, 7);
    CHECK_INT(camera_swing_turn, 2340);
    swing_setup();
    camera_start_swing(&swung, 0.0F, 10.0F, 1);
    CHECK_NEAR(camera_swing_turn, 0x4000, 1);
    swing_setup();
    swung.ang.y = 0x2000;
    camera_start_swing(&swung, 0.0F, 10.0F, 1);
    CHECK_INT(camera_state_record.ang_y, 0xc000);
    CHECK_POINT(camera_state_record.pos, 1.0F - 40.0F, 2.0F, 3.0F);
}

#ifdef SA_US
TEST(us_a_near_swing_starts_twice_out)
{
    swing_setup();
    camera_start_swing_near(&swung, 5.0F, 10.0F, 90);
    CHECK_STR(trace, "disable");
    CHECK_INT(camera_swing_done, 0);
    CHECK_PTR(camera_swing_work, &swung);
    CHECK_FLOAT(camera_swing_height, 5.0F);
    CHECK_FLOAT(camera_swing_near, 10.0F);
    CHECK_FLOAT(camera_swing_distance, 20.0F);
    CHECK_NEAR(camera_swing_close_step, -10.0F / 60.0F, 0.00001);
    CHECK_POINT(camera_swing_target, 1.0F, 7.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 7.0F, 3.0F);
    CHECK_INT(camera_swing_turn, 182);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(camera_swing_heading, 0x10000);
    CHECK_INT(camera_state_record.ang_y, 0x10000);
    CHECK_INT(camera_swing_turned, 0);
    CHECK_INT(camera_swing_phase, SWING_CLOSING);
    CHECK_POINT(camera_state_record.pos, 1.0F, 7.0F, 23.0F);
    swing_setup();
    camera_start_swing_near(&swung, 0.0F, 10.0F, 7);
    CHECK_INT(camera_swing_turn, 2340);
}
#endif

TEST(the_swing_closes_in_then_turns)
{
    swing_setup();
    camera_start_swing(&swung, 0.0F, 10.0F, 2);
    trace[0] = '\0';
    camera_swing_close_step = -15.0F;
    camera_swing_turn = 0x2000;
    camera_step_chaos_stinit(&view);
    CHECK_FLOAT(camera_swing_distance, 25.0F);
    CHECK_INT(camera_swing_phase, SWING_CLOSING);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 28.0F);
    camera_step_chaos_stinit(&view);
    CHECK_FLOAT(camera_swing_distance, 10.0F);
    CHECK_INT(camera_swing_phase, SWING_TURNING);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 13.0F);
    camera_step_chaos_stinit(&view);
    CHECK_INT(camera_swing_turned, 0x2000);
    CHECK_INT(camera_swing_heading, 0x12000);
    CHECK_INT(camera_state_record.ang_y, 0x12000);
    CHECK_INT(camera_swing_phase, SWING_TURNING);
    CHECK_INT(camera_swing_done, 0);
    CHECK_STR(trace, "");
    camera_step_chaos_stinit(&view);
    CHECK_INT(camera_swing_turned, 0x4000);
    CHECK_INT(camera_swing_phase, SWING_ROUND);
    CHECK_INT(camera_swing_done, 1);
    CHECK_STR(trace, "enable");
    CHECK_POINT(camera_state_record.pos, 1.0F + 10.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.pos, 9.0F, 9.0F, 9.0F);
    camera_state_record.ang_y = 5;
    camera_step_chaos_stinit(&view);
    CHECK_POINT(camera_state_record.pos, 9.0F, 9.0F, 9.0F);
    CHECK_INT(camera_state_record.ang_y, 5);
    CHECK_STR(trace, "enable");
}

TEST(the_swing_closes_past_its_near_point)
{
    swing_setup();
    camera_start_swing(&swung, 0.0F, 10.0F, 2);
    camera_swing_close_step = -31.0F;
    camera_step_chaos_stinit(&view);
    CHECK_FLOAT(camera_swing_distance, 9.0F);
    CHECK_INT(camera_swing_phase, SWING_TURNING);
    swing_setup();
    camera_start_swing(&swung, 0.0F, 10.0F, 2);
    camera_swing_close_step = -29.0F;
    camera_step_chaos_stinit(&view);
    CHECK_INT(camera_swing_phase, SWING_CLOSING);
}

TEST(the_swing_ends_once_a_quarter_round)
{
    swing_setup();
    camera_swing_phase = SWING_TURNING;
    camera_swing_turn = 0x100;
    camera_swing_turned = 0x4000 - 0x101;
    camera_step_chaos_stinit(&view);
    CHECK_INT(camera_swing_phase, SWING_TURNING);
    swing_setup();
    camera_swing_phase = SWING_TURNING;
    camera_swing_turn = 0x100;
    camera_swing_turned = 0x4000 - 0x100;
    camera_step_chaos_stinit(&view);
    CHECK_INT(camera_swing_phase, SWING_ROUND);
    swing_setup();
    camera_swing_phase = 3;
    camera_swing_heading = 0x77;
    camera_step_chaos_stinit(&view);
    CHECK_INT(camera_state_record.ang_y, 0x77);
}
