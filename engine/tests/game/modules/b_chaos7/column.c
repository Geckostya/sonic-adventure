/* modules/b_chaos7/column.c: the column of water that rises and sinks */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/column.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static Bool leaves, redrawing;
static int draws;
static Float lower, upper, color;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 5010.0F * 5010.0F);
    return leaves;
}

int present_drawing(const struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return redrawing;
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->a, 0.0F);
    color = mat->r;
}

void draw_tree(NJS_OBJECT *object)
{
    Float height = placed(0.0F, 1.0F, 0.0F).y - 20.0F;

    CHECK_FLOAT(color, -1.0F);
    if (object == &column_lower_object) {
        lower = height;
        CHECK_AT(placed(1.0F, 0.0F, 0.0F), 11.0F, 20.0F, 30.0F);
    } else {
        CHECK_PTR(object, &column_upper_object);
        upper = height;
        draws++;
    }
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    leaves = redrawing = FALSE;
    frame_step = 0;
    draws = 0;
    task_create(TASK_WORK, 1, chaos7_column_step);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 30.0F;
    STEP_CHILD(0);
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

TEST(it_rises_stands_and_sinks_as_its_top_rises)
{
    int count;

    begin();
    CHECK_INT(draws, 0);
    STEP_CHILD(0);
    CHECK_NEAR(lower, 0.05F, 1e-4F);
    CHECK_NEAR(upper, 0.0F, 1e-4F);
    CHECK_FLOAT(color, 0.0F);
    CHECK_NEAR((Float)until(COLUMN_STANDING), 20.0F, 1.0F);
    CHECK_INT(until(COLUMN_SINKING), 61);
    CHECK_INT(CHILD(0)->submode, UPPER_RISING);
    CHECK_NEAR(CHILD(0)->scl.y, 0.05F, 1e-4F);
    CHECK_NEAR((Float)until(COLUMN_SUNK), 21.0F, 1.0F);
    CHECK_NEAR(CHILD(0)->scl.y, 1.0F, 0.06F);
    for (count = 0; killed == 0; count++) {
        STEP_CHILD(0);
        CHECK(count < 100);
    }
    CHECK_NEAR((Float)count, 21.0F, 2.0F);
}

TEST(five_textures_turn_until_it_has_sunk)
{
    int i;

    begin();
    for (i = 1; i <= 12; i++) {
        STEP_CHILD(0);
        CHECK_PTR(MODEL(CHILD(0))->texlist, &column_texlists[i % 5]);
    }
    until(COLUMN_SUNK);
    i = CHILD(0)->tick;
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->tick, i);
}

TEST(a_second_picture_steps_its_top_back)
{
    begin();
    CHILD(0)->mode = COLUMN_SINKING;
    CHILD(0)->submode = UPPER_RISING;
    CHILD(0)->scl.x = 1.0F;
    CHILD(0)->scl.y = 0.5F;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(upper, 0.5F, 1e-4F);
    redrawing = TRUE;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(upper, 0.45F, 1e-4F);
    CHILD(0)->submode = UPPER_SINKING;
    CHILD(0)->scl.y = 0.5F;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(upper, 0.55F, 1e-4F);
    CHILD(0)->scl.y = 1.04F; /* it has just turned */
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(upper, 0.99F, 1e-4F);
    CHILD(0)->mode = COLUMN_SUNK;
    CHILD(0)->scl.y = 0.5F;
    children[0].task.draw(&children[0].task);
    CHECK_NEAR(upper, 0.5F, 1e-4F);
}

TEST(it_leaves_far_off_and_draws_once_a_frame)
{
    begin();
    frame_step = 1;
    STEP_CHILD(0);
    CHECK_INT(draws, 0);
    CHECK_NEAR(CHILD(0)->scl.x, 0.05F, 1e-4F);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_NEAR(CHILD(0)->scl.x, 0.05F, 1e-4F);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(killed, 1);
}
