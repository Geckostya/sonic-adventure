/* modules/stg09/stopper.c: the pinball tables' three stoppers */
#include "check.h"

#include "stg09/stopper.c"

#include "src/object/objects.h"

static NJS_OBJECT solid;

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_34);
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK_PTR(motion, NULL);
    work->collision->flags &= ~COLLISION_HIT;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, SELF);
    CHECK_PTR(object, &solid);
    say("remove;");
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &solid);
    say("free;");
}

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_INT(ang[0], 0);
    CHECK_INT(ang[1], 0x8000);
    CHECK_INT(ang[2], 0);
    CHECK_VEC(*speed, 5.0F, 0.0F, 0.0F, 0.0F);
    say("fly;");
}

static const struct side {
    void (*start)(struct task *task);
    Uint32 up, others;
} sides[2] = {
    {stopper_l_step, CASINO_STOPPER_L_UP,
     CASINO_STOPPER_R_UP | CASINO_STOPPER_C_UP},
    {stopper_r_step, CASINO_STOPPER_R_UP,
     CASINO_STOPPER_L_UP | CASINO_STOPPER_C_UP},
};

static void begin(void (*start)(struct task *task))
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    casino_flags =
        CASINO_STOPPER_L_UP | CASINO_STOPPER_R_UP | CASINO_STOPPER_C_UP;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    WORK->flags = 0;
    start(SELF);
    world_log[0] = 0;
    draws = registers = 0;
}

static void step(struct task *task)
{
    draws = 0;
    task->step(task);
}

TEST(the_middle_one_rises_and_sinks)
{
    int i;

    begin(stopper_c_step);
    CHECK_INT(casino_flags, CASINO_STOPPER_L_UP | CASINO_STOPPER_R_UP);
    CHECK_FLOAT(VARS(WORK)->height, -4.5F);
    CHECK_FLOAT(WORK->collision->shapes->radius, 12.0F);
    CHECK(WORK->collision->shapes->flags & SHAPE_OFF);
    step(SELF);
    CHECK_FLOAT(VARS(WORK)->height, -4.5F);
    CHECK(WORK->collision->shapes->flags & SHAPE_OFF);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &stopper_c_base_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &stopper_c_top_model);
    CHECK_VEC(drawn[1].at, 10.0F, 15.5F, 30.0F, 0.0F);
    casino_flags = CASINO_STOPPER_C_UP;
    for (i = 1; i <= 9; i++) {
        step(SELF);
        CHECK_FLOAT(VARS(WORK)->height, -4.5F + (0.5F * (Float)i));
        CHECK_INT(WORK->collision->shapes->flags & SHAPE_OFF, 0);
    }
    step(SELF);
    CHECK_FLOAT(VARS(WORK)->height, 0.0F);
    CHECK_PTR(drawn[0].what, &stopper_c_base_up_model);
    CHECK_PTR(drawn[1].what, &stopper_c_top_up_model);
    CHECK_VEC(drawn[1].at, 10.0F, 20.0F, 30.0F, 0.0F);
    casino_flags = ~CASINO_STOPPER_C_UP;
    for (i = 1; i <= 9; i++) {
        step(SELF);
        CHECK_FLOAT(VARS(WORK)->height, -0.5F * (Float)i);
        /* it stops nothing only the step after it is all the way down */
        CHECK_INT(WORK->collision->shapes->flags & SHAPE_OFF, 0);
    }
    step(SELF);
    CHECK(WORK->collision->shapes->flags & SHAPE_OFF);
    CHECK_INT(registers, 21);
    CHECK_LOG("%s", "");
    CHECK_POPPED();
}

TEST(the_middle_one_overshoots_neither_way)
{
    begin(stopper_c_step);
    casino_flags = CASINO_STOPPER_C_UP;
    VARS(WORK)->height = -0.25F;
    step(SELF);
    CHECK_FLOAT(VARS(WORK)->height, 0.0F);
    casino_flags = 0;
    VARS(WORK)->height = -4.25F;
    step(SELF);
    CHECK_FLOAT(VARS(WORK)->height, -4.5F);
    /* a touch does nothing but clear */
    touch(WORK->collision, &players[0].task);
    step(SELF);
    CHECK_INT(WORK->collision->flags & COLLISION_HIT, 0);
    CHECK_LOG("%s", "");
}

TEST(the_middle_one_leaves_the_world)
{
    begin(stopper_c_step);
    VARS(WORK)->object = &solid;
    SELF->destructor(SELF);
    CHECK_LOG("remove;free;");
    CHECK_PTR(SELF->draw, stopper_c_draw);
}

