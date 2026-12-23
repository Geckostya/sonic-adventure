/* src/camera/modes.c's steps from LINE to TAIHO: LINE, KLAMATH (its height,
 * its sink in the air, the triggers that hand it to the follow), ASHLAND,
 * the event's step, the view's target, FIXED, the unused close-up, the
 * played path (its modes, its end, the turn the way player 0 faces), the
 * eyes (and the US light-attack target), the path helpers (the squared
 * distance, the ends, the tracked point, the nearest point), the stretch's
 * step (its reset, the focus, the walls and the sight, the cut, the kept
 * move and its bug, the ease and the turn), POSE and TAIHO */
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
static Float sample_y;
static Float turn_z;

static void path_setup(void)
{
    setup();
    memset(&view, 0, sizeof view);
    record.consts.eye_height = 10.0F;
    sample_y = 0.0F;
    turn_z = 0.0F;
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

/* ---- the game's other fakes ----------------------------------------------- */

void event_camera_step(void)
{
    add("event");
    set_pos(&cam.pos, 7.0F, 8.0F, 9.0F);
    cam.ang.x = 1;
    cam.ang.y = 2;
    cam.ang.z = 3;
}

/* a path's points are 10 apart: index i lies at distance 10 i. a point at
 * or past the count is invalid */
Bool path_get_distance(struct path *path, Uint32 index, Float *distance)
{
    add("get:%u", index);
    if (index >= path->count) {
        return FALSE;
    }
    *distance = 10.0F * index;
    return TRUE;
}

/* a sample lies along z at its distance, sample_y up */

Bool path_sample(struct path *path, struct path_sample *sample)
{
    add("sample:%g", sample->distance);
    sample->pos.x = 0.0F;
    sample->pos.y = sample_y;
    sample->pos.z = sample->distance;
    return TRUE;
}

/* a world turn that moves the vector 1 along x, and turn_z along z, to show
 * it ran */

void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    CHECK_PTR(work, &player);
    vector->x += 1.0F;
    vector->z += turn_z;
}

/* the casts' answers, in order: a hit at a distance, at a point */
static struct {
    Bool hit;
    Float distance;
    NJS_POINT3 at;
} casts[4];
static int casts_queued;
static int casts_taken;

static void queue_cast(Bool hit, Float distance, Float x, Float y, Float z)
{
    casts[casts_queued].hit = hit;
    casts[casts_queued].distance = distance;
    set_pos(&casts[casts_queued].at, x, y, z);
    casts_queued++;
}

Bool polygon_cast_ray(struct ray_query *query)
{
    Bool hit = FALSE;

    add("cast:%g@%g,%g,%g+%g,%g,%g", query->length, query->origin.x,
        query->origin.y, query->origin.z, query->dir.x, query->dir.y,
        query->dir.z);
    if (casts_taken < casts_queued) {
        hit = casts[casts_taken].hit;
        query->distance = casts[casts_taken].distance;
        query->hit = casts[casts_taken].at;
    }
    casts_taken++;
    return hit;
}

#ifdef SA_US
static struct task_work *attack_target;

struct task_work *sonic_restart_attack(struct task_work *work,
                                       struct player *record)
{
    CHECK_PTR(work, &player);
    add("attack");
    return attack_target;
}
#endif

/* ---- LINE ------------------------------------------------------------------ */

TEST(line_sits_40_beyond_player_0_from_the_views_target)
{
    path_setup();
    set_pos(&player.pos, 30.0F, 5.0F, 40.0F);
    camera_step_line(&view);
    CHECK_POINT(camera_state_record.pos, 54.0F, 25.0F, 72.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 5.0F - 18.75F, 0.0F);
    path_setup();
    set_pos(&view.target, 10.0F, 99.0F, 20.0F);
    set_pos(&player.pos, 13.0F, 0.0F, 24.0F);
    camera_step_line(&view);
    CHECK_POINT(camera_state_record.pos, 37.0F, 20.0F, 56.0F);
    CHECK_POINT(camera_state_record.target, 10.0F, -1.875F, 20.0F);
}

TEST(line_drops_its_target_by_just_under_three_eighths)
{
    path_setup();
    set_pos(&player.pos, 0.0F, 0.0F, 1000.0F);
    camera_step_line(&view);
    /* SHC folds the factor to 0.37499997F; the host's fold gives 0.375 */
    CHECK_NEAR(camera_state_record.target.y, -375.0F, 0.0001);
}

/* ---- KLAMATH --------------------------------------------------------------- */

/* the view's target at the origin, 20 across, player 0 at 30, 5, 40 on
 * the ground */
static void klamath_setup(int steps)
{
    path_setup();
    view.steps = steps;
    view.distance = 20.0F;
    view.ang_x = 100;
    set_pos(&player.pos, 30.0F, 5.0F, 40.0F);
    player.flags = PLAYER_ON_LAND;
    set_pos(&cam.pos, 1.0F, 2.0F, 3.0F);
}

