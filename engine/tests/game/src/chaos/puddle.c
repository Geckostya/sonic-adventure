/* src/chaos/puddle.c: an event's puddle, and the blobs round a Chaos */
#include <stdlib.h>

static int randoms[4];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "chaos/puddle.c"
#undef rand

#include "fakes/xmtrx.h"

#define HALF ((RAND_MAX + 1) / 2)

static NJS_MATRIX stack[8];
static struct task task;
static struct task_work work;
static struct chaos chaos;
static NJS_MODEL model;
static NJS_MATERIAL material;
static int deform_calls, deform_mode;
static NJS_POINT3 asked[32];
static int asks;
static Angle asked_from, asked_to, asked_step;
static struct {
    NJS_OBJECT *object;
    NJS_POINT3 at;
    NJS_VECTOR scale;
} drawn[32];
static int draws;

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, sizeof chaos);
    memset(&chaos, 0, sizeof chaos);
    return &chaos;
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 1);
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

void chaos_puddle_deform(struct task_work *given, struct chaos *puddle,
                         NJS_OBJECT *object)
{
    CHECK_PTR(given, &work);
    CHECK_PTR(puddle, &chaos);
    CHECK_PTR(object, &chaos_puddle);
    deform_calls++;
    deform_mode = puddle->puddle_mode;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    asked_from = from;
    asked_to = to;
    asked_step = step;
    return 0x2222;
}

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    asked[asks & 31].x = x;
    asked[asks & 31].y = y;
    asked[asks++ & 31].z = z;
    return 50.0F + (Float)asks;
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR one = {1.0F, 1.0F, 1.0F};

    drawn[draws].object = object;
    njCalcPoint(NULL, &zero, &drawn[draws].at);
    njCalcVector(NULL, &one, &drawn[draws++].scale);
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static void setup(void)
{
    memset(&work, 0, sizeof work);
    memset(&chaos, 0, sizeof chaos);
    asks = draws = deform_calls = random_count = random_next = 0;
    chaos_puddle.model = &model;
    model.mats = &material;
    material.attrflags = 1;
    njInitMatrix(stack, 8, 0);
}

TEST(blobs_lie_round_the_work)
{
    int i;

    setup();
    work.pos.x = 100.0F;
    work.pos.y = 50.0F;
    work.pos.z = 200.0F;
    random_count = 2;
    randoms[0] = HALF; /* 12.5 out */
    randoms[1] = HALF; /* 0.7 across */
    blob_place(&work, 0, 4);
    CHECK_INT(blob_count, 4);
    CHECK_INT(asks, 4);
    check_point(&blob_pos[0], 12.5F, 1.0F, 0.0F);
    check_point(&blob_pos[1], 0.0F, 2.0F, 12.5F);
    check_point(&blob_pos[2], -12.5F, 3.0F, 0.0F);
    check_point(&blob_pos[3], 0.0F, 4.0F, -12.5F);
    check_point(&asked[0], 112.5F, 53.0F, 200.0F);
    check_point(&asked[1], 100.0F, 53.0F, 212.5F);
    for (i = 0; i < 4; i++) {
        CHECK_NEAR(blob_size[i], 0.7F, 0.001F);
    }
    randoms[0] = 0;
    randoms[1] = RAND_MAX;
    blob_place(&work, 0, 1);
    check_point(&blob_pos[0], 10.0F, 5.0F, 0.0F);
    CHECK_NEAR(blob_size[0], 0.9F, 0.001F);
    blob_place(&work, 0, 16);
    CHECK_INT(blob_count, 16);
    blob_place(&work, 0, 17);
    CHECK_INT(blob_count, 16);
    asks = 0;
    blob_place(&work, 0, 0);
    CHECK_INT(blob_count, 0);
    CHECK_INT(asks, 0);
    blob_draw(NULL, &chaos);
    blob_draw_spread(NULL, &chaos, 1.0F);
    CHECK_INT(draws, 0);
}

