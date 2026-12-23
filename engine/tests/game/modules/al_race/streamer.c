/* modules/al_race/streamer.c: the ribbons a cracker fires */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/streamer.c"
#undef rand

#include "src/object/objects.h"

static struct streamer record;
static Bool full;
static int triangles;

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof record);
    memset(&record, 0xa5, sizeof record);
    return full ? NULL : &record;
}

void njDrawTriangle3D(NJS_POINT3COL *strip, Int count, Uint32 attr)
{
    CHECK_INT(count, 18);
    triangles++;
}

/* a streamer fired from height y along x */
static struct task *fire(Float y, Float speed)
{
    static NJS_POINT3 pos;
    static NJS_VECTOR way;

    world_begin();
    made = 1;
    place(&pos, 10.0F, y, 30.0F);
    place(&way, speed, 0.0F, 0.0F);
    DICE(0.5);
    streamer_create(&pos, &way);
    return &MADE(0)->task;
}

static void step(int count)
{
    while (count--) {
        streamer_step(&MADE(0)->task);
    }
}

TEST(a_streamer_starts_in_a_heap)
{
    struct task *task = fire(50.0F, 2.0F);
    int i;

    CHECK_PTR(task->step, streamer_step);
    CHECK_PTR(task->draw, streamer_draw);
    for (i = 0; i < STREAMER_NODES; i++) {
        CHECK_VEC(record.nodes[i].pos, 10.0F, 50.0F, 30.0F, 0.0F);
        CHECK_NEAR(record.nodes[i].side.x, 0.0F, 1e-4F);
        CHECK_NEAR(record.nodes[i].side.z, 0.3F, 1e-4F);
    }
    CHECK_VEC(record.head_speed, 2.0F, 0.0F, 0.0F, 1e-6F);
    CHECK_INT(record.timer, 0);
    task->destructor(task);
}

TEST(a_streamer_s_speed_scatters)
{
    static NJS_POINT3 pos;
    static NJS_VECTOR way = {1.0F, 1.0F, 1.0F};

    world_begin();
    DICE(0.0, 0.25, 0.75, 3 / 32768.0);
    streamer_create(&pos, &way);
    CHECK_VEC(record.head_speed, 0.8F, 0.9F, 1.1F, 1e-6F);
    CHECK_INT(record.palette, 3);
}

TEST(a_streamer_may_not_fit)
{
    static NJS_POINT3 pos;
    static NJS_VECTOR way;

    world_begin();
    DICE(0.5);
    no_tasks = TRUE;
    streamer_create(&pos, &way);
    CHECK_LOG("%s", "");
    no_tasks = FALSE;
    full = TRUE;
    streamer_create(&pos, &way);
    CHECK_LOG("destroy;");
}

TEST(the_head_flies_while_the_tail_stays)
{
    fire(50.0F, 2.0F);
    step(1);
    CHECK_VEC(record.nodes[0].pos, 12.0F, 50.0F, 30.0F, 1e-5F);
    CHECK_NEAR(record.head_speed.x, 1.97F, 1e-5F);
    CHECK_NEAR(record.head_speed.y, -0.005F, 1e-6F);
    CHECK_VEC(record.nodes[9].pos, 10.0F, 50.0F, 30.0F, 0.0F);
    CHECK_NEAR(record.nodes[1].pos.x, 10.0F, 1e-5F);
    CHECK_NEAR(record.nodes[1].pos.y, 50.0F - 0.003F, 1e-5F);
    step(1);
    /* the next node follows, a tenth of the way as speed */
    CHECK_NEAR(record.nodes[1].pos.x, 10.2F, 1e-3F);
    step(17);
    CHECK_VEC(record.nodes[9].pos, 10.0F, 50.0F, 30.0F, 0.0F);
    step(1);
    CHECK(record.nodes[9].pos.x != 10.0F);
    CHECK_FLOAT(record.nodes[0].pos.x, record.head.x);
}

TEST(a_streamer_falls_free_after_its_hold)
{
    Float x;

    fire(200.0F, 2.0F);
    step(100);
    CHECK_FLOAT(record.nodes[0].speed.x, record.head_speed.x);
    CHECK_FLOAT(record.nodes[0].pos.x, record.head.x);
    x = record.nodes[0].pos.x;
    memset(&record.nodes[9].speed, 0, sizeof(NJS_VECTOR));
    {
        Float speed = record.nodes[0].speed.x;
        Float tail = record.nodes[9].pos.y;

        step(1);
        CHECK_NEAR(record.nodes[0].pos.x, x + speed * 0.99F, 1e-4F);
        CHECK_NEAR(record.nodes[9].pos.y, tail - 0.003F + 9 * 0.00002F, 1e-4F);
    }
}

TEST(a_streamer_lands_or_grows_old)
{
    fire(11.0F, 0.0F);
    record.head_speed.y = -2.0F;
    step(1);
    /* the head stops at the floor, and waits for the tail */
    CHECK_VEC(record.head_speed, 0.0F, 0.0F, 0.0F, 0.0F);
    step(1);
    CHECK_LOG("%s", "");
    record.nodes[9].pos.y = 9.9F;
    triangles = 0;
    step(1);
    CHECK_LOG("kill;");
    CHECK_INT(triangles, 0);
    fire(9000.0F, 0.0F);
    step(999);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("kill;");
}

TEST(a_streamer_draws_a_strip)
{
    fire(50.0F, 2.0F);
    streamers_init();
    record.palette = 2;
    record.nodes[4].pos.x = 14.0F;
    record.nodes[4].side.x = 0.25F;
    streamer_draw(&MADE(0)->task);
    CHECK_INT(triangles, 1);
    CHECK_PTR(streamer_strip.col, streamer_blue);
    CHECK_INT(streamer_blue[19].color, 0x002020c0);
    CHECK_VEC(streamer_points[8], 14.25F, 50.0F, 30.3F, 1e-4F);
    CHECK_VEC(streamer_points[9], 13.75F, 50.0F, 29.7F, 1e-4F);
    frame_step = 1;
    streamer_draw(&MADE(0)->task);
    CHECK_INT(triangles, 1);
}
