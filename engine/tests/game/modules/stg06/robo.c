/* modules/stg06/robo.c: the robots' beats, and how all slide with the deck */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "stg06/robo.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MOTION motion;
static NJS_OBJECT body, chest, eye;
static NJS_MODEL eye_model;
static NJS_MATERIAL eye_material;
static NJS_POINT3 home;
static Bool leaves, editing;
static int draws, splashes, shown_alpha;
static Float frame_drawn, alpha, alpha_drawn;
static NJS_OBJECT *drawn;
static NJS_POINT3 at, side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 1010.0F * 1010.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 0.0F);
    alpha = mat->a;
}

static void note(void)
{
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action->object, &body);
    frame_drawn = frame;
    shown_alpha = (eye_material.attrflags & NJD_FLAG_USE_ALPHA) != 0;
    alpha_drawn = alpha;
    note();
}

void draw_tree(NJS_OBJECT *object)
{
    drawn = object;
    note();
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    drawn = object;
    note();
}

void splash_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_PTR(speed, &world_gravity);
    CHECK_FLOAT(scale, 1.0F);
    splashes++;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&home, 0, sizeof home);
    memset(&world_gravity, 0, sizeof world_gravity);
    world_gravity_ang_x = world_gravity_ang_z = 0;
    eye_model.mats = &eye_material;
    eye_material.attrflags = 0;
    eye.model = &eye_model;
    chest.child = &eye;
    body.child = &chest;
    motion.nbFrame = 10;
    robo_a_action.object = robo_b_action.object = &body;
    robo_a_action.motion = robo_b_action.motion = &motion;
    leaves = editing = FALSE;
    edit_mode = 0;
    alpha = 0.0F;
    draws = splashes = 0;
    drawn = NULL;
    task_create(TASK_WORK, 2, step);
    children[0].task.extra = &home;
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 30.0F;
    CHILD(0)->pos.z = -400.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static int until_submode(int submode)
{
    int count = 0;

    while (CHILD(0)->submode != submode) {
        STEP_CHILD(0);
        CHECK(++count < 1000);
    }
    return count;
}

static int until_mode(int mode)
{
    int count = 0;

    while (CHILD(0)->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 1000);
    }
    return count;
}

/* the deck tilts, and pulls 2 along x and 1 along z */
static void tilt(void)
{
    world_gravity_ang_x = 0x800;
    world_gravity_ang_z = -0x400;
    world_gravity.x = 2.0F;
    world_gravity.y = -1.0F;
    world_gravity.z = 1.0F;
}

static void level(void)
{
    world_gravity_ang_x = world_gravity_ang_z = 0;
}

TEST(robot_a_sidesteps_round_its_home)
{
    begin(robo_a_step);
    CHILD(0)->scl.x = 12.0F;
    CHILD(0)->scl.y = 15.0F;
    step(1);
    CHECK_AT(home, 100.0F, 30.0F, -400.0F);
    CHECK_FLOAT(CHILD(0)->scl.z, 10.0F);
    CHECK_INT(CHILD(0)->tick, 0);
    CHECK_INT(draws, 0);
    CHECK_NEAR((Float)until_submode(1), 121.0F, 2.0F);
    CHECK_NEAR(CHILD(0)->pos.x, 88.0F, 0.15F);
    CHECK_INT(until_submode(2), 1); /* it is within scl.y already */
    CHECK_NEAR((Float)until_submode(3), 270.0F, 3.0F);
    CHECK_NEAR(CHILD(0)->pos.x, 115.0F, 0.15F);
    CHECK_NEAR((Float)until_submode(0), 31.0F, 2.0F);
    CHECK_NEAR(CHILD(0)->pos.x, 112.0F, 0.15F);
    CHECK_INT(CHILD(0)->ang.y, 0);
    CHECK_FLOAT(CHILD(0)->pos.y, 30.0F);
    CHECK_INT(registered, draws);
}

TEST(robot_b_walks_and_turns_about)
{
    begin(robo_b_step);
    CHILD(0)->ang.y = 0x4000;
    CHILD(0)->scl.x = 20.5F;
    CHILD(0)->scl.y = 15.5F;
    step(1);
    CHECK_INT(until_submode(1), 21);
    CHECK_NEAR(CHILD(0)->pos.x, 121.0F, 0.02F);
    CHECK_INT(shown_alpha, 1);
    CHECK_FLOAT(alpha_drawn, -1.0F);
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_INT((int)eye_material.attrflags, 0);
    CHECK_INT(until_submode(2), 64);
    CHECK_INT(CHILD(0)->ang.y & 0xffff, 0xc000);
    CHECK_NEAR(CHILD(0)->pos.x, 121.0F, 0.02F);
    CHECK_INT(shown_alpha, 0);
    CHECK_INT(until_submode(3), 6);
    CHECK_INT(until_submode(4), 31);
    CHECK_NEAR(CHILD(0)->pos.x, 84.0F, 0.05F);
    CHECK_INT(until_submode(5), 64);
    CHECK_INT(CHILD(0)->ang.y & 0xffff, 0x4000);
    CHECK_INT(until_submode(0), 1);
    CHECK_INT(until_submode(1), 36);
    CHECK_NEAR(CHILD(0)->pos.x, 121.0F, 0.05F);
}

