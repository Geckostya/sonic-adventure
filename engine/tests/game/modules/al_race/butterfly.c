/* modules/al_race/butterfly.c: a butterfly that wanders about its place */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/butterfly.c"
#undef rand

#include "things.h"

static struct butterfly fly;
static int lines;

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof fly);
    return &fly;
}

void njControl3D(Uint32 flags)
{
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njSetConstantMaterial(NJS_ARGB *color)
{
}

void njDrawLine3D(NJS_POINT3COL *line, Int n, Uint32 attr)
{
    lines++;
    CHECK_VEC(line->p[0], 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_NEAR(line->p[1].y, 20.0F + fly.offset.y, 1e-5F);
}

static void begin(void)
{
    world_begin();
    memset(&fly, 0, sizeof fly);
    SELF->extra = NULL;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 5.0F, 2.0F, 0.0F);
    DICE(0.5);
    butterfly_init(SELF);
}

TEST(a_butterfly_flaps_nine_steps_each_way)
{
    int i;

    begin();
    CHECK_PTR(SELF->extra, &fly);
    CHECK_INT(fly.flap, 0x8000);
    butterfly_flap(SELF);
    CHECK_INT(fly.flap, 0x8000 + 0xeee);
    for (i = 0; i < 8; i++) {
        butterfly_flap(SELF);
    }
    /* a flap ends at its bound, and the next starts from there */
    CHECK_INT(fly.flap, 0);
    CHECK_NEAR(WORK->ang.z, 75 * 65536 / 360, 1.0F);
    for (i = 0; i < 9; i++) {
        butterfly_flap(SELF);
    }
    CHECK_INT(fly.flap, 0x8000);
    CHECK_NEAR(WORK->ang.z, -75 * 65536 / 360, 1.0F);
    fly.bob = 0x4000 - BOB_SPEED;
    butterfly_flap(SELF);
    CHECK_NEAR(fly.offset.y, 0.0F, 1e-3F);
    fly.bob = -BOB_SPEED;
    butterfly_flap(SELF);
    CHECK_NEAR(fly.offset.y, 1.15F, 1e-4F);
}

TEST(a_wander_s_speed_is_bounded)
{
    int i;

    begin();
    butterfly_wander(SELF);
    CHECK_INT(fly.speed_x, 0);
    CHECK_FLOAT(fly.offset.x, 0.0F);
    DICE(0.75, 0.25);
    butterfly_wander(SELF);
    CHECK_INT(fly.speed_x, 227);
    CHECK_INT(fly.speed_z, -227);
    CHECK_INT(fly.wander_x, 227);
    CHECK_INT(fly.wander_z, -227);
    /* two degrees a step at the most */
    for (i = 0; i < 3; i++) {
        DICE(0.75, 0.25);
        butterfly_wander(SELF);
    }
    CHECK_INT(fly.speed_x, 364);
    CHECK_INT(fly.speed_z, -364);
    DICE(0.5);
    fly.wander_x = 0x4000 - 364;
    fly.wander_z = 0xc000 + 364;
    butterfly_wander(SELF);
    CHECK_NEAR(fly.offset.x, 5.0F, 1e-4F);
    CHECK_NEAR(fly.offset.z, -5.0F, 1e-4F);
    /* a set entry with no speed keeps still */
    WORK->scl.y = 0.0F;
    DICE(0.99);
    butterfly_wander(SELF);
    CHECK_INT(fly.speed_x, 0);
}

TEST(a_butterfly_draws_two_pairs_of_wings)
{
    int i;

    begin();
    place(&fly.offset, 1.0F, 2.0F, 3.0F);
    butterfly_draw(SELF);
    CHECK_INT(draws, 4);
    for (i = 0; i < 4; i++) {
        CHECK_PTR(drawn[i].what, &dat_0cbc724c);
        CHECK_NEAR(drawn[i].at.y, 22.0F, 1e-5F);
    }
    /* a pair's roots mirror about z */
    CHECK_NEAR(drawn[0].at.x + drawn[1].at.x, 2 * drawn[0].at.x, 1e-2F);
    CHECK_NEAR(drawn[0].at.z - 33.0F, 33.0F - drawn[1].at.z, 1e-2F);
    CHECK_NEAR(drawn[2].at.z - 33.0F, 33.0F - drawn[3].at.z, 1e-2F);
    CHECK_POPPED();
    frame_step = 1;
    butterfly_draw(SELF);
    CHECK_INT(draws, 4);
    CHECK_INT(lines, 0);
}

TEST(a_butterfly_far_away_ends)
{
    begin();
    SELF->step(SELF);
    CHECK_LOG("%s", "");
    CHECK_INT(draws, 4);
    far_away = TRUE;
    SELF->step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 4);
    butterflies_init();
    butterfly_destroy(SELF);
}

TEST(the_editor_steps_and_restarts_it)
{
    begin();
    editing = TRUE;
    SELF->step = NULL;
    butterfly_init(SELF);
    CHECK_PTR(SELF->step, NULL);
    CHECK_INT(draws, 4);
    CHECK_INT(lines, 1);
    CHECK_INT(fly.flap, 0x8000 + 0xeee);
    butterfly_init(SELF);
    CHECK_INT(fly.flap, 0x8000 + 0xeee);
}
