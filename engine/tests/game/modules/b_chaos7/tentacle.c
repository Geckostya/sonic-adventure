/* modules/b_chaos7/tentacle.c: the tentacle's wait, lash and shapes */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/tentacle.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_OBJECT object;
static NJS_MOTION motion;
static struct task_work hero;
static Bool leaves, editing;
static int draws, labels;
static Float alpha, frame_drawn;
static NJS_ARGB color;
static NJS_POINT3 at, side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 4010.0F * 4010.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK_INT(s[0], '>');
    labels++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void draw_shape_motion(NJS_OBJECT *drawn, NJS_MOTION *played, NJS_MOTION *shape,
                       Float frame)
{
    CHECK_PTR(drawn, &object);
    CHECK_PTR(played, &motion);
    CHECK_PTR(shape, &tentacle_shape_motion);
    CHECK_FLOAT(color.r, 1.0F);
    CHECK_FLOAT(color.g, 1.0F);
    CHECK_FLOAT(color.b, 1.0F);
    alpha = color.a;
    frame_drawn = frame;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    player_work[0] = &hero;
    motion.nbFrame = 5;
    tentacle_action.object = &object;
    tentacle_action.motion = &motion;
    leaves = editing = FALSE;
    edit_mode = 0;
    draws = labels = 0;
    task_create(TASK_WORK, 1, chaos7_tentacle_step);
    CHILD(0)->pos.x = 1000.0F;
    CHILD(0)->ang.x = 5;
    CHILD(0)->ang.y = 0x4000;
    CHILD(0)->ang.z = 6;
}

static int until(int mode)
{
    int count = 0;

    while (CHILD(0)->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 200);
    }
    return count;
}

TEST(it_rises_as_the_player_comes_near)
{
    int i;

    begin();
    for (i = 0; i < 10; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(CHILD(0)->mode, TENTACLE_WAITING);
    CHECK_INT(draws, 0);
    CHECK_INT(CHILD(0)->ang.x + CHILD(0)->ang.z, 0);
    CHECK_FLOAT(children[0].collision.radius, 150.0F);
    hero.pos.x = 0.5F;
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->mode, TENTACLE_FADING_IN);
    STEP_CHILD(0);
    CHECK_NEAR(alpha, -0.9F, 1e-4F);
    CHECK_FLOAT(color.a, 0.0F);
    CHECK_FLOAT(color.r, 0.0F);
    CHECK_FLOAT(frame_drawn, 0.0F);
    CHECK_AT(at, 1000.0F, 0.0F, 0.0F);
    CHECK_AT(side, 1000.0F, 0.0F, -1.0F);
    CHECK_NEAR((Float)until(TENTACLE_LASHING), 20.0F, 1.0F);
    CHECK_FLOAT(alpha, 1.0F);
    CHECK_INT(registered, 0);
}

TEST(it_lashes_sinks_and_waits_again)
{
    int count;

    begin();
    hero.pos.x = 1000.0F;
    until(TENTACLE_LASHING);
    STEP_CHILD(0);
    CHECK_NEAR(frame_drawn, 0.1F, 1e-4F);
    count = until(TENTACLE_FADING_OUT) + 1;
    CHECK_NEAR((Float)count, 50.0F, 1.0F);
    CHECK_INT(registered, count);
    CHECK_FLOAT(frame_drawn, 5.0F);
    CHECK_FLOAT(children[0].shapes[0].radius, 5.0F);
    STEP_CHILD(0);
    CHECK_NEAR(alpha, 0.9F, 1e-4F);
    CHECK_NEAR((Float)until(TENTACLE_WAITING), 20.0F, 1.0F);
    CHECK_FLOAT(alpha, -1.0F);
    CHECK_INT(CHILD(0)->submode, 0);
    CHECK_INT(registered, count);
    CHECK_FLOAT(children[0].shapes[0].radius, 0.0F); /* new shapes */
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->mode, TENTACLE_FADING_IN);
}

