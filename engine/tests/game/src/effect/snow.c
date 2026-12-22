/* src/effect/snow.c: puffs of snow */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/snow.c"
#undef rand

#include "src/effect/puffs.h"

/* 45 degrees, less half of 22.5 */
#define TURNED (0x2000 - 0x800)

TEST(a_puff_of_snow)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};

    puff_setup(&snow_pool);
    CHECK_INT(snow_anim.frames, 8);
    randoms[0] = QUARTER;
    randoms[1] = HALF;
    snow_create(&pos, &speed, 2.0F);
    CHECK(puff_step == snow_step);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    check_vector(&puff.speed, 4.0F, 5.0F, 6.0F);
    CHECK_FLOAT(puff.scale, 2.0F);
    CHECK_FLOAT(puff.time, 1.0F);
    CHECK_NEAR(puff.ang, TURNED, 1);
    check_white();
    CHECK_PTR(SNOW(&puff)->params, &snow_defaults);
    none_free = TRUE;
    snow_create(&pos, &speed, 2.0F);
    snow_create_from(&given);
    CHECK_INT(random_next, 2);
}

TEST(snow_from_params)
{
    puff_setup(&snow_pool);
    randoms[0] = QUARTER;
    randoms[1] = HALF;
    snow_create_from(&given);
    check_given(2.0F, 1.0F, TURNED);
    check_moves(0.5F, 3.0F, 7);
}
