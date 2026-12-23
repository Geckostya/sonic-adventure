/* modules/b_chaos2/table.c: the hall's tables and their flat flowers */
#include "check.h"

#include <ninja.h>

#include "b_chaos2/table.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work eye;
static Bool leaves, editing;
static int tables, flowers, cleared;
static NJS_POINT3 table_at, table_x, flower_at, flower_x;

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

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chaos2_table_object);
    table_at = placed(0.0F, 0.0F, 0.0F);
    table_x = placed(1.0F, 0.0F, 0.0F);
    tables++;
}

void njEasyDrawModel(NJS_MODEL *model)
{
    CHECK_PTR(model, &chaos2_table_flower_model);
    flower_at = placed(0.0F, 0.0F, 0.0F);
    flower_x = placed(1.0F, 0.0F, 0.0F);
    flowers++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&eye, 0, sizeof eye);
    camera_work = &eye;
    leaves = editing = FALSE;
    tables = flowers = cleared = 0;
    task_create(TASK_WORK, 1, chaos2_table_step);
    CHILD(0)->pos.x = 10.0F;
    STEP_CHILD(0);
}

TEST(only_the_flowers_face_the_camera)
{
    begin();
    CHECK_INT(tables, 0);
    CHILD(0)->ang.y = 0x4000;
    eye.ang.y = 0x8000;
    STEP_CHILD(0);
    CHECK_INT(tables, 1);
    CHECK_INT(flowers, 1);
    CHECK_INT(cleared, 1);
    CHECK_AT(table_at, 10.0F, 0.0F, 0.0F);
    CHECK_AT(table_x, 10.0F, 0.0F, -1.0F);
    CHECK_AT(flower_at, 10.0F, 7.5F, 0.0F);
    CHECK_AT(flower_x, 9.0F, 7.5F, 0.0F);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
}

TEST(the_set_editor_moves_it_alive)
{
    begin();
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(tables, 1);
    CHECK_INT(cleared, 0);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(tables, 1);
    children[0].task.destructor(&children[0].task);
}
