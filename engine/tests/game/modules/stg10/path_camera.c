/* modules/stg10/path_camera.c: Final Egg's path cameras, which walk from
 * point to point of the path itself, where the other stages' sample a curve */
#include "check.h"

#include "stg10/path_camera.c"

#include <math.h>
#include <ninja.h>
#include <string.h>

#define POINTS 12
#define THE_WORK CAMERA(&root)
#define THE_TRACK TRACK(THE_WORK)
#define FOLLOW() final_path_camera_follow(THE_WORK, &hero, &view)
#define TAKE() final_path_camera_take(THE_WORK, &hero, &view)

static NJS_MATRIX stack[16];
static struct task root;
static union {
    struct task_work work;
    char room[256];
} body;
static struct task_work hero, view;
static struct player player;
static struct final_path_camera setting;
static struct final_path_camera_track track;
static struct path road;
static struct path_point points[POINTS];
static int act, allocs, frees, kills;
static Bool comp, event, hits;
static int overrides, override_adjust, restores, adjusts, last_adjust, sweeps;
static NJS_POINT3 swept_from;
static NJS_VECTOR swept_by;

void *heap_alloc(int size)
{
    CHECK_INT(size, (int)sizeof track);
    allocs++;
    memset(&track, 0x55, sizeof track);
    return &track;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &track);
    frees++;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &root);
    kills++;
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 0);
    return &player;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)act;
}

Bool camera_at_comp_level(void)
{
    return comp;
}

Bool camera_at_event_level(void)
{
    return event;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_PTR(step, camera_step_pose);
    CHECK_INT(type, CAMERA_BY_STEP);
    override_adjust = adjust;
    overrides++;
}

void camera_restore(void)
{
    restores++;
}

void camera_set_adjust(int adjust)
{
    last_adjust = adjust;
    adjusts++;
}

/* a wall halfway */
Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    CHECK_PTR(ang, NULL);
    CHECK_FLOAT(radius, 9.99F);
    sweeps++;
    swept_from = *pos;
    swept_by = *speed;
    if (hits) {
        speed->x *= 0.5F;
        speed->y *= 0.5F;
        speed->z *= 0.5F;
    }
    return hits;
}

/* a path of points 10 apart along x, and a camera of its own settings */
static void begin(void)
{
    int i;

    memset(&root, 0, sizeof root);
    memset(&body, 0, sizeof body);
    memset(&hero, 0, sizeof hero);
    memset(&view, 0, sizeof view);
    memset(&player, 0, sizeof player);
    memset(&setting, 0, sizeof setting);
    memset(points, 0, sizeof points);
    njInitMatrix(stack, 16, 0);
    allocs = frees = kills = overrides = restores = adjusts = sweeps = 0;
    comp = event = hits = FALSE;
    act = 0xa00;
    camera_pose_taken = FALSE;
    player_work[0] = &hero;
    camera_work = &view;
    for (i = 0; i < POINTS; i++) {
        points[i].pos.x = 10.0F * (Float)i;
    }
    road.count = POINTS;
    road.points = points;
    root.work = &body.work;
    THE_WORK->stage_act = (Sint16)act;
    THE_WORK->path = &road;
    THE_WORK->camera = &setting;
    setting.look_ahead = 30.0F;
    setting.sit_back = 40.0F;
    setting.look_share = 0.5F;
    setting.sit_share = 0.75F;
    setting.height = 9.99F; /* plus 0.01, 10 above him */
    setting.turn = 0.25F;
    setting.ease = 1.0F;
    setting.wait = 100;
    setting.first_adjust = 3;
    setting.adjust = 5;
    setting.reach = 50.0F;
    setting.leave = 70.0F;
    hero.pos.x = 55.0F;
    final_path_camera_init(&root);
    THE_TRACK->direction.x = -1.0F;
    THE_TRACK->direction.y = THE_TRACK->direction.z = 0.0F;
    /* where the follow would have it */
    view.pos.x = 15.0F;
    view.pos.y = 7.5F;
    view.ang.y = 0xc000;
}

