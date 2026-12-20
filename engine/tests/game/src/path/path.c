/* paths through a stage, src/path/path.c: the tasks each act makes for its
 * paths, places along a path by distance, its segments and distances, the
 * nearest place to a point, the quadratic b-spline's samples, and the cubic
 * spline helpers no caller feeds. the bugs the source names are pinned as it
 * ships them: the cubic solve's writes past the knots, the sampler's single
 * output slot a span, a single point path's read past its point */
#include "check.h"

#include <math.h>
#include <string.h>

#include "path/path.c"

/* ---- collaborators ----------------------------------------------------- */

static Uint16 current_stage_act;

Uint16 stage_get_stage_act(void)
{
    return current_stage_act;
}

/* task_create: records each call and hands out tasks from a pool, or fails
 * from the call numbered fail_from on */
#define TASKS 16
static struct task tasks[TASKS];
static struct task_work works[TASKS];
static int created;
static int fail_from = 1000;
static struct {
    Uint16 flags;
    int level;
    void (*step)(struct task *task);
} calls[TASKS];
static int call_count;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    int call = call_count++;

    if (call < TASKS) {
        calls[call].flags = flags;
        calls[call].level = level;
        calls[call].step = step;
    }
    if (call >= fail_from || created == TASKS) {
        return NULL;
    }
    tasks[created].step = step;
    tasks[created].work = &works[created];
    return &tasks[created++];
}

/* util.c's contract: value less whole periods, into 0 to period, and 0 for a
 * period of 0 */
Float float_wrap(Float value, Float period)
{
    if (period == 0.0F) {
        return 0.0F;
    }
    return value - (floorf(value / period) * period);
}

/* util.c's contract: the short turn from from to to, -0x8000 to 0x7fff */
Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(Uint16)((Uint16)to - (Uint16)from);
}

/* how far point is from the segment start to end, and its nearest point */
Float collision_segment_distance(NJS_POINT3 *point, NJS_POINT3 *start,
                                 NJS_POINT3 *end, NJS_POINT3 *nearest)
{
    double dx = end->x - start->x;
    double dy = end->y - start->y;
    double dz = end->z - start->z;
    double span = (dx * dx) + (dy * dy) + (dz * dz);
    double t = 0.0;
    NJS_POINT3 on;

    if (span > 0.0) {
        t = (((point->x - start->x) * dx) + ((point->y - start->y) * dy) +
             ((point->z - start->z) * dz)) /
            span;
        t = t < 0.0 ? 0.0 : t > 1.0 ? 1.0 : t;
    }
    on.x = (Float)(start->x + (t * dx));
    on.y = (Float)(start->y + (t * dy));
    on.z = (Float)(start->z + (t * dz));
    if (nearest != NULL) {
        *nearest = on;
    }
    return (Float)sqrt(((point->x - on.x) * (point->x - on.x)) +
                       ((point->y - on.y) * (point->y - on.y)) +
                       ((point->z - on.z) * (point->z - on.z)));
}

static void step_a(struct task *task)
{
    (void)task;
}

static void step_b(struct task *task)
{
    (void)task;
}

/* the lists path_create_tasks reads: the game's are the disc's data */
struct path_list path_lists[6];

/* ---- path_create_manager and the tasks it makes ------------------------- */

static struct path path_a = {PATH_STOP, 0, 0.0F, NULL, step_a};
static struct path path_b = {PATH_LOOP, 0, 0.0F, NULL, step_b};
static struct path path_none = {PATH_STOP, 0, 0.0F, NULL, NULL};
static struct path *act_one[] = {&path_a, &path_none, &path_b, NULL};
static struct path *act_two[] = {&path_b, NULL};
static struct path *act_empty[] = {NULL};

static void set_lists(void)
{
    path_lists[0].stage_act = 0x0100;
    path_lists[0].paths = act_one;
    path_lists[1].stage_act = 0x0201;
    path_lists[1].paths = act_two;
    path_lists[2].stage_act = 0x0300;
    path_lists[2].paths = act_empty;
    path_lists[3].stage_act = PATH_LIST_END;
    path_lists[3].paths = NULL;
    /* past the end: never read */
    path_lists[4].stage_act = 0x0500;
    path_lists[4].paths = act_two;
}

TEST(manager_created_at_level_two_with_a_work_and_the_act)
{
    struct task *task;

    current_stage_act = 0x0201;
    CHECK_INT(path_create_manager(), TRUE);
    CHECK_INT(call_count, 1);
    CHECK_INT(calls[0].flags, TASK_WORK);
    CHECK_INT(calls[0].level, 2);
    CHECK(calls[0].step == path_manager_step);
    task = &tasks[0];
    CHECK_INT(PATH_VARS(task->work)->stage_act, 0x0201);
    CHECK_INT(task->work->mode, PATH_MANAGER_START);
}

TEST(manager_reports_a_failed_create)
{
    fail_from = 0;
    CHECK_INT(path_create_manager(), FALSE);
    CHECK_INT(call_count, 1);
}