TEST(klamath_looks_at_player_0_from_beyond_him)
{
    klamath_setup(0);
    camera_klamath_sink = 5.0F;
    camera_klamath_follows = 1;
    camera_state_record.ang_z = 4;
    camera_step_klamath(&view);
    CHECK_FLOAT(camera_klamath_height, 10.0F);
    CHECK_FLOAT(camera_klamath_sink, 0.0F);
    CHECK_INT(camera_klamath_follows, 0);
    CHECK_POINT(camera_state_record.pos, 42.0F, 15.0F, 56.0F);
    CHECK_POINT(camera_state_record.target, 30.0F, 5.0F + 50.0F / 7.0F,
                40.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
#ifdef SA_US
    CHECK(traced("push:42,15,56 swept:1,2,3>42,15,56 ease:1,2,3>42,15,56 "
                 "sweep:"));
#else
    CHECK(traced("push:42,15,56 ease:1,2,3>42,15,56 sweep:"));
#endif
}

TEST(klamath_measures_from_the_views_target_off_the_origin)
{
    klamath_setup(1);
    camera_klamath_height = 10.0F;
    set_pos(&view.target, 6.0F, 99.0F, 8.0F);
    set_pos(&player.pos, 9.0F, 5.0F, 12.0F);
    camera_step_klamath(&view);
    CHECK_POINT(camera_state_record.pos, 21.0F, 15.0F, 28.0F);
    CHECK_NEAR(camera_state_record.target.y, 5.0F + 10.0F * 5.0F / 25.0F,
               0.0001);
}

TEST(klamath_takes_its_height_from_the_view)
{
    klamath_setup(0);
    view.ang_x = 0;
    camera_step_klamath(&view);
    CHECK_FLOAT(camera_klamath_height, 10.0F);
    klamath_setup(0);
    view.ang_x = 0;
    view.distance = 30.0F;
    camera_step_klamath(&view);
    CHECK_FLOAT(camera_klamath_height, 15.0F);
    klamath_setup(0);
    view.ang_x = -10;
    camera_step_klamath(&view);
    CHECK_FLOAT(camera_klamath_height, 65526 * 0.1F);
    klamath_setup(1);
    camera_klamath_height = 3.0F;
    view.ang_x = 500;
    camera_step_klamath(&view);
    CHECK_FLOAT(camera_klamath_height, 3.0F);
}

TEST(klamath_rises_while_player_0_is_in_the_air)
{
    klamath_setup(0);
    player.flags = 0;
    camera_step_klamath(&view);
    CHECK_NEAR(camera_klamath_sink, -0.2F, 0.00001);
    CHECK_NEAR(camera_state_record.pos.y, 15.2F, 0.0001);
    view.steps = 1;
    camera_step_klamath(&view);
    CHECK_NEAR(camera_klamath_sink, -0.4F, 0.00001);
    player.flags = PLAYER_ON_TASK;
    camera_step_klamath(&view);
    CHECK_NEAR(camera_klamath_sink, -0.36F, 0.00001);
    CHECK_NEAR(camera_state_record.pos.y, 15.36F, 0.0001);
}

TEST(klamath_with_its_view_ang_y_set_never_rises)
{
    klamath_setup(1);
    player.flags = 0;
    view.ang_y = 1;
    camera_klamath_sink = -1.0F;
    camera_klamath_height = 10.0F;
    camera_step_klamath(&view);
    CHECK_NEAR(camera_klamath_sink, -0.9F, 0.00001);
    klamath_setup(1);
    player.flags = 0;
    view.ang_y = (Sint16)0x10000;
    camera_klamath_sink = 0.0F;
    camera_klamath_height = 10.0F;
    camera_step_klamath(&view);
    CHECK_NEAR(camera_klamath_sink, -0.2F, 0.00001);
}

TEST(klamath_lifts_its_target_by_how_far_out_the_camera_is)
{
    klamath_setup(1);
    camera_klamath_height = 10.0F;
    camera_klamath_sink = 0.0F;
    set_pos(&player.pos, 0.0F, 0.0F, 10.0F);
    view.distance = 30.0F;
    camera_step_klamath(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 40.0F);
    CHECK_NEAR(camera_state_record.target.y, 10.0F * 10.0F / 40.0F, 0.0001);
}

TEST(klamath_hands_over_to_the_follow_at_a_trigger)
{
    klamath_setup(0);
    pad_records[0].l = 1;
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 1);
    CHECK_POINT(camera_state_record.pos, 42.0F, 15.0F, 56.0F);
    klamath_setup(0);
    pad_records[0].r = 0xff;
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 1);
    klamath_setup(0);
    pad_records[0].r = 0xff;
    pad_enabled = FALSE;
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 0);
}

TEST(klamath_follows_till_the_triggers_and_player_0_move)
{
    klamath_setup(1);
    camera_klamath_follows = 1;
    pad_records[0].l = 1;
    cam.ang.x = KNUCKLES_PITCH;
    set_pos(&camera_state_record.pos, 30.0F, 5.0F, 90.0F);
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 1);
    /* the follow's step placed the camera, 50 from player 0 */
    CHECK_POINT(camera_state_record.pos, 30.0F, 5.0F, 90.0F);
    CHECK(!traced("ease:"));
    pad_records[0].l = 0;
    camera_player_still = TRUE;
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 1);
    camera_player_still = FALSE;
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 0);
    CHECK(traced("adjust:26"));
    klamath_setup(1);
    camera_klamath_follows = 1;
    pad_records[0].r = 1;
    camera_step_klamath(&view);
    CHECK_INT(camera_klamath_follows, 1);
}

/* ---- ASHLAND --------------------------------------------------------------- */

static void ashland_setup(int mode, int steps)
{
    path_setup();
    camera_mode = mode;
    view.steps = steps;
    set_pos(&view.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&player.pos, 10.0F, 20.0F, 30.0F);
    camera_state_record.ang_z = 6;
}

TEST(ashland_sits_at_the_view_and_looks_above_player_0)
{
    ashland_setup(CAMERA_MODE_ASHLAND, 0);
    camera_ashland_follows = 1;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 0);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 10.0F, 27.0F, 30.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
}

TEST(ashland_hands_over_to_the_follow_at_a_trigger)
{
    ashland_setup(CAMERA_MODE_C_ASHLAND, 0);
    pad_records[0].l = 4;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 1);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    ashland_setup(CAMERA_MODE_ASHLAND, 0);
    pad_records[0].r = 4;
    pad_enabled = FALSE;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 0);
    ashland_setup(CAMERA_MODE_ASHLAND, 0);
    pad_records[0].r = 4;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 1);
}

TEST(ashland_i_and_other_modes_keep_the_view_at_a_trigger)
{
    ashland_setup(CAMERA_MODE_ASHLAND_I, 0);
    pad_records[0].l = 4;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 0);
    ashland_setup(CAMERA_MODE_ASHLAND - 1, 0);
    pad_records[0].l = 4;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 0);
    ashland_setup(CAMERA_MODE_ASHLAND_I, 1);
    camera_ashland_follows = 1;
    camera_step_ashland(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
}

TEST(ashland_follows_till_the_triggers_and_player_0_move)
{
    ashland_setup(CAMERA_MODE_ASHLAND + 1, 1);
    camera_ashland_follows = 1;
    cam.ang.x = KNUCKLES_PITCH;
    set_pos(&camera_state_record.pos, 10.0F, 20.0F, 80.0F);
    pad_records[0].l = 1;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 1);
    CHECK_POINT(camera_state_record.pos, 10.0F, 20.0F, 80.0F);
    pad_records[0].l = 0;
    camera_player_still = TRUE;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 1);
    camera_player_still = FALSE;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 0);
    CHECK(traced("adjust:26"));
    CHECK_POINT(camera_state_record.pos, 10.0F, 20.0F, 80.0F);
    ashland_setup(CAMERA_MODE_ASHLAND, 1);
    camera_ashland_follows = 1;
    pad_records[0].r = 1;
    camera_step_ashland(&view);
    CHECK_INT(camera_ashland_follows, 1);
}

/* ---- the event, the view's target, FIXED ----------------------------------- */

TEST(the_event_step_takes_the_works_place)
{
    path_setup();
    camera_step_event(&view);
    CHECK_STR(trace, "event");
    CHECK_POINT(camera_state_record.pos, 7.0F, 8.0F, 9.0F);
    CHECK_INT(camera_state_record.ang_x, 1);
    CHECK_INT(camera_state_record.ang_y, 2);
    CHECK_INT(camera_state_record.ang_z, 3);
}

