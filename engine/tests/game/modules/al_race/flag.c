/* modules/al_race/flag.c: a flag that waves */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/flag.c"
#undef rand

#include "things.h"

static Float shown;
static NJS_POINT3 x;
static NJS_MOTION wave = {.nbFrame = 11};

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_POINT3 one = {1.0F, 0.0F, 0.0F};

    CHECK_PTR(action, &dat_0cbd2278);
    njCalcPoint(NULL, &one, &x);
    shown = frame;
    draws++;
}

TEST(a_flag_waves_from_a_random_frame)
{
    int i;

    world_begin();
    WORK->ang.y = 0x1234; /* which it doesn't heed */
    dat_0cbd2278.motion = &wave;
    DICE(0.75);
    flag_init(SELF);
    flag_step(SELF);
    CHECK_FLOAT(shown, 8.5F);
    CHECK_VEC(x, 10.0F + njCos(0x7000), 20.0F, 30.0F - njSin(0x7000), 1e-4F);
    flag_step(SELF);
    CHECK_FLOAT(shown, 9.5F);
    flag_step(SELF);
    CHECK_FLOAT(shown, 0.5F);
    CHECK_POPPED();
    far_away = TRUE;
    for (i = 0; i < 4; i++) {
        flag_step(SELF);
    }
    CHECK_INT(draws, 3);
    far_away = FALSE;
    frame_step = 1;
    flag_step(SELF);
    CHECK_INT(draws, 3);
    frame_step = 0;
    flag_draw(SELF);
    CHECK_FLOAT(shown, 5.5F);
}