TEST(its_shapes_follow_the_lash)
{
    static const struct {
        int calls;
        struct {
            Float y, z, radius, size;
            int ang;
        } part[2];
    } cases[] = {
        {1, {{0.0F, 0.0F, 0.0F, 0.0F, 0}, {0.0F, 0.0F, 0.0F, 0.0F, 0}}},
        {2, {{0.0F, 0.0F, 2.5F, 0.0F, 0}, {0.0F, 0.0F, 0.0F, 0.0F, 0}}},
        {3, {{5.0F, 0.0F, 2.5F, 5.0F, 0}, {10.0F, 0.0F, 5.0F, 0.0F, 0}}},
        {4, {{10.0F, 0.0F, 5.0F, 5.0F, 0xf700}, {25.0F, -2.5F, 7.5F, 0.0F, 0}}},
        {6,
         {{30.0F, -5.0F, 5.0F, 15.0F, 0xf000},
          {55.0F, -22.5F, 12.5F, 0.0F, 0}}},
        {8,
         {{35.0F, -7.5F, 5.0F, 20.0F, 0xf000},
          {72.5F, -50.0F, 12.5F, 17.5F, 0xd000}}},
        {11,
         {{35.0F, -7.5F, 5.0F, 35.0F, 0xf000},
          {85.0F, -75.0F, 12.5F, 40.0F, 0xca00}}},
        {13,
         {{40.0F, -5.0F, 5.0F, 40.0F, 0xf600},
          {110.0F, -70.0F, 12.5F, 45.0F, 0xd100}}},
        {14,
         {{55.0F, 2.5F, 5.0F, 50.0F, 0},
          {140.0F, -20.0F, 15.0F, 30.0F, 0xf000}}},
        {15,
         {{55.0F, 15.0F, 5.0F, 50.0F, 0x1000},
          {140.0F, 75.0F, 15.0F, 30.0F, 0x2300}}},
        {17,
         {{30.0F, 15.0F, 5.0F, 30.0F, 0x2200},
          {25.0F, 90.0F, 7.5F, 40.0F, 0x5a00}}},
        {20,
         {{10.0F, 5.0F, 5.0F, 10.0F, 0x2800},
          {10.0F, 40.0F, 5.0F, 25.0F, 0x4b00}}}};
    int i, j;

    for (i = 0; i < (int)(sizeof cases / sizeof *cases); i++) {
        begin();
        STEP_CHILD(0);
        VARS(CHILD(0))->frame = 30.0F;
        for (j = 0; j < cases[i].calls; j++) {
            tentacle_follow(&children[0].task);
        }
        CHECK_INT(CHILD(0)->submode, cases[i].calls < 20 ? cases[i].calls : 19);
        for (j = 0; j < 2; j++) {
            struct collision_shape *shape = &children[0].shapes[j];

            CHECK_FLOAT(shape->center.y, cases[i].part[j].y);
            CHECK_FLOAT(shape->center.z, cases[i].part[j].z);
            CHECK_FLOAT(shape->radius, cases[i].part[j].radius);
            CHECK_FLOAT(shape->size_y, cases[i].part[j].size);
            CHECK_INT(shape->ang.x & 0xffff, cases[i].part[j].ang);
        }
    }
}

TEST(a_whole_frame_takes_the_shapes_on)
{
    int i;

    for (i = 0; i < 19; i++) {
        begin();
        STEP_CHILD(0);
        CHILD(0)->submode = (Sint8)i;
        VARS(CHILD(0))->frame = (Float)i + 0.99F;
        tentacle_follow(&children[0].task);
        CHECK_INT(CHILD(0)->submode, i);
        VARS(CHILD(0))->frame = (Float)i + 1.0F;
        tentacle_follow(&children[0].task);
        CHECK_INT(CHILD(0)->submode, i + 1);
    }
}

TEST(the_editor_shows_it_and_it_leaves)
{
    begin();
    edit_mode = 1;
    STEP_CHILD(0);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_INT(labels, 0);
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(labels, 6);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    leaves = FALSE;
    edit_mode = 0;
    STEP_CHILD(0);
    CHILD(0)->mode = TENTACLE_IDLE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(killed, 1);
}