TEST(manager_first_step_makes_the_acts_path_tasks)
{
    struct task *manager;

    set_lists();
    current_stage_act = 0x0100;
    path_create_manager();
    manager = &tasks[0];
    manager->step(manager);
    CHECK_INT(manager->work->mode, PATH_MANAGER_WATCH);
    /* path_none has no step and makes no task */
    CHECK_INT(created, 3);
    CHECK(tasks[1].step == step_a);
    CHECK_PTR(PATH_VARS(tasks[1].work)->path, &path_a);
    CHECK_INT(PATH_VARS(tasks[1].work)->stage_act, 0x0100);
    CHECK(tasks[2].step == step_b);
    CHECK_PTR(PATH_VARS(tasks[2].work)->path, &path_b);
    CHECK_INT(calls[1].flags, TASK_WORK);
    CHECK_INT(calls[1].level, 2);
}

TEST(manager_watches_for_a_new_act)
{
    struct task *manager;

    set_lists();
    current_stage_act = 0x0100;
    path_create_manager();
    manager = &tasks[0];
    manager->step(manager);
    CHECK_INT(created, 3);
    /* the same act: nothing new, however many steps */
    manager->step(manager);
    manager->step(manager);
    CHECK_INT(created, 3);
    /* another act: its paths' tasks, once */
    current_stage_act = 0x0201;
    manager->step(manager);
    CHECK_INT(created, 4);
    CHECK_PTR(PATH_VARS(tasks[3].work)->path, &path_b);
    CHECK_INT(PATH_VARS(tasks[3].work)->stage_act, 0x0201);
    CHECK_INT(PATH_VARS(manager->work)->stage_act, 0x0201);
    manager->step(manager);
    CHECK_INT(created, 4);
    /* back to the first: its tasks again */
    current_stage_act = 0x0100;
    manager->step(manager);
    CHECK_INT(created, 6);
}

TEST(manager_act_with_no_row_makes_nothing_and_the_end_row_stops_search)
{
    struct task *manager;

    set_lists();
    /* 0x0500's row lies past the end row */
    current_stage_act = 0x0500;
    path_create_manager();
    manager = &tasks[0];
    manager->step(manager);
    CHECK_INT(created, 1);
    CHECK_INT(call_count, 1);
    /* a row with no paths */
    current_stage_act = 0x0300;
    manager->step(manager);
    CHECK_INT(created, 1);
    CHECK_INT(PATH_VARS(manager->work)->stage_act, 0x0300);
}

TEST(manager_first_row_wins_and_acts_must_match_whole)
{
    struct task *manager;

    set_lists();
    path_lists[1].stage_act = 0x0100;
    /* an act of the same stage isn't the act */
    current_stage_act = 0x0101;
    path_create_manager();
    manager = &tasks[0];
    manager->step(manager);
    CHECK_INT(created, 1);
    current_stage_act = 0x0100;
    manager->step(manager);
    CHECK_INT(created, 3);
}

TEST(manager_a_failed_path_task_leaves_the_rest)
{
    struct task *manager;

    set_lists();
    current_stage_act = 0x0100;
    path_create_manager();
    manager = &tasks[0];
    /* the manager is call 0; path_a's task, call 1, fails */
    fail_from = 1;
    manager->step(manager);
    CHECK_INT(call_count, 3);
    CHECK_INT(created, 1);
}

TEST(manager_with_an_act_at_or_above_0x8000_remakes_every_step)
{
    /* the vars keep the act as a Sint16 and compare it with the Uint16
     * stage_get_stage_act returns: an act of 0x8000 or more never matches.
     * no stage's act reaches it */
    struct task *manager;

    set_lists();
    path_lists[0].stage_act = 0x8001;
    current_stage_act = 0x8001;
    path_create_manager();
    manager = &tasks[0];
    manager->step(manager);
    CHECK_INT(created, 3);
    manager->step(manager);
    CHECK_INT(created, 5);
}

/* ---- path_sample -------------------------------------------------------- */

/* a path that stops: (0,0,0) to (10,0,0) to (10,20,0), then (10,20,5), the
 * last point's length 0 */