TEST(view_target_sits_50_beyond_player_0)
{
    path_setup();
    set_pos(&view.target, 0.0F, 7.5F, 0.0F);
    set_pos(&player.pos, 30.0F, 0.0F, 40.0F);
    camera_step_view_target(&view);
    CHECK_POINT(camera_state_record.pos, 60.0F, 7.5F, 80.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 7.5F, 0.0F);
    path_setup();
    set_pos(&view.target, 1.0F, 2.0F, 3.0F);
    set_pos(&player.pos, 1.0F, 2.0F - 7.5F + 10.0F, 3.0F);
    camera_step_view_target(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 62.0F, 3.0F);
    path_setup();
    set_pos(&view.target, 5.0F, 0.0F, 0.0F);
    set_pos(&player.pos, 35.0F, -47.5F, 0.0F);
    camera_step_view_target(&view);
    CHECK_POINT(camera_state_record.pos, 65.0F, -80.0F, 0.0F);
}

TEST(fixed_takes_the_view)
{
    path_setup();
    set_pos(&view.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&view.target, 4.0F, 5.0F, 6.0F);
    camera_step_fixed(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 4.0F, 5.0F, 6.0F);
}

/* ---- the unused close-up --------------------------------------------------- */

static void close_up(Float distance, int ang_x, int ang_y)
{
    path_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    player.ang.y = 0x1000;
    camera_state_record.distance = distance;
    camera_state_record.ang_x = ang_x;
    camera_state_record.ang_y = ang_y;
    camera_state_record.ang_z = 5;
    fun_8c021da0();
}

TEST(the_close_up_spins_in_toward_the_eyes)
{
    close_up(20.0F, 0, 0x1000);
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
    CHECK_FLOAT(camera_state_record.distance, 18.0F);
    CHECK_INT(camera_state_record.ang_x, 0xff00);
    CHECK_INT(camera_state_record.ang_y, 0x800);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_from_target, 1);
    close_up(8.0F, 0, 0);
    CHECK_INT(camera_state_record.ang_y, -0x800);
    close_up(11.0F, 0xfc00, 0);
    CHECK_INT(camera_state_record.ang_y, -0x800);
    close_up(10.0F, 0xfc00, 0);
    CHECK_INT(camera_state_record.ang_y, 0x800);
}

TEST(the_close_up_then_turns_toward_behind_player_0)
{
    close_up(9.0F, 0xfd00, 0);
    CHECK_FLOAT(camera_state_record.distance, 8.0F);
    CHECK_INT(camera_state_record.ang_x, 0xfc00);
    CHECK_INT(camera_state_record.ang_y, 0x800);
    close_up(8.0F, 0xfc00, 0x2100);
    CHECK_INT(camera_state_record.ang_y, 0x2000);
    close_up(4.0F, 0xfc00, 0);
    CHECK_FLOAT(camera_state_record.distance, 6.0F);
    CHECK_INT(camera_state_record.ang_y, -0x800);
}

/* ---- the played path ------------------------------------------------------- */

static struct path played;

/* player 0 at 1, 2, 3 facing 0x8000, which turns the path none, moving 1
 * each way a step, on a path of three points */
static void played_setup(int mode, Uint32 steps)
{
    path_setup();
    memset(&played, 0, sizeof played);
    played.count = 3;
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    player.ang.y = 0x8000;
    set_pos(&motion.speed, 1.0F, 1.0F, 1.0F);
    camera_start_path(&played, mode, steps);
    trace[0] = '\0';
}

TEST(a_played_path_overrides_the_camera)
{
    path_setup();
    PATH_PLAY_VARS(&cam)->point = 9;
    camera_start_path(&played, CAMERA_PATH_HOLD, 77);
    CHECK_STR(trace, "override:0:2");
    CHECK_INT(CAMERA_LOOK_AT, 2);
    CHECK_PTR(PATH_PLAY_VARS(&cam)->path, &played);
    CHECK_INT(PATH_PLAY_VARS(&cam)->mode, CAMERA_PATH_HOLD);
    CHECK_INT(PATH_PLAY_VARS(&cam)->steps, 77);
    CHECK_INT(PATH_PLAY_VARS(&cam)->point, 0);
}

TEST(a_played_path_takes_a_point_a_step)
{
    played_setup(CAMERA_PATH_ONCE, 0);
    PATH_PLAY_VARS(&cam)->point = 5;
    camera_step_along_path(&view);
    CHECK_INT(path_playing, 1);
    CHECK_INT(PATH_PLAY_VARS(&cam)->point, 1);
    CHECK_STR(trace, "get:1 sample:10");
    CHECK_POINT(camera_state_record.pos, 2.0F, 3.0F, 14.0F);
    CHECK_POINT(camera_state_record.target, 3.0F, 13.0F, 4.0F);
    view.steps = 1;
    camera_step_along_path(&view);
    CHECK_INT(PATH_PLAY_VARS(&cam)->point, 2);
    CHECK_POINT(camera_state_record.pos, 2.0F, 3.0F, 24.0F);
}

TEST(a_played_path_adds_the_samples_and_the_eyes_on_every_axis)
{
    played_setup(CAMERA_PATH_ONCE, 0);
    sample_y = 0.5F;
    turn_z = 2.0F;
    push_marked_matrix();
    camera_step_along_path(&view);
    check_marked_matrix();
    CHECK_POINT(camera_state_record.pos, 2.0F, 3.5F, 14.0F);
    CHECK_POINT(camera_state_record.target, 3.0F, 13.0F, 6.0F);
}

TEST(a_played_path_turns_the_way_player_0_faces)
{
    played_setup(CAMERA_PATH_ONCE, 0);
    player.ang.y = 0x4000;
    camera_step_along_path(&view);
    CHECK_POINT(camera_state_record.pos, 12.0F, 3.0F, 4.0F);
    played_setup(CAMERA_PATH_ONCE, 0);
    player.ang.y = 0;
    camera_step_along_path(&view);
    CHECK_POINT(camera_state_record.pos, 2.0F, 3.0F, -6.0F);
}

TEST(once_ends_past_the_last_point)
{
    played_setup(CAMERA_PATH_ONCE, 0);
    camera_step_along_path(&view);
    view.steps = 1;
    camera_step_along_path(&view);
    trace[0] = '\0';
    set_pos(&camera_state_record.pos, 9.0F, 9.0F, 9.0F);
    camera_step_along_path(&view);
    CHECK_STR(trace, "get:3 restore");
    CHECK_INT(path_playing, 0);
    CHECK_POINT(camera_state_record.pos, 9.0F, 9.0F, 9.0F);
    trace[0] = '\0';
    camera_end_path();
    CHECK_STR(trace, "");
}

TEST(keep_holds_the_last_point)
{
    int mode;

    for (mode = CAMERA_PATH_KEEP; mode <= CAMERA_PATH_KEEP_2; mode++) {
        played_setup(mode, 0);
        PATH_PLAY_VARS(&cam)->point = 2;
        view.steps = 40;
        path_playing = 1;
        camera_step_along_path(&view);
        CHECK_STR(trace, "get:3 get:2 sample:20");
        CHECK_INT(PATH_PLAY_VARS(&cam)->point, 2);
        CHECK_POINT(camera_state_record.pos, 2.0F, 3.0F, 24.0F);
        CHECK_INT(path_playing, 1);
    }
}

