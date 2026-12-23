/* src/animal/sparks.c: the sparks and the flash of an animal set free */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"

static int roll;

static int test_rand(void)
{
    return roll;
}

#define rand test_rand
#include "animal/sparks.c"
#undef rand

#include "fakes/xmtrx.h"

static struct task tasks[SPARK_COUNT + 1];
static struct task_work works[SPARK_COUNT + 1];
static int made, tasks_left = SPARK_COUNT + 1, kills;
static NJS_MATRIX stack[4];
static NJS_ARGB material;
static int source, destination;

static struct {
    const NJS_SPRITE *sprite;
    int frame, count;
    NJS_POINT3 at;
    NJS_ARGB color;
} shown;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    if (made >= tasks_left) {
        return NULL;
    }
    memset(&works[made], 0xff, sizeof works[made]);
    tasks[made].work = &works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

void task_kill(struct task *task)
{
    kills++;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
}

void njControl3D(Uint32 flag)
{
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    material = *mat;
}

void njColorBlendingMode(Int target, Int mode)
{
    if (target == NJD_SOURCE_COLOR) {
        source = mode;
    } else {
        destination = mode;
    }
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    CHECK_INT(source, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destination, NJD_COLOR_BLENDING_ONE);
    shown.sprite = sp;
    shown.frame = n;
    shown.count++;
    shown.color = material;
    njCalcPoint(NULL, &zero, &shown.at);
}

#define CHECK_VEC(v, vx, vy, vz)                                               \
    do {                                                                       \
        CHECK_NEAR((v).x, vx, 2e-3F);                                          \
        CHECK_NEAR((v).y, vy, 2e-3F);                                          \
        CHECK_NEAR((v).z, vz, 2e-3F);                                          \
    } while (0)

static NJS_POINT3 place = {10.0F, 20.0F, 30.0F};

static void burst(int its_roll, int grounded)
{
    njInitMatrix(stack, 4, 0);
    roll = its_roll;
    made = kills = 0;
    animal_sparks_create(&place, SPARK_RED, grounded);
}

TEST(half_a_burst_is_slow_and_half_fast)
{
    int i;

    burst(0, FALSE);
    CHECK_INT(made, SPARK_COUNT);
    for (i = 0; i < SPARK_COUNT; i++) {
        CHECK_VEC(works[i].pos, 10.0F, 20.0F, 30.0F);
        CHECK_INT(works[i].mode, SPARK_RED);
        CHECK_FLOAT(SPARK(&works[i])->fade, 0.0F);
        CHECK_INT(SPARK(&works[i])->sprite, i < 7 ? SPARK_SLOW : SPARK_FAST);
        CHECK_INT(SPARK(&works[i])->delay, i < 7 ? 0 : 10);
        if (i < 7) {
            CHECK_VEC(works[i].scl, 1.5F, 0.0F, 0.0F);
        } else {
            /* the lowest pitch, 30 degrees down */
            CHECK_VEC(works[i].scl, 2.598F, -1.5F, 0.0F);
        }
    }
#ifdef SA_US
    CHECK(tasks[0].draw == animal_spark_draw);
#else
    CHECK_PTR(tasks[0].draw, NULL);
#endif
}

TEST(sparks_turn_by_their_heading_and_wait_at_random)
{
    burst(0x2000, FALSE);
    /* pitched up and turned a quarter */
    CHECK_VEC(works[0].scl, 0.0F, 1.5F, 0.0F);
    CHECK_INT(SPARK(&works[0])->delay, 1);
    CHECK_VEC(works[7].scl, 0.0F, -0.776F, -2.898F);
    burst(0x7fff, FALSE);
    CHECK_INT(SPARK(&works[0])->delay, 4);
    CHECK_VEC(works[7].scl, 2.598F, 1.5F, 0.0F);
}

TEST(over_ground_no_spark_starts_downward)
{
    burst(0, TRUE);
    CHECK_VEC(works[7].scl, 2.598F, 1.5F, 0.0F);
    burst(0x6000, FALSE);
    CHECK_VEC(works[0].scl, 0.0F, -1.5F, 0.0F);
    burst(0x6000, TRUE);
    CHECK_VEC(works[0].scl, 0.0F, 1.5F, 0.0F);
    CHECK_NEAR(works[7].scl.y, 0.776F, 2e-3F);
}

