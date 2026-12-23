/* modules/stg09/cannon.c: the cannons on the tables and their confetti */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "stg09/cannon.c"
#undef rand

#include "src/object/objects.h"

Uint32 casino_flags;

static void begin(void (*step)(struct task *task))
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    casino_flags = 0;
    PLAYER(0)->flags = PLAYER_ON_LAND;
    WORK->flags = 0;
    step(SELF);
    world_log[0] = 0;
}

TEST(it_fires_when_asked_with_the_player_on_land)
{
    static const Uint32 asks[2] = {CASINO_HOUDAI_L_FIRES,
                                   CASINO_HOUDAI_R_FIRES};
    int side;

    for (side = 0; side < 2; side++) {
        begin(side ? cannon_right_step : cannon_left_step);
        CHECK_INT(WORK->mode, side);
        DICE(0.5);
        casino_flags = asks[!side]; /* the other one's */
        SELF->step(SELF);
        CHECK_INT(made, 1);
        CHECK_INT(casino_flags, asks[!side]);
        casino_flags = asks[0] | asks[1];
        PLAYER(0)->flags = 0;
        SELF->step(SELF); /* it waits for him to land */
        CHECK_INT(made, 1);
        PLAYER(0)->flags = PLAYER_ON_LAND;
        world_log[0] = 0;
        SELF->step(SELF);
        CHECK_INT(made, 51);
        CHECK_INT(casino_flags, asks[!side]);
        CHECK_LOG("step children;sound 28;");
        SELF->step(SELF);
        CHECK_INT(made, 51);
        CHECK_PTR(MADE(49)->task.step, confetti_run);
        CHECK_PTR(MADE(49)->task.parent, SELF);
        SELF->destructor(SELF); /* does nothing */
        CHECK_LOG("step children;");
    }
}

TEST(each_side_fires_its_own_way)
{
    int side;
    Float way;

    for (side = 0; side < 2; side++) {
        begin(cannon_left_step);
        way = side ? 1.0F : -1.0F;
        WORK->ang.x = 0x2000;
        WORK->ang.y = 0x4000;
        DICE(0.0, 0.25);
        cannon_fire(SELF, side);
        cannon_fire(SELF, side);
        CHECK_VEC(MADE(0)->body.work.pos, 10.0F, 25.0F, 30.0F, 0.0F);
        CHECK_VEC(MADE(0)->body.work.scl, way, way * 0.70711F, 0.0F, 1e-4F);
        CHECK_FLOAT(VARS(&MADE(0)->body.work)->speed, 8.0F);
        CHECK_FLOAT(VARS(&MADE(1)->body.work)->speed, 13.0F);
        WORK->ang.y = 0;
        cannon_fire(SELF, side);
        CHECK_VEC(MADE(2)->body.work.scl, 0.0F, way * 0.70711F, way, 1e-4F);
    }
}

TEST(a_piece_waits_flies_and_falls)
{
    struct task *task;
    struct task_work *work;
    int i;

    begin(cannon_right_step);
    DICE(0.0);
    cannon_fire(SELF, CANNON_RIGHT);
    task = &MADE(0)->task;
    work = task->work;
    place(&work->scl, 1.0F, 2.0F, -1.0F);
    for (i = 0; i < 10; i++) {
        task->step(task);
        CHECK_VEC(work->pos, 10.0F, 25.0F, 30.0F, 0.0F);
    }
    for (i = 1; i <= 10; i++) {
        task->step(task);
        CHECK_VEC(work->pos, 10.0F + (8.0F * i), 25.0F + (16.0F * i),
                  30.0F - (8.0F * i), 1e-3F);
    }
    CHECK_INT(work->tick, 20);
    CHECK_NEAR(VARS(work)->speed, 0.4F, 1e-6F);
    DICE(0.25, 0.0); /* its drift goes by its spin */
    task->step(task);
    CHECK_VEC(work->pos, 91.0F, 184.6F, -50.0F, 1e-3F);
    task->step(task);
    CHECK_VEC(work->pos, 91.0F, 184.2F, -49.0F, 1e-3F);
    work->pos.y = -9.9F;
    task->step(task);
    CHECK_LOG("%s", "");
    CHECK_NEAR(work->pos.y, -10.3F, 1e-4F);
    task->step(task);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 24);
}

TEST(its_spin_picks_the_face)
{
    struct task_work *work = &MADE(3)->body.work;

    begin(cannon_left_step);
    place(&work->pos, 1.0F, 2.0F, 3.0F);
    VARS(work)->spin = 0x4000;
    confetti_draw(work);
    VARS(work)->spin = 0x4004;
    confetti_draw(work);
    VARS(work)->spin = 0x400b;
    confetti_draw(work);
    CHECK_PTR(drawn[0].what, &confetti_model_0);
    CHECK_PTR(drawn[1].what, &confetti_model_1);
    CHECK_PTR(drawn[2].what, &confetti_model_0);
    CHECK_VEC(drawn[0].at, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    CHECK_POPPED();
}

TEST(a_paused_stage_holds_the_confetti)
{
    struct task *task;

    begin(cannon_left_step);
    DICE(0.5);
    cannon_fire(SELF, CANNON_LEFT);
    task = &MADE(0)->task;
    SELF->draw(SELF);
    CHECK_INT(WORK->flags & CANNON_HELD, CANNON_HELD);
    CHECK_LOG("step children;");
    task->step(task);
    CHECK_INT(task->work->tick, 0);
    CHECK_INT(draws, 2);
    SELF->step(SELF);
    CHECK_INT(WORK->flags & CANNON_HELD, 0);
    task->step(task);
    CHECK_INT(task->work->tick, 1);
}

TEST(it_draws_turned_and_tilted)
{
    begin(cannon_left_step);
    WORK->ang.x = 0x4000;
    WORK->ang.y = 0x4000;
    SELF->draw(SELF); /* a point tilts about x, then turns about y */
    CHECK_PTR(drawn[0].what, &cannon_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    CHECK_VEC(drawn[0].y, 1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_POPPED();
}