/* ---- the task ------------------------------------------------------------ */

TEST(each_step_takes_its_stretch)
{
    static const struct {
        void (*step)(struct task *task);
        int camera;
    } entries[] = {{final_path_camera_0, 0},
                   {final_path_camera_1, 0},
                   {final_path_camera_2, 1},
                   {final_path_camera_3, 1}};
    static struct path_point long_points[30];
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        road.count = 30;
        road.points = long_points;
        THE_WORK->timer = 77;
        THE_WORK->held = HELD;
        entries[i].step(&root);
        CHECK_PTR(THE_WORK->camera, &final_path_cameras[entries[i].camera]);
        CHECK_INT(THE_WORK->timer, 0);
        CHECK_INT(THE_WORK->held, 0);
        CHECK_INT(allocs, 2);
        CHECK_PTR(root.step, final_path_camera_step);
        root.destructor(&root);
        CHECK_INT(frees, 1);
    }
}

TEST(the_box_leaves_points_off_both_ends)
{
    NJS_VECTOR margin = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 low, high;

    begin();
    points[1].pos.x = -1000.0F; /* off it */
    points[9].pos.x = 1000.0F;
    points[2].pos.z = -4.0F;
    points[4].pos.y = 50.0F;
    points[5].pos.z = 7.0F;
    points[7].pos.x = -30.0F;
    points[8].pos.y = -6.0F;
    final_path_camera_box(&road, 2, 3, &margin, &low, &high);
    CHECK_FLOAT(low.x, -31.0F);
    CHECK_FLOAT(low.y, -8.0F);
    CHECK_FLOAT(low.z, -7.0F);
    CHECK_FLOAT(high.x, 81.0F);
    CHECK_FLOAT(high.y, 52.0F);
    CHECK_FLOAT(high.z, 10.0F);
}

TEST(a_point_lies_in_the_box_within_the_margin)
{
    static NJS_POINT3 low = {-10.0F, -20.0F, -30.0F};
    static NJS_POINT3 high = {10.0F, 20.0F, 30.0F};
    static NJS_VECTOR margin = {1.0F, 2.0F, 3.0F};
    static const Float edges[3] = {11.0F, 22.0F, 33.0F};
    NJS_POINT3 at;
    int axis, side;

    for (axis = 0; axis < 3; axis++) {
        for (side = -1; side <= 1; side += 2) {
            at.x = at.y = at.z = 0.0F;
            VECTOR_FLOATS(&at)[axis] = (Float)side * edges[axis];
            CHECK(final_path_camera_in_box(&at, &low, &high, &margin));
            VECTOR_FLOATS(&at)[axis] = (Float)side * (edges[axis] + 0.01F);
            CHECK(!final_path_camera_in_box(&at, &low, &high, &margin));
        }
    }
}

TEST(it_takes_the_camera_after_a_rest)
{
    begin();
    THE_WORK->timer = REST;
    final_path_camera_step(&root);
    CHECK_INT(overrides, 0);
    CHECK_INT(THE_WORK->timer, 61);
    event = TRUE;
    final_path_camera_step(&root);
    event = FALSE;
    hero.pos.x = 161.0F; /* past the box's reach */
    final_path_camera_step(&root);
    hero.pos.x = 55.0F;
    hero.pos.y = 49.0F;
    comp = TRUE;
    camera_pose_taken = TRUE;
    final_path_camera_step(&root);
    CHECK_INT(camera_pose_taken, FALSE);
    CHECK_INT(overrides, 0);
    CHECK_INT(THE_WORK->timer, 63); /* it stands at the other's level */
    comp = FALSE;
    final_path_camera_step(&root);
    CHECK_INT(overrides, 1);
    CHECK_INT(THE_WORK->held, HELD);
    CHECK_INT(THE_WORK->timer, 1);
}