TEST(a_beat_is_ten_at_least)
{
    void (*robots[])(struct task *task) = {robo_a_step, robo_b_step};
    int i;

    for (i = 0; i < 2; i++) {
        begin(robots[i]);
        CHILD(0)->scl.x = 9.9F;
        CHILD(0)->scl.y = -5.0F;
        CHILD(0)->scl.z = 0.1F;
        CHILD(0)->pos.z = 400.0F;
        step(1);
        CHECK_FLOAT(CHILD(0)->scl.x, 10.0F);
        CHECK_FLOAT(CHILD(0)->scl.y, 10.0F);
        CHECK_INT(CHILD(0)->tick, 1);
        CHECK_FLOAT(CHILD(0)->pos.z, 400.0F);
        children[0].task.destructor(&children[0].task);
        CHECK_INT(killed, 1);
    }
}

TEST(an_action_plays_while_it_is_drawn)
{
    int i;

    begin(robo_a_step);
    step(1);
    for (i = 0; i < 25; i++) {
        step(1);
        CHECK_FLOAT(frame_drawn, (Float)(i % 10));
    }
    editing = TRUE;
    step(2);
    CHECK_FLOAT(frame_drawn, 5.0F);
}

TEST(the_robots_slide_and_walk_home)
{
    static const struct {
        void (*step)(struct task *task);
        int tumble; /* how the tilt turns it, as a shift */
        int back; /* the steps it takes to turn back a quarter turn */
    } robots[] = {{robo_a_step, 3, 0x4000 / 0x100},
                  {robo_b_step, 0, 0x4000 / 0x200}};
    int i, right;

    for (i = 0; i < 2; i++) {
        begin(robots[i].step);
        CHILD(0)->ang.y = 0x8000;
        step(1);
        tilt();
        step(1);
        CHECK_INT(CHILD(0)->mode, ROBO_SLIDE);
        CHILD(0)->pos.x = 100.0F;
        CHILD(0)->pos.z = -400.0F;
        step(10);
        CHECK_AT(CHILD(0)->pos, 120.0F, 30.0F, -390.0F);
        CHECK_INT(CHILD(0)->ang.x, -10 * (0x800 >> robots[i].tumble));
        CHECK_INT(CHILD(0)->ang.z, 10 * (0x400 >> robots[i].tumble));
        CHILD(0)->ang.x = -0x1000;
        CHILD(0)->ang.z = 0x800;
        CHILD(0)->pos.z = -400.0F;
        level();
        step(1);
        CHECK_INT(CHILD(0)->mode, ROBO_RIGHT);
        /* home is along -x now, a quarter turn from its heading */
        right = until_mode(ROBO_HOME);
        CHECK_INT(right, 0x4000 / 0x200);
        CHECK_INT(CHILD(0)->ang.x & 0xffff, 0);
        CHECK_INT(CHILD(0)->ang.z & 0xffff, 0);
        CHECK_INT(CHILD(0)->ang.y & 0xffff, 0xc000);
        CHECK_NEAR((Float)until_mode(ROBO_TURN_BACK), 20.0F, 1.0F);
        CHECK_AT(CHILD(0)->pos, 100.0F, 30.0F, -400.0F);
        CHECK_INT(until_mode(ROBO_WALK), robots[i].back + 1);
        CHECK_INT(CHILD(0)->ang.y & 0xffff, 0x8000);
    }
}

TEST(a_new_tilt_takes_a_robot_from_any_mode)
{
    void (*robots[])(struct task *task) = {robo_a_step, robo_b_step};
    static const int modes[] = {ROBO_WALK, ROBO_RIGHT, ROBO_HOME,
                                ROBO_TURN_BACK};
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            begin(robots[i]);
            step(1);
            CHILD(0)->mode = (Sint8)modes[j];
            world_gravity_ang_x = j & 1;
            world_gravity_ang_z = !(j & 1);
            step(1);
            CHECK_INT(CHILD(0)->mode, ROBO_SLIDE);
            CHECK_INT(draws, 1);
            CHECK_INT(registered, 1);
        }
        CHILD(0)->mode = ROBO_STOP;
        step(1);
        CHECK_INT(draws, 1);
    }
}

