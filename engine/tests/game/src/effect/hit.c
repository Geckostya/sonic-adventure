/* src/effect/hit.c: the flashes of hits, and lightning */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/hit.c"
#undef rand

#include "src/effect/puffs.h"

#define TURNED (0x2000 - 0x800)

TEST(a_hit)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};

    puff_setup(&hit_pool);
    CHECK_INT(hit_anim.frames, 8);
    randoms[0] = QUARTER;
    randoms[1] = HALF;
    puff.pos = pos;
    puff.speed.x = 9.0F;
    hit_create(&pos, 2.0F);
    CHECK(puff_step == hit_step);
    /* it goes to 0, not pos, and keeps the speed the particle had */
    check_vector(&puff.pos, 0.0F, 0.0F, 0.0F);
    CHECK_FLOAT(puff.speed.x, 9.0F);
    CHECK_FLOAT(puff.scale, 2.0F);
    CHECK_FLOAT(puff.time, 1.0F);
    CHECK_NEAR(puff.ang, TURNED, 1);
    check_white();
    CHECK_PTR(DUST(&puff)->params, &hit_defaults);
    none_free = TRUE;
    hit_create(&pos, 2.0F);
    hit_create_from(&given);
    CHECK_INT(random_next, 2);
}

TEST(a_hit_from_params)
{
    puff_setup(&hit_pool);
    hit_create_from(&given);
    check_given(2.0F, 0.0F, TURNED);
    check_moves(0.5F, 3.0F, 7);
}

TEST(lightning)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    int i;

    puff_setup(&lightning_pool);
    CHECK_INT(lightning_anim.frames, 8);
    puff.ang = 5;
    lightning_create(&pos, 2.0F);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(puff.scale, 0.3F, 0.0001F);
    CHECK_FLOAT(puff.time, 0.0F);
    CHECK_INT(puff.ang, 0);
    check_white();
    for (i = 0; i < 8; i++) {
        puff_step(&puff, &pool_made);
        CHECK_INT(puff.frame, i);
        CHECK_INT(kills, 0);
    }
    puff_step(&puff, &pool_made);
    CHECK_INT(puff.frame, 7);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(puff.time, 8.0F);
    none_free = TRUE;
    lightning_create(&pos, 2.0F);
}
