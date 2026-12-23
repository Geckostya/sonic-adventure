/* modules/shooting/arm.c: the arm that swings until it is touched */
#include "check.h"

#include "shooting/arm.c"

#include "modules/shooting/foes.h"

TEST(it_swings)
{
    int i;

    foe_begin(arm_step, COLLISION_ITEM, 1);
    WORK->collision->hit = NULL;
    for (i = 0; i < 50; i++) {
        foe_step(1);
        CHECK_FLOAT(shown, (Float)(i % 20));
        CHECK_LOG("step children;");
    }
    CHECK_INT(draws, 50);
    CHECK_INT(registers, 50);
    CHECK_PTR(drawn[0].what, &arm_action);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_HELD();
    frame_step = 1;
    SELF->draw(SELF);
    frame_step = 0;
    event = TRUE;
    SELF->draw(SELF);
    CHECK_INT(draws, 50);
    CHECK_POPPED();
    SELF->destructor(SELF);
    CHECK_LOG("end;");
}

TEST(any_touch_bursts_it)
{
    foe_begin(arm_step, COLLISION_ITEM, 1);
    shooting_score = 7;
    touch(WORK->collision, &players[1].task);
    foe_step(1);
    CHECK_LOG("let go;bomb 3;sound %d;step children;", SE_SHOT_DOWN);
    CHECK_INT(shooting_score, 57);
    CHECK_INT(registers, 1);
    foe_step(1);
    CHECK_LOG("placement kill;step children;");
    CHECK_INT(shooting_score, 57);
}

TEST(it_goes_as_the_course_ends)
{
    foe_begin(arm_step, COLLISION_ITEM, 1);
    shooting_stage_mode = SHOOTING_CLEAR;
    CHECK_HELD();
    foe_step(1);
    CHECK_LOG("placement kill;step children;");
    CHECK_INT(shooting_score, 0);
}