TEST(a_burst_with_no_tasks_left_makes_what_it_can)
{
    tasks_left = 3;
    burst(0, FALSE);
    CHECK_INT(made, 3);
    tasks_left = made = 0;
    animal_flash_create(&place, SPARK_RED);
    CHECK_INT(made, 0);
}

TEST(a_spark_waits_then_falls_slows_and_fades)
{
    int i;

    burst(0, FALSE);
    for (i = 0; i < 10; i++) {
        animal_spark_step(&tasks[7]);
    }
    CHECK_INT(shown.count, 0);
    CHECK_VEC(works[7].pos, 10.0F, 20.0F, 30.0F);
    animal_spark_step(&tasks[7]);
    CHECK_INT(shown.count, 1);
    CHECK_PTR(shown.sprite, &animal_fast_sprite);
    CHECK_INT(shown.frame, 0);
    CHECK_VEC(works[7].scl, 2.0785F, -1.216F, 0.0F);
    CHECK_VEC(shown.at, 12.0785F, 18.784F, 30.0F);
    CHECK_NEAR(shown.color.a, 0.97F, 1e-5F);
    CHECK_FLOAT(shown.color.r, 1.0F);
    CHECK_NEAR(shown.color.g, 0.955F, 1e-5F);
    CHECK_NEAR(shown.color.b, 0.955F, 1e-5F);
    /* the draw puts the material and the blending back */
    CHECK_FLOAT(material.a, 1.0F);
    CHECK_FLOAT(material.g, 1.0F);
    CHECK_INT(source, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destination, NJD_COLOR_BLENDING_BOTHSRCALPHA);
}

TEST(a_spark_lives_33_steps)
{
    int i;

    burst(0, FALSE);
    for (i = 0; i < 33; i++) {
        animal_spark_step(&tasks[0]);
        CHECK_INT(shown.count, i + 1);
        CHECK_PTR(shown.sprite, &animal_slow_sprite);
        if (i >= 22) {
            CHECK_FLOAT(shown.color.g, 0.0F);
        }
    }
    CHECK_INT(kills, 0);
    animal_spark_step(&tasks[0]);
    CHECK_INT(kills, 1);
    CHECK_INT(shown.count, 33);
}

static void check_color(int color, Float r, Float g, Float b)
{
    NJS_ARGB argb = animal_spark_color(color, 0.3F, 0.25F);

    CHECK_FLOAT(argb.a, 0.3F);
    CHECK_FLOAT(argb.r, r);
    CHECK_FLOAT(argb.g, g);
    CHECK_FLOAT(argb.b, b);
}

TEST(a_color_keeps_its_own_channels_full)
{
    check_color(SPARK_RED, 1.0F, 0.25F, 0.25F);
    check_color(SPARK_GREEN, 0.25F, 1.0F, 0.25F);
    check_color(SPARK_BLUE, 0.25F, 0.25F, 1.0F);
    check_color(SPARK_WHITE, 1.0F, 1.0F, 1.0F);
    check_color(SPARK_YELLOW, 1.0F, 1.0F, 0.25F);
    check_color(SPARK_MAGENTA, 1.0F, 0.25F, 1.0F);
    check_color(SPARK_CYAN, 0.25F, 1.0F, 1.0F);
    check_color(SPARK_MINT, 0.5F, 1.0F, 0.7F);
    check_color(99, 0.5F, 1.0F, 0.7F);
}

/* what plus takes to sum exactly */
static Float just_before(Float sum, Float plus)
{
    Float from = sum - plus;
    volatile Float got = from + plus;

    while (got != sum) {
        from = nextafterf(from, got < sum ? 2.0F : -2.0F);
        got = from + plus;
    }
    return from;
}