TEST(it_gives_the_camera_back_far_off)
{
    begin();
    THE_WORK->held = HELD;
    THE_WORK->timer = 50;
    final_path_camera_step(&root);
    CHECK_INT(restores, 0);
    CHECK_INT(THE_WORK->timer, 51);
    hero.pos.y = 61.0F;
    final_path_camera_step(&root);
    CHECK_INT(restores, 1);
    CHECK_INT(THE_WORK->held, 0);
    CHECK_INT(THE_WORK->timer, 1);
}

TEST(it_ends_with_its_act)
{
    begin();
    act++;
    final_path_camera_step(&root);
    CHECK_INT(kills, 1);
    CHECK_INT(THE_WORK->timer, 0);
}

TEST(its_timer_holds_at_its_top)
{
    begin();
    event = TRUE;
    THE_WORK->timer = 65534;
    final_path_camera_step(&root);
    CHECK_INT(THE_WORK->timer, 65535);
    final_path_camera_step(&root);
    CHECK_INT(THE_WORK->timer, 65535);
}

/* ---- the path ------------------------------------------------------------ */

TEST(the_nearest_point_is_of_the_stretch)
{
    NJS_POINT3 at = {34.0F, 3.0F, 4.0F};
    Float distance;

    begin();
    CHECK_INT(final_path_camera_nearest(&at, &road, 0, 0, &distance), 3);
    CHECK_NEAR(distance, sqrtf(41.0F), 1e-3F);
    CHECK_INT(final_path_camera_nearest(&at, &road, 5, 0, NULL), 5);
    CHECK_INT(final_path_camera_nearest(&at, &road, 0, 10, NULL), 1);
    at.x = 35.0F; /* a tie goes to the first */
    CHECK_INT(final_path_camera_nearest(&at, &road, 0, 0, NULL), 3);
}

TEST(a_walk_goes_a_segment_at_a_time)
{
    static const struct {
        int from;
        Float x;
        Bool shared;
        int to;
        Float out;
    } cases[] = {
        {3, 34.0F, FALSE, 3, 34.0F},
        {3, 40.0F, FALSE, 3, 40.0F},
        {3, 41.0F, TRUE, 4, 40.0F},
        {3, 29.0F, TRUE, 2, 30.0F},
        {3, 99.0F, TRUE, 4, 40.0F},
        {1, 5.0F, FALSE, 0, 5.0F}, /* at the ends it stays on the line */
        {0, -8.0F, FALSE, 0, -8.0F},
        {10, 130.0F, FALSE, 11, 130.0F},
        {11, 104.0F, FALSE, 10, 104.0F}, /* the last point has no segment */
        {40, 104.0F, FALSE, 10, 104.0F},
    };
    int i, index;
    NJS_POINT3 at, out;
    NJS_VECTOR way;

    begin();
    for (i = 0; i < 10; i++) {
        index = cases[i].from;
        at.x = cases[i].x;
        at.y = 5.0F;
        at.z = 0.0F;
        CHECK_INT(
            final_path_camera_walk(&index, 0, 0, &out, &at, &way, THE_WORK),
            cases[i].shared);
        CHECK_INT(index, cases[i].to);
        CHECK_NEAR(out.x, cases[i].out, 1e-3F);
        CHECK_NEAR(out.y, 0.0F, 1e-3F);
        CHECK_FLOAT(way.x, -10.0F);
    }
}

TEST(a_walk_keeps_to_its_stretch)
{
    int index = 3;
    NJS_POINT3 at = {25.0F, 0.0F, 0.0F}, out;

    begin();
    CHECK_INT(final_path_camera_walk(&index, 3, 4, &out, &at, NULL, THE_WORK),
              FALSE);
    CHECK_INT(index, 3);
    CHECK_NEAR(out.x, 25.0F, 1e-3F);
    index = 6;
    at.x = 75.0F;
    CHECK_INT(final_path_camera_walk(&index, 3, 4, &out, &at, NULL, THE_WORK),
              FALSE);
    CHECK_INT(index, 7);
    CHECK_NEAR(out.x, 75.0F, 1e-3F);
}