TEST(all_stay_inside_their_lane)
{
    static const struct {
        Float x, z, side, kept_x, kept_z;
    } cases[] = {{-50.0F, -500.0F, 0.0F, 10.0F, -430.0F},
                 {700.0F, 0.0F, 0.0F, 590.0F, -380.0F},
                 {300.0F, -390.0F, 0.0F, 300.0F, -390.0F},
                 {0.0F, 0.0F, 1.0F, 10.0F, 380.0F},
                 {600.0F, 500.0F, 1.0F, 590.0F, 430.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(robo_a_step);
        CHILD(0)->pos.x = cases[i].x;
        CHILD(0)->pos.z = cases[i].z;
        CHILD(0)->scl.z = cases[i].side;
        step(1);
        CHECK_AT(CHILD(0)->pos, cases[i].kept_x, 30.0F, cases[i].kept_z);
    }
}

static const struct {
    void (*step)(struct task *task);
    NJS_OBJECT *object;
    Float radius;
    int tumbles, right; /* the steps it rights 0x1000 in, or 0 */
} props[] = {{buket_step, &buket_object, 5.58F, 1, 4},
             {box_step, &box_object, 12.313767F, 0, 4},
             {ueki_step, &ueki_object, 11.57098F, 0, 0}};

TEST(the_props_rest_and_slide)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin(props[i].step);
        step(1);
        CHECK_FLOAT(CHILD(0)->scl.z, props[i].radius);
        CHECK_INT(draws, 0);
        step(5);
        CHECK_PTR(drawn, props[i].object);
        CHECK_INT(registered, 5);
        CHECK_AT(at, 100.0F, 30.0F, -400.0F);
        tilt();
        step(1);
        CHECK_AT(CHILD(0)->pos, 100.0F, 30.0F, -400.0F);
        step(10);
        CHECK_AT(CHILD(0)->pos, 120.0F, 30.0F, -390.0F);
        CHECK_INT(CHILD(0)->ang.x, props[i].tumbles * -10 * 0x800);
        CHECK_INT(CHILD(0)->ang.z, props[i].tumbles * 10 * 0x400);
        CHECK_INT(splashes, props[i].tumbles * 10);
        level();
        CHILD(0)->ang.x = 0x1000;
        CHILD(0)->ang.z = 0;
        step(1);
        if (props[i].right != 0) {
            CHECK_INT(CHILD(0)->mode, BUKET_RIGHT);
            CHECK_INT(until_mode(BUKET_REST), props[i].right);
            CHECK_INT(CHILD(0)->ang.x, 0);
        } else {
            CHECK_INT(CHILD(0)->mode, UEKI_REST);
            CHECK_INT(CHILD(0)->ang.x, 0x1000);
        }
        CHECK_AT(CHILD(0)->pos, 120.0F, 30.0F, -390.0F);
        CHILD(0)->mode = BUKET_STOP;
        draws = 0;
        step(1);
        CHECK_INT(draws, 0);
    }
}

TEST(a_tilt_takes_a_prop_as_it_rights_itself)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin(props[i].step);
        step(1);
        CHILD(0)->mode = BUKET_RIGHT;
        world_gravity_ang_z = 1;
        step(1);
        CHECK_INT(CHILD(0)->mode, BUKET_SLIDE);
    }
}

TEST(a_prop_turns_by_all_its_angles)
{
    begin(box_step);
    CHILD(0)->ang.y = 0x4000;
    CHILD(0)->scl.z = 1.0F;
    CHILD(0)->pos.z = 400.0F;
    step(2);
    CHECK_INT(CHILD(0)->tick, 1);
    CHECK_AT(side, 100.0F, 30.0F, 399.0F);
    CHILD(0)->ang.x = 0x4000;
    step(1);
    CHECK_AT(side, 100.0F, 31.0F, 400.0F);
    CHILD(0)->ang.z = 0x4000;
    step(1);
    CHECK_AT(side, 99.0F, 30.0F, 400.0F);
}

TEST(the_editor_draws_each_at_rest)
{
    static const struct {
        void (*step)(struct task *task);
        NJS_OBJECT *object;
    } all[] = {{robo_a_step, &robo_a_object},
               {robo_b_step, &robo_b_object},
               {buket_step, &buket_object},
               {box_step, &box_object},
               {ueki_step, &ueki_object}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(all[i].step);
        edit_mode = 1;
        CHILD(0)->pos.x = -99.0F; /* the lane doesn't hold it */
        CHILD(0)->ang.y = 0x4000;
        step(1);
        CHECK_PTR(drawn, all[i].object);
        CHECK_AT(at, -99.0F, 30.0F, -400.0F);
        CHECK_AT(side, -99.0F, 30.0F, -401.0F);
        CHECK_INT(CHILD(0)->mode, ROBO_INIT);
        leaves = TRUE;
        step(1);
        CHECK_INT(draws, 1);
    }
}
