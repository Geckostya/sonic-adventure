/* src/effect/wind.c: the wind's gusts */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/wind.c"
#undef rand

#define HALF ((RAND_MAX + 1) / 2)

static struct task task;
static struct task_work work;
static int made, ended;
static Bool no_task;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 0);
    if (no_task) {
        return NULL;
    }
    made++;
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

void task_destroy(struct task *of)
{
    CHECK_PTR(of, &task);
    ended++;
}

Float float_wrap(Float value, Float period)
{
    return period == 0.0F ? 0.0F
                          : value - (period * (Float)(int)(value / period));
}

static void setup(void)
{
    wind_task = NULL;
    made = ended = random_next = 0;
    random_count = 1;
    randoms[0] = HALF;
    no_task = FALSE;
}

TEST(the_wind_starts_and_stops)
{
    Angle heading = 0x1234;
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    setup();
    CHECK_INT(wind_get_force(&pos, NULL), FALSE);
    no_task = TRUE;
    wind_set(2, &heading);
    CHECK_PTR(wind_task, NULL);
    no_task = FALSE;
    wind_set(2, NULL);
    CHECK_INT(work.submode, 2);
    CHECK_INT(work.ang.y, 32767);
    CHECK_FLOAT(work.pos.x, -100000.0F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_FLOAT(work.pos.z, -100000.0F);
    CHECK_INT(wind_get_force(&pos, NULL), TRUE);
    wind_set(3, &heading);
    CHECK_INT(made, 1);
    CHECK_INT(work.submode, 3);
    CHECK_INT(work.ang.y, 0x1234);
    wind_set(1, NULL);
    CHECK_INT(work.ang.y, 0x1234);
    wind_stop();
    wind_stop();
    CHECK_INT(ended, 1);
    CHECK_PTR(wind_task, NULL);
    wind_set(1, NULL);
    CHECK_INT(made, 2);
    task.destructor(&task);
    CHECK_PTR(wind_task, NULL);
}

TEST(the_winds_strength)
{
    static const Float strengths[] = {0.0F, 0.75F, 1.5F, 2.5F, 4.0F, 4.0F};
    int level;

    for (level = 0; level < 6; level++) {
        setup();
        wind_set((Sint8)level, NULL);
        task.step(&task);
        CHECK_FLOAT(work.scl.x, strengths[level]);
        CHECK_INT(work.ang.z, 364 - 146);
        CHECK_INT(work.ang.x, 218);
        CHECK_NEAR(work.scl.z, strengths[level] * 65536.0F / 218.0F, 0.01F);
    }
}

/* past a turn, the phase never comes back, so each step picks anew:
 * wind_step's @bug */
TEST(when_the_wind_picks_a_strength)
{
    setup();
    wind_set(2, NULL);
    task.step(&task);
    randoms[0] = 0;
    task.step(&task);
    CHECK_FLOAT(work.scl.x, 1.5F);
    CHECK_INT(work.ang.x, 436);
    work.ang.x = 0xffff;
    task.step(&task);
    CHECK_FLOAT(work.scl.x, 1.5F);
    work.ang.x = 0x10000;
    task.step(&task);
    CHECK_FLOAT(work.scl.x, 1.0F);
    CHECK_INT(work.ang.z, 364);
    CHECK_INT(work.ang.x, 0x10000 + 364);
}

TEST(the_winds_force)
{
    Angle heading = 0x4000;
    NJS_POINT3 pos = {-100000.0F, 0.0F, -99999.5F};
    NJS_VECTOR force;

    setup();
    wind_set(2, &heading);
    work.scl.x = 10.0F;
    work.scl.z = 100.0F;
    CHECK_INT(wind_get_force(&pos, &force), TRUE);
    CHECK_NEAR(force.x, 5.0F, 0.01F); /* half a turn: half strength */
    CHECK_FLOAT(force.y, 0.0F);
    CHECK_NEAR(force.z, 0.0F, 0.01F);
    work.ang.x = 0x4000; /* three quarters: none */
    wind_get_force(&pos, &force);
    CHECK_NEAR(force.x, 0.0F, 0.01F);
    work.ang.x = 0xc000; /* at its most: 0.7 of it */
    work.ang.y = 0x2000;
    wind_get_force(&pos, &force);
    CHECK_NEAR(force.x, 7.0F * 0.70711F, 0.01F);
    CHECK_NEAR(force.z, 7.0F * 0.70711F, 0.01F);
    work.ang.x = 0;
    work.ang.y = 0;
    work.scl.z = 0.3125F; /* 0.1875 left of the half */
    wind_get_force(&pos, &force);
    CHECK_NEAR(force.z, 7.0F, 0.01F);
    work.scl.z = 0.5F;
    pos.y = 1.0F; /* measured in y too */
    pos.z = -100000.0F + 0.75F;
    wind_get_force(&pos, &force); /* 1.25 off: a quarter left */
    CHECK_NEAR(force.z, 7.0F, 0.01F);
    work.ang.x = 0x8000;
    wind_get_force(&pos, &force);
    CHECK_NEAR(force.z, 0.0F, 0.01F);
}
