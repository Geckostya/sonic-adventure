/* modules/b_chaos0/pole.c: the pole's collision and its draw */
#include "check.h"

#include <ninja.h>

#include "b_chaos0/pole.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static Bool leaves, editing;
static int draws;
static NJS_POINT3 drawn_at;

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

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chaos0_pole_object);
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    leaves = editing = FALSE;
    draws = 0;
    task_create(TASK_WORK, 1, chaos0_pole_step);
    CHILD(0)->pos.x = 10.0F;
}

TEST(it_stands_solid)
{
    begin();
    STEP_CHILD(0);
    CHECK_INT(children[0].collision.count, 1);
    CHECK_INT(draws, 0);
    STEP_CHILD(0);
    CHECK_INT(draws, 1);
    CHECK_INT(registered, 1);
    CHECK_AT(drawn_at, 10.0F, 0.0F, 0.0F);
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    CHECK_INT(registered, 1);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    children[0].task.destructor(&children[0].task);
}

TEST(out_of_reach_it_never_starts)
{
    begin();
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_PTR(children[0].task.step, chaos0_pole_step);
    CHECK_INT(children[0].collision.count, 0);
}
