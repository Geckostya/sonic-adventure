/* src/effect/splash.c: drops out of the water, and ripples */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "effect/splash.c"
#undef rand

#include "src/effect/puffs.h"

#include "fakes/xmtrx.h"

#define TURNED 25486

TEST(a_drop)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};

    puff_setup(&splash_pool);
    CHECK_INT(splash_anim.frames, 8);
    splash_create(&pos, &speed, 2.0F);
    CHECK(puff_step == splash_step);
    check_vector(&puff.pos, 1.0F, 2.0F, 3.0F);
    check_vector(&puff.speed, 4.0F, 5.0F, 6.0F);
    CHECK_NEAR(puff.scale, 0.34F, 0.0001F);
    CHECK_FLOAT(puff.time, 2.5F);
    CHECK_NEAR(puff.ang, TURNED, 1);
    check_white();
    CHECK_PTR(DUST(&puff)->params, &splash_defaults);
    none_free = TRUE;
    splash_create(&pos, &speed, 2.0F);
    splash_create_from(&given);
    CHECK_INT(random_next, 2);
}

TEST(a_drop_from_params)
{
    puff_setup(&splash_pool);
    splash_create_from(&given);
    check_given(2.0F, 2.5F, TURNED); /* its scale is the params' own */
    check_moves(0.7F, 0.765F, 7);
    puff.time = 5.9F;
    puff_step(&puff, &pool_made);
    CHECK_NEAR(puff.time, 6.6F, 0.0001F);
    puff.time = 6.0F;
    puff_step(&puff, &pool_made);
    CHECK_NEAR(puff.time, 7.4F, 0.0001F);
}

/* the ripple */
static NJS_MATRIX stack[8];
static struct task task;
static struct task_work work;
static int draws, ended, saved, textures;
static NJS_POINT3 corner;
static Float material[4];
static int source_now, destination_now;
static Uint32 attrs;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

void task_kill(struct task *of)
{
    ended++;
}

Bool texture_set_regular(void)
{
    textures++;
    return TRUE;
}

void draw_attr_save(void)
{
    saved++;
}

void draw_attr_restore(void)
{
    saved--;
}

void draw_attr_set(Uint32 clear, Uint32 set)
{
    CHECK_INT(saved, 1);
    CHECK_INT(clear, 0);
    attrs = set;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material[0] = a;
    material[1] = r;
    material[2] = g;
    material[3] = b;
}

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

static Float shade;

void njDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 one = {1.0F, 1.0F, 1.0F};

    CHECK_PTR(object, &ripple_object);
    CHECK_INT(attrs, NJD_FLAG_USE_ALPHA);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    CHECK_FLOAT(material[0], 0.0F);
    CHECK_FLOAT(material[2], material[1]);
    CHECK_FLOAT(material[3], material[1]);
    shade = material[1];
    njCalcPoint(NULL, &one, &corner);
    draws++;
}

static void ripple_make(void)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR growth = {0.5F, 99.0F, 3.0F};

    frame_step = 0;
    frame_split = FALSE;
    draws = ended = saved = textures = 0;
    njInitMatrix(stack, 8, 0);
    ripple_create(&pos, &growth, 2.0F);
}

TEST(a_ripple_spreads)
{
    int i;

    ripple_make();
    CHECK_FLOAT(work.scl.x, 2.0F);
    task.step(&task);
    CHECK_PTR(task.step, ripple_step);
    CHECK_PTR(task.draw, ripple_draw);
    task.destructor(&task);
    CHECK_INT(draws, 0);
    task.step(&task);
    CHECK_FLOAT(shade, -0.5F);
    check_vector(&corner, 12.5F, 21.0F, 32.5F);
    CHECK_FLOAT(material[1], 0.0F);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_BOTHSRCALPHA);
    CHECK_INT(saved, 0);
    CHECK_INT(textures, 1);
    CHECK_INT(_stack_size_, 1);
    task.step(&task); /* 3 isn't past 3 */
    CHECK_INT(work.mode, RIPPLE_GROW);
    task.step(&task);
    CHECK_INT(work.mode, RIPPLE_FADE);
    CHECK_FLOAT(work.scl.x, 3.5F);
    for (i = 1; work.mode == RIPPLE_FADE; i++) {
        CHECK(i < 40);
        task.step(&task);
        CHECK_NEAR(shade, -0.5F - (0.02F * (Float)i), 0.001F);
        CHECK_FLOAT(work.scl.x, 3.5F + (0.5F * (Float)i));
    }
    CHECK(i == 26 || i == 27);
    work.mode = RIPPLE_FADE; /* a fade of just -1 goes on */
    RIPPLE(&work)->fade = -0.98F;
    task.step(&task);
    CHECK_FLOAT(RIPPLE(&work)->fade, -1.0F);
    CHECK_INT(work.mode, RIPPLE_FADE);
    work.mode = RIPPLE_END;
    CHECK_INT(ended, 0);
    task.step(&task);
    CHECK_INT(ended, 1);
}

TEST(when_a_ripple_draws)
{
    ripple_make();
    task.step(&task);
    frame_step = 1;
    task.step(&task);
#ifdef SA_US
    CHECK_INT(draws, 0);
#else
    CHECK_INT(draws, 1);
#endif
    frame_split = TRUE;
    draws = 0;
    task.step(&task);
    CHECK_INT(draws, 0);
    frame_step = 0;
    task.step(&task);
    CHECK_INT(draws, 1);
}
