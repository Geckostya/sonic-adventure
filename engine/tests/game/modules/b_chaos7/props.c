/* modules/b_chaos7/props.c: the eight props, which are only drawn */
#include "check.h"

#include <ninja.h>

#include "b_chaos7/props.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static Bool leaves, editing;
static int draws, labels, gone;
static NJS_OBJECT *drawn;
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

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    gone++;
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

void draw_tree(NJS_OBJECT *object)
{
    drawn = object;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    leaves = editing = FALSE;
    edit_mode = 0;
    draws = labels = gone = 0;
    task_create(TASK_WORK, 1, step);
    CHILD(0)->pos.x = 1.0F;
    CHILD(0)->pos.y = 2.0F;
    CHILD(0)->pos.z = 3.0F;
}

TEST(each_step_draws_its_own)
{
    static const struct {
        void (*step)(struct task *task);
        NJS_OBJECT *object;
    } cases[] = {{chaos7_cone_step, &cone_object},
                 {chaos7_prop_1_step, &prop_1_object},
                 {chaos7_prop_2_step, &prop_2_object},
                 {chaos7_prop_3_step, &prop_3_object},
                 {chaos7_prop_4_step, &prop_4_object},
                 {chaos7_prop_5_step, &prop_5_object},
                 {chaos7_signal_step, &signal_object},
                 {chaos7_tire_step, &tire_object}};
    int i;

    for (i = 0; i < 8; i++) {
        begin(cases[i].step);
        STEP_CHILD(0);
        CHECK_INT(draws, 0);
        STEP_CHILD(0);
        CHECK_PTR(drawn, cases[i].object);
        children[0].task.draw(&children[0].task);
        CHECK_INT(draws, 2);
        children[0].task.destructor(&children[0].task);
        CHECK_INT(killed, 1);
    }
}

TEST(a_prop_turns_by_two_of_its_angles)
{
    begin(chaos7_cone_step);
    CHILD(0)->ang.x = 0x4000; /* this one doesn't count */
    CHILD(0)->ang.y = 0x4000;
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_AT(at, 1.0F, 2.0F, 3.0F);
    CHECK_AT(side, 1.0F, 2.0F, 2.0F);
    CHILD(0)->ang.y = 0;
    CHILD(0)->ang.z = 0x4000;
    STEP_CHILD(0);
    CHECK_AT(side, 1.0F, 3.0F, 3.0F);
}

TEST(the_editor_shows_it_and_a_lost_one_goes)
{
    begin(chaos7_tire_step);
    edit_mode = 1;
    STEP_CHILD(0);
    CHECK_INT(draws, 1);
    CHECK_INT(labels, 0);
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(labels, 6);
    CHECK_PTR(drawn, &tire_object);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    leaves = FALSE;
    edit_mode = 0;
    CHILD(0)->mode = PROP_GONE;
    STEP_CHILD(0);
    CHECK_INT(gone, 1);
}