TEST(hold_ends_at_its_steps)
{
    int mode;

    for (mode = CAMERA_PATH_HOLD; mode <= CAMERA_PATH_HOLD_2; mode++) {
        played_setup(mode, 5);
        PATH_PLAY_VARS(&cam)->point = 2;
        view.steps = 4;
        path_playing = 1;
        camera_step_along_path(&view);
        CHECK_STR(trace, "get:3 get:2 sample:20");
        CHECK_INT(path_playing, 1);
        view.steps = 5;
        trace[0] = '\0';
        camera_step_along_path(&view);
        CHECK_STR(trace, "get:3 restore");
        CHECK_INT(path_playing, 0);
    }
}

TEST(hold_plays_points_till_its_steps)
{
    played_setup(CAMERA_PATH_HOLD_2, 3);
    camera_step_along_path(&view);
    CHECK_STR(trace, "get:1 sample:10");
    played_setup(CAMERA_PATH_HOLD, 0);
    camera_step_along_path(&view);
    CHECK_STR(trace, "get:1 restore");
}

TEST(an_unknown_mode_ends_at_once)
{
    int mode;

    for (mode = 5; mode <= 6; mode++) {
        played_setup(mode, 0);
        path_playing = 1;
        camera_step_along_path(&view);
        CHECK_STR(trace, "get:1 restore");
        CHECK_INT(path_playing, 0);
    }
    played_setup(-1, 0);
    camera_step_along_path(&view);
    CHECK(traced("restore"));
}

/* ---- the eyes -------------------------------------------------------------- */

TEST(the_eyes_look_at_player_0s_eyes)
{
    path_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    camera_step_eyes(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
    CHECK_INT(placed_look_at, 1);
}

#ifdef SA_US
static struct task_work attacked;

static void eyes_at(Float z)
{
    path_setup();
    set_pos(&camera_state_record.target, 1.0F, 2.0F, 3.0F);
    memset(&attacked, 0, sizeof attacked);
    set_pos(&attacked.pos, 1.0F, 2.0F, 3.0F + z);
    attack_target = &attacked;
    camera_step_eyes(&view);
}

TEST(us_eyes_ease_toward_what_player_0_would_attack)
{
    eyes_at(1.0F);
    CHECK(traced("attack"));
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 3.25F);
    eyes_at(8.0F);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 7.0F);
    eyes_at(-1.5F);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 3.0F - 0.5625F);
    CHECK_INT(placed_look_at, 1);
}

TEST(us_eyes_ease_in_3d)
{
    path_setup();
    set_pos(&camera_state_record.target, 1.0F, 2.0F, 3.0F);
    memset(&attacked, 0, sizeof attacked);
    set_pos(&attacked.pos, 1.3F, 2.4F, 4.2F);
    attack_target = &attacked;
    camera_step_eyes(&view);
    CHECK_POINT(camera_state_record.target, 1.0F + 0.3F * 0.325F,
                2.0F + 0.4F * 0.325F, 3.0F + 1.2F * 0.325F);
}

TEST(us_eyes_snap_below_0_39999998)
{
    path_setup();
    memset(&attacked, 0, sizeof attacked);
    set_pos(&attacked.pos, 0.0F, 0.0F, 0.39999998F);
    attack_target = &attacked;
    camera_step_eyes(&view);
    CHECK_NEAR(camera_state_record.target.z, 0.39999998F * 0.1F, 0.000001);
    path_setup();
    set_pos(&attacked.pos, 0.0F, 0.0F, 0.39999995F);
    attack_target = &attacked;
    camera_step_eyes(&view);
    CHECK_FLOAT(camera_state_record.target.z, 0.39999995F);
}

TEST(us_eyes_snap_to_a_near_attack_target)
{
    eyes_at(0.3F);
    CHECK_POINT(camera_state_record.target, 1.0F, 2.0F, 3.3F);
    eyes_at(0.39999998F);
    CHECK_NEAR(camera_state_record.target.z,
               3.0F + 0.39999998F * 0.39999998F * 0.25F, 0.00001);
}