TEST(a_find_goes_round_a_corner)
{
    NJS_POINT3 at = {60.0F, 0.0F, 3.0F}, nearest;
    NJS_VECTOR way;
    Float distance;
    int i;

    begin();
    for (i = 6; i < POINTS; i++) { /* the path turns at point 5 */
        points[i].pos.x = 50.0F;
        points[i].pos.z = 10.0F * (Float)(i - 5);
    }
    CHECK_INT(final_path_camera_find(&at, &nearest, &way, &distance, THE_WORK),
              5);
    CHECK_NEAR(nearest.x, 50.0F, 1e-3F);
    CHECK_NEAR(nearest.z, 3.0F, 1e-3F);
    CHECK_NEAR(distance, 10.0F, 1e-3F);
    CHECK_FLOAT(way.z, -10.0F);
    at.x = 47.0F;
    at.z = -2.0F; /* before the corner: back a segment */
    CHECK_INT(final_path_camera_find(&at, &nearest, NULL, NULL, THE_WORK), 4);
    CHECK_NEAR(nearest.x, 47.0F, 1e-3F);
    CHECK_NEAR(nearest.z, 0.0F, 1e-3F);
}

TEST(the_ends_are_a_segment_and_three_points)
{
    begin();
    CHECK(final_path_camera_at_end(0, 0, 0, THE_WORK));
    CHECK(!final_path_camera_at_end(1, 0, 0, THE_WORK));
    CHECK(!final_path_camera_at_end(8, 0, 0, THE_WORK));
    CHECK(final_path_camera_at_end(9, 0, 0, THE_WORK));
    CHECK(final_path_camera_at_end(3, 3, 0, THE_WORK));
    CHECK(final_path_camera_at_end(7, 0, 2, THE_WORK));
}

/* ---- the take ------------------------------------------------------------ */

TEST(the_take_needs_player_0_within_reach_and_off_the_ends)
{
    static const struct {
        int flags;
        Float x, y;
        Bool takes;
        int index;
    } cases[] = {{0, 55.0F, 49.9F, TRUE, 5},
                 {0, 55.0F, 50.1F, FALSE, 5},
                 {0, 2.0F, 0.0F, TRUE, 0},
                 {PATH_CAMERA_ENDS, 2.0F, 0.0F, FALSE, 0},
                 {PATH_CAMERA_ENDS, 12.0F, 0.0F, TRUE, 1},
                 {PATH_CAMERA_ENDS, 88.0F, 0.0F, TRUE, 8},
                 {PATH_CAMERA_ENDS, 92.0F, 0.0F, FALSE, 9}};
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        setting.flags = cases[i].flags;
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y;
        view.ang.x = 11;
        view.ang.z = 13;
        camera_pose_taken = TRUE;
        THE_TRACK->direction.x = 5.0F;
        CHECK_INT(TAKE(), cases[i].takes);
        CHECK_INT(THE_TRACK->follow_index, cases[i].index);
        CHECK_INT(THE_TRACK->sit_index, cases[i].index);
        CHECK_INT(THE_TRACK->look_index, cases[i].index);
        CHECK_FLOAT(THE_TRACK->direction.x, -10.0F);
        CHECK_INT(overrides, cases[i].takes);
        CHECK_INT(camera_pose_taken, !cases[i].takes);
        if (cases[i].takes) {
            CHECK_INT(override_adjust, 3);
            CHECK_FLOAT(camera_pose_pos.x, 15.0F);
            CHECK_FLOAT(camera_pose_pos.y, 7.5F);
            CHECK_INT(camera_pose_ang.x, 11);
            CHECK_INT(camera_pose_ang.y, 0xc000);
            CHECK_INT(camera_pose_ang.z, 13);
        }
    }
}

