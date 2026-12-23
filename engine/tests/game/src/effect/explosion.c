/* src/effect/explosion.c: a blast and its sparks */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/explosion.c"
#undef rand

#include "effect/dust.h"
#include "src/effect/puffs.h"

static struct task task;
static struct task_work work;
static int sounds, sparks, ended;
static Bool no_task;
static NJS_VECTOR spark_speed[3];

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    if (no_task) {
        return NULL;
    }
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

void task_kill(struct task *of)
{
    ended++;
}

int sound_play(int sound, int a, int b, int c)
{
    CHECK_INT(sound, SE_EXPLOSION);
    CHECK_INT(a, 0);
    CHECK_INT(b, 0);
    CHECK_INT(c, 0);
    sounds++;
    return 0;
}

void spark_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float unused)
{
    CHECK_PTR(pos, &work.pos);
    CHECK_FLOAT(unused, 1.0F);
    spark_speed[sparks++ % 3] = *speed;
}

static void setup(void)
{
    puff_setup(&explosion_pool);
    sounds = sparks = ended = 0;
    no_task = FALSE;
}

TEST(an_explosion)
{
    struct task_work at;
    int i;

    setup();
    CHECK_INT(explosion_anim.frames, 8);
    memset(&at, 0, sizeof at);
    at.pos.x = 1.0F;
    at.pos.y = 2.0F;
    at.pos.z = 3.0F;
    explosion_create(&at, 4.0F);
    CHECK_INT(sounds, 1);
    task.step(&task);
    CHECK_PTR(pool_asked, &pool_made);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(puff.scale, 4.0F);
    CHECK_FLOAT(puff.time, 0.0F);
    CHECK_NEAR(puff.ang, 0x8000, 1);
    check_white();
    CHECK_INT(sparks, 0);
    random_count = 3;
    random_next = 0;
    randoms[2] = 0;
    for (i = 1; i <= 17; i++) {
        task.step(&task);
        CHECK_INT(sparks, 3 * i);
    }
    check_vector(&spark_speed[1], 0.0F, -0.625F, -2.75F);
    CHECK_INT(work.mode, EXPLOSION_SPARK);
    task.step(&task);
    CHECK_INT(sparks, 51);
    CHECK_INT(ended, 0);
    task.step(&task);
    CHECK_INT(ended, 1);
}

TEST(the_sparks_ways)
{
    struct task_work at;

    setup();
    memset(&at, 0, sizeof at);
    explosion_create(&at, 1.0F);
    task.step(&task);
    random_count = 3;
    random_next = 0;
    randoms[0] = QUARTER;
    randoms[1] = HALF;
    randoms[2] = HALF + QUARTER;
    task.step(&task);
    check_vector(&spark_speed[0], -1.375F, 0.75F, 1.375F);
    check_vector(&spark_speed[2], -1.375F, 0.75F, 1.375F);
    VARS(&work)->time = 7.0F - 0.4F; /* at 7 they go on */
    task.step(&task);
    CHECK_FLOAT(VARS(&work)->time, 7.0F);
    CHECK_INT(work.mode, EXPLOSION_SPARK);
    CHECK_INT(sparks, 6);
}

TEST(an_explosion_without_a_particle_or_a_task)
{
    struct task_work at;

    setup();
    memset(&at, 0, sizeof at);
    none_free = TRUE;
    explosion_create_at(1.0F, 2.0F, 3.0F, 4.0F);
    CHECK_INT(sounds, 1);
    check_vector(&work.pos, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(work.scl.x, 4.0F);
    task.step(&task);
    CHECK_INT(random_next, 0);
    task.step(&task);
    CHECK_INT(sparks, 3);
    no_task = TRUE;
    explosion_create(&at, 1.0F);
    explosion_create_at(1.0F, 2.0F, 3.0F, 4.0F);
    CHECK_INT(sounds, 3);
}

TEST(the_blast_plays)
{
    int i;

    setup();
    explosion_create_at(1.0F, 2.0F, 3.0F, 4.0F);
    task.step(&task);
    for (i = 1; i <= 20; i++) {
        puff_step(&puff, &pool_made);
        CHECK_INT(kills, 0);
    }
    CHECK_INT(puff.frame, 7);
    puff.time = 8.0F;
    puff_step(&puff, &pool_made);
    CHECK_INT(kills, 1);
    CHECK_INT(puff.frame, 7);
    CHECK_FLOAT(puff.time, 8.0F);
}
