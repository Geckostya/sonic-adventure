/* what the tests of the effects that make particles from dust_params share:
 * a particle, a pool, and checks of what a create leaves. include it after
 * the game's file */
#ifndef TESTS_GAME_EFFECT_PUFFS_H
#define TESTS_GAME_EFFECT_PUFFS_H

#define HALF ((RAND_MAX + 1) / 2)
#define QUARTER ((RAND_MAX + 1) / 4)

static struct particle puff;
static struct particle_pool pool_made;
static struct particle_pool *pool_asked;
static void (*puff_step)(struct particle *particle, struct particle_pool *pool);
static Bool none_free;
static int kills;
static struct dust_params given;

struct particle *particle_alloc(struct particle_pool *pool,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    pool_asked = pool;
    puff_step = step;
    return none_free ? NULL : &puff;
}

void particle_kill(struct particle *particle)
{
    CHECK_PTR(particle, &puff);
    kills++;
}

/* the first random is a half, the second a quarter, and so on */
static void puff_setup(struct particle_pool_spec *spec)
{
    static const struct dust_params params = {2.0F,
                                              3.0F,
                                              0.5F,
                                              0.25F,
                                              1.0F,
                                              {1.0F, 2.0F, 3.0F},
                                              {4.0F, 5.0F, 6.0F},
                                              {0.1F, 0.2F, 0.3F, 0.4F}};

    memset(&puff, 0, sizeof puff);
    memset(&pool_made, 0, sizeof pool_made);
    puff.frame = 77;
    puff.time = 77.0F;
    pool_made.anim = spec->anim;
    spec->pool = &pool_made;
    pool_asked = NULL;
    puff_step = NULL;
    none_free = FALSE;
    kills = 0;
    given = params;
    random_next = 0;
    random_count = 2;
    randoms[0] = HALF;
    randoms[1] = QUARTER;
}

static void check_vector(const NJS_VECTOR *vector, Float x, Float y, Float z)
{
    CHECK_NEAR(vector->x, x, 0.001F);
    CHECK_NEAR(vector->y, y, 0.001F);
    CHECK_NEAR(vector->z, z, 0.001F);
}

/* the puff is as given says */
static void check_given(Float scale, Float time, Angle ang)
{
    CHECK_PTR(pool_asked, &pool_made);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    check_vector(&puff.speed, 4.0F, 5.0F, 6.0F);
    CHECK_NEAR(puff.scale, scale, 0.0001F);
    CHECK_NEAR(puff.time, time, 0.0001F);
    CHECK_NEAR(puff.ang, ang, 1);
    CHECK_FLOAT(puff.color.a, 0.1F);
    CHECK_FLOAT(puff.color.r, 0.2F);
    CHECK_FLOAT(puff.color.g, 0.3F);
    CHECK_FLOAT(puff.color.b, 0.4F);
    CHECK_PTR(DUST(&puff)->params, &given);
}

static void check_white(void)
{
    CHECK_FLOAT(puff.color.a, 1.0F);
    CHECK_FLOAT(puff.color.r, 1.0F);
    CHECK_FLOAT(puff.color.g, 1.0F);
    CHECK_FLOAT(puff.color.b, 1.0F);
}

/* a step keeps three quarters of the speed, lifts it by 1 and moves. from
 * frame `last` on, the puff ends */
static void check_moves(Float rate, Float growth, int last)
{
    puff.time = 1.75F;
    puff.scale = 1.0F;
    puff.speed.x = 4.0F;
    puff.speed.y = 8.0F;
    puff.speed.z = -4.0F;
    puff_step(&puff, &pool_made);
    CHECK_INT(puff.frame, 1);
    CHECK_NEAR(puff.time, 1.75F + rate, 0.0001F);
    check_vector(&puff.speed, 3.0F, 7.0F, -3.0F);
    check_vector(&puff.pos, 4.0F, 9.0F, 0.0F);
    CHECK_NEAR(puff.scale, 1.0F + growth, 0.0001F);
    puff.time = (Float)last + 0.99F;
    puff_step(&puff, &pool_made);
    CHECK_INT(puff.frame, last);
    CHECK_INT(kills, 0);
    puff.time = (Float)last + 1.0F;
    puff.scale = 9.0F;
    puff_step(&puff, &pool_made);
    CHECK_INT(puff.frame, last);
    CHECK_INT(kills, 1);
    CHECK_FLOAT(puff.scale, 9.0F);
}

#endif