static void blobs_set(void)
{
    setup();
    blob_count = 2;
    blob_pos[0].x = 10.0F;
    blob_pos[0].y = -3.0F;
    blob_pos[0].z = 4.0F;
    blob_pos[1].x = -8.0F;
    blob_pos[1].y = 2.0F;
    blob_pos[1].z = 0.0F;
    blob_size[0] = 0.5F;
    blob_size[1] = 0.75F;
    chaos.scale.x = 1.75F;
    chaos.scale.y = 4.0F;
    chaos.scale.z = 99.0F; /* unread */
}

TEST(blobs_draw)
{
    blobs_set();
    blob_draw(NULL, &chaos);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].object, &chaos_blob);
    check_point(&drawn[0].at, 10.0F, -3.0F, 4.0F);
    check_point(&drawn[0].scale, 0.875F, 2.0F, 0.875F);
    check_point(&drawn[1].at, -8.0F, 2.0F, 0.0F);
    check_point(&drawn[1].scale, 1.3125F, 3.0F, 1.3125F);
    draws = 0;
    chaos.scale.x = 1.25F;
    blob_draw(NULL, &chaos);
    check_point(&drawn[0].at, 5.0F, -3.0F, 2.0F);
    draws = 0;
    chaos.scale.x = 0.5F; /* no nearer than the middle */
    blob_draw(NULL, &chaos);
    check_point(&drawn[0].at, 0.0F, -3.0F, 0.0F);
    check_point(&drawn[0].scale, 0.25F, 2.0F, 0.25F);
    CHECK_INT(_stack_size_, 1);
}

TEST(blobs_draw_spread)
{
    blobs_set();
    chaos.scale.x = 0.5F;
    blob_draw_spread(NULL, &chaos, 3.0F);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].object, &chaos_blob);
    check_point(&drawn[0].at, 7.5F, -3.0F, 3.0F);
    check_point(&drawn[0].scale, 0.25F, 2.0F, 0.25F);
    check_point(&drawn[1].at, -6.0F, 2.0F, 0.0F);
    check_point(&drawn[1].scale, 0.375F, 3.0F, 0.375F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_puddles_life)
{
    NJS_POINT3 pos = {0.0F, 7.0F, -5.0F};
    NJS_VECTOR scale = {2.0F, 3.0F, 4.0F};

    setup();
    CHECK_PTR(puddle_create(0x1234), &task);
    CHECK_INT(work.ang.y, 0x1234);
    CHECK_PTR(chaos.texlist, &puddle_texlist);
    CHECK_INT(deform_calls, 1);
    CHECK_INT(deform_mode, PUDDLE_MAKE);
    CHECK_INT(material.attrflags, 1 | NJD_FLAG_USE_ALPHA);
    CHECK_INT(material.diffuse.argb.a, 0x99);
    puddle_move(&pos, &scale);
    CHECK_INT(asked_from, 0x1234);
    CHECK_NEAR((Float)asked_to, -16384.0F, 1.0F);
    CHECK_INT(asked_step, 910);
    CHECK_INT(work.ang.y, 0x2222);
    check_point(&work.pos, 0.0F, 7.0F, -5.0F);
    pos.x = 10.0F;
    pos.z = 5.0F;
    puddle_move(&pos, &scale);
    CHECK_NEAR((Float)asked_to, 8192.0F, 1.0F);
    pos.x = 0.0F;
    pos.z = -5.0F;
    puddle_move(&pos, &scale);
    CHECK_NEAR((Float)asked_to, -24576.0F, 1.0F);
    pos.x = 10.0F;
    pos.z = 5.0F;
    puddle_move(&pos, &scale);
    task.step(&task);
    CHECK_INT(stub_calls("chaos_animate_surface"), 1);
    CHECK_INT(deform_calls, 2);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].object, &chaos_puddle);
    check_point(&drawn[0].at, 10.0F, 7.0F, 5.0F);
    check_point(&drawn[0].scale, 2.0F, 3.0F, 4.0F);
    CHECK_INT(_stack_size_, 1);
    task.destructor(&task);
    CHECK_INT(deform_calls, 3);
    CHECK_INT(deform_mode, PUDDLE_FREE);
}
