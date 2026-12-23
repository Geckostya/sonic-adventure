/* modules/shooting/renzako.c: a small craft that three hits send down */
#include "check.h"

#include "shooting/renzako.c"

#include "modules/shooting/foes.h"

TEST(it_holds_its_place)
{
    int i;

    foe_begin(renzako_step, COLLISION_ENEMY, 2);
    CHECK_FLOAT(WORK->collision->shapes[0].center.x, 20.0F);
    CHECK_FLOAT(WORK->collision->shapes[1].center.x, -20.0F);
    for (i = 0; i < 40; i++) {
        foe_step(1);
        CHECK_FLOAT(shown, (Float)(i % 15));
    }
    CHECK_INT(registers, 40);
    CHECK_PTR(drawn[0].what, &renzako_action);
    CHECK_HELD();
    frame_step = 1;
    SELF->draw(SELF);
    frame_step = 0;
    event = TRUE;
    SELF->draw(SELF);
    event = FALSE;
    CHECK_INT(draws, 40);
    WORK->ang.x = WORK->ang.y = WORK->ang.z = 0x4000;
    draws = 0;
    SELF->draw(SELF); /* z, then x, then y */
    CHECK_VEC(drawn[0].x, -1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_POPPED();
    SELF->destructor(SELF);
    CHECK_LOG("end;");
}

TEST(the_third_hit_sends_it_down)
{
    int i;

    foe_begin(renzako_step, COLLISION_ENEMY, 2);
    for (i = 0; i < 3; i++) {
        CHECK_INT(WORK->mode, RENZAKO_RUN);
        WORK->flags = COLLISION_DAMAGED;
        foe_step(1);
        CHECK_LOG("score 50;count;bomb 1;");
        WORK->flags = 0;
        if (i < 2) {
            foe_step(5);
        }
    }
    CHECK_INT(WORK->mode, RENZAKO_FALL);
    registers = 0;
    WORK->flags = COLLISION_DAMAGED; /* which no longer counts */
    for (i = 1; i <= 90; i++) {
        foe_step(1);
        CHECK_LOG("%s", i % 8 == 2 ? "bomb 1;" : "");
        CHECK_FLOAT(WORK->pos.y, 20.0F - (2.0F * i));
        CHECK_FLOAT(shown, (Float)((i + 12) % 15));
    }
    CHECK_INT(registers, 0);
    foe_step(1);
    CHECK_LOG("%s", "");
    foe_step(1);
    CHECK_LOG("placement kill;");
}

TEST(it_stays_as_the_course_ends)
{
    foe_begin(renzako_step, COLLISION_ENEMY, 2);
    shooting_stage_mode = SHOOTING_CLEAR;
    foe_step(2);
    CHECK_INT(WORK->mode, RENZAKO_RUN);
    CHECK_LOG("%s", "");
}
