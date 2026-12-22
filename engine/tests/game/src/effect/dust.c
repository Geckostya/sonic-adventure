/* src/effect/dust.c: puffs of dust */
#include <stdlib.h>

static int randoms[4];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 4];
}

#include "check.h"

#define rand test_rand
#include "effect/dust.c"
#undef rand

#define HALF ((RAND_MAX + 1) / 2)

static struct particle_pool plain, glow;
static struct particle puff;
static struct particle_pool *asked;
static Bool none_free;
static int kills;

struct particle *particle_alloc(struct particle_pool *pool,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    CHECK(step == dust_step);
    asked = pool;
    return none_free ? NULL : &puff;
}

void particle_kill(struct particle *particle)
{
    CHECK_PTR(particle, &puff);
    kills++;
}

static void setup(void)
{
    memset(&puff, 0, sizeof puff);
    plain.anim = &dust_anim;
    glow.anim = &dust_glow_anim;
    dust_pool.pool = &plain;
    dust_glow_pool.pool = &glow;
    none_free = FALSE;
    kills = random_next = 0;
    asked = NULL;
    randoms[0] = randoms[2] = HALF;
    randoms[1] = randoms[3] = HALF / 2;
}

static void check_vector(const NJS_VECTOR *vector, Float x, Float y, Float z)
{
    CHECK_NEAR(vector->x, x, 0.0001F);
    CHECK_NEAR(vector->y, y, 0.0001F);
    CHECK_NEAR(vector->z, z, 0.0001F);
}

TEST(the_pools_of_dust)
{
    CHECK_INT(dust_anim.frames, 10);
    CHECK_INT(dust_glow_anim.frames, 10);
    CHECK_PTR(dust_pool.anim, &dust_anim);
    CHECK_PTR(dust_glow_pool.anim, &dust_glow_anim);
    CHECK_INT(dust_anim.dst_blend, NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(dust_glow_anim.dst_blend, NJD_COLOR_BLENDING_ONE);
    CHECK_INT(dust_glow_anim.src_blend, NJD_COLOR_BLENDING_SRCALPHA);
}

TEST(a_white_puff)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};

    setup();
    dust_create(&pos, &speed, 2.0F);
    CHECK_PTR(asked, &plain);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    check_vector(&puff.speed, 4.0F, 5.0F, 6.0F);
    CHECK_NEAR(puff.scale, 0.3F, 0.0001F);
    CHECK_FLOAT(puff.time, 3.0F);
    CHECK_NEAR(puff.ang, 0x4000, 1);
    CHECK_FLOAT(puff.color.a, 1.0F);
    CHECK_FLOAT(puff.color.r, 1.0F);
    CHECK_FLOAT(puff.color.g, 1.0F);
    CHECK_FLOAT(puff.color.b, 1.0F);
    CHECK_PTR(DUST(&puff)->params, &dust_defaults);
    none_free = TRUE;
    dust_create(&pos, &speed, 2.0F);
    CHECK_INT(random_next, 2);
}

static void creates(void (*create)(struct dust_params *params),
                    struct particle_pool *pool)
{
    struct dust_params params = {2.0F,
                                 0.0F,
                                 0.0F,
                                 0.0F,
                                 0.0F,
                                 {1.0F, 2.0F, 3.0F},
                                 {4.0F, 5.0F, 6.0F},
                                 {0.1F, 0.2F, 0.3F, 0.4F}};

    setup();
    create(&params);
    CHECK_PTR(asked, pool);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    check_vector(&puff.speed, 4.0F, 5.0F, 6.0F);
    CHECK_NEAR(puff.scale, 0.3F, 0.0001F);
    CHECK_FLOAT(puff.time, 3.0F);
    CHECK_NEAR(puff.ang, 0x4000, 1);
    CHECK_FLOAT(puff.color.a, 0.1F);
    CHECK_FLOAT(puff.color.r, 0.2F);
    CHECK_FLOAT(puff.color.g, 0.3F);
    CHECK_FLOAT(puff.color.b, 0.4F);
    CHECK_PTR(DUST(&puff)->params, &params);
    none_free = TRUE;
    create(&params);
    CHECK_INT(random_next, 2);
}

TEST(a_puff_from_params)
{
    creates(dust_create_from, &plain);
    creates(dust_create_glow, &glow);
}

TEST(a_puff_steps_by_its_params)
{
    struct dust_params params = {1.0F, 2.0F, 0.5F, 0.25F, 1.0F};

    setup();
    DUST(&puff)->params = &params;
    puff.time = 5.75F;
    puff.speed.x = 4.0F;
    puff.speed.y = 8.0F;
    puff.speed.z = -4.0F;
    dust_step(&puff, &plain);
    CHECK_INT(puff.frame, 5);
    CHECK_FLOAT(puff.time, 6.25F);
    check_vector(&puff.speed, 3.0F, 7.0F, -3.0F);
    check_vector(&puff.pos, 3.0F, 7.0F, -3.0F);
    CHECK_NEAR(puff.scale, 0.3F, 0.0001F);
    dust_step(&puff, &plain); /* twice as fast from frame 6 */
    CHECK_INT(puff.frame, 6);
    CHECK_FLOAT(puff.time, 7.25F);
    check_vector(&puff.pos, 5.25F, 13.25F, -5.25F);
    puff.time = 6.0F;
    dust_step(&puff, &plain);
    CHECK_FLOAT(puff.time, 7.0F);
    puff.time = 9.9F;
    dust_step(&puff, &plain);
    CHECK_INT(puff.frame, 9);
    CHECK_INT(kills, 0);
    puff.time = 10.0F;
    puff.scale = 1.0F;
    dust_step(&puff, &plain);
    CHECK_INT(puff.frame, 9);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(puff.scale, 1.0F);
}

TEST(a_puff_rises)
{
    setup();
    puff.time = 5.9F;
    dust_rise_step(&puff, &plain);
    CHECK_INT(puff.frame, 5);
    CHECK_NEAR(puff.time, 6.09F, 0.0001F);
    CHECK_NEAR(puff.scale, 0.0057F, 0.00001F);
    check_vector(&puff.pos, 0.0F, 0.3F, 0.1F);
    dust_rise_step(&puff, &plain);
    CHECK_INT(puff.frame, 6);
    CHECK_NEAR(puff.time, 6.66F, 0.0001F);
    puff.time = 6.0F;
    dust_rise_step(&puff, &plain);
    CHECK_NEAR(puff.time, 6.57F, 0.0001F);
    puff.time = 9.0F;
    dust_rise_step(&puff, &plain);
    CHECK_INT(kills, 0);
    puff.time = 10.0F;
    dust_rise_step(&puff, &plain);
    CHECK_INT(kills, 1);
    CHECK_INT(puff.frame, 9);
    CHECK_NEAR(puff.pos.y, 1.2F, 0.0001F);
}

TEST(a_puff_grows)
{
    setup();
    puff.time = 1.0F;
    dust_grow_step(&puff, &plain);
    CHECK_INT(puff.frame, 1);
    CHECK_NEAR(puff.time, 1.158333F, 0.0001F);
    CHECK_NEAR(puff.scale, 0.0969F, 0.0001F);
    puff.time = 9.5F;
    dust_grow_step(&puff, &plain);
    CHECK_INT(puff.frame, 9);
    CHECK_INT(kills, 0);
    puff.time = 10.0F;
    dust_grow_step(&puff, &plain);
    CHECK_INT(puff.frame, 9);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(puff.time, 10.0F);
}
