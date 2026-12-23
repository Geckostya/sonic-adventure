/* src/player/e102_smoke.c: E-102's puffs of smoke */
#include <stdlib.h>

static int randoms[2];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 2];
}

#include "check.h"

#define rand test_rand
#include "player/e102_smoke.c"
#undef rand

static struct particle_pool pool;
static struct particle puff;
static Bool none_free;
static int kills;

struct particle_pool *particle_pool_create(struct particle_anim *anim,
                                           Uint32 size)
{
    CHECK_PTR(anim, &smoke_anim);
    CHECK_INT(size, 0);
    pool.anim = anim;
    return &pool;
}

struct particle *particle_alloc(struct particle_pool *from,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    CHECK_PTR(from, &pool);
    CHECK(step == smoke_step);
    return none_free ? NULL : &puff;
}

void particle_kill(struct particle *particle)
{
    CHECK_PTR(particle, &puff);
    kills++;
}

static void create(void)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};

    e102_smoke_init();
    e102_smoke_create(&pos, &speed, 0.5F);
}

TEST(a_puff_starts_as_it_is_given)
{
    randoms[0] = randoms[1] = (RAND_MAX + 1) / 2;
    create();
    CHECK_FLOAT(puff.pos.x, 1.0F);
    CHECK_FLOAT(puff.pos.y, 2.0F);
    CHECK_FLOAT(puff.pos.z, 3.0F);
    CHECK_FLOAT(puff.speed.x, 4.0F);
    CHECK_FLOAT(puff.speed.y, 5.0F);
    CHECK_FLOAT(puff.speed.z, 6.0F);
    CHECK_FLOAT(puff.scale, 0.5F);
    CHECK_FLOAT(puff.time, 2.0F);
    CHECK_INT(puff.ang, 0x2000 - 0x800);
    CHECK_FLOAT(puff.color.a, 1.0F);
    CHECK_FLOAT(puff.color.r, 1.0F);
    CHECK_FLOAT(puff.color.g, 1.0F);
    CHECK_FLOAT(puff.color.b, 1.0F);
    CHECK_PTR(SMOKE(&puff)->params, &smoke_params);
}

TEST(chance_keeps_a_puff_in_its_first_four_frames)
{
    create();
    CHECK_FLOAT(puff.time, 0.0F);
    CHECK_INT(puff.ang, 0x2000);
    randoms[0] = randoms[1] = RAND_MAX;
    create();
    CHECK(puff.time < 4.0F && puff.time > 3.99F);
    CHECK_INT(puff.ang, 0x1001);
}

TEST(no_puff_comes_from_a_full_pool)
{
    none_free = TRUE;
    puff.scale = 9.0F;
    create();
    CHECK_FLOAT(puff.scale, 9.0F);
    CHECK_INT(random_next, 0);
}

TEST(a_puff_drags_rises_and_grows)
{
    create();
    smoke_step(&puff, &pool);
    CHECK_INT(puff.frame, 0);
    CHECK_FLOAT(puff.time, smoke_params.rate);
    CHECK_NEAR(puff.speed.x, 4.0F * (1.0F - smoke_params.drag), 1e-5F);
    CHECK_NEAR(puff.speed.y,
               (5.0F * (1.0F - smoke_params.drag)) + smoke_params.lift, 1e-5F);
    CHECK_NEAR(puff.speed.z, 6.0F * (1.0F - smoke_params.drag), 1e-5F);
    CHECK_NEAR(puff.pos.x, 1.0F + puff.speed.x, 1e-5F);
    CHECK_NEAR(puff.pos.y, 2.0F + puff.speed.y, 1e-5F);
    CHECK_NEAR(puff.pos.z, 3.0F + puff.speed.z, 1e-5F);
    CHECK_NEAR(puff.scale, 0.5F + smoke_params.growth, 1e-5F);
    CHECK_INT(kills, 0);
}

TEST(a_puff_ends_past_its_last_frame_without_moving)
{
    create();
    puff.time = 7.9F;
    smoke_step(&puff, &pool);
    CHECK_INT(puff.frame, 7);
    CHECK_INT(kills, 0);
    puff.time = 8.0F;
    puff.pos.x = 50.0F;
    smoke_step(&puff, &pool);
    CHECK_INT(puff.frame, 7);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(puff.pos.x, 50.0F);
    CHECK_FLOAT(puff.time, 8.0F);
}