/* ---- the follow ---------------------------------------------------------- */

TEST(the_camera_sits_behind_and_looks_ahead)
{
    int posed;

    for (posed = 0; posed < 2; posed++) {
        begin();
        setting.turn = 1.0F;
        view.pos.x = 1000.0F;
        camera_pose_taken = posed;
        THE_TRACK->follow_index = 5;
        THE_TRACK->sit_index = 2;
        THE_TRACK->look_index = 7;
        CHECK(FOLLOW());
        CHECK_NEAR(camera_pose_pos.x, 15.0F, 1e-3F);
        CHECK_NEAR(camera_pose_pos.y, 7.5F, 1e-3F); /* 0.75 of 10 */
        CHECK_INT(THE_TRACK->follow_index, 5);
        CHECK_INT(THE_TRACK->sit_index, 1);
        CHECK_INT(THE_TRACK->look_index, 8);
        CHECK_INT(camera_pose_taken, FALSE);
        /* from (15, 7.5) at (85, 5) */
        CHECK_NEAR((Sint16)(camera_pose_ang.y - 0xc000), 0, 1.0F);
        CHECK_NEAR(camera_pose_ang.x, atan2f(-2.5F, 70.0F) * 10430.378F, 2.0F);
        CHECK_INT(camera_pose_ang.z, 0);
        CHECK_INT(sweeps, 0);
        CHECK_INT(adjusts, 0);
    }
}

TEST(past_the_paths_start_it_sits_on_the_line)
{
    begin();
    hero.pos.x = 15.0F;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.x, -25.0F, 1e-3F);
    CHECK_INT(THE_TRACK->sit_index, 0);
}

TEST(once_posed_it_walks_two_segments_a_step)
{
    begin();
    camera_pose_taken = TRUE;
    THE_TRACK->follow_index = 1;
    THE_TRACK->sit_index = THE_TRACK->look_index = 1;
    hero.pos.x = 95.0F;
    FOLLOW();
    CHECK_INT(THE_TRACK->follow_index, 3);
    CHECK_INT(THE_TRACK->sit_index, 3);
    CHECK_INT(THE_TRACK->look_index, 3);
    camera_pose_taken = TRUE;
    FOLLOW();
    CHECK_INT(THE_TRACK->follow_index, 5);
    FOLLOW(); /* it wasn't posed: it finds it afresh */
    CHECK_INT(THE_TRACK->follow_index, 9);
    CHECK_INT(THE_TRACK->sit_index, 5);
}

TEST(its_direction_keeps_seven_tenths)
{
    static const Float length = 0.761577F; /* of (0.3, 0.7) */

    begin();
    THE_TRACK->direction.x = 0.0F;
    THE_TRACK->direction.z = 1.0F;
    FOLLOW();
    CHECK_NEAR(THE_TRACK->direction.x, -0.3F / length, 1e-4F);
    CHECK_NEAR(THE_TRACK->direction.y, 0.0F, 1e-6F);
    CHECK_NEAR(THE_TRACK->direction.z, 0.7F / length, 1e-4F);
}

TEST(the_offset_from_the_path_is_shared_out)
{
    begin();
    hero.pos.z = 20.0F;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.y, 7.5F, 1e-3F);
    CHECK_NEAR(camera_pose_pos.z, 15.0F, 1e-3F);
}

TEST(the_followed_point_is_up_his_own_axis)
{
    begin();
    hero.ang.z = 0x4000;
    CHECK(FOLLOW());
    CHECK_INT(THE_TRACK->follow_index, 4);
    /* unposed, it walks once from his feet's segment, so it takes the
     * followed point, at 45, as 5 off the segments' shared point */
    CHECK_NEAR(camera_pose_pos.x, 5.0F - (0.75F * 5.0F), 1e-2F);
    CHECK_NEAR(camera_pose_pos.y, 0.0F, 1e-2F);
    begin();
    hero.ang.x = 0x4000;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.z, 7.5F, 1e-2F);
}

