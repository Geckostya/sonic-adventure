/* modules/b_egm2/camera.c: the camera of the Egg Walker's fight: its goal
 * near him and away from him, the street's bounds, its glide and its shake */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "b_egm2/camera.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"

#include "modules/b_chaos0/children.h"

static struct camera_state state;
struct camera_state *const camera_state = &state;
static struct camera_view view;
static NJS_MATRIX stack[16];
static NJS_POINT3 body, stand, sky_at;
static struct angles turned;
static int overrides, skies;

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_PTR(step, egg_walker_camera_step);
    CHECK_INT(adjust, 0);
    CHECK_INT(type, CAMERA_LOOK_AT);
    overrides++;
}

NJS_POINT3 *egg_walker_part_pos(int part)
{
    CHECK_INT(part, 0);
    return &body;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    return NULL;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    CHECK_PTR(list, &egm2_sky_texlist);
    return 0;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(object, &egm2_sky_object);
    njCalcPoint(NULL, &origin, &sky_at);
    skies++;
}

/* the boss stands at boss_z, and player 0 at x and z on the street */
static void begin(Float boss_z, Float x, Float z)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&state, 0, sizeof state);
    overrides = skies = 0;
    body.x = stand.x = -440.0F;
    body.y = 30.0F;
    stand.y = -1.36F;
    body.z = stand.z = boss_z;
    turned.x = turned.y = turned.z = 0;
    hero.pos.x = x;
    hero.pos.y = 0.0F;
    hero.pos.z = z;
    beyond_boss = face_boss = FALSE;
    orbit_yaw = 0;
    egg_walker_camera_start(&stand, &turned);
}

static void step(int count)
{
    while (count-- > 0) {
        egg_walker_camera_step(&view);
    }
}

static void check_goal(Float x, Float y, Float z)
{
    CHECK_NEAR(goal_pos.x, x, 0.02F);
    CHECK_NEAR(goal_pos.y, y, 0.02F);
    CHECK_NEAR(goal_pos.z, z, 0.02F);
}

/* ---- the start ---------------------------------------------------------- */

TEST(it_starts_from_player_0)
{
    begin(1200.0F, -440.0F, 1350.0F);
    CHECK_INT(overrides, 1);
    CHECK_INT(made, 1);
    CHECK_PTR(anchor_pos, &CHILD(0)->pos);
    CHECK_FLOAT(anchor_pos->z, 1350.0F);
    CHECK_INT(children[0].collision.kind, COLLISION_OBJECT_MUTUAL);
    STEP_CHILD(0);
    CHECK_INT(registered, 1);
    CHECK_INT(first_step, TRUE);
    step(1);
    CHECK_INT(first_step, FALSE);
    CHECK_FLOAT(state.pos.z, 1350.0F);
    CHECK_FLOAT(state.pos.y, 2.5F); /* no lower than its floor */
    CHECK_FLOAT(state.target.x, -440.0F);
    CHECK_FLOAT(egg_walker_camera_pos()->z, 1350.0F);
    CHECK_FLOAT(egg_walker_camera_pos()->y, 2.5F);
}

/* ---- away from the boss ------------------------------------------------- */

TEST(far_off_it_stands_behind_player_0)
{
    begin(1100.0F, -442.5F, 1300.0F);
    step(1);
    check_goal(-442.5F, 1.0F, 1350.0F); /* away from the low end */
    begin(1500.0F, -442.5F, 1300.0F);
    hero.pos.y = 20.0F;
    step(1);
    check_goal(-442.5F, 21.0F, 1250.0F);
    CHECK_FLOAT(goal_target.y, 20.0F);
    begin(1100.0F, -400.0F, 1300.0F);
    step(1);
    check_goal(-396.06F, 1.0F, 1349.84F);
}

TEST(its_height_comes_down_to_1_above_him)
{
    int i;

    begin(1100.0F, -442.5F, 1300.0F);
    goal_height = 2.0F;
    for (i = 0; i < 6; i++) {
        static const Float heights[] = {1.7F, 1.4F, 1.1F, 1.0F, 1.0F, 1.0F};

        step(1);
        CHECK_NEAR(goal_pos.y, heights[i], 1e-3F);
    }
}

