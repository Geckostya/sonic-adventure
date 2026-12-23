/* modules/b_chaos7/road.c: the roads and the ground they put in the world */
#include "check.h"

#include <ninja.h>

#include "b_chaos7/road.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_OBJECT ground, sibling;
static NJS_MODEL ground_model;
static Bool leaves, editing, near;
static Float reach;
static int draws, labels, adds, removes, frees, allocs;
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

NJS_OBJECT *world_object_alloc(void)
{
    allocs++;
    return &ground;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_LARGE);
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &ground);
    adds++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &ground);
    removes++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &ground);
    CHECK_INT(removes, 1);
    frees++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    reach = radius;
    return near;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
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
    leaves = editing = near = FALSE;
    edit_mode = 0;
    draws = labels = adds = removes = frees = allocs = 0;
    task_create(TASK_WORK, 1, step);
    CHILD(0)->pos.x = 1.0F;
    CHILD(0)->pos.y = 2.0F;
    CHILD(0)->pos.z = 3.0F;
    CHILD(0)->ang.y = 0x4000;
}

TEST(each_road_has_its_model_ground_and_reach)
{
    static const struct {
        void (*step)(struct task *task);
        NJS_OBJECT *object, *ground;
        Float radius;
    } cases[] = {
        {chaos7_road_0_step, &road_0_object, NULL, 171.8F},
        {chaos7_road_1_step, &road_1_object, &road_1_ground_object, 157.2F},
        {chaos7_road_2_step, &road_2_object, &road_2_ground_object, 196.3F},
        {chaos7_road_3_step, &road_3_object, &road_3_ground_object, 221.2F},
        {chaos7_road_4_step, &road_4_object, &road_4_ground_object, 158.4F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(cases[i].step);
        if (cases[i].ground != NULL) {
            cases[i].ground->model = &ground_model;
            cases[i].ground->sibling = &sibling;
            cases[i].ground->evalflags = 0xff;
        }
        STEP_CHILD(0);
        CHECK_INT(allocs, 1);
        CHECK_INT(adds, cases[i].ground != NULL);
        CHECK_INT(draws, 0);
        STEP_CHILD(0);
        CHECK_PTR(drawn, cases[i].object);
        CHECK_FLOAT(reach, cases[i].radius);
        children[0].task.destructor(&children[0].task);
        CHECK_INT(removes, cases[i].ground != NULL);
        CHECK_INT(frees, cases[i].ground != NULL);
        CHECK_INT(killed, 1);
    }
}

TEST(its_ground_stands_as_the_road)
{
    begin(chaos7_road_1_step);
    road_1_ground_object.model = &ground_model;
    road_1_ground_object.sibling = &sibling;
    road_1_ground_object.evalflags = 0xff;
    CHILD(0)->ang.z = 5;
    STEP_CHILD(0);
    CHECK_PTR(ground.model, &ground_model);
    CHECK_PTR(ground.sibling, &sibling);
    CHECK_FLOAT(ground.pos[2], 3.0F);
    CHECK_INT(ground.ang[1], 0x4000);
    CHECK_INT(ground.ang[2], 5);
    CHECK_FLOAT(ground.scl[1], 1.0F);
    CHECK_INT((int)ground.evalflags,
              0xff & ~(int)(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG));
    CHILD(0)->ang.z = 0;
    STEP_CHILD(0);
    CHECK_AT(at, 1.0F, 2.0F, 3.0F);
    CHECK_AT(side, 1.0F, 2.0F, 2.0F);
}

TEST(the_world_tests_it_near_a_player)
{
    begin(chaos7_road_1_step);
    STEP_CHILD(0);
    near = TRUE;
    STEP_CHILD(0);
    CHECK((CHILD(0)->flags & WORLD_TESTED) != 0);
    near = FALSE;
    STEP_CHILD(0);
    CHECK((CHILD(0)->flags & WORLD_TESTED) == 0);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    leaves = FALSE;
    CHILD(0)->mode = ROAD_IDLE;
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    editing = TRUE; /* the editor keeps its ground */
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removes, 0);
}

TEST(the_editor_shows_it)
{
    begin(chaos7_road_3_step);
    edit_mode = 1;
    STEP_CHILD(0);
    CHECK_PTR(drawn, &road_3_object);
    CHECK_INT(labels, 0);
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(labels, 6);
    CHECK_INT(allocs, 0);
}
