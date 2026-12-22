/* src/effect/bomb.c: a bomb's puff */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/bomb.c"
#undef rand

#include "src/effect/puffs.h"

TEST(a_bomb)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    int i;

    puff_setup(&bomb_pool);
    CHECK_INT(bomb_anim.frames, 16);
    puff.ang = 5;
    bomb_create(&pos, 3.0F);
    CHECK_PTR(pool_asked, &pool_made);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(puff.scale, 1.5F);
    CHECK_FLOAT(puff.time, 0.0F);
    CHECK_INT(puff.ang, 0);
    check_white();
    for (i = 1; kills == 0; i++) {
        CHECK(i < 60);
        puff_step(&puff, &pool_made);
    }
    /* 38 steps to frame 15, then two of 0.8 */
    CHECK(i == 41 || i == 42);
    CHECK_INT(puff.frame, 15);
    puff.time = 14.9F;
    puff_step(&puff, &pool_made);
    CHECK_NEAR(puff.time, 15.3F, 0.0001F);
    CHECK_INT(puff.frame, 14);
    puff_step(&puff, &pool_made);
    CHECK_NEAR(puff.time, 16.1F, 0.0001F);
    puff.time = 15.0F;
    puff_step(&puff, &pool_made);
    CHECK_NEAR(puff.time, 15.8F, 0.0001F);
    CHECK_INT(kills, 1);
    none_free = TRUE;
    bomb_create(&pos, 3.0F);
}