TEST(its_goal_stops_at_the_streets_edge)
{
    static const struct {
        Float boss, x, z, to_x, to_z;
    } cases[] = {{1100.0F, -442.5F, 1480.0F, -442.5F, 1500.0F},
                 {1300.0F, -442.5F, 930.0F, -442.5F, 910.0F},
                 {1100.0F, -355.0F, 1300.0F, -350.0F, 1330.71F},
                 {1100.0F, -351.0F, 1499.0F, -350.876F, 1500.0F},
                 /* both edges, that of x first */
                 {1100.0F, -351.0F, 1460.0F, -350.0F, 1467.62F},
                 {1300.0F, -536.0F, 940.0F, -537.0F, 932.513F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(cases[i].boss, cases[i].x, cases[i].z);
        hero.pos.y = 5.0F;
        goal_height = 20.0F;
        step(1);
        check_goal(cases[i].to_x, 6.0F, cases[i].to_z); /* just 1 above */
        CHECK_NEAR(goal_height, 19.7F, 1e-3F);
    }
}

TEST(told_to_face_the_boss_it_looks_over_player_0)
{
    begin(1100.0F, -440.0F, 1300.0F);
    egg_walker_camera_face_boss();
    step(1);
    CHECK_FLOAT(state.target.z, 1100.0F);
    CHECK_FLOAT(state.target.y, 30.0F);
    check_goal(-440.0F, 0.0F, 1310.0F);
    step(1); /* for that step alone */
    CHECK_FLOAT(state.target.z, 1300.0F);
    begin(1300.0F, -440.0F, 1340.0F);
    egg_walker_camera_face_boss(); /* near him it looks at player 0 */
    step(1);
    CHECK_FLOAT(state.target.z, 1340.0F);
}

/* ---- near the boss ------------------------------------------------------ */

TEST(near_him_begins_at_90_and_ends_at_100)
{
    begin(1200.0F, -440.0F, 1290.0F);
    hero.pos.y = 7.0F;
    step(1);
    CHECK_INT(near_boss, FALSE);
    hero.pos.z = 1289.5F;
    step(1);
    CHECK_INT(near_boss, TRUE);
    CHECK_NEAR(goal_height, 8.3F, 1e-3F); /* now above the street */
    hero.pos.z = 1100.0F;
    step(1);
    CHECK_INT(near_boss, TRUE);
    CHECK_NEAR(goal_height, 8.6F, 1e-3F);
    hero.pos.z = 1099.5F;
    step(1);
    CHECK_INT(near_boss, FALSE);
    CHECK_NEAR(goal_height, 1.3F, 1e-3F); /* and above him again */
}

TEST(near_him_it_stands_behind_player_0_on_the_boss_line)
{
    static const struct {
        int turn;
        Float dx, dz, to_x, to_z;
    } cases[] = {{0, 0.0F, 80.0F, 0.0F, 130.0F},
                 {0, 0.0F, 50.0F, 0.0F, 110.0F},
                 {0, 48.0F, 64.0F, 0.0F, 130.0F},
                 {0, 0.0F, -80.0F, 0.0F, -130.0F},
                 {0x2000, 0.0F, 80.0F, -91.92F, 91.92F},
                 {0x2000, 0.0F, -80.0F, 91.92F, -91.92F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(1200.0F, -440.0F + cases[i].dx, 1200.0F + cases[i].dz);
        turned.y = cases[i].turn;
        step(1);
        check_goal(-440.0F + cases[i].to_x, 1.3F, 1200.0F + cases[i].to_z);
        CHECK_INT(egg_walker_camera_beyond_boss(), cases[i].dz > 0.0F);
        CHECK_FLOAT(state.target.z, hero.pos.z);
    }
}

TEST(it_keeps_its_side_as_player_0_runs_under_him)
{
    begin(1200.0F, -440.0F, 1280.0F);
    step(1);
    hero.pos.z = 1120.0F;
    step(1);
    CHECK_INT(egg_walker_camera_beyond_boss(), TRUE);
    check_goal(-440.0F, 1.6F, 1310.0F);
    step(200);
    CHECK_FLOAT(goal_height, 30.0F);
    CHECK_FLOAT(goal_pos.y, 30.0F);
}

TEST(told_to_look_past_him_it_swings_to_the_other_side)
{
    int i;

    begin(1200.0F, -440.0F, 1280.0F);
    step(3);
    CHECK_INT(orbit_yaw, 0);
    hero.pos.z = 1120.0F;
    egg_walker_camera_look_past();
    step(1);
    CHECK_INT(egg_walker_camera_beyond_boss(), FALSE);
    CHECK_INT(orbit_yaw, 546); /* 3 degrees a step */
    CHECK_NEAR(goal_height, 1.6F, 1e-3F);
    for (i = 0; i < 10; i++) {
        egg_walker_camera_look_past();
        step(1);
    }
    CHECK_INT(orbit_yaw, 11 * 546);
    CHECK_FLOAT(goal_height, 0.0F);
    for (i = 0; i < 80; i++) {
        egg_walker_camera_look_past();
        step(1);
    }
    CHECK_NEAR(orbit_yaw, 0x8000, 1.0F);
    check_goal(-440.0F, 0.0F, 1070.0F);
}

TEST(it_swings_the_short_way_half_the_way_at_most)
{
    static const struct {
        int from, to;
    } cases[] = {{-1000, -500},
                 {1000, 500},
                 {-0x6000, -0x6000 + 546},
                 {0x6000, 0x6000 - 546}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(1000.0F, -440.0F, 1300.0F);
        orbit_yaw = cases[i].from;
        egg_walker_camera_look_past(); /* far from him too */
        step(1);
        CHECK_INT(orbit_yaw, cases[i].to);
        CHECK_INT(near_boss, FALSE);
        CHECK_FLOAT(state.target.z, 1000.0F); /* it faces him as well */
    }
}

/* ---- its glide ---------------------------------------------------------- */

TEST(it_glides_to_its_goal)
{
    begin(1100.0F, -442.5F, 1300.0F);
    step(1);
    CHECK_FLOAT(state.pos.z, 1300.0F);
    CHECK_NEAR(anchor_pos->z, 1301.5F, 1e-3F);
    step(1);
    CHECK_NEAR(state.pos.z, 1301.5F, 1e-3F);
    CHECK_NEAR(anchor_pos->z, 1301.5F + 1.05F + 1.455F, 1e-2F);
    step(200);
    CHECK_NEAR(state.pos.z, 1350.0F, 0.01F);
    CHECK_NEAR(pos_speed.z, 0.0F, 0.01F);
}

TEST(it_stays_on_the_street)
{
    static const struct {
        NJS_POINT3 anchor, seen;
    } cases[] = {{{-600.0F, 0.0F, 800.0F}, {-537.0F, 2.5F, 910.0F}},
                 {{-300.0F, 60.0F, 1600.0F}, {-350.0F, 60.0F, 1500.0F}},
                 {{-400.0F, 2.6F, 1000.0F}, {-400.0F, 2.6F, 1000.0F}}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(1100.0F, -442.5F, 1300.0F);
        *anchor_pos = cases[i].anchor;
        step(1);
        CHECK_FLOAT(state.pos.x, cases[i].seen.x);
        CHECK_FLOAT(state.pos.y, cases[i].seen.y);
        CHECK_FLOAT(state.pos.z, cases[i].seen.z);
        CHECK_FLOAT(egg_walker_camera_pos()->x, cases[i].seen.x);
    }
}

TEST(a_shake_springs_and_dies_out)
{
    Float lowest = 0.0F;
    int i;

    begin(1100.0F, -442.5F, 1300.0F);
    egg_walker_camera_shake(4);
    egg_walker_camera_shake(6);
    CHECK_FLOAT(shake.y, 5.0F);
    step(1);
    CHECK_NEAR(shake.y, 4.5F, 1e-4F);
    CHECK_NEAR(state.target.y, 4.5F, 1e-4F);
    CHECK_NEAR(state.pos.y, 4.5F, 1e-4F);
    step(1);
    CHECK_NEAR(shake.y, 4.5F - 0.475F - 0.45F, 1e-4F);
    for (i = 0; i < 300; i++) {
        step(1);
        lowest = shake.y < lowest ? shake.y : lowest;
    }
    CHECK(lowest < -2.5F);
    CHECK_NEAR(shake.y, 0.0F, 0.02F);
    CHECK_FLOAT(shake.x, 0.0F);
}

TEST(it_watches_player_0_move)
{
    begin(1100.0F, -442.5F, 1300.0F);
    hero.pos.z += 0.49F;
    step(1);
    CHECK_INT(player_moving, FALSE);
    hero.pos.z += 0.5F;
    step(1);
    CHECK_INT(player_moving, TRUE);
    CHECK_NEAR(player_move.z, 0.5F, 1e-3F);
    step(1);
    CHECK_INT(player_moving, FALSE);
    hero.pos.y = 0.1F;
    step(2);
    CHECK_INT(player_moving, TRUE); /* as long as he is off the street */
}

/* ---- the sky and the swing's target ------------------------------------- */

TEST(the_sky_goes_with_it)
{
    begin(1100.0F, -442.5F, 1300.0F);
    step(1);
    egg_walker_sky_draw();
    CHECK_INT(skies, 1);
    CHECK_FLOAT(sky_at.x, state.pos.x);
    CHECK_FLOAT(sky_at.y, 2.5F);
    CHECK_FLOAT(sky_at.z, 1300.0F);
}

TEST(its_swings_target_stands_40_above)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    struct task_work *target;

    begin(1100.0F, -442.5F, 1300.0F);
    target = egg_walker_camera_target_create(&pos);
    CHECK_PTR(target, CHILD(1));
    CHECK_FLOAT(target->pos.x, 1.0F);
    CHECK_FLOAT(target->pos.y, 42.0F);
    STEP_CHILD(1);
    CHECK_FLOAT(target->pos.y, 42.0F);
    no_tasks = TRUE;
    CHECK_PTR(egg_walker_camera_target_create(&pos), NULL);
    CHECK_FLOAT(pos.y, 2.0F);
}

TEST(without_a_task_the_old_anchor_goes_on)
{
    NJS_POINT3 *was;

    begin(1100.0F, -442.5F, 1300.0F);
    was = anchor_pos;
    no_tasks = TRUE;
    egg_walker_camera_start(&stand, &turned);
    CHECK_PTR(anchor_pos, was);
}