TEST(an_arm_starts_with_its_switch)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin(stopper_c_step); /* its mode is to change */
        begin(sides[i].start);
        CHECK_INT(casino_flags, sides[i].others);
        CHECK_INT(made, 2);
        CHECK_PTR(MADE(0)->task.step, stopper_switch_run);
        CHECK_VEC(MADE(0)->body.work.pos, 10.0F, 20.0F, -10.0F, 0.0F);
        CHECK_FLOAT(WORK->collision->shapes->center.z, -10.0F);
        CHECK_FLOAT(MADE(0)->body.work.collision->shapes->center.z, 0.0F);
        CHECK_PTR(SELF->draw, stopper_arm_draw);
        SELF->destructor(SELF);
        CHECK_LOG("destroy children;");
        /* the switch turns as the arm does */
        world_begin();
        WORK->ang.x = 1;
        WORK->ang.y = 2;
        WORK->ang.z = 3;
        made = 1;
        sides[i].start(SELF);
        CHECK_INT(MADE(0)->body.work.ang.x, 1);
        CHECK_INT(MADE(0)->body.work.ang.y, 2);
        CHECK_INT(MADE(0)->body.work.ang.z, 3);
    }
}

TEST(an_arm_swings_down_and_up)
{
    int i, j;

    for (i = 0; i < 2; i++) {
        begin(sides[i].start);
        for (j = 1; j <= 18; j++) {
            step(SELF);
            CHECK_INT(WORK->ang.x, -0x100 * j);
            CHECK_LOG("step children;");
        }
        step(SELF); /* 25.5 degrees */
        CHECK_INT(WORK->ang.x, ARM_DOWN);
        CHECK(ARM_DOWN < -0x1200 && ARM_DOWN > -0x1300);
        step(SELF);
        CHECK_INT(WORK->ang.x, ARM_DOWN);
        world_log[0] = 0;
        /* a touch while down does nothing */
        touch(WORK->collision, &players[0].task);
        step(SELF);
        CHECK_LOG("step children;");
        CHECK_INT(WORK->collision->flags & COLLISION_HIT, 0);
        casino_flags = sides[i].up;
        for (j = 1; j <= 18; j++) {
            step(SELF);
            CHECK_INT(WORK->ang.x, ARM_DOWN + (0x100 * j));
        }
        step(SELF);
        CHECK_INT(WORK->ang.x, 0);
        step(SELF);
        CHECK_INT(WORK->ang.x, 0);
        CHECK_INT(casino_flags, sides[i].up);
        CHECK_INT(registers, 41);
    }
}

TEST(a_raised_arm_throws_who_touches_it)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin(sides[i].start);
        casino_flags = sides[i].up | sides[i].others;
        WORK->ang.x = -0x180;
        touch(WORK->collision, &players[1].task); /* whoever it was */
        step(SELF);
        CHECK_LOG("fly;sound %d;rings 8;step children;", SE_SPRING);
        CHECK_INT(casino_flags, sides[i].others);
        CHECK_INT(WORK->ang.x, -0x80); /* it still rose this step */
        CHECK_INT(WORK->collision->flags & COLLISION_HIT, 0);
        step(SELF);
        CHECK_LOG("step children;");
        CHECK_INT(WORK->ang.x, -0x180);
    }
}

TEST(an_arm_draws_as_its_own_bit_says)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin(sides[i].start);
        WORK->ang.x = 0x4000;
        WORK->ang.y = 0x4000;
        SELF->draw(SELF);
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[0].what, &stopper_base_model);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
        CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
        CHECK_VEC(drawn[0].y, 0.0F, 1.0F, 0.0F, 1e-5F);
        CHECK_PTR(drawn[1].what, &stopper_arm_model);
        CHECK_VEC(drawn[1].y, 1.0F, 0.0F, 0.0F, 1e-5F);
        casino_flags = sides[i].up;
        SELF->draw(SELF);
        CHECK_PTR(drawn[2].what, &stopper_base_up_model);
        CHECK_VEC(drawn[2].y, 0.0F, 1.0F, 0.0F, 1e-5F);
        CHECK_PTR(drawn[3].what, &stopper_arm_up_model);
        CHECK_VEC(drawn[3].y, 1.0F, 0.0F, 0.0F, 1e-5F);
        CHECK_POPPED();
    }
}

TEST(the_switch_toggles_once_a_touch)
{
    struct task *gate;

    begin(stopper_l_step);
    gate = &MADE(0)->task;
    pinball_view = 0;
    casino_flags = CASINO_STOPPER_C_UP;
    gate->step(gate);
    CHECK_INT(casino_flags, CASINO_STOPPER_C_UP);
    touch(gate->work->collision, &players[0].task);
    gate->step(gate);
    CHECK_INT(casino_flags, CASINO_STOPPER_C_UP | CASINO_UNK_100);
    CHECK_INT(pinball_view, 0);
    CHECK_INT(gate->work->collision->flags & COLLISION_HIT, 0);
    touch(gate->work->collision, &players[0].task); /* still there */
    gate->step(gate);
    CHECK_INT(casino_flags, CASINO_STOPPER_C_UP | CASINO_UNK_100);
    gate->step(gate); /* gone, then back */
    touch(gate->work->collision, &players[0].task);
    gate->step(gate);
    CHECK_INT(casino_flags, CASINO_STOPPER_C_UP);
    CHECK_INT(pinball_view, PINBALL_VIEW_MOVING | PINBALL_VIEW_TABLE);
    CHECK_INT(registers, 5);
}