TEST(sparks_and_flashes_end_at_1)
{
    burst(0, FALSE);
    SPARK(&works[0])->fade = just_before(1.0F, SPARK_FADE_STEP);
    animal_spark_step(&tasks[0]);
    CHECK_FLOAT(SPARK(&works[0])->fade, 1.0F);
    CHECK_INT(kills, 1);
    CHECK_INT(shown.count, 0);
    made = kills = 0;
    animal_flash_create(&place, SPARK_BLUE);
    FLASH(&works[0])->fade = just_before(0.5F, 0.02F);
    njPushMatrix(NULL);
    animal_flash_step(&tasks[0]);
    CHECK_INT(_stack_size_, 2);
    CHECK_FLOAT(FLASH(&works[0])->fade, 0.5F);
    CHECK_INT(works[0].mode, FLASH_FIRST); /* it holds past a half */
    works[0].mode = FLASH_PLAY;
    FLASH(&works[0])->fade = just_before(1.0F, 0.015F);
    animal_flash_step(&tasks[0]);
    CHECK_FLOAT(FLASH(&works[0])->fade, 1.0F);
    CHECK_INT(kills, 1);
    CHECK_INT(shown.count, 1);
    burst(0, FALSE);
    njPushMatrix(NULL);
    animal_spark_step(&tasks[0]);
    CHECK_INT(shown.count, 2);
    CHECK_INT(_stack_size_, 2);
}

TEST(a_flash_holds_then_plays_then_fades)
{
    int steps = 0;

    njInitMatrix(stack, 4, 0);
    animal_flash_create(&place, SPARK_BLUE);
    CHECK_INT(made, 1);
    CHECK_INT(works[0].mode, FLASH_FIRST);
    animal_flash_step(&tasks[0]);
    CHECK_PTR(shown.sprite, &animal_flash_sprite);
    CHECK_INT(shown.frame, 0);
    CHECK_VEC(shown.at, 10.0F, 20.0F, 30.0F);
    CHECK_NEAR(shown.color.a, 0.98F, 1e-5F);
    CHECK_NEAR(shown.color.r, 0.964F, 1e-5F);
    CHECK_FLOAT(shown.color.b, 1.0F);
    CHECK_FLOAT(material.a, 1.0F);
    CHECK_INT(destination, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    while (works[0].mode == FLASH_FIRST) {
        animal_flash_step(&tasks[0]);
        CHECK_INT(shown.frame, 0);
        CHECK(++steps < 100);
    }
    CHECK(FLASH(&works[0])->fade > 0.5F);
    CHECK_NEAR(FLASH(&works[0])->fade, 0.51F, 0.011F);
    animal_flash_step(&tasks[0]);
    CHECK_INT(shown.frame, 1);
    animal_flash_step(&tasks[0]);
    CHECK_INT(shown.frame, 2);
    for (steps = 0; kills == 0; steps++) {
        animal_flash_step(&tasks[0]);
        CHECK_INT(shown.frame, 3);
        CHECK(shown.color.a > 0.0F);
        CHECK(shown.color.r >= -0.8F);
        CHECK(steps < 100);
    }
    CHECK_NEAR(steps, 31, 1);
    CHECK_INT(FLASH(&works[0])->timer, shown.count + 1);
    CHECK_NEAR(shown.color.r, -0.78F, 0.03F);
}

#ifdef SA_US
/* the US release draws apart from the step, as in a pause */
TEST(draws_show_on_a_frames_first_step_alone)
{
    burst(0, FALSE);
    tasks[0].draw(&tasks[0]);
    CHECK_INT(shown.count, 1);
    CHECK_VEC(works[0].pos, 10.0F, 20.0F, 30.0F);
    frame_step = 1;
    tasks[0].draw(&tasks[0]);
    CHECK_INT(shown.count, 1);
    animal_flash_create(&place, SPARK_RED);
    made = 0;
    animal_flash_create(&place, SPARK_RED);
    tasks[0].draw(&tasks[0]);
    CHECK_INT(shown.count, 1);
    frame_step = 0;
    FLASH(&works[0])->fade = 0.999F;
    tasks[0].draw(&tasks[0]);
    CHECK_INT(shown.count, 2);
    CHECK_NEAR(shown.color.g, -0.7982F, 1e-4F);
}
#endif
