/* modules/b_chaos0/helicopter.c: the helicopter's bob, its frames and its
 * searchlight */
#include "check.h"

#include <ninja.h>

#include "b_chaos0/helicopter.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static Bool leaves, editing;
static int draws, cleared;
static NJS_POINT3 body_at, body_x, light_at;
static NJS_VECTOR light_dir;
static Float drawn_frame;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_PTR(motion, NULL);
    cleared++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &chaos0_helicopter_action);
    drawn_frame = frame;
    body_at = placed(0.0F, 0.0F, 0.0F);
    body_x = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void lens_draw_facing(NJS_POINT3 *pos, NJS_VECTOR *dir)
{
    light_at = *pos;
    light_dir = *dir;
}

static void begin(Float share)
{
    children_begin();
    roll_all(share);
    njInitMatrix(stack, 16, 0);
    leaves = editing = FALSE;
    draws = cleared = 0;
    task_create(TASK_WORK, 1, chaos0_helicopter_step);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 100.0F;
    STEP_CHILD(0);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(it_bobs_ten_either_way)
{
    begin(0.0F);
    CHECK_INT(draws, 0);
    step(128); /* 128 a step at the slowest */
    CHECK_AT(body_at, 10.0F, 110.0F, 0.0F);
    CHECK_AT(light_at, 10.0F, 110.0F, 0.0F);
    step(256);
    CHECK_AT(body_at, 10.0F, 90.0F, 0.0F);
    CHECK_FLOAT(CHILD(0)->pos.y, 100.0F);
    begin(0.5F);
    step(1);
    CHECK_INT(HELICOPTER_VARS(CHILD(0))->bob[0], 192);
    CHECK_INT(cleared, 1);
    children[0].task.destructor(&children[0].task);
}

TEST(it_plays_eight_frames)
{
    int i;

    begin(0.0F);
    for (i = 1; i <= 20; i++) {
        step(1);
        CHECK_FLOAT(drawn_frame, (Float)(i % 8));
    }
}

TEST(its_light_turns_with_its_heading_alone)
{
    begin(0.0F);
    step(1);
    CHECK_AT(light_dir, -0.5F, -0.866F, 0.0F);
    CHILD(0)->ang.y = 0x4000;
    step(1);
    CHECK_AT(light_dir, 0.0F, -0.866F, 0.5F);
    CHECK_AT(body_x, 10.0F, body_at.y, -1.0F);
    CHILD(0)->ang.y = 0;
    CHILD(0)->ang.z = 0x4000;
    step(1);
    CHECK_AT(light_dir, -0.5F, -0.866F, 0.0F);
    CHECK_AT(body_x, 10.0F, body_at.y + 1.0F, 0.0F);
}

TEST(the_set_editor_moves_it_alive)
{
    begin(0.0F);
    editing = TRUE;
    step(3);
    CHECK_INT(cleared, 0);
    CHECK_INT(draws, 3);
    leaves = TRUE;
    step(3);
    CHECK_INT(draws, 3);
}