TEST(it_lets_go_far_from_the_path_or_at_its_ends)
{
    static const struct {
        int flags;
        Float x, y;
        Bool stays;
    } cases[] = {{0, 55.0F, 59.9F, TRUE},
                 {0, 55.0F, 60.1F, FALSE},
                 {0, 2.0F, 0.0F, TRUE},
                 {PATH_CAMERA_ENDS, 2.0F, 0.0F, FALSE},
                 {PATH_CAMERA_ENDS, 12.0F, 0.0F, TRUE},
                 {PATH_CAMERA_ENDS, 92.0F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        setting.flags = cases[i].flags;
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y;
        CHECK_INT(FOLLOW(), cases[i].stays);
        CHECK_INT(camera_pose_taken, FALSE);
    }
}

TEST(it_turns_a_share_of_the_short_way)
{
    static const struct {
        int from, to;
    } cases[] = {{0xc100, 0xc0c0},
                 {0xbf00, 0xbf40},
                 {0x3000, 0x1400},
                 {0x5000, 0x6c00},
                 {0x1c100, 0x1c0c0}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        view.ang.y = cases[i].from;
        CHECK(FOLLOW());
        CHECK_NEAR((Sint16)(camera_pose_ang.y - cases[i].to), 0, 1.0F);
    }
    begin();
    setting.look_share = 0.75F; /* level */
    view.ang.x = 0x1000;
    CHECK(FOLLOW());
    CHECK_NEAR((Sint16)camera_pose_ang.x, 0x0c00, 1.0F);
}

TEST(it_moves_a_share_of_the_way)
{
    begin();
    setting.ease = 0.25F;
    view.pos.x = -25.0F;
    view.pos.y = 107.5F;
    view.pos.z = 40.0F;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.x, -15.0F, 1e-2F);
    CHECK_NEAR(camera_pose_pos.y, 82.5F, 1e-2F);
    CHECK_NEAR(camera_pose_pos.z, 30.0F, 1e-2F);
}

TEST(a_wall_stops_the_camera_but_for_a_place_below_him)
{
    static const struct {
        int flags;
        Bool wall;
        Float up; /* his ground's normal, by which the place is above */
        int sweeps;
        Float after;
    } cases[] = {
        {PATH_CAMERA_WALLS, TRUE, 1.0F, 1, 22.5F},
        {PATH_CAMERA_WALLS, FALSE, 1.0F, 1, 7.5F},
        {PATH_CAMERA_WALLS, TRUE, 0.0F, 1, 22.5F},
        {PATH_CAMERA_WALLS, TRUE, -1.0F, 1, 7.5F},
        {0, TRUE, 1.0F, 0, 7.5F},
    };
    static struct polygon_ball ground;
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        setting.flags = cases[i].flags;
        hits = cases[i].wall;
        player.contact = &ground;
        ground.normal.y = cases[i].up;
        view.pos.y = 37.5F;
        CHECK(FOLLOW());
        CHECK_INT(sweeps, cases[i].sweeps);
        CHECK_NEAR(camera_pose_pos.y, cases[i].after, 1e-3F);
        if (sweeps) {
            CHECK_FLOAT(swept_from.y, 37.5F);
            CHECK_NEAR(swept_by.y, -30.0F, 1e-3F);
            CHECK_NEAR(swept_by.x, 0.0F, 1e-3F);
        }
    }
}

TEST(it_sets_its_adjust_after_a_wait)
{
    begin();
    THE_WORK->timer = 99;
    FOLLOW();
    CHECK_INT(adjusts, 0);
    THE_WORK->timer = 100;
    FOLLOW();
    CHECK_INT(adjusts, 1);
    CHECK_INT(last_adjust, 5);
}