TEST(us_eyes_look_at_the_eyes_with_nothing_to_attack_or_falling)
{
    path_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    attack_target = NULL;
    camera_step_eyes(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
    eyes_at(1.0F);
    path_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    attack_target = &attacked;
    record.effects = PLAYER_FALLING;
    camera_step_eyes(&view);
    CHECK(!traced("attack"));
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
}
#endif

/* ---- the path helpers ------------------------------------------------------ */

static struct path_point points[10];
static struct path stretch_path;
static struct camera_path stretch;

/* a path of count points along x, 10 apart from the origin */
static void stretch_setup(int count)
{
    int i;

    path_setup();
    memset(points, 0, sizeof points);
    memset(&stretch_path, 0, sizeof stretch_path);
    memset(&stretch, 0, sizeof stretch);
    for (i = 0; i < count; i++) {
        points[i].pos.x = 10.0F * i;
    }
    stretch_path.count = count;
    stretch_path.points = points;
    stretch.path = &stretch_path;
    CAMERA_VARS(&cam)->path = &stretch;
    casts_queued = 0;
    casts_taken = 0;
}

TEST(the_squared_distance)
{
    NJS_POINT3 a = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 b = {4.0F, 6.0F, 15.0F};

    CHECK_FLOAT(vec3_distance_squared(&a, &b), 169.0F);
    CHECK_FLOAT(vec3_distance_squared(&b, &a), 169.0F);
    CHECK_FLOAT(vec3_distance_squared(&a, &a), 0.0F);
}

TEST(a_paths_ends_are_its_first_point_and_last_three)
{
    int i;

    stretch_setup(10);
    for (i = 0; i < 10; i++) {
        CHECK_INT(at_path_end(i, NULL, &stretch), i == 0 || i >= 7);
    }
}

static int track(int *index, Float x, Float y, NJS_POINT3 *out,
                 NJS_VECTOR *dir)
{
    NJS_POINT3 point;

    set_pos(&point, x, y, 0.0F);
    return path_track_point(index, out, &point, dir, &stretch);
}

TEST(a_tracked_point_on_its_segment_stays)
{
    NJS_POINT3 out;
    NJS_VECTOR dir;
    int index = 0;

    stretch_setup(4);
    CHECK_INT(track(&index, 5.0F, 3.0F, &out, &dir), 0);
    CHECK_INT(index, 0);
    CHECK_POINT(out, 5.0F, 0.0F, 0.0F);
    CHECK_POINT(dir, -10.0F, 0.0F, 0.0F);
    index = 1;
    CHECK_INT(track(&index, 10.0F, 0.0F, &out, NULL), 0);
    CHECK_INT(index, 1);
    CHECK_POINT(out, 10.0F, 0.0F, 0.0F);
}

TEST(a_tracked_point_past_its_segment_moves_on)
{
    NJS_POINT3 out;
    int index = 0;

    stretch_setup(4);
    CHECK_INT(track(&index, 15.0F, 3.0F, &out, NULL), 1);
    CHECK_INT(index, 1);
    CHECK_POINT(out, 10.0F, 0.0F, 0.0F);
    index = 2;
    CHECK_INT(track(&index, 15.0F, 0.0F, &out, NULL), 1);
    CHECK_INT(index, 1);
    CHECK_POINT(out, 20.0F, 0.0F, 0.0F);
}

TEST(a_tracked_point_stops_at_the_paths_ends)
{
    NJS_POINT3 out;
    int index = 2;

    stretch_setup(4);
    CHECK_INT(track(&index, 35.0F, 0.0F, &out, NULL), 0);
    CHECK_INT(index, 3);
    CHECK_POINT(out, 35.0F, 0.0F, 0.0F);
    index = 1;
    CHECK_INT(track(&index, 5.0F, 0.0F, &out, NULL), 0);
    CHECK_INT(index, 0);
    CHECK_POINT(out, 5.0F, 0.0F, 0.0F);
    index = 0;
    CHECK_INT(track(&index, -5.0F, 0.0F, &out, NULL), 0);
    CHECK_INT(index, 0);
    CHECK_POINT(out, -5.0F, 0.0F, 0.0F);
}

TEST(a_tracked_point_starts_no_later_than_the_last_segment)
{
    NJS_POINT3 out;
    NJS_VECTOR dir;
    int index = 5;

    stretch_setup(4);
    CHECK_INT(track(&index, 25.0F, 0.0F, &out, &dir), 0);
    CHECK_INT(index, 2);
    CHECK_POINT(out, 25.0F, 0.0F, 0.0F);
    index = 3;
    CHECK_INT(track(&index, 25.0F, 0.0F, &out, NULL), 0);
    CHECK_INT(index, 2);
}

TEST(a_tracked_point_follows_the_shifted_path)
{
    NJS_POINT3 out;
    NJS_VECTOR dir;
    int index = 0;

    stretch_setup(4);
    set_pos(&stretch.path_shift, 1.0F, 5.0F, 2.0F);
    points[1].pos.y = 10.0F;
    CHECK_INT(track(&index, 1.0F, 5.0F, &out, &dir), 0);
    CHECK_POINT(out, 1.0F, 5.0F, 0.0F + 2.0F);
    CHECK_POINT(dir, -10.0F, -10.0F, 0.0F);
    index = 1;
    CHECK_INT(track(&index, 11.0F, 15.0F, &out, NULL), 0);
}

TEST(a_tracked_point_projects_onto_a_slanted_segment)
{
    NJS_POINT3 out;
    NJS_VECTOR dir;
    int index = 0;

    stretch_setup(3);
    set_pos(&points[1].pos, 10.0F, 10.0F, 10.0F);
    set_pos(&points[2].pos, 20.0F, 20.0F, 20.0F);
    CHECK_INT(path_track_point(&index, &out, &(NJS_POINT3){5.0F, 5.0F, 8.0F},
                               &dir, &stretch),
              0);
    CHECK_POINT(out, 6.0F, 6.0F, 6.0F);
    CHECK_POINT(dir, -10.0F, -10.0F, -10.0F);
    index = 1;
    set_pos(&stretch.path_shift, 1.0F, 2.0F, 3.0F);
    CHECK_INT(path_track_point(&index, &out,
                               &(NJS_POINT3){15.0F, 18.0F, 15.0F}, NULL,
                               &stretch),
              0);
    CHECK_POINT(out, 15.0F, 16.0F, 17.0F);
}

TEST(a_tracked_point_before_the_first_stays_on_the_line)
{
    NJS_POINT3 out;
    int index = 0;

    stretch_setup(3);
    CHECK_INT(path_track_point(&index, &out, &(NJS_POINT3){-5.0F, 1.0F, 0.0F},
                               NULL, &stretch),
              0);
    CHECK_INT(index, 0);
    CHECK_POINT(out, -5.0F, 0.0F, 0.0F);
}

TEST(the_nearest_point_of_a_slanted_shifted_path)
{
    NJS_POINT3 at;
    int i;

    stretch_setup(10);
    for (i = 0; i < 10; i++) {
        set_pos(&points[i].pos, 10.0F * i, 10.0F * i, 0.0F);
    }
    set_pos(&stretch.path_shift, 0.0F, 40.0F, 0.0F);
    set_pos(&at, 30.0F, 70.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 3);
    for (i = 0; i < 10; i++) {
        set_pos(&points[i].pos, 10.0F * i, 0.0F, 10.0F * i);
    }
    set_pos(&stretch.path_shift, 0.0F, 0.0F, 40.0F);
    set_pos(&at, 30.0F, 0.0F, 70.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 3);
}

TEST(the_nearest_point_of_a_path)
{
    NJS_POINT3 at;

    stretch_setup(10);
    set_pos(&at, 44.0F, 3.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 4);
    set_pos(&at, 45.0F, 0.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 4);
    set_pos(&at, 46.0F, 0.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 5);
    set_pos(&at, -50.0F, 0.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 0);
    set_pos(&at, 500.0F, 0.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 9);
    set_pos(&stretch.path_shift, 0.0F, 0.0F, 7.0F);
    set_pos(&at, 31.0F, 0.0F, 7.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 3);
    set_pos(&stretch.path_shift, 20.0F, 0.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 1);
    set_pos(&stretch.path_shift, 0.0F, 0.0F, 0.0F);
    stretch_path.count = 3;
    set_pos(&at, 31.0F, 0.0F, 0.0F);
    CHECK_INT(path_nearest_index(&at, &stretch), 2);
}

TEST(an_empty_path_has_its_first_point_nearest)
{
    NJS_POINT3 at = {5.0F, 0.0F, 0.0F};

    stretch_setup(0);
    CHECK_INT(path_nearest_index(&at, &stretch), 0);
}

/* ---- the stretch's step ---------------------------------------------------- */

/* ten points along x, player 0 at 45 between the fifth and the sixth, the
 * camera sitting 20 back and looking 20 ahead, 10 up */
static void step_setup(void)
{
    stretch_setup(10);
    set_pos(&player.pos, 45.0F, 0.0F, 0.0F);
    stretch.sit_back = 20.0F;
    stretch.look_ahead = 20.0F;
    stretch.sit_share = 0.5F;
    stretch.look_share = 0.25F;
    set_pos(&stretch.shift, 0.0F, 10.0F, 0.0F);
    stretch.turn = 1.0F;
    set_pos(&cam.pos, 1.0F, 2.0F, 3.0F);
    cam.submode = 0x70;
}

TEST(the_stretch_starts_on_the_path_behind_player_0)
{
    step_setup();
    view.steps = 5;
    camera_step_path(&view);
    CHECK_INT(view.steps, 1);
    CHECK_INT(cam.submode, 0);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 0.0F);
    CHECK_NEAR((Uint16)camera_state_record.ang_y, 0xc000, 1);
    CHECK_NEAR((Uint16)camera_state_record.ang_x, 0xe000, 1);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_at_angles, 1);
    CHECK_POINT(cam.pos, 40.0F, 10.0F, 0.0F);
}

