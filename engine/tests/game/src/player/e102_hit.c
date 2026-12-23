/* src/player/e102_hit.c: the flash and the sparks of E-102's hit */
#include <stdlib.h>

static int randoms[4];
static int random_next;

static int test_rand(void)
{
    return randoms[random_next++ % 4];
}

#include "check.h"

#define rand test_rand
#include "player/e102_hit.c"
#undef rand

static struct task pool, *killed;
static Bool no_pool;
static int flash_binds, spark_binds, pools, adds, kills, flashes;
static NJS_VECTOR first_speed;
static Float first_age, first_depth;
static struct sprite_desc made;

void sprite_bind(NJS_TEXLIST *texlist, const struct sprite_frame *frames,
                 int flags)
{
    CHECK_PTR(texlist, &e102hit_texlist);
    CHECK_INT(flags, 0);
    if (frames == hit_flash_frames) {
        flash_binds++;
    } else {
        CHECK_PTR(frames, hit_spark_frames);
        spark_binds++;
    }
}

struct task *sprite_pool_create(int count, struct sprite_motion *motion,
                                const struct sprite_frame *frames,
                                Bool (*step)(struct sprite_slot *slot,
                                             struct sprite_motion *motion,
                                             const struct sprite_frame *frames))
{
    CHECK_INT(count, 40);
    CHECK_FLOAT(motion->drag, 0.03F);
    CHECK_FLOAT(motion->gravity, 0.0F);
    CHECK_PTR(frames, hit_spark_frames);
    CHECK(step == NULL);
    pools++;
    return no_pool ? NULL : &pool;
}

static NJS_POINT3 at = {1.0F, 2.0F, 3.0F};

void sprite_pool_add(struct task *task, NJS_POINT3 *pos, NJS_VECTOR *speed,
                     Float age, Float depth)
{
    CHECK_PTR(task, &pool);
    CHECK_PTR(pos, &at);
    if (adds++ == 0) {
        first_speed = *speed;
        first_age = age;
        first_depth = depth;
    }
}

struct task *sprite_create(NJS_POINT3 *pos, struct sprite_desc *desc, int flags)
{
    CHECK_PTR(pos, &at);
    CHECK_INT(flags, SPRITE_MOVES);
    made = *desc;
    flashes++;
    return NULL;
}

void task_kill(struct task *task)
{
    killed = task;
    kills++;
}

TEST(init_makes_one_pool_however_often_it_runs)
{
    e102_hit_init();
    CHECK_INT(flash_binds, 1);
    CHECK_INT(spark_binds, 1);
    CHECK_INT(pools, 1);
    e102_hit_init();
    CHECK_INT(flash_binds, 2);
    CHECK_INT(spark_binds, 1);
    CHECK_INT(pools, 1);
}

TEST(free_ends_the_pool_once_and_init_makes_another)
{
    e102_hit_free();
    CHECK_INT(kills, 0);
    e102_hit_init();
    e102_hit_free();
    CHECK_INT(kills, 1);
    CHECK_PTR(killed, &pool);
    e102_hit_free();
    CHECK_INT(kills, 1);
    e102_hit_init();
    CHECK_INT(pools, 2);
}

TEST(a_hit_flashes_and_throws_20_sparks)
{
    randoms[0] = 0;
    randoms[1] = (RAND_MAX + 1) / 2;
    randoms[2] = (RAND_MAX + 1) / 4 * 3;
    randoms[3] = (RAND_MAX + 1) / 3;
    e102_hit_init();
    e102_hit_create(&at, 7.0F);
    CHECK_INT(flashes, 1);
    CHECK(made.step == NULL);
    CHECK_FLOAT(made.speed.x, 0.0F);
    CHECK_FLOAT(made.speed.y, 0.0F);
    CHECK_FLOAT(made.speed.z, 0.0F);
    CHECK_FLOAT(made.scale, 1.0F);
    CHECK_FLOAT(made.depth, 7.0F);
    CHECK_FLOAT(made.drag, 0.0F);
    CHECK_FLOAT(made.gravity, 0.0F);
    CHECK_PTR(made.frames, hit_flash_frames);
    CHECK_FLOAT(made.rate, 1.0F);
    CHECK_INT(adds, 20);
    CHECK_FLOAT(first_speed.x, -2.0F);
    CHECK_FLOAT(first_speed.y, 0.0F);
    CHECK_FLOAT(first_speed.z, 1.0F);
    CHECK_NEAR(first_age, 5.0F, 0.01F);
    CHECK_FLOAT(first_depth, 7.0F);
    randoms[0] = (RAND_MAX + 1) / 4;
    random_next = adds = 0;
    e102_hit_create(&at, 7.0F);
    CHECK_FLOAT(first_speed.x, -1.0F);
}

TEST(a_hit_with_no_pool_only_flashes)
{
    no_pool = TRUE;
    e102_hit_init();
    e102_hit_create(&at, 0.0F);
    CHECK_INT(flashes, 1);
    CHECK_INT(adds, 0);
    /* and init tries again */
    e102_hit_init();
    CHECK_INT(pools, 2);
}
