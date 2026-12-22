/* modules/al_race/palm.c: things of the course that are only drawn */
#include "check.h"

#include "al_race/palm.c"

#include "things.h"

static NJS_MODEL models[3];

/* what init's task draws, and where */
static const void *draws_with(void (*init)(struct task *))
{
    int before;

    world_begin();
    memset(&WORK->ang, 0, sizeof WORK->ang);
    init(SELF);
    CHECK_PTR(SELF->step, race_palm_draw);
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

TEST(a_palm)
{
    dat_0cbd0f40.model = &models[0];
    CHECK_PTR(draws_with(race_palm_init), &dat_0cbd0f40);
}