TEST(the_stretch_follows_player_0_along_the_path)
{
    step_setup();
    camera_step_path(&view);
    set_pos(&player.pos, 55.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    CHECK_INT(view.steps, 2);
    CHECK_POINT(camera_state_record.pos, 37.2F, 10.0F, 0.0F);
}

TEST(the_stretch_follows_a_point_above_player_0)
{
    step_setup();
    stretch.height = 5.0F;
    player.ang.z = 0x4000;
    set_pos(&player.pos, 50.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    /* the height turned with player 0's ang_z, back to 45 */
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 0.0F);
}

TEST(the_stretch_marks_a_point_far_from_the_path)
{
    step_setup();
    stretch.flags = CAMERA_STRETCH_MEASURE;
    stretch.far = 4.0F;
    set_pos(&player.pos, 45.0F, 0.0F, 5.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_FAR, CAMERA_PATH_FAR);
    set_pos(&player.pos, 45.0F, 0.0F, 3.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_FAR, 0);
    step_setup();
    stretch.far = 4.0F;
    set_pos(&player.pos, 45.0F, 0.0F, 5.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_FAR, 0);
}

TEST(the_stretch_marks_the_paths_ends)
{
    step_setup();
    set_pos(&player.pos, 85.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_AT_END, CAMERA_PATH_AT_END);
    step_setup();
    stretch.look_ahead = 0.0F;
    set_pos(&player.pos, 15.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_AT_END, CAMERA_PATH_AT_END);
    step_setup();
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_AT_END, 0);
}

TEST(the_stretch_moves_out_toward_a_point_off_the_path)
{
    step_setup();
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 4.0F);
}

TEST(the_stretch_stops_its_way_out_at_a_wall)
{
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(TRUE, 2.0F, 40.0F, 0.0F, 2.0F);
    camera_step_path(&view);
    CHECK(traced("cast:8@40,0,0+0,0,8"));
    CHECK_INT(casts_taken, 1);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 1.0F);
    CHECK_INT(cam.submode & CAMERA_PATH_WALLED, 0);
}

TEST(the_stretch_passes_a_wall_beyond_its_way_out)
{
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(TRUE, 9.0F, 40.0F, 0.0F, 2.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 4.0F);
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(TRUE, 8.0F, 40.0F, 0.0F, 2.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 1.0F);
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(FALSE, 2.0F, 40.0F, 0.0F, 2.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 4.0F);
}

TEST(the_stretch_marks_a_point_walled_off_from_the_path)
{
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS | CAMERA_STRETCH_SIGHT;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    cam.submode = CAMERA_PATH_WALLED;
    queue_cast(TRUE, 2.0F, 40.0F, 0.0F, 2.0F);
    queue_cast(TRUE, 8.0F, 45.0F, 0.0F, 8.0F);
    camera_step_path(&view);
    CHECK(traced("cast:8@45,0,0+0,0,8"));
    CHECK_INT(cam.submode & CAMERA_PATH_WALLED, CAMERA_PATH_WALLED);
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS | CAMERA_STRETCH_SIGHT;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(TRUE, 2.0F, 40.0F, 0.0F, 2.0F);
    queue_cast(TRUE, 8.5F, 45.0F, 0.0F, 8.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_WALLED, 0);
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS | CAMERA_STRETCH_SIGHT;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(TRUE, 2.0F, 40.0F, 0.0F, 2.0F);
    queue_cast(FALSE, 1.0F, 45.0F, 0.0F, 8.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_WALLED, 0);
    step_setup();
    stretch.flags = CAMERA_STRETCH_WALLS | CAMERA_STRETCH_SIGHT;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    queue_cast(FALSE, 2.0F, 40.0F, 0.0F, 2.0F);
    camera_step_path(&view);
    CHECK_INT(casts_taken, 1);
}

TEST(the_stretch_cuts_its_way_out_short)
{
    step_setup();
    stretch.short_by = 2.0F;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 3.0F);
    step_setup();
    stretch.short_by = 20.0F;
    set_pos(&player.pos, 45.0F, 0.0F, 8.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 0.0F);
}

TEST(the_stretch_kept_move_is_the_whole_move)
{
    /* length > length never holds: the kept move takes the whole change,
     * and the camera goes where it would have gone */
    step_setup();
    stretch.flags = CAMERA_STRETCH_KEEP_MOVE;
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 40.0F, 10.0F, 0.0F);
    set_pos(&player.pos, 55.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 37.2F, 10.0F, 0.0F);
}

TEST(the_stretch_eases_its_move)
{
    step_setup();
    stretch.flags = CAMERA_STRETCH_EASE;
    stretch.ease = 0.25F;
    camera_step_path(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F + 39.0F * 0.25F,
                2.0F + 8.0F * 0.25F, 3.0F - 3.0F * 0.25F);
}

TEST(the_stretch_turns_a_share_of_the_way)
{
    step_setup();
    stretch.turn = 0.5F;
    cam.ang.z = 0x100;
    camera_step_path(&view);
    CHECK_NEAR((Uint16)camera_state_record.ang_y, 0xe000, 1);
    CHECK_NEAR((Uint16)camera_state_record.ang_x, 0xf000, 1);
    CHECK_INT(camera_state_record.ang_z, 0x100);
    step_setup();
    stretch.turn = 0.5F;
    cam.ang.x = 0xf000;
    cam.ang.y = 0x2000;
    camera_step_path(&view);
    CHECK_NEAR((Uint16)camera_state_record.ang_x, 0xe800, 1);
    CHECK_NEAR((Uint16)camera_state_record.ang_y, 0xf000, 1);
    step_setup();
    stretch.turn = 0.0F;
    cam.ang.x = 0x123;
    cam.ang.y = 0x456;
    camera_step_path(&view);
    CHECK_INT(camera_state_record.ang_x, 0x123);
    CHECK_INT(camera_state_record.ang_y, 0x456);
}

/* a path slanted up y and z, its points 10 apart; player 0 44 along it and
 * 5 off it, 3 across x, 4 up and back across it */
static void slant_setup(void)
{
    int i;

    step_setup();
    for (i = 0; i < 10; i++) {
        set_pos(&points[i].pos, 0.0F, 6.0F * i, 8.0F * i);
    }
    set_pos(&player.pos, 3.0F, 26.4F + 3.2F, 35.2F - 2.4F);
    set_pos(&stretch.shift, 1.0F, 2.0F, 3.0F);
}

