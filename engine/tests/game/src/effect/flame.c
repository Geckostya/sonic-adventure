/* src/effect/flame.c: flames that rise */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/flame.c"
#undef rand

#include "src/effect/puffs.h"

/* 140 degrees, a quarter of the way from 100 to 260 */
#define TURNED 25486

TEST(a_flame)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};

    puff_setup(&flame_pool);
    CHECK_INT(flame_anim.frames, 10);
    flame_create(&pos, &speed, 2.0F);
    CHECK(puff_step == flame_step);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    check_vector(&puff.speed, 4.0F, 5.0F, 6.0F);
    CHECK_NEAR(puff.scale, 0.3F, 0.0001F);
    CHECK_FLOAT(puff.time, 2.5F);
    CHECK_NEAR(puff.ang, TURNED, 1);
    check_white();
    CHECK_PTR(FLAME(&puff)->params, &flame_defaults);
    none_free = TRUE;
    flame_create(&pos, &speed, 2.0F);
    flame_create_from(&given);
    CHECK_INT(random_next, 2);
}

TEST(a_flame_from_params)
{
    puff_setup(&flame_pool);
    flame_create_from(&given);
    check_given(0.3F, 2.5F, TURNED);
    check_moves(0.5F, 0.45F, 9);
}
