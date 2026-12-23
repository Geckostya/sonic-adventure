/* modules/al_race/coconut.c: a coconut that bounces to rest */
#include "check.h"

#include "al_race/coconut.c"

#include "things.h"

static NJS_MODEL model;
static int bounces = 3; /* until it lies still */

Bool object_bounce(NJS_POINT3 *pos, NJS_VECTOR *speed, NJS_VECTOR *bounce,
                   Float offset)
{
    CHECK_PTR(pos, &WORK->pos);
    CHECK_FLOAT(bounce->y, 0.5F);
    CHECK_FLOAT(offset, 2.7F);
    say("bounce;");
    return --bounces > 0;
}

static void begin(void)
{
    world_begin();
    memset(&WORK->ang, 0, sizeof WORK->ang);
    dat_0cbd12e8.model = &model;
    coconut_init(SELF);
}

TEST(a_coconut_comes_to_rest)
{
    int i;

    begin();
    CHECK_VEC(COCONUT(SELF)->speed, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_PTR(COCONUT(SELF)->knocker, NULL);
    for (i = 0; i < 6; i++) {
        coconut_step(SELF);
    }
    CHECK_LOG("bounce;bounce;bounce;");
    CHECK_INT(registers, 3);
    CHECK_INT(draws, 6);
    CHECK_PTR(drawn[0].what, &model);
    CHECK_FLOAT(drawn[0].at.x, 10.0F);
    CHECK_POPPED();
    /* and a Chao knocks it loose */
    hitter = thing(0);
    coconut_step(SELF);
    CHECK_PTR(COCONUT(SELF)->knocker, thing(0));
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 3);
    bounces = 2;
    for (i = 0; i < 2; i++) {
        coconut_step(SELF);
    }
    CHECK_LOG("bounce;bounce;");
}

TEST(an_edited_coconut_hangs)
{
    editing = TRUE;
    begin();
    CHECK_PTR(WORK->collision, NULL);
    coconut_step(SELF);
    CHECK_LOG("%s", "");
    CHECK_INT(draws, 1);
    far_away = TRUE;
    coconut_step(SELF);
    far_away = FALSE;
    frame_step = 1;
    coconut_step(SELF);
    CHECK_INT(draws, 1);
}

TEST(it_turns_about_y_then_x_then_z)
{
    NJS_POINT3 x = {1.0F, 0.0F, 0.0F};
    struct angles ang = {0x4000, 0x4000, 0x4000};

    begin();
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    coconut_turn_z(&ang);
    coconut_turn_x(&ang);
    coconut_turn_y(&ang);
    njCalcPoint(NULL, &x, &x);
    /* x to -z, -z to y, y to -x */
    CHECK_VEC(x, -1.0F, 0.0F, 0.0F, 1e-5F);
}
