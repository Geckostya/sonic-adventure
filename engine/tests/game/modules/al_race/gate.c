/* modules/al_race/gate.c: the gates the racing Chao go through */
#include "check.h"

#include "al_race/gate.c"

#include "things.h"

static struct collision_shape touched[2];
static struct collision_work someone;
static struct collision_work chao = {0};
static NJS_OBJECT object;
static NJS_MOTION opening;

void scenery_place(struct task_work *work, NJS_OBJECT *object)
{
}

#define THE_GATE GATE(thing(0))

static void begin(void)
{
    int i;

    world_begin();
    opening.nbFrame = 2;
    for (i = 0; i < GATE_COUNT; i++) {
        gate_kinds[i].action->motion = &opening;
        gate_kinds[i].action->object = &object;
    }
    gates_create();
    CHECK_INT(added, GATE_COUNT);
    chao.kind = COLLISION_ENEMY;
    for (i = 0; i < GATE_COUNT; i++) {
        thing(i)->work->collision->shapes = touched;
        thing(i)->work->collision->hit = &chao;
        thing(i)->work->collision->flags = COLLISION_HIT;
    }
}

static int step_through(int index, enum gate_touch touch)
{
    struct task *task = thing(index);
    int mode = GATE(task)->mode, steps = 0;

    touched[0].hit = touch == TOUCH_NEAR ? &someone : NULL;
    touched[1].hit = touch == TOUCH_IN ? &someone : NULL;
    do {
        gate_step(task);
        steps++;
    } while (GATE(task)->mode == mode && steps < 100);
    return steps;
}

TEST(a_gate_opens_for_a_chao_and_shuts_after)
{
    int steps;

    begin();
    CHECK_INT(step_through(0, TOUCH_NONE), 100);
    CHECK_INT(step_through(0, TOUCH_NEAR), 1);
    CHECK_LOG("near %d;", SE_GATE);
    steps = step_through(0, TOUCH_NEAR);
    CHECK(steps == 30 || steps == 31);
    CHECK_INT(THE_GATE->mode, GATE_OPEN);
    CHECK_INT(step_through(0, TOUCH_NEAR), 100);
    CHECK_INT(step_through(0, TOUCH_NONE), 1);
    step_through(0, TOUCH_NONE);
    CHECK_INT(THE_GATE->mode, GATE_SHUT);
    CHECK_INT(gates_passed, 0);
}

TEST(only_a_chao_opens_it)
{
    begin();
    chao.kind = COLLISION_PLAYER;
    CHECK_INT(step_through(0, TOUCH_NEAR), 100);
    chao.kind = COLLISION_ENEMY;
    thing(0)->work->collision->flags = 0;
    CHECK_INT(step_through(0, TOUCH_NEAR), 100);
    thing(0)->work->collision->flags = COLLISION_HIT;
    thing(0)->work->collision->hit = NULL;
    CHECK_INT(step_through(0, TOUCH_NEAR), 100);
}

TEST(all_have_passed_once_each_gate_is_done)
{
    int i;

    begin();
    for (i = 0; i < GATE_COUNT; i++) {
        CHECK_INT(gates_all_passed(), FALSE);
        CHECK_INT(step_through(i, TOUCH_IN), 1);
        CHECK_INT(GATE(thing(i))->mode, GATE_PASS_OPENING);
        while (GATE(thing(i))->mode != GATE_DONE) {
            CHECK(step_through(i, TOUCH_NONE) <= 31);
        }
        CHECK_INT(gates_passed, i + 1);
        CHECK_INT(step_through(i, TOUCH_IN), 100); /* it counts once */
    }
    CHECK_INT(gates_all_passed(), TRUE);
    added = 0;
    gates_create();
    CHECK_INT(gates_all_passed(), FALSE);
}

TEST(a_chao_may_pass_from_any_mode)
{
    begin();
    step_through(0, TOUCH_NEAR);
    step_through(0, TOUCH_IN);
    CHECK_INT(THE_GATE->mode, GATE_PASS_OPENING);
    step_through(1, TOUCH_NEAR);
    step_through(1, TOUCH_NEAR);
    step_through(1, TOUCH_IN);
    CHECK_INT(GATE(thing(1))->mode, GATE_PASS_SHUTTING);
    step_through(2, TOUCH_NEAR);
    step_through(2, TOUCH_NONE);
    CHECK_INT(GATE(thing(2))->mode, GATE_SHUTTING);
    step_through(2, TOUCH_IN);
    CHECK_INT(GATE(thing(2))->mode, GATE_PASS_OPENING);
}

TEST(the_far_side_lies_ten_through_the_gate)
{
    NJS_POINT3 pos;
    int i;

    begin();
    object.pos[0] = 100.0F;
    object.pos[1] = 5.0F;
    for (i = 0; i < GATE_COUNT; i++) {
        CHECK_INT(gate_get_far_side(&pos, i), TRUE);
        CHECK_NEAR(
            sqrtf(((pos.x - 100.0F) * (pos.x - 100.0F)) + (pos.z * pos.z)),
            10.0F, 1e-3F);
        CHECK(pos.x < 100.0F); /* they all face into the hall */
        CHECK_FLOAT(pos.y, 5.0F);
        CHECK_INT(gate_get_spot(&pos, i), TRUE);
    }
    CHECK_INT(gate_get_far_side(&pos, GATE_COUNT), FALSE);
    CHECK_INT(gate_get_far_side(&pos, -1), FALSE);
    CHECK_INT(gate_get_far_side(NULL, 0), FALSE);
    CHECK_INT(gate_get_spot(&pos, GATE_COUNT), FALSE);
    CHECK_INT(gate_get_spot(&pos, -1), FALSE);
    CHECK_INT(gate_get_spot(NULL, 0), FALSE);
}
