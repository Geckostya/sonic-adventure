/* modules/shooting/zako.c: a small craft a hit sends falling */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/zako.c"
#undef rand

#include "modules/shooting/foes.h"

static struct task_work camera;
struct task_work *camera_work = &camera;

static void begin(void)
{
    foe_begin(zako1_step, COLLISION_ENEMY, 1);
    place(&camera.pos, 10.0F, 20.0F, 30.0F);
}

TEST(it_holds_its_place)
{
    int i;

    begin();
    CHECK_FLOAT(WORK->collision->shapes[0].radius, 30.0F);
    for (i = 0; i < 40; i++) {
        foe_step(1);
        CHECK_FLOAT(shown, (Float)(i % 15));
    }
    CHECK_INT(draws, 40);
    CHECK_INT(registers, 40);
    CHECK_VEC(WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_LOG("%s", "");
    CHECK_HELD();
    SELF->destructor(SELF);
    CHECK_LOG("end;");
    CHECK_POPPED();
}

TEST(it_draws_simpler_from_afar)
{
    begin();
    camera.pos.z = 30.0F + 499.0F;
    foe_step(1);
    CHECK_PTR(drawn[0].what, &zako_near_action);
    camera.pos.z = 30.0F + 500.0F;
    foe_step(1);
    CHECK_PTR(drawn[1].what, &zako_far_action);
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 0x4000;
    SELF->draw(SELF); /* z, then x, then y */
    CHECK_VEC(drawn[2].x, -1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[2].y, 0.0F, 0.0F, 1.0F, 1e-5F);
}

TEST(a_hit_sends_it_falling)
{
    int i, bombs = 0;

    begin();
    foe_step(1);
    DICE(0.0, 0.5, 0.75);
    WORK->flags = COLLISION_DAMAGED;
    foe_step(1);
    CHECK_LOG("score 30;count;bomb 1;");
    CHECK_VEC(WORK->scl, -5.0F, 5.0F, 2.5F, 1e-3F);
    CHECK_INT(registers, 2);
    for (i = 1; i <= 120; i++) {
        foe_step(1);
        CHECK_LOG("%s", i % 8 == 0 ? "bomb 1;" : "");
        bombs += i % 8 == 0;
    }
    CHECK_INT(bombs, 15);
    CHECK_INT(registers, 2);
    /* 120 steps at 5 up, less 0.2 more each */
    CHECK_VEC(WORK->pos, 10.0F - 600.0F, 20.0F + 600.0F - 1428.0F,
              30.0F + 300.0F, 0.1F);
    CHECK_INT(WORK->mode, ZAKO_FALL);
    foe_step(1);
    CHECK_INT(WORK->mode, ZAKO_GONE);
    CHECK_LOG("%s", "");
    foe_step(1);
    CHECK_LOG("placement kill;");
}

TEST(it_goes_as_the_course_ends)
{
    begin();
    event = TRUE;
    shooting_stage_mode = SHOOTING_CLEAR;
    foe_step(1);
    CHECK_INT(WORK->mode, ZAKO_RUN);
    event = FALSE;
    foe_step(1);
    CHECK_LOG("placement kill;");
    CHECK_INT(draws, 0);
}