TEST(the_stretch_in_3d)
{
    Float x;
    Float z;

    slant_setup();
    push_marked_matrix();
    camera_step_path(&view);
    check_marked_matrix();
    /* the sit lags a segment behind at p4, the look a segment ahead at p5 */
    CHECK_POINT(camera_state_record.pos, 2.5F, 27.6F, 33.8F);
    x = 2.5F - 0.75F;
    z = 33.8F - 39.4F;
    CHECK_NEAR((Uint16)camera_state_record.ang_y,
               (Uint16)(Angle)(atan2f(x, z) * ANGLE_PER_RADIAN), 1);
    CHECK_NEAR((Uint16)camera_state_record.ang_x,
               (Uint16)(Angle)(atan2f(30.8F - 27.6F, sqrtf((x * x) + (z * z))) *
                               ANGLE_PER_RADIAN),
               1);
    CHECK_INT(cam.submode, 0);
}

TEST(the_stretch_in_3d_follows_along_its_path)
{
    slant_setup();
    camera_step_path(&view);
    player.pos.y += 3.0F;
    player.pos.z += 4.0F;
    camera_step_path(&view);
    CHECK_INT(view.steps, 2);
    CHECK_POINT(camera_state_record.pos, 2.5F, 21.6F, 25.8F);
}

TEST(the_stretch_in_3d_stops_at_a_wall)
{
    slant_setup();
    stretch.flags = CAMERA_STRETCH_WALLS;
    cam.submode = 0x7f & ~CAMERA_PATH_WALLED;
    queue_cast(TRUE, 2.0F, 1.2F, 25.28F, 31.04F);
    camera_step_path(&view);
    CHECK_STR(trace, "cast:5@0,24,32+3,3.2,-2.4 at_angles");
    CHECK_POINT(camera_state_record.pos, 1.6F, 26.64F, 34.52F);
    CHECK_INT(cam.submode, 0);
    /* the lift shrinks as the reach did, to 2 of 5: the target 0.3, 30.32,
     * 39.76 */
    CHECK_NEAR((Uint16)camera_state_record.ang_y,
               (Uint16)(Angle)(atan2f(1.3F, -5.24F) * ANGLE_PER_RADIAN), 1);
    CHECK_NEAR((Uint16)camera_state_record.ang_x,
               (Uint16)(Angle)(atan2f(3.68F, sqrtf((1.3F * 1.3F) +
                                                   (5.24F * 5.24F))) *
                               ANGLE_PER_RADIAN),
               1);
}

/* a path of points 10 apart along y, or z */
static void axis_setup(int axis)
{
    int i;

    step_setup();
    for (i = 0; i < 10; i++) {
        set_pos(&points[i].pos, 0.0F, axis == 1 ? 10.0F * i : 0.0F,
                axis == 2 ? 10.0F * i : 0.0F);
    }
    set_pos(&player.pos, 0.0F, axis == 1 ? 45.0F : 0.0F,
            axis == 2 ? 45.0F : 0.0F);
}

TEST(the_stretch_keeps_on_paths_along_y_and_z)
{
    int axis;

    for (axis = 1; axis <= 2; axis++) {
        axis_setup(axis);
        camera_step_path(&view);
        camera_step_path(&view);
        CHECK_INT(view.steps, 2);
    }
}

TEST(the_stretch_is_far_only_past_its_far)
{
    step_setup();
    stretch.flags = CAMERA_STRETCH_MEASURE;
    stretch.far = 4.0F;
    set_pos(&player.pos, 45.0F, 0.0F, 4.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_FAR, 0);
}

TEST(the_stretch_kept_still_stays_put)
{
    int i;

    step_setup();
    stretch.flags = CAMERA_STRETCH_KEEP_MOVE;
    /* the sit settles 20 behind player 0 by the third step. from the fifth
     * there is no move, and none kept */
    for (i = 0; i < 6; i++) {
        camera_step_path(&view);
    }
    CHECK_POINT(camera_state_record.pos, 25.0F, 10.0F, 0.0F);
}

TEST(the_stretch_marks_the_end_its_sit_reaches)
{
    step_setup();
    set_pos(&player.pos, 5.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_AT_END, CAMERA_PATH_AT_END);
}

TEST(the_stretch_marks_the_end_its_look_reaches)
{
    step_setup();
    set_pos(&player.pos, 65.0F, 0.0F, 0.0F);
    camera_step_path(&view);
    CHECK_INT(cam.submode & CAMERA_PATH_AT_END, CAMERA_PATH_AT_END);
}

/* a path along x to 40, then on up y and z, 6 and 8 a point */
static void bend_setup(void)
{
    int i;

    step_setup();
    for (i = 0; i < 10; i++) {
        if (i <= 4) {
            set_pos(&points[i].pos, 10.0F * i, 0.0F, 0.0F);
        } else {
            set_pos(&points[i].pos, 40.0F, 6.0F * (i - 4), 8.0F * (i - 4));
        }
    }
    stretch.sit_back = 12.0F;
    stretch.look_ahead = 12.0F;
    set_pos(&player.pos, 35.0F, 0.0F, 0.0F);
}

TEST(round_a_bend_the_way_back_turns_a_share_at_a_time)
{
    bend_setup();
    camera_step_path(&view);
    set_pos(&player.pos, 40.0F, 18.0F, 24.0F);
    camera_step_path(&view);
    camera_step_path(&view);
    camera_step_path(&view);
    /* two steps on, the focus reaches the slant, and the way back takes 0.3
     * of its turn up y and z. pinned from a run: the sit and the look then
     * fall on other points of the slant */
    CHECK_POINT(camera_state_record.pos, 28.0F, 19.0F, 12.0F);
    CHECK_NEAR((Uint16)camera_state_record.ang_x, 0x688, 1);
    CHECK_NEAR((Uint16)camera_state_record.ang_y, 0x97f6, 1);
}

/* the bend turns 45 degrees across x and z, so both the turn's share and
 * the way back's old part reach the tracked points */
static void bend45_setup(void)
{
    int i;

    step_setup();
    for (i = 0; i < 10; i++) {
        if (i <= 4) {
            set_pos(&points[i].pos, 10.0F * i, 0.0F, 0.0F);
        } else {
            set_pos(&points[i].pos, 40.0F + 6.0F * (i - 4), 3.0F * (i - 4),
                    8.0F * (i - 4));
        }
    }
    stretch.sit_back = 12.0F;
    stretch.look_ahead = 12.0F;
    set_pos(&player.pos, 35.0F, 0.0F, 0.0F);
}

