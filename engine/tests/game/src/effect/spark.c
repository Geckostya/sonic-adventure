/* src/effect/spark.c: streaks of light that fly, slow and fall */
#include "check.h"

#include "effect/spark.c"

static struct task task;
static struct task_work work;
static int kills, draws, untimed;
static Bool no_task, in_view;
static NJS_POINT3 head, tail;
static int source_now, destination_now;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    if (no_task) {
        return NULL;
    }
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

void task_kill(struct task *of)
{
    kills++;
}

static Bool viewed(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, work.pos.x);
    CHECK_FLOAT(y, work.pos.y);
    CHECK_FLOAT(z, work.pos.z);
    CHECK_FLOAT(radius, 5.0F);
    return in_view;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_INT(untimed, 0);
    return viewed(x, y, z, radius);
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    CHECK_INT(untimed, 1);
    return viewed(x, y, z, radius);
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void njColorBlendingMode(Int target, Int mode)
{
    *(target == NJD_SOURCE_COLOR ? &source_now : &destination_now) = mode;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &spark_line);
    CHECK_INT(n, 1);
    CHECK_INT(attr, NJD_DRAW_NORMAL);
    CHECK_INT(source_now, NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_ONE);
    head = spark_ends[0];
    tail = spark_ends[1];
    draws++;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.001F);
    CHECK_NEAR(point->y, y, 0.001F);
    CHECK_NEAR(point->z, z, 0.001F);
}

/* a spark whose next speed is 1, 2, 2: 3 long */
static void setup(void)
{
    NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    NJS_VECTOR speed = {1.0F / 0.975F, 2.085F / 0.975F, 2.0F / 0.975F};

    no_task = FALSE;
    in_view = TRUE;
    kills = draws = untimed = 0;
    frame_step = 0;
    frame_split = frame_redrawing = frame_later_draws = FALSE;
    spark_create(&pos, &speed, 1.0F);
}

TEST(a_spark_flies)
{
    setup();
    CHECK_INT(TASK_TIMER(&work), 0);
    task.draw = spark_redraw;
    task.step(&task);
    CHECK_PTR(task.draw, NULL);
    check_point(&work.scl, 1.0F, 2.0F, 2.0F);
    check_point(&work.pos, 11.0F, 22.0F, 32.0F);
    check_point(&head, 11.1F, 22.2F, 32.2F);
    check_point(&tail, 10.9F, 21.8F, 31.8F);
    CHECK_INT(draws, 1);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
    in_view = FALSE;
    task.step(&task);
    CHECK_INT(draws, 1);
    check_point(&work.pos, 11.0F, 22.0F, 32.0F);
    CHECK_INT(TASK_TIMER(&work), 2);
    no_task = TRUE;
    spark_create(&work.pos, &work.scl, 1.0F);
}

TEST(a_spark_another_way)
{
    setup();
    work.scl.x *= 2.0F;
    work.scl.y -= 1.0F / 0.975F;
    task.step(&task);
    check_point(&work.scl, 2.0F, 1.0F, 2.0F);
    check_point(&head, 12.2F, 21.1F, 32.2F);
    check_point(&tail, 11.8F, 20.9F, 31.8F);
}

TEST(a_spark_ends)
{
    int i;

    setup();
    for (i = 0; i < 16; i++) {
        task.step(&task);
    }
    CHECK_INT(kills, 0);
    CHECK_INT(draws, 16);
    task.step(&task);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 16);
}

/* what a spark shows on the second picture: half its next move on */
static void check_still(void)
{
    check_point(&head, 10.6F, 21.2F, 31.2F);
    check_point(&tail, 10.4F, 20.8F, 30.8F);
    check_point(&work.pos, 10.0F, 20.0F, 30.0F);
    CHECK_INT(destination_now, NJD_COLOR_BLENDING_INVSRCALPHA);
}

TEST(a_sparks_second_picture)
{
    setup();
    frame_step = 1;
    frame_split = TRUE;
    frame_later_draws = TRUE;
    task.step(&task);
    CHECK_INT(draws, 1);
    CHECK_PTR(task.draw, NULL);
    CHECK_INT(untimed, 0);
    CHECK_INT(TASK_TIMER(&work), 1);
    check_still();
    in_view = FALSE;
    task.step(&task);
    CHECK_INT(draws, 1);
    in_view = TRUE;
    /* where step 1 draws nothing, the callback does */
    frame_later_draws = FALSE;
    task.step(&task);
    CHECK_INT(draws, 1);
    CHECK_PTR(task.draw, spark_redraw);
    frame_step = 0;
    task.draw(&task);
    CHECK_INT(draws, 1);
    memset(&head, 0, sizeof head);
    frame_redrawing = TRUE;
    TASK_TIMER(&work) = 40;
    task.draw(&task);
    CHECK_INT(draws, 2);
    CHECK_INT(kills, 0);
    CHECK_INT(TASK_TIMER(&work), 40);
    check_still();
    /* a frame shown once */
    frame_redrawing = frame_split = FALSE;
    TASK_TIMER(&work) = 0;
    task.draw = NULL;
    frame_step = 1;
    task.step(&task);
    CHECK_PTR(task.draw, NULL);
    CHECK_INT(draws, 2);
}
