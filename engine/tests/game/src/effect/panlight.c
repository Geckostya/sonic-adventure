/* src/effect/panlight.c: glows that fade as they go */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/panlight.c"
#undef rand

#include "src/effect/puffs.h"

TEST(a_panlight)
{
    puff_setup(&panlight_pool);
    CHECK_INT(panlight_anim.frames, 1);
    panlight_create(&given);
    check_given(0.3F, 0.0F, 0x8000);
    CHECK_INT(puff.frame, 0);
    puff.color.a = 0.06F;
    puff.speed.x = 4.0F;
    puff.speed.y = 8.0F;
    puff.speed.z = -4.0F;
    puff.scale = 2.0F;
    puff_step(&puff, &pool_made);
    CHECK_NEAR(puff.color.a, 0.01F, 0.0001F);
    check_vector(&puff.speed, 3.0F, 7.0F, -3.0F);
    check_vector(&puff.pos, 4.0F, 9.0F, 0.0F);
    CHECK_NEAR(puff.scale, 2.0F - (2.0F * 3.0F * 0.015F), 0.0001F);
    CHECK_INT(kills, 0);
    puff_step(&puff, &pool_made);
    CHECK_INT(kills, 1);
    check_vector(&puff.pos, 4.0F, 9.0F, 0.0F);
    given.rate = 0.0F;
    puff.color.a = 0.0F;
    puff_step(&puff, &pool_made); /* at 0 it still goes on */
    CHECK_INT(kills, 1);
    none_free = TRUE;
    panlight_create(&given);
    CHECK_INT(random_next, 1);
}