TEST(round_a_slanted_bend_the_way_back_turns_a_share_at_a_time)
{
    /* pinned from a run, a step at a time: each blend of the way back moves
     * where the sit and the look land on the slant */
    static const float pinned[4][3] = {{35.8300F, 12.9400F, 7.8400F},
                                       {42.9966F, 11.4988F, 3.9968F},
                                       {45.8944F, 12.9472F, 7.8592F},
                                       {45.4988F, 12.7494F, 7.3317F}};
    static const Uint16 pitch[4] = {0xe973, 0xf535, 0xf821, 0xf97b};
    static const Uint16 heading[4] = {0xb3b0, 0x9a39, 0x9a38, 0x9a38};
    int k;

    bend45_setup();
    camera_step_path(&view);
    set_pos(&player.pos, 52.0F, 6.0F, 16.0F);
    for (k = 0; k < 4; k++) {
        camera_step_path(&view);
        CHECK_POINT(camera_state_record.pos, pinned[k][0], pinned[k][1],
                    pinned[k][2]);
        CHECK_NEAR((Uint16)camera_state_record.ang_x, pitch[k], 1);
        CHECK_NEAR((Uint16)camera_state_record.ang_y, heading[k], 1);
    }
}

TEST(another_path_starts_the_stretch_over)
{
    static struct path_point other_points[10];
    static struct path other;
    int i;

    step_setup();
    camera_step_path(&view);
    set_pos(&player.pos, 55.0F, 0.0F, 0.0F);
    for (i = 0; i < 10; i++) {
        other_points[i].pos.x = 10.0F * i;
    }
    other.count = 10;
    other.points = other_points;
    stretch.path = &other;
    view.steps = 7;
    set_pos(&cam.pos, 3.0F, 3.0F, 3.0F);
    camera_step_path(&view);
    CHECK_INT(view.steps, 1);
    CHECK_POINT(camera_state_record.pos, 50.0F, 10.0F, 0.0F);
}

/* ---- POSE and TAIHO -------------------------------------------------------- */

TEST(pose_takes_the_pose)
{
    path_setup();
    set_pos(&camera_pose_pos, 1.0F, 2.0F, 3.0F);
    camera_pose_ang.x = 4;
    camera_pose_ang.y = 5;
    camera_pose_ang.z = 6;
    camera_pose_taken = 0;
    set_pos(&cam.pos, 9.0F, 9.0F, 9.0F);
    camera_step_pose(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_INT(camera_state_record.ang_x, 4);
    CHECK_INT(camera_state_record.ang_y, 5);
    CHECK_INT(camera_state_record.ang_z, 6);
    CHECK_INT(camera_pose_taken, 1);
    CHECK_INT(placed_at_angles, 1);
    CHECK_POINT(cam.pos, 1.0F, 2.0F, 3.0F);
}

static void taiho_setup(int steps, int x1, int y1)
{
    path_setup();
    view.steps = steps;
    set_pos(&camera_place.pos, 1.0F, 2.0F, 3.0F);
    camera_place.ang.y = 0x4000;
    pad_records[0].x1 = x1;
    pad_records[0].y1 = y1;
}

TEST(taiho_starts_2_out_from_the_place)
{
    taiho_setup(0, 0, 0);
    taiho_turn.x = 50;
    camera_step_taiho(&view);
    CHECK_POINT(camera_state_record.pos, 3.0F, 2.0F, 3.0F);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0xc000);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_STR(trace, "stop:197 at_angles");
    taiho_setup(0, 0, 0);
    camera_place.ang.x = 0x4000;
    camera_place.ang.y = 0;
    camera_place.ang.z = 0x100;
    camera_step_taiho(&view);
    CHECK_NEAR(camera_state_record.pos.x, 1.0F + 2.0F * njSin(0x100), 0.0001);
    CHECK_NEAR(camera_state_record.pos.y, 2.0F - 2.0F * njCos(0x100), 0.0001);
    CHECK_NEAR(camera_state_record.pos.z, 3.0F, 0.0001);
    CHECK_INT(camera_state_record.ang_x, 0x4000);
    CHECK_INT(camera_state_record.ang_y, 0x8000);
    CHECK_INT(camera_state_record.ang_z, 0x100);
}

TEST(taiho_starts_2_ahead_along_z_unturned)
{
    taiho_setup(0, 0, 0);
    camera_place.ang.y = 0;
    camera_step_taiho(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 5.0F);
}

TEST(taiho_keeps_its_start)
{
    taiho_setup(0, 0, 0);
    camera_step_taiho(&view);
    taiho_setup(1, 0, 0);
    set_pos(&camera_state_record.pos, 7.0F, 7.0F, 7.0F);
    camera_place.ang.y = 0;
    taiho_turn.y = 10;
    camera_step_taiho(&view);
    CHECK_POINT(camera_state_record.pos, 7.0F, 7.0F, 7.0F);
    CHECK_INT(camera_state_record.ang_y, 0xc000 + 10);
}

TEST(taiho_turns_by_the_stick_and_sounds)
{
    taiho_setup(0, 0, 100);
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.x, -291);
    CHECK_INT(camera_state_record.ang_x, -291);
    CHECK_STR(trace, "play:197:0:0:0 at_angles");
    taiho_setup(0, -100, 0);
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.y, 291);
    CHECK_INT(camera_state_record.ang_y, 0xc000 + 291);
    CHECK(traced("play:197"));
    taiho_setup(0, 2, 2);
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.x, -5);
    CHECK_INT(taiho_turn.y, -5);
    CHECK(traced("stop:197"));
    taiho_setup(0, 17, 1);
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.y, -49);
    CHECK_INT(taiho_turn.x, -2);
    CHECK(traced("play:197"));
    taiho_setup(0, 17, 0);
    camera_step_taiho(&view);
    CHECK(traced("stop:197"));
}

TEST(taiho_sounds_only_past_50)
{
    taiho_setup(1, 0, 0);
    taiho_turn.x = TAIHO_TURN_MAX + 50;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.x, TAIHO_TURN_MAX);
    CHECK(traced("stop:197"));
    taiho_setup(1, 0, 0);
    taiho_turn.y = -TAIHO_TURN_MAX - 51;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.y, -TAIHO_TURN_MAX);
    CHECK(traced("play:197"));
}

TEST(taiho_turns_no_more_than_45_degrees)
{
    taiho_setup(1, 0, -100);
    taiho_turn.x = 8000;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.x, TAIHO_TURN_MAX);
    taiho_setup(1, 0, 100);
    taiho_turn.x = -8000;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.x, -TAIHO_TURN_MAX);
    taiho_setup(1, -100, 0);
    taiho_turn.y = 8000;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.y, TAIHO_TURN_MAX);
    taiho_setup(1, 100, 0);
    taiho_turn.y = -8000;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.y, -TAIHO_TURN_MAX);
    taiho_setup(1, 0, 0);
    taiho_turn.x = TAIHO_TURN_MAX;
    taiho_turn.y = -TAIHO_TURN_MAX;
    camera_step_taiho(&view);
    CHECK_INT(taiho_turn.x, TAIHO_TURN_MAX);
    CHECK_INT(taiho_turn.y, -TAIHO_TURN_MAX);
}