static struct path_point bent_points[] = {
    {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
    {0x1000, 0, 20.0F, {10.0F, 0.0F, 0.0F}},
    {0x2000, 0x4000, 5.0F, {10.0F, 20.0F, 0.0F}},
    {0x3000, 0x4000, 0.0F, {10.0F, 20.0F, 5.0F}},
};
static struct path bent = {PATH_STOP, 4, 35.0F, bent_points, NULL};

static Bool sample_at(struct path *path, Float distance,
                      struct path_sample *sample)
{
    memset(sample, 0, sizeof *sample);
    sample->distance = distance;
    return path_sample(path, sample);
}

#define CHECK_POINT(p, x_, y_, z_, tol)                                        \
    do {                                                                       \
        CHECK_NEAR((p).x, (x_), (tol));                                        \
        CHECK_NEAR((p).y, (y_), (tol));                                        \
        CHECK_NEAR((p).z, (z_), (tol));                                        \
    } while (0)

TEST(sample_off_a_stopping_path_is_refused)
{
    struct path_sample sample;
    struct path_sample before;

    memset(&sample, 0x5a, sizeof sample);
    sample.distance = -0.001F;
    before = sample;
    CHECK_INT(path_sample(&bent, &sample), FALSE);
    CHECK_MEM(&sample, &before, sizeof sample);
    sample.distance = 35.001F;
    before = sample;
    CHECK_INT(path_sample(&bent, &sample), FALSE);
    CHECK_MEM(&sample, &before, sizeof sample);
}

TEST(sample_moves_along_each_segment)
{
    struct path_sample sample;

    CHECK_INT(sample_at(&bent, 0.0F, &sample), TRUE);
    CHECK_POINT(sample.pos, 0, 0, 0, 1e-6);
    CHECK_INT(sample_at(&bent, 4.0F, &sample), TRUE);
    CHECK_POINT(sample.pos, 4, 0, 0, 1e-6);
    CHECK_POINT(sample.pos_copy, 4, 0, 0, 1e-6);
    CHECK_POINT(sample.ahead, 1, 0, 0, 1e-6);
    /* at a join: the next segment's start */
    sample_at(&bent, 10.0F, &sample);
    CHECK_POINT(sample.pos, 10, 0, 0, 1e-6);
    CHECK_POINT(sample.ahead, 0, 1, 0, 1e-6);
    sample_at(&bent, 25.0F, &sample);
    CHECK_POINT(sample.pos, 10, 15, 0, 1e-5);
    sample_at(&bent, 32.5F, &sample);
    CHECK_POINT(sample.pos, 10, 20, 2.5, 1e-5);
    CHECK_POINT(sample.ahead, 0, 0, 1, 1e-6);
    /* the distance itself is left as it was */
    CHECK_FLOAT(sample.distance, 32.5F);
}

TEST(sample_at_the_end_of_a_stopping_path_is_its_last_point)
{
    struct path_sample sample;

    CHECK_INT(sample_at(&bent, 35.0F, &sample), TRUE);
    CHECK_POINT(sample.pos, 10, 20, 5, 1e-6);
    /* its segment runs from the last point to itself: no way ahead */
    CHECK_POINT(sample.ahead, 0, 0, 0, 0);
    CHECK_INT(sample.ang_x, 0x3000);
}

TEST(sample_past_the_points_total_takes_the_last_point)
{
    /* the total is 30, but the path says 40: a distance of 38 is no
     * point's, and the last point takes it past its segment's end */
    struct path_point points[] = {
        {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 20.0F, {10.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 2, 40.0F, points, NULL};
    struct path_sample sample;

    CHECK_INT(sample_at(&path, 38.0F, &sample), TRUE);
    /* its segment runs from point 1 to itself */
    CHECK_POINT(sample.pos, 10, 0, 0, 1e-6);
}

TEST(sample_takes_a_zero_length_point_as_one_long)
{
    struct path_point points[] = {
        {0, 0, 0.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 0.0F, {0.0F, 8.0F, 0.0F}},
        {0, 0, 0.0F, {0.0F, 8.0F, 8.0F}},
    };
    struct path path = {PATH_STOP, 3, 2.0F, points, NULL};
    struct path_sample sample;

    sample_at(&path, 0.5F, &sample);
    CHECK_POINT(sample.pos, 0, 4, 0, 1e-6);
    sample_at(&path, 1.25F, &sample);
    CHECK_POINT(sample.pos, 0, 8, 2, 1e-6);
}

TEST(sample_with_no_points_is_refused)
{
    struct path path = {PATH_LOOP, 0, 10.0F, NULL, NULL};
    struct path_sample sample;

    CHECK_INT(sample_at(&path, 3.0F, &sample), FALSE);
}

/* a loop round a square, 10 a side */
static struct path_point square_points[] = {
    {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
    {0, 0, 10.0F, {10.0F, 0.0F, 0.0F}},
    {0, 0, 10.0F, {10.0F, 0.0F, 10.0F}},
    {0, 0, 10.0F, {0.0F, 0.0F, 10.0F}},
};
static struct path square = {PATH_LOOP, 4, 40.0F, square_points, NULL};

TEST(sample_on_a_loop_wraps_its_distance_in_place)
{
    struct path_sample sample;

    CHECK_INT(sample_at(&square, 45.0F, &sample), TRUE);
    CHECK_FLOAT(sample.distance, 5.0F);
    CHECK_POINT(sample.pos, 5, 0, 0, 1e-6);
    CHECK_INT(sample_at(&square, -5.0F, &sample), TRUE);
    CHECK_FLOAT(sample.distance, 35.0F);
    /* the last segment runs back to the first point */
    CHECK_POINT(sample.pos, 0, 0, 5, 1e-5);
    CHECK_POINT(sample.ahead, 0, 0, -1, 1e-6);
    sample_at(&square, 40.0F, &sample);
    CHECK_FLOAT(sample.distance, 0.0F);
    CHECK_POINT(sample.pos, 0, 0, 0, 1e-6);
    sample_at(&square, -80.0F, &sample);
    CHECK_FLOAT(sample.distance, 0.0F);
}

TEST(sample_up_from_the_points_angles)
{
    struct path_point points[] = {
        {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
        {0x4000, 0, 10.0F, {10.0F, 0.0F, 0.0F}},
        {0, 0x4000, 10.0F, {20.0F, 0.0F, 0.0F}},
        {0, 0, 10.0F, {30.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 4, 30.0F, points, NULL};
    struct path_sample sample;

    sample_at(&path, 1.0F, &sample);
    CHECK_INT(sample.ang_x, 0);
    CHECK_POINT(sample.up, 0, 1, 0, 1e-6);
    /* turned about x a quarter: up is z */
    sample_at(&path, 11.0F, &sample);
    CHECK_INT(sample.ang_x, 0x4000);
    CHECK_POINT(sample.up, 0, 0, 1, 1e-5);
    /* about z a quarter: up is -x */
    sample_at(&path, 21.0F, &sample);
    CHECK_INT(sample.ang_z, 0x4000);
    CHECK_POINT(sample.up, -1, 0, 0, 1e-5);
}

TEST(sample_smooth_angles_turn_from_half_way_to_half_way)
{
    /* at a segment's start, the smooth angle is half way from the point
     * before's angle to its point's, and at its end half way from its
     * point's to the next's */
    struct path_point points[] = {
        {0, 0, 16.0F, {0.0F, 0.0F, 0.0F}},
        {0x1000, 0x0800, 16.0F, {16.0F, 0.0F, 0.0F}},
        {0x2000, 0x0800, 16.0F, {32.0F, 0.0F, 0.0F}},
        {0x2000, 0x0800, 16.0F, {48.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 4, 48.0F, points, NULL};
    struct path_sample sample;

    sample_at(&path, 16.0F, &sample);
    CHECK_INT(sample.ang_x, 0x1000);
    CHECK_INT(sample.smooth_x, 0x0800);
    CHECK_INT(sample.smooth_z, 0x0400);
    sample_at(&path, 24.0F, &sample);
    /* half way from 0x800 to 0x1800 */
    CHECK_INT(sample.smooth_x, 0x1000);
    CHECK_INT(sample.smooth_z, 0x0600);
    /* the first point has none before: its own angle */
    sample_at(&path, 0.0F, &sample);
    CHECK_INT(sample.smooth_x, 0);
    sample_at(&path, 8.0F, &sample);
    CHECK_INT(sample.smooth_x, 0x0400);
    /* the smooth up follows the smooth angles */
    CHECK_NEAR(sample.smooth_up.z, sin(0x0400 * 2 * M_PI / 65536), 1e-5);
}

TEST(sample_smooth_angles_take_the_short_way_round)
{
    struct path_point points[] = {
        {(Sint16)0xf000, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
        {0x1000, 0, 10.0F, {10.0F, 0.0F, 0.0F}},
        {0x1000, 0, 10.0F, {20.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 3, 20.0F, points, NULL};
    struct path_sample sample;

    /* half way from -0x1000 to 0x1000 the short way is 0, not 0x8000 */
    sample_at(&path, 10.0F, &sample);
    CHECK_INT(sample.smooth_x, 0);
    CHECK_NEAR(sample.smooth_up.y, 1.0, 1e-6);
}

TEST(sample_loop_smooths_its_first_point_with_its_last)
{
    struct path_point points[] = {
        {0x2000, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
        {0x2000, 0, 10.0F, {10.0F, 0.0F, 0.0F}},
        {0x0000, 0, 10.0F, {10.0F, 0.0F, 10.0F}},
    };
    struct path path = {PATH_LOOP, 3, 30.0F, points, NULL};
    struct path_sample sample;

    sample_at(&path, 0.0F, &sample);
    CHECK_INT(sample.smooth_x, 0x1000);
    /* and its last segment's end with its first */
    sample_at(&path, 29.999F, &sample);
    CHECK_NEAR(sample.smooth_x, 0x1000, 2);
}

TEST(sample_single_point_path_reads_the_point_after_it)
{
    /* with one point, its segment's end is points[1], one past the path,
     * which segment_ends clamps only when before is in range */
    struct path_point points[] = {
        {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 0.0F, {0.0F, 0.0F, 10.0F}}, /* not the path's */
    };
    struct path path = {PATH_STOP, 1, 10.0F, points, NULL};
    struct path_sample sample;

    CHECK_INT(sample_at(&path, 5.0F, &sample), TRUE);
    CHECK_POINT(sample.pos, 0, 0, 5, 1e-6);
}

/* ---- path_sample_from --------------------------------------------------- */

TEST(mark_records_the_first_search)
{
    struct path_mark mark = {0.0F, 0.0F, -1};
    struct path_sample sample;

    memset(&sample, 0, sizeof sample);
    sample.distance = 27.0F;
    CHECK_INT(path_sample_from(&bent, &sample, &mark), TRUE);
    CHECK_FLOAT(mark.distance, 27.0F);
    CHECK_FLOAT(mark.sum, 10.0F);
    CHECK_INT(mark.index, 1);
    /* a held mark isn't moved by later searches */
    sample.distance = 33.0F;
    path_sample_from(&bent, &sample, &mark);
    CHECK_INT(mark.index, 1);
    CHECK_FLOAT(mark.distance, 27.0F);
    /* and path_sample alone touches none */
    mark.index = -1;
    sample_at(&bent, 3.0F, &sample);
    CHECK_INT(mark.index, -1);
}

TEST(mark_a_refused_sample_records_nothing)
{
    struct path_mark mark = {0.0F, 0.0F, -1};
    struct path_sample sample;

    memset(&sample, 0, sizeof sample);
    sample.distance = 99.0F;
    CHECK_INT(path_sample_from(&bent, &sample, &mark), FALSE);
    CHECK_INT(mark.index, -1);
}

TEST(mark_gives_the_same_samples_as_a_whole_search_property)
{
    /* for any order of distances, with a mark set by any of them, each
     * sample is path_sample's */
    static const Float marks[] = {0.0F, 9.99F, 10.0F, 17.0F, 30.0F, 34.0F};
    unsigned int seed = 12345;
    int m;
    int i;

    for (m = 0; m < (int)(sizeof marks / sizeof marks[0]); m++) {
        struct path_mark mark = {0.0F, 0.0F, -1};
        struct path_sample first;

        memset(&first, 0, sizeof first);
        first.distance = marks[m];
        path_sample_from(&bent, &first, &mark);
        for (i = 0; i < 200; i++) {
            struct path_sample whole;
            struct path_sample marked;
            Float distance;

            seed = (seed * 1103515245U) + 12345U;
            distance = (Float)((seed >> 8) % 3600) / 100.0F;
            memset(&marked, 0, sizeof marked);
            marked.distance = distance;
            CHECK_INT(path_sample_from(&bent, &marked, &mark),
                      sample_at(&bent, distance, &whole));
            CHECK_MEM(&marked, &whole, sizeof whole);
        }
    }
}

TEST(mark_out_of_range_is_ignored)
{
    struct path_mark mark = {0.0F, 999.0F, 7};
    struct path_sample marked;
    struct path_sample whole;

    memset(&marked, 0, sizeof marked);
    marked.distance = 12.0F;
    path_sample_from(&bent, &marked, &mark);
    sample_at(&bent, 12.0F, &whole);
    CHECK_MEM(&marked, &whole, sizeof whole);
    CHECK_INT(mark.index, 7);
}

/* ---- path_find_segment, path_get_distance, path_wrap --------------------- */

/* lengths 10, 20, 30, and one more past the last that find_segment reads */
static struct path_point run_points[] = {
    {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
    {0, 0, 20.0F, {0.0F, 0.0F, 0.0F}},
    {0, 0, 30.0F, {0.0F, 0.0F, 0.0F}},
    {0, 0, 1000.0F, {0.0F, 0.0F, 0.0F}},
};
static struct path run = {PATH_STOP, 3, 60.0F, run_points, NULL};

TEST(find_segment_boundaries)
{
    static const struct {
        Float distance;
        Uint32 index;
    } cases[] = {
        {-5.0F, 0}, {0.0F, 0},   {10.0F, 0},  {10.001F, 1}, {30.0F, 1},
        {30.01F, 2}, {60.0F, 2}, {60.01F, 3}, {1e9F, 3},
    };
    int i;

    for (i = 0; i < (int)(sizeof cases / sizeof cases[0]); i++) {
        Uint32 index = 77;
        CHECK_INT(path_find_segment(&run, cases[i].distance, &index), TRUE);
        CHECK_INT(index, cases[i].index);
    }
}

TEST(get_distance_sums_the_lengths_before)
{
    Float distance = -1.0F;

    CHECK_INT(path_get_distance(&run, 0, &distance), TRUE);
    CHECK_FLOAT(distance, 0.0F);
    CHECK_INT(path_get_distance(&run, 1, &distance), TRUE);
    CHECK_FLOAT(distance, 10.0F);
    CHECK_INT(path_get_distance(&run, 2, &distance), TRUE);
    CHECK_FLOAT(distance, 30.0F);
    /* count itself: the whole run */
    CHECK_INT(path_get_distance(&run, 3, &distance), TRUE);
    CHECK_FLOAT(distance, 60.0F);
    distance = -1.0F;
    CHECK_INT(path_get_distance(&run, 4, &distance), FALSE);
    CHECK_FLOAT(distance, -1.0F);
    CHECK_INT(path_get_distance(&run, 0xffffffffU, &distance), FALSE);
}

TEST(find_segment_and_get_distance_agree_property)
{
    Float d;

    for (d = 0.25F; d <= 60.0F; d += 0.25F) {
        Uint32 index;
        Float start;
        Float end;

        path_find_segment(&run, d, &index);
        path_get_distance(&run, index, &start);
        path_get_distance(&run, index + 1, &end);
        CHECK(start < d && d <= end);
    }
}

TEST(wrap_into_the_length)
{
    CHECK_FLOAT(path_wrap(&run, 61.0F), 1.0F);
    CHECK_FLOAT(path_wrap(&run, -1.0F), 59.0F);
    CHECK_FLOAT(path_wrap(&run, 60.0F), 0.0F);
    CHECK_FLOAT(path_wrap(&run, 0.0F), 0.0F);
    run.length = 0.0F;
    CHECK_FLOAT(path_wrap(&run, 13.0F), 0.0F);
    run.length = 60.0F;
}

/* ---- path_find_nearest -------------------------------------------------- */

TEST(nearest_on_a_stopping_path)
{
    NJS_POINT3 pos = {12.0F, 7.0F, 0.0F};
    NJS_POINT3 nearest = {0};
    Float along = -1.0F;

    /* bent's second segment, x = 10 from y 0 to 20 */
    CHECK_NEAR(path_find_nearest(&bent, &pos, &nearest, &along), 2.0, 1e-5);
    CHECK_POINT(nearest, 10, 7, 0, 1e-5);
    CHECK_NEAR(along, 17.0, 1e-4);
    /* before the start: its first point */
    pos.x = -3.0F;
    pos.y = 0.0F;
    CHECK_NEAR(path_find_nearest(&bent, &pos, &nearest, &along), 3.0, 1e-5);
    CHECK_POINT(nearest, 0, 0, 0, 1e-6);
    CHECK_NEAR(along, 0.0, 1e-6);
    /* past the end: its last point, and the whole length */
    pos.x = 10.0F;
    pos.y = 20.0F;
    pos.z = 9.0F;
    CHECK_NEAR(path_find_nearest(&bent, &pos, &nearest, &along), 4.0, 1e-5);
    CHECK_POINT(nearest, 10, 20, 5, 1e-5);
    CHECK_NEAR(along, 35.0, 1e-4);
}

TEST(nearest_takes_null_outputs)
{
    NJS_POINT3 pos = {5.0F, 1.0F, 0.0F};

    CHECK_NEAR(path_find_nearest(&bent, &pos, NULL, NULL), 1.0, 1e-6);
}

TEST(nearest_on_a_loop_reaches_its_closing_segment)
{
    NJS_POINT3 pos = {-2.0F, 0.0F, 6.0F};
    NJS_POINT3 nearest;
    Float along;

    CHECK_NEAR(path_find_nearest(&square, &pos, &nearest, &along), 2.0, 1e-5);
    CHECK_POINT(nearest, 0, 0, 6, 1e-5);
    CHECK_NEAR(along, 34.0, 1e-4);
    /* a stopping path over the same points has no closing segment */
    square.ends = PATH_STOP;
    CHECK_NEAR(path_find_nearest(&square, &pos, &nearest, &along),
               sqrt(4.0 + 16.0), 1e-5);
    CHECK_POINT(nearest, 0, 0, 10, 1e-5);
    CHECK_NEAR(along, 30.0, 1e-4);
    square.ends = PATH_LOOP;
}

TEST(nearest_tie_keeps_the_earlier_segment)
{
    /* equally far from the first and the third segments of the square */
    NJS_POINT3 pos = {5.0F, 0.0F, 5.0F};
    NJS_POINT3 nearest;
    Float along;

    CHECK_NEAR(path_find_nearest(&square, &pos, &nearest, &along), 5.0, 1e-6);
    CHECK_POINT(nearest, 5, 0, 0, 1e-6);
    CHECK_NEAR(along, 5.0, 1e-5);
}

TEST(nearest_without_a_segment_is_infinitely_far)
{
    struct path_point points[] = {{0, 0, 0.0F, {1.0F, 2.0F, 3.0F}}};
    struct path path = {PATH_STOP, 1, 0.0F, points, NULL};
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 nearest = {7.0F, 7.0F, 7.0F};
    Float along = 7.0F;

    CHECK(isinf(path_find_nearest(&path, &pos, &nearest, &along)));
    CHECK_FLOAT(nearest.x, 7.0F);
    CHECK_FLOAT(along, 7.0F);
}

TEST(nearest_after_a_zero_length_start_takes_the_next_without_comparing)
{
    /* the first point's length is 0, so start stays 0 into the second
     * segment, which sets best though it is farther */
    struct path_point points[] = {
        {0, 0, 0.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 10.0F, {0.0F, 10.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 3, 10.0F, points, NULL};
    NJS_POINT3 pos = {-1.0F, -1.0F, 0.0F};
    NJS_POINT3 nearest;
    Float along;

    /* equally near both: the second segment's answer, with no NaN */
    CHECK_NEAR(path_find_nearest(&path, &pos, &nearest, &along), sqrt(2.0),
               1e-6);
    CHECK_NEAR(along, 0.0, 1e-6);
    /* the inconsistent case: lengths that don't match the points */
    points[1].pos.x = 100.0F;
    points[2].pos.x = 100.0F;
    CHECK_NEAR(path_find_nearest(&path, &pos, &nearest, &along),
               sqrt(101.0 * 101.0 + 1.0), 1e-3);
    CHECK_POINT(nearest, 100, 0, 0, 1e-4);
}

TEST(nearest_along_a_zero_length_first_segment_is_nan)
{
    /* part divides by the segment's length of 0 */
    struct path_point points[] = {
        {0, 0, 0.0F, {0.0F, 0.0F, 0.0F}},
        {0, 0, 10.0F, {0.0F, 0.0F, 0.0F}},
    };
    struct path path = {PATH_STOP, 2, 0.0F, points, NULL};
    NJS_POINT3 pos = {3.0F, 4.0F, 0.0F};
    Float along = 0.0F;

    CHECK_NEAR(path_find_nearest(&path, &pos, NULL, &along), 5.0, 1e-6);
    CHECK(isnan(along));
}

/* ---- path_spline_sample ------------------------------------------------- */

/* a straight spline along x, points every 10, each span 10 long, and a side
 * spline beside it */
static struct path_spline_point line_points[6];
static struct path_spline_point line_side[6];
static struct path_spline line;

static void set_line(Float side_z, Uint8 ends)
{
    int i;

    for (i = 0; i < 6; i++) {
        line_points[i].length = 10.0F;
        line_points[i].pos.x = 10.0F * (Float)i;
        line_points[i].pos.y = 0.0F;
        line_points[i].pos.z = 0.0F;
        line_side[i] = line_points[i];
        line_side[i].pos.z = side_z;
    }
    line.flags = (Uint8)(ends << 2);
    line.count = 6;
    line.length = 40.0F;
    line.reach = 0.25F;
    line.points = line_points;
    line.side = line_side;
}

static Bool spline_at(Float distance, struct path_sample *sample)
{
    memset(sample, 0, sizeof *sample);
    sample->distance = distance;
    return path_spline_sample(&line, sample);
}

TEST(spline_position_weights)
{
    struct path_spline_point points[3] = {
        {0.0F, {0.0F, 0.0F, 0.0F}},
        {0.0F, {4.0F, 8.0F, 0.0F}},
        {0.0F, {8.0F, 0.0F, 4.0F}},
    };
    NJS_POINT3 out;

    /* part 0: half way from point 0 to point 1; part 1: from 1 to 2 */
    spline_position(&out, points, 1, 0.0F);
    CHECK_POINT(out, 2, 4, 0, 1e-6);
    spline_position(&out, points, 1, 1.0F);
    CHECK_POINT(out, 6, 4, 2, 1e-6);
    /* part 1/2: 1/8, 3/4, 1/8 */
    spline_position(&out, points, 1, 0.5F);
    CHECK_POINT(out, 4, 6, 0.5, 1e-6);
}

TEST(spline_samples_a_straight_line_evenly)
{
    struct path_sample sample;
    Float d;

    set_line(5.0F, PATH_STOP);
    for (d = 0.0F; d <= 40.0F; d += 2.5F) {
        CHECK_INT(spline_at(d, &sample), TRUE);
        CHECK_POINT(sample.pos, 5.0 + d, 0, 0, 1e-4);
        CHECK_POINT(sample.pos_copy, 5.0 + d, 0, 0, 1e-4);
        CHECK_POINT(sample.ahead, 1, 0, 0, 1e-5);
        CHECK_POINT(sample.up, 0, 1, 0, 1e-5);
        CHECK_POINT(sample.smooth_up, 0, 1, 0, 1e-5);
        CHECK_INT(sample.ang_x, 0);
        CHECK_INT(sample.ang_z, 0);
    }
}

TEST(spline_off_a_stopping_spline_is_refused)
{
    struct path_sample sample;

    set_line(5.0F, PATH_STOP);
    CHECK_INT(spline_at(-0.5F, &sample), FALSE);
    CHECK_INT(spline_at(40.5F, &sample), FALSE);
}

TEST(spline_side_below_turns_up_over)
{
    struct path_sample sample;

    set_line(-5.0F, PATH_STOP);
    spline_at(12.0F, &sample);
    CHECK_POINT(sample.up, 0, -1, 0, 1e-5);
    CHECK_INT(sample.ang_x, 0);
    CHECK_INT(sample.smooth_z, sample.ang_z);
    CHECK_INT((Uint16)sample.ang_z, 0x8000);
}

TEST(spline_side_turns_ang_x_and_ang_z)
{
    struct path_sample sample;
    int i;

    /* the side above and to +z: up leans to -z, so ang_x is negative */
    set_line(5.0F, PATH_STOP);
    for (i = 0; i < 6; i++) {
        line_side[i].pos.y = 5.0F;
    }
    spline_at(12.0F, &sample);
    CHECK_NEAR(sample.up.y, sqrt(0.5), 1e-5);
    CHECK_NEAR(sample.up.z, -sqrt(0.5), 1e-5);
    CHECK_INT(sample.ang_x, -0x2000);
    CHECK_INT(sample.smooth_x, -0x2000);
    CHECK_INT(sample.ang_z, 0);
}

TEST(spline_never_samples_its_last_span)
{
    /* the search ends at span count - 3, 3 here: a distance in span 4 runs
     * span 3 on past its end, so point 5 has no say */
    struct path_sample sample;

    set_line(5.0F, PATH_STOP);
    line_points[5].pos.y = 100.0F;
    spline_at(35.0F, &sample);
    CHECK_POINT(sample.pos, 40, 0, 0, 1e-4);
}

TEST(spline_find_span_boundaries)
{
    int index;
    Float part;

    set_line(5.0F, PATH_STOP);
    line_points[1].length = 4.0F;
    line_points[2].length = 8.0F;
    spline_find_span(0.0F, &line, &index, &part);
    CHECK_INT(index, 1);
    CHECK_FLOAT(part, 0.0F);
    spline_find_span(3.0F, &line, &index, &part);
    CHECK_INT(index, 1);
    CHECK_FLOAT(part, 0.75F);
    /* the end of span 1 is span 2's start */
    spline_find_span(4.0F, &line, &index, &part);
    CHECK_INT(index, 2);
    CHECK_FLOAT(part, 0.0F);
    /* past span 2 (count - 4): span 3, measured by span 2's length */
    spline_find_span(16.0F, &line, &index, &part);
    CHECK_INT(index, 3);
    CHECK_FLOAT(part, 0.5F);
}

TEST(spline_find_span_with_few_points_measures_by_span_one)
{
    int index;
    Float part;

    set_line(5.0F, PATH_STOP);
    line.count = 4;
    line_points[1].length = 8.0F;
    spline_find_span(6.0F, &line, &index, &part);
    CHECK_INT(index, 1);
    CHECK_FLOAT(part, 0.75F);
}

TEST(spline_loop_wraps_its_distance_and_its_reach)
{
    struct path_sample sample;

    set_line(5.0F, PATH_LOOP);
    CHECK_INT(spline_at(41.0F, &sample), TRUE);
    CHECK_FLOAT(sample.distance, 1.0F);
    CHECK_POINT(sample.pos, 6, 0, 0, 1e-4);
    /* reaching behind the first span wraps to span count - 2, whose
     * positions lie at the far end: ahead points back along -x */
    CHECK(sample.ahead.x < 0.0F);
    CHECK_INT(spline_at(-1.0F, &sample), TRUE);
    CHECK_FLOAT(sample.distance, 39.0F);
}

TEST(spline_stopping_reach_clamps_at_its_ends)
{
    struct path_sample sample;

    set_line(5.0F, PATH_STOP);
    /* at the start, behind clamps to span 1's start: ahead still +x */
    spline_at(0.5F, &sample);
    CHECK_POINT(sample.ahead, 1, 0, 0, 1e-5);
    /* the same at the end */
    spline_at(39.5F, &sample);
    CHECK_POINT(sample.ahead, 1, 0, 0, 1e-5);
}

/* ---- the cubic spline helpers ------------------------------------------- */

TEST(cubic_run_with_its_count_of_0_samples_nothing)
{
    path_run_cubic();
    fun_8c08e0e0();
}

TEST(cubic_setup_distances_shares_and_pivots)
{
    /* knots[0] is a guard before the knots the setup reads */
    struct cubic_knot all[8];
    struct cubic_knot *knots = all + 1;

    memset(all, 0, sizeof all);
    knots[0].pos.x = 0.0F;
    knots[1].pos.x = 3.0F;
    knots[2].pos.x = 3.0F;
    knots[2].pos.y = 4.0F;
    knots[3].pos.x = 3.0F;
    knots[3].pos.y = 12.0F;
    cubic_setup(knots, 4);
    CHECK_FLOAT(knots[0].distance, 0.0F);
    CHECK_FLOAT(knots[1].distance, 3.0F);
    CHECK_FLOAT(knots[2].distance, 7.0F);
    CHECK_FLOAT(knots[3].distance, 15.0F);
    CHECK_FLOAT(knots[1].length, 3.0F);
    CHECK_FLOAT(knots[3].length, 8.0F);
    CHECK_NEAR(knots[1].next_share, 4.0 / 7.0, 1e-6);
    CHECK_NEAR(knots[1].prev_share, 3.0 / 7.0, 1e-6);
    CHECK_NEAR(knots[2].next_share, 8.0 / 12.0, 1e-6);
    CHECK_FLOAT(knots[1].pivot, 2.0F);
    CHECK_NEAR(knots[2].factor, (4.0 / 12.0) / 2.0, 1e-6);
    CHECK_NEAR(knots[2].pivot, 2.0 - ((4.0 / 24.0) * (4.0 / 7.0)), 1e-6);
}

TEST(cubic_solve_bend_and_writes_past_the_knots)
{
    /* the first knot's bend reads the guard before the knots, and the end
     * zero lands count - 1 knots past the last, knots[4] of 3 */
    struct cubic_knot all[8];
    struct cubic_knot *knots = all + 1;

    memset(all, 0, sizeof all);
    knots[1].pos.x = 3.0F;
    knots[1].pos.y = 4.0F;
    knots[2].pos.x = 6.0F;
    cubic_setup(knots, 3);
    knots[2].bend.y = 9.0F;
    knots[4].bend.x = 9.0F;
    knots[4].bend.y = 9.0F;
    knots[4].bend.z = 9.0F;
    cubic_solve(knots, 3);
    /* 6 ((0 - 4) / 5 - (4 - 0) / 5) / 10 over the pivot 2 */
    CHECK_NEAR(knots[1].bend.y, -0.48, 1e-6);
    CHECK_NEAR(knots[1].bend.x, 0.0, 1e-6);
    CHECK_FLOAT(knots[2].bend.y, 0.0F);
    CHECK_FLOAT(knots[4].bend.x, 0.0F);
    CHECK_FLOAT(knots[4].bend.y, 0.0F);
    CHECK_FLOAT(knots[4].bend.z, 0.0F);
}

TEST(cubic_sample_overwrites_a_spans_samples_in_one_slot)
{
    struct cubic_knot all[4];
    struct cubic_knot *knots = all + 1;
    NJS_POINT3 out[4];

    memset(all, 0, sizeof all);
    memset(out, 0x7f, sizeof out);
    knots[0].pos.x = 0.0F;
    knots[1].pos.x = 2.5F;
    knots[2].pos.x = 5.0F;
    cubic_setup(knots, 3);
    /* straight: no bends */
    CHECK_INT(cubic_sample(knots, out, 3), 3);
    CHECK_POINT(out[0], 0, 0, 0, 0);
    /* three samples of the span to knot 1, at 1, 2 and 2.5, all in out[1] */
    CHECK_POINT(out[1], 2.5, 0, 0, 1e-6);
    /* the span to knot 2 goes unwalked */
    CHECK_INT(float_bits_of(out[2].x), 0x7f7f7f7f);
}

TEST(cubic_sample_stops_at_its_cap)
{
    struct cubic_knot all[4];
    struct cubic_knot *knots = all + 1;
    NJS_POINT3 out[4];

    memset(all, 0, sizeof all);
    knots[1].pos.x = 1000.0F;
    knots[2].pos.x = 2000.0F;
    cubic_setup(knots, 3);
    CHECK_INT(cubic_sample(knots, out, 3), CUBIC_SAMPLES);
    CHECK_POINT(out[1], CUBIC_SAMPLES, 0, 0, 1e-3);
}
