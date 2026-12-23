/* modules/al_race/bow_chao.c: a Chao that bows by the hall's door */
#include "check.h"

#include "al_race/bow_chao.c"

#include "things.h"

static int opening;
static Float shown;
static NJS_POINT3 up;
static NJS_MOTION bow = {.nbFrame = 3};

Bool door_opening(void)
{
    return opening;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_POINT3 one = {1.0F, 1.0F, 0.0F};

    CHECK_PTR(action, &dat_0cbd2ee4);
    njCalcPoint(NULL, &one, &up);
    shown = frame;
    draws++;
}

static void begin(void)
{
    world_begin();
    memset(&WORK->ang, 0, sizeof WORK->ang);
    dat_0cbd2ee4.motion = &bow;
    bow_chao_init(SELF);
}

static void step(int count)
{
    while (count--) {
        bow_chao_step(SELF);
    }
}

TEST(it_bows_as_the_door_opens)
{
    begin();
    WORK->ang.y = 0x4000;
    step(5);
    CHECK_FLOAT(shown, 0.0F);
    CHECK_INT(draws, 5);
    CHECK_INT(registers, 5);
    CHECK_VEC(up, 10.0F, 22.0F, 28.0F, 1e-4F);
    opening = 1;
    step(1);
    opening = 0;
    CHECK_FLOAT(shown, 0.0F);
    step(9);
    CHECK_NEAR(shown, 1.98F, 1e-5F);
    step(1);
    CHECK_FLOAT(shown, 0.0F);
    step(5);
    CHECK_FLOAT(shown, 0.0F);
    CHECK_POPPED();
}

TEST(it_bows_to_a_touch)
{
    begin();
    WORK->collision->flags = COLLISION_HIT;
    step(2);
    CHECK_NEAR(shown, 0.22F, 1e-6F);
}

TEST(an_edited_one_stands_still)
{
    editing = TRUE;
    begin();
    CHECK_PTR(WORK->collision, NULL);
    opening = 1;
    step(5);
    CHECK_FLOAT(shown, 0.0F);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 5);
    frame_step = 1;
    step(1);
    CHECK_INT(draws, 5);
    frame_step = 0;
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 5);
}
