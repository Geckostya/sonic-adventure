/* modules/al_race/flower.c: things of the course that are only drawn */
#include "check.h"

#include "al_race/flower.c"

#include "things.h"

static NJS_MODEL models[3];

/* what init's task draws, and where */
static const void *draws_with(void (*init)(struct task *))
{
    int before;

    world_begin();
    memset(&WORK->ang, 0, sizeof WORK->ang);
    init(SELF);
    CHECK_PTR(SELF->step, flower_draw);
    before = draws;
    SELF->step(SELF);
    CHECK_INT(draws, before + 1);
    CHECK_FLOAT(drawn[before].at.x, 10.0F);
    CHECK_FLOAT(drawn[before].at.y, 20.0F);
    CHECK_FLOAT(drawn[before].at.z, 30.0F);
    CHECK_POPPED();
    far_away = TRUE;
    SELF->step(SELF);
    far_away = FALSE;
    frame_step = 1;
    SELF->step(SELF);
    frame_step = 0;
    CHECK_INT(draws, before + 1);
    return drawn[before].what;
}

TEST(two_flowers)
{
    dat_0cbc1730.model = &models[0];
    dat_0cbc0fd0.model = &models[1];
    CHECK_PTR(draws_with(white_flower_init), &models[0]);
    CHECK_PTR(draws_with(purple_flower_init), &models[1]);
}

TEST(a_flower_turns_about_y_then_x_then_z)
{
    NJS_POINT3 x = {1.0F, 0.0F, 0.0F};
    struct angles ang = {0x4000, 0x4000, 0x4000};

    world_begin();
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    flower_turn_z(&ang);
    flower_turn_x(&ang);
    flower_turn_y(&ang);
    njCalcPoint(NULL, &x, &x);
    CHECK_VEC(x, -1.0F, 0.0F, 0.0F, 1e-5F);
}
