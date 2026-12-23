/* src/effect/pools.c: the particle pools each stage makes */
#include "check.h"

#include "effect/pools.c"

static Uint16 stage_act;
static struct particle_pool pools[32];
static struct particle_anim anims[32];
static struct particle_anim *asked[32];
static Uint32 sizes[32];
static int made, inits;
static struct particle_pool *given;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

struct particle_pool *particle_pool_create(struct particle_anim *anim,
                                           Uint32 size)
{
    asked[made] = anim;
    sizes[made] = size;
    return &pools[made++];
}

static void init(struct particle_pool *pool)
{
    given = pool;
    inits++;
}

static void create(int stage)
{
    made = inits = 0;
    given = NULL;
    stage_act = (Uint16)((stage << 8) | 2);
    particle_create_pools();
}

TEST(every_stages_pools)
{
    static struct particle_pool_spec *const specs[] = {
        &flame_pool,         &dust_pool,     &dust_glow_pool, &explosion_pool,
        &bomb_pool,          &panlight_pool, &sparkle_pool,   &hit_pool,
        &rocket_thrust_pool, &splash_pool,   &snow_pool,      &lightning_pool};
    int i;

    for (i = 0; i < 12; i++) {
        specs[i]->anim = &anims[i];
        specs[i]->size = 100 + i;
    }
    bomb_pool.init = init;
    create(STAGE_WINDY);
    CHECK_INT(made, 12);
    for (i = 0; i < 12; i++) {
        CHECK_PTR(asked[i], &anims[i]);
        CHECK_INT(sizes[i], 100 + i);
        CHECK_PTR(specs[i]->pool, &pools[i]);
    }
    CHECK_INT(inits, 1);
    CHECK_PTR(given, &pools[4]);
}

static void check_stage(int stage, struct particle_pool_spec *spec)
{
    static struct particle_anim anim;

    spec->anim = &anim;
    spec->size = 7;
    create(stage);
    CHECK_INT(made, 13);
    CHECK_PTR(asked[12], &anim);
    CHECK_INT(sizes[12], 7);
    CHECK_PTR(spec->pool, &pools[12]);
}

TEST(a_stages_own_pools)
{
    check_stage(STAGE_TWINKLE, &twinkle_coaster_sparkle_pool);
    check_stage(STAGE_MOUNTAIN, &rock_burst_dust_pool);
    check_stage(STAGE_ICECAP, &snowman_snow_pool);
    check_stage(STAGE_CASINO, &water_smoke_pool);
    check_stage(STAGE_SHELTER, &final_puff_pool);
    check_stage(STAGE_CHAOS6, &chaos6_snow_pool);
    /* a common pool made a second time */
    check_stage(STAGE_CHAOS7, &splash_pool);
    check_stage(STAGE_ALIFE_SS, &sparkle_pool);
}

/* the lists the modules keep */
TEST(a_modules_list)
{
    static struct particle_pool_spec one, two;
    static const int stages[] = {STAGE_FINAL, STAGE_EGG_CARRIER,
                                 STAGE_EGG_CARRIER_INSIDE, STAGE_SUNABOARD,
                                 STAGE_ALIFE_RACE};
    struct particle_pool_spec **lists[5];
    int i;

    lists[0] = final_pools;
    lists[1] = lists[2] = egg_carrier_pools;
    lists[3] = sunaboard_pools;
    lists[4] = race_pools;
    for (i = 0; i < 5; i++) {
        create(stages[i]);
        CHECK_INT(made, i == 2 ? 14 : 12);
        lists[i][0] = &one;
        lists[i][1] = &two;
        lists[i][2] = NULL;
        create(stages[i]);
        CHECK_INT(made, 14);
        CHECK_PTR(two.pool, &pools[13]);
    }
}

TEST(the_other_stages_add_none)
{
    static const Uint8 own[] = {STAGE_TWINKLE, STAGE_MOUNTAIN, STAGE_ICECAP,
                                STAGE_CASINO,  STAGE_SHELTER,  STAGE_CHAOS6,
                                STAGE_CHAOS7,  STAGE_ALIFE_SS};
    int stage, i;

    for (stage = 0; stage < STAGE_COUNT; stage++) {
        for (i = 0; i < 8 && own[i] != stage; i++) {
        }
        create(stage);
        CHECK_INT(made, i < 8 ? 13 : 12);
    }
}
