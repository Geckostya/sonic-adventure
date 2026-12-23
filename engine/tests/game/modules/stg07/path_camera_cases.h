/* the tests of the four stages' path cameras, whose files are one but for
 * their names, their settings and how densely they sample. a test file
 * defines PC(name), a name of its camera's, PATH_CAMERA, its settings'
 * struct, and ENTRIES, its steps and the settings each takes. LOST_TIMER is
 * the timer from which it goes on once another takes its camera, and HOLDERS
 * how many may hold samples at once. include this after the game's file */
#ifndef TESTS_GAME_PATH_CAMERA_CASES_H
#define TESTS_GAME_PATH_CAMERA_CASES_H

#include <math.h>
#include <stdlib.h>
#include <string.h>

static NJS_MATRIX stack[16];
static struct task root;
static union {
    struct task_work work;
    char room[256];
} body;
static struct task_work hero, view;
static struct PATH_CAMERA setting;
static struct path road;
static struct path_point points[12];
static int act, live, sizes[4], allocs, frees;
static void *freed[4];
static Bool comp, event, hits, was_killed;
static int overrides, override_adjust, restores, adjusts, last_adjust;
static NJS_POINT3 keys_seen[12], *out_seen;
static int curves, curve_keys;
static Float curve_step;
static int sweeps;
static NJS_POINT3 swept_from;
static NJS_VECTOR swept_by;
static Float swept_radius;

#define LINE 1000
static NJS_POINT3 line[LINE];

#define WORK CAMERA(&root)
#define FOLLOW() PC(follow)(WORK, &hero, &view)
#define TAKE() PC(take)(WORK, &hero, &view)

/* ---- the fakes ---------------------------------------------------------- */

void *heap_alloc(int size)
{
    void *mem = malloc((size_t)size);

    CHECK(mem != NULL);
    CHECK(allocs < 4);
    memset(mem, 0xcc, (size_t)size);
    sizes[allocs++] = size;
    live++;
    return mem;
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    CHECK(frees < 4);
    freed[frees++] = mem;
    live--;
    free(mem);
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &root);
    was_killed = TRUE;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)act;
}

Bool camera_at_comp_level(void)
{
    return comp;
}

Bool camera_at_event_level(void)
{
    return event;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_PTR(step, camera_step_pose);
    CHECK_INT(type, CAMERA_BY_STEP);
    override_adjust = adjust;
    overrides++;
}

void camera_restore(void)
{
    restores++;
}

void camera_set_adjust(int adjust)
{
    last_adjust = adjust;
    adjusts++;
}

/* the curve runs along x, with its sample i, once the track has skipped its
 * first, at i */
int path_curve_sample(struct path_curve *curve)
{
    int i, count = curve->count * SAMPLES_PER_POINT;

    CHECK_STR(curve->format, "FFF");
    CHECK_INT(curve->kind, PATH_CURVE_BSPLINE);
    CHECK(curve->count <= 12);
    curves++;
    curve_keys = curve->count;
    curve_step = curve->step;
    memcpy(keys_seen, curve->keys, (size_t)curve->count * sizeof *keys_seen);
    out_seen = curve->out;
    for (i = 0; i < count; i++) {
        out_seen[i].x = (Float)(i - SAMPLES_SKIPPED);
        out_seen[i].y = out_seen[i].z = 0.0F;
    }
    return count;
}

/* a wall halfway */
Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    CHECK_PTR(ang, NULL);
    sweeps++;
    swept_from = *pos;
    swept_by = *speed;
    swept_radius = radius;
    if (hits) {
        speed->x *= 0.5F;
        speed->y *= 0.5F;
        speed->z *= 0.5F;
    }
    return hits;
}

/* ---- the setting -------------------------------------------------------- */

static void begin(void)
{
    int i;

    memset(&root, 0, sizeof root);
    memset(&body, 0, sizeof body);
    memset(&hero, 0, sizeof hero);
    memset(&view, 0, sizeof view);
    memset(&setting, 0, sizeof setting);
    memset(points, 0, sizeof points);
    njInitMatrix(stack, 16, 0);
    live = allocs = frees = overrides = restores = adjusts = curves = 0;
    sweeps = 0;
    comp = event = hits = was_killed = FALSE;
    act = 0x700;
    frame_step = 0;
    PC(sampled) = 0;
    camera_pose_taken = FALSE;
    player_work[0] = &hero;
    camera_work = &view;
    for (i = 0; i < 12; i++) {
        points[i].pos.x = 10.0F * (Float)i;
        points[i].pos.y = -(Float)i;
        points[i].pos.z = 100.0F - (Float)i;
    }
    for (i = 0; i < LINE; i++) {
        line[i].x = (Float)i;
        line[i].y = line[i].z = 0.0F;
    }
    road.count = 12;
    road.points = points;
    root.work = &body.work;
    WORK->stage_act = (Sint16)act;
    WORK->path = &road;
    setting.look_ahead = 60.0F;
    setting.sit_back = 40.0F;
    setting.look_share = 0.5F;
    setting.sit_share = 0.75F;
    setting.height = 9.99F; /* plus 0.01, 10 above him */
    setting.turn = 0.25F;
    setting.ease = 1.0F;
    setting.wait = 100;
    setting.first_adjust = 3;
    setting.adjust = 5;
    setting.reach = 50.0F;
    setting.leave = 70.0F;
    hero.pos.z = 95.0F; /* beside the box */
}

/* a task of this file's settings, whose box and curve are road's */
static void begin_task(void)
{
    begin();
    WORK->camera = &setting;
    PC(init)(&root);
}

/* the camera on the long line, held, with its last search at x */
static void begin_line(int x)
{
    begin_task();
    TRACK(WORK)->samples = line;
    TRACK(WORK)->count = LINE;
    TRACK(WORK)->follow_index = TRACK(WORK)->sit_index =
        TRACK(WORK)->look_index = x;
    WORK->held = HELD;
    event = TRUE;
    hero.pos.x = (Float)x;
    hero.pos.z = 0.0F;
    /* where follow would have it, looking along the line */
    view.pos.x = (Float)x - 40.0F;
    view.pos.y = 7.5F;
    view.ang.y = 0xc000;
}

/* ---- the task ----------------------------------------------------------- */

TEST(each_step_takes_its_settings)
{
    static const struct {
        void (*step)(struct task *task);
        struct PATH_CAMERA *camera;
    } entries[] = {ENTRIES};
    int i;

    for (i = 0; i < (int)(sizeof entries / sizeof entries[0]); i++) {
        begin();
        WORK->timer = 77;
        WORK->held = HELD;
        entries[i].step(&root);
        CHECK_PTR(WORK->camera, entries[i].camera);
        CHECK_INT(WORK->timer, 0);
        CHECK_INT(WORK->held, 0);
        CHECK_INT(allocs, 1);
        CHECK_INT(sizes[0], (int)sizeof *TRACK(WORK));
        CHECK_PTR(TRACK(WORK)->samples, NULL);
        CHECK_INT(TRACK(WORK)->count, 0);
        CHECK_INT(TRACK(WORK)->flags, 0);
        CHECK_PTR(root.step, PC(step));
        root.destructor(&root);
        CHECK_INT(live, 0);
        CHECK_INT(PC(sampled), 0);
    }
}

TEST(the_box_leaves_points_off_both_ends)
{
    begin();
    WORK->camera = &setting;
    setting.first = 2;
    setting.skip = 3;
    points[4].pos.y = 50.0F;
    points[5].pos.z = 1.0F;
    points[6].pos.x = 200.0F;
    points[7].pos.x = -30.0F;
    points[1].pos.x = -1000.0F; /* off it */
    points[9].pos.x = 1000.0F;
    PC(init)(&root);
    CHECK_FLOAT(WORK->low.x, -30.0F);
    CHECK_FLOAT(WORK->low.y, -8.0F);
    CHECK_FLOAT(WORK->low.z, 1.0F);
    CHECK_FLOAT(WORK->high.x, 200.0F);
    CHECK_FLOAT(WORK->high.y, 50.0F);
    CHECK_FLOAT(WORK->high.z, 98.0F);
    PC(destroy)(&root);
}

TEST(a_box_grows_by_its_margin)
{
    NJS_VECTOR margin = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 low, high;

    begin();
    PC(box)(&road, 0, 0, &margin, &low, &high);
    CHECK_FLOAT(low.x, -1.0F);
    CHECK_FLOAT(low.y, -13.0F);
    CHECK_FLOAT(low.z, 86.0F);
    CHECK_FLOAT(high.x, 111.0F);
    CHECK_FLOAT(high.y, 2.0F);
    CHECK_FLOAT(high.z, 103.0F);
}

TEST(a_point_lies_in_the_box_within_the_margin)
{
    static NJS_POINT3 low = {-10.0F, -20.0F, -30.0F};
    static NJS_POINT3 high = {10.0F, 20.0F, 30.0F};
    static NJS_VECTOR margin = {1.0F, 2.0F, 3.0F};
    static const Float edges[3] = {11.0F, 22.0F, 33.0F};
    NJS_POINT3 at;
    int axis, side;

    for (axis = 0; axis < 3; axis++) {
        for (side = -1; side <= 1; side += 2) {
            at.x = at.y = at.z = 0.0F;
            VECTOR_FLOATS(&at)[axis] = (Float)side * edges[axis];
            CHECK(PC(in_box)(&at, &low, &high, &margin));
            VECTOR_FLOATS(&at)[axis] = (Float)side * (edges[axis] + 0.01F);
            CHECK(!PC(in_box)(&at, &low, &high, &margin));
        }
    }
}

/* ---- the step ----------------------------------------------------------- */

TEST(the_task_ends_with_its_act)
{
    begin_task();
    act++;
    PC(step)(&root);
    CHECK(was_killed);
    CHECK_INT(WORK->timer, 0);
    PC(destroy)(&root);
}

TEST(it_acts_on_a_frames_first_step)
{
    begin_task();
    WORK->timer = REST + 1;
    frame_step = 1;
    PC(step)(&root);
    CHECK_INT(WORK->timer, REST + 1);
    CHECK_INT(curves, 0);
    frame_step = 0;
    PC(step)(&root);
    CHECK_INT(WORK->timer, REST + 2);
    CHECK_INT(curves, 1);
    PC(destroy)(&root);
}

TEST(it_samples_the_curve_near_the_box_after_a_rest)
{
    int i;

    begin();
    WORK->camera = &setting;
    setting.first = 1;
    setting.skip = 2;
    PC(init)(&root);
    WORK->timer = REST;
    PC(step)(&root);
    CHECK_INT(curves, 0);
    CHECK_INT(WORK->timer, REST + 1);
    PC(step)(&root);
    CHECK_INT(curves, 1);
    /* the curve's keys run from point skip, and leave first off the end */
    CHECK_INT(curve_keys, 9);
    for (i = 0; i < 9; i++) {
        CHECK_FLOAT(keys_seen[i].x, points[i + 2].pos.x);
        CHECK_FLOAT(keys_seen[i].y, points[i + 2].pos.y);
        CHECK_FLOAT(keys_seen[i].z, points[i + 2].pos.z);
    }
    CHECK_FLOAT(curve_step, 1.0F / SAMPLES_PER_POINT);
    CHECK_INT(sizes[1], 12 * SAMPLES_PER_POINT * 12);
    CHECK_INT(sizes[2], 9 * 12);
    CHECK_INT(live, 2); /* the keys are gone */
    CHECK_PTR(TRACK(WORK)->samples, out_seen + SAMPLES_SKIPPED);
    CHECK_INT(TRACK(WORK)->count,
              9 * SAMPLES_PER_POINT - SAMPLES_SKIPPED - SAMPLES_DROPPED);
    CHECK_INT(PC(sampled), 1);
    CHECK_INT(WORK->held, 0);
    PC(destroy)(&root);
    CHECK_INT(live, 0);
    CHECK_INT(PC(sampled), 0);
}

TEST(it_stays_idle_while_the_camera_is_taken_or_far)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin_task();
        WORK->timer = REST + 1;
        comp = i == 0;
        event = i == 1;
        hero.pos.x = i == 2 ? 161.0F : i == 3 ? -51.0F : 0.0F;
        hero.pos.z = 95.0F;
        PC(step)(&root);
        CHECK_INT(curves, 0);
        comp = event = FALSE;
        hero.pos.x = i == 2 ? 159.0F : -49.0F;
        PC(step)(&root);
        CHECK_INT(curves, 1);
        PC(destroy)(&root);
    }
}

TEST(only_so_many_hold_samples_at_once)
{
    begin_task();
    WORK->timer = REST + 1;
    PC(sampled) = HOLDERS;
    PC(step)(&root);
    CHECK_INT(curves, 0);
    PC(sampled) = HOLDERS - 1;
    PC(step)(&root);
    CHECK_INT(curves, 1);
    CHECK_INT(PC(sampled), HOLDERS);
    hero.pos.x = 50.0F; /* it goes on with those it has */
    hero.pos.z = 45.0F;
    PC(step)(&root);
    CHECK_INT(WORK->held, HELD);
    PC(destroy)(&root);
    CHECK_INT(PC(sampled), HOLDERS - 1);
}

TEST(it_takes_the_camera_a_frame_later_and_frees_far_off)
{
    begin_task();
    WORK->timer = REST + 1;
    hero.pos.x = 20.0F;
    hero.pos.z = 51.0F; /* past reach of the curve, not of the box */
    PC(step)(&root);
    CHECK_INT(curves, 1);
    PC(step)(&root);
    CHECK_INT(WORK->held, 0);
    CHECK_INT(overrides, 0);
    hero.pos.z = 49.0F;
    PC(step)(&root);
    CHECK_INT(WORK->held, HELD);
    CHECK_INT(WORK->timer, 1);
    CHECK_INT(overrides, 1);
    WORK->held = 0;
    WORK->timer = REST;
    hero.pos.x = 5000.0F;
    PC(step)(&root); /* it rests first */
    CHECK_INT(live, 2);
    PC(step)(&root);
    CHECK_INT(live, 1);
    CHECK_PTR(freed[1], out_seen);
    CHECK_PTR(TRACK(WORK)->samples, NULL);
    CHECK_INT(TRACK(WORK)->count, 0);
    CHECK_INT(PC(sampled), 0);
    PC(step)(&root);
    CHECK_INT(live, 1);
    PC(destroy)(&root);
    CHECK_INT(live, 0);
}

TEST(it_gives_the_camera_back)
{
    static const struct {
        Bool comp, event;
        Float hero_y;
        Bool held;
        int restores, timer;
    } cases[] = {
        {FALSE, TRUE, 0.0F, TRUE, 0, 51},
        {FALSE, TRUE, 61.0F, FALSE, 1, 1}, /* follow lets go */
        {FALSE, FALSE, 0.0F, FALSE, 0, LOST_TIMER + 1}, /* another took it */
        {TRUE, TRUE, 0.0F, FALSE, 0, LOST_TIMER + 1},
        {TRUE, FALSE, 0.0F, FALSE, 0, LOST_TIMER + 1}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_line(500);
        WORK->timer = 50;
        comp = cases[i].comp;
        event = cases[i].event;
        hero.pos.y = cases[i].hero_y;
        camera_pose_taken = TRUE;
        PC(step)(&root);
        CHECK_INT(WORK->held, cases[i].held ? HELD : 0);
        CHECK_INT(WORK->timer, cases[i].timer);
        CHECK_INT(restores, cases[i].restores);
        CHECK_INT(camera_pose_taken, FALSE);
        TRACK(WORK)->samples = NULL;
        PC(destroy)(&root);
    }
}

TEST(its_timer_holds_at_its_top)
{
    begin_line(500);
    WORK->timer = 65534;
    PC(step)(&root);
    CHECK_INT(WORK->timer, 65535);
    PC(step)(&root);
    CHECK_INT(WORK->timer, 65535);
}

/* ---- the searches ------------------------------------------------------- */

static NJS_POINT3 cloud[40];

/* the search as its comment tells it: the nearest of samples from first to
 * last, a tie to the later, and the runner-up the nearest before it */
static int brute(const NJS_POINT3 *at, int first, int last, Bool flat,
                 int *second, double *best)
{
    double nearest = 1e30, gap;
    int i, index = -1;

    *second = -1;
    for (i = first; i <= last; i++) {
        double x = (double)at->x - cloud[i].x;
        double y = flat ? 0.0 : (double)at->y - cloud[i].y;
        double z = (double)at->z - cloud[i].z;

        gap = x * x + y * y + z * z;
        if (gap <= nearest) {
            *second = index;
            nearest = gap;
            index = i;
        }
    }
    if (*second < 0) {
        *second = first + 1;
    }
    *best = sqrt(nearest);
    return index;
}

TEST(the_searches_find_the_nearest_sample)
{
    unsigned seed = 12345;
    int run, i, k, index, second, want, first, last;
    double best;
    Float distance;
    NJS_POINT3 at, nearest;
    NJS_VECTOR way;

    njInitMatrix(stack, 16, 0);
    for (run = 0; run < 2000; run++) {
        Float *walk = VECTOR_FLOATS(&cloud[0]);
        Bool flat = run & 1;
        int from = run % 40;

        /* whole coordinates, for ties */
        for (i = 0; i < 40 * 3; i++) {
            seed = seed * 1103515245U + 12345U;
            walk[i] = (Float)((int)(seed >> 16) % 13 - 6);
        }
        walk = VECTOR_FLOATS(&at);
        for (i = 0; i < 3; i++) {
            seed = seed * 1103515245U + 12345U;
            walk[i] = (Float)((int)(seed >> 16) % 17 - 8);
        }
        if (run & 2) {
            first = from - 5 < 0 ? 0 : from - 5;
            last = from + 5 > 39 ? 39 : from + 5;
            index = flat ? PC(nearest_flat_near)(from, 5, &at, cloud, 40,
                                                 &distance, NULL, &way)
                         : PC(nearest_near)(from, 5, &at, cloud, 40, &distance,
                                            NULL, &way);
        } else {
            first = 0;
            last = 39;
            index =
                flat ? PC(nearest_flat)(&at, cloud, 40, &distance, NULL, &way)
                     : PC(nearest)(&at, cloud, 40, &distance, NULL, &way);
        }
        want = brute(&at, first, last, flat, &second, &best);
        CHECK_INT(index, want);
        CHECK_NEAR(distance, (Float)best, 1e-4F);
        if (cloud[second].x == cloud[index].x &&
            cloud[second].y == cloud[index].y &&
            cloud[second].z == cloud[index].z) {
            continue; /* two samples in one place have no line */
        }
        if (run & 2) {
            k = flat ? PC(nearest_flat_near)(from, 5, &at, cloud, 40, NULL,
                                             &nearest, &way)
                     : PC(nearest_near)(from, 5, &at, cloud, 40, NULL, &nearest,
                                        &way);
        } else {
            k = flat ? PC(nearest_flat)(&at, cloud, 40, NULL, &nearest, &way)
                     : PC(nearest)(&at, cloud, 40, NULL, &nearest, &way);
        }
        CHECK_INT(k, want);
        CHECK_FLOAT(way.x, cloud[second].x - cloud[index].x);
        CHECK_FLOAT(way.y, cloud[second].y - cloud[index].y);
        CHECK_FLOAT(way.z, cloud[second].z - cloud[index].z);
        /* the point on their line square to it */
        CHECK_NEAR((at.x - nearest.x) * way.x + (at.y - nearest.y) * way.y +
                       (at.z - nearest.z) * way.z,
                   0.0F, 2e-2F);
    }
}

TEST(a_find_measures_to_the_line_in_all_three_axes)
{
    NJS_POINT3 at = {300.25F, 4.0F, 3.0F}, nearest;
    NJS_VECTOR way;
    Float distance;

    begin_line(500);
    CHECK_INT(PC(find)(&at, &nearest, &way, &distance, WORK), 300);
    CHECK_NEAR(distance, 5.0F, 1e-3F);
    CHECK_NEAR(nearest.x, 300.25F, 1e-3F);
    CHECK_FLOAT(way.x, -1.0F); /* back to the sample before */
    CHECK_INT(PC(find_flat)(&at, &nearest, &way, &distance, WORK), 300);
    CHECK_NEAR(distance, 5.0F, 1e-3F);
    CHECK_INT(PC(find)(&at, &nearest, &way, NULL, WORK), 300);
}

TEST(the_flat_distance_leaves_y_out)
{
    NJS_POINT3 one = {1.0F, 100.0F, 2.0F}, other = {4.0F, -7.0F, 6.0F};

    CHECK_FLOAT(PC(flat_distance_squared)(&one, &other), 25.0F);
    CHECK_FLOAT(PC(distance_squared)(&one, &other), 25.0F + 107.0F * 107.0F);
}

TEST(the_ends_are_the_first_sample_and_the_last_two)
{
    begin_line(500);
    CHECK(PC(at_ends)(-1, WORK));
    CHECK(PC(at_ends)(0, WORK));
    CHECK(!PC(at_ends)(1, WORK));
    CHECK(!PC(at_ends)(LINE - 3, WORK));
    CHECK(PC(at_ends)(LINE - 2, WORK));
    CHECK(PC(at_ends)(LINE - 1, WORK));
}

/* ---- the take ----------------------------------------------------------- */

TEST(the_take_needs_player_0_within_reach_and_off_the_ends)
{
    static const struct {
        int flags;
        Float x, y;
        Bool takes;
    } cases[] = {{0, 500.0F, 49.9F, TRUE},
                 {0, 500.0F, 50.1F, FALSE},
                 {PATH_CAMERA_FLAT, 500.0F, 49.9F, TRUE},
                 {PATH_CAMERA_FLAT, 500.0F, 50.1F, FALSE},
                 {0, 0.0F, 0.0F, TRUE},
                 {PATH_CAMERA_ENDS, 0.0F, 0.0F, FALSE},
                 {PATH_CAMERA_ENDS, 1.0F, 0.0F, TRUE},
                 {PATH_CAMERA_ENDS, 998.0F, 0.0F, FALSE},
                 {PATH_CAMERA_ENDS, 997.0F, 0.0F, TRUE}};
    int i;

    for (i = 0; i < 9; i++) {
        begin_line(7);
        setting.flags = cases[i].flags;
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y;
        view.ang.x = 11;
        view.ang.z = 13;
        camera_pose_taken = TRUE;
        CHECK_INT(TAKE(), cases[i].takes);
        CHECK_INT(TRACK(WORK)->follow_index, (int)cases[i].x);
        CHECK_INT(TRACK(WORK)->sit_index, (int)cases[i].x);
        CHECK_INT(TRACK(WORK)->look_index, (int)cases[i].x);
        CHECK_INT(overrides, cases[i].takes);
        CHECK_INT(camera_pose_taken, !cases[i].takes);
        if (cases[i].takes) {
            CHECK_INT(override_adjust, 3);
            CHECK_FLOAT(camera_pose_pos.x, view.pos.x);
            CHECK_FLOAT(camera_pose_pos.y, view.pos.y);
            CHECK_INT(camera_pose_ang.x, 11);
            CHECK_INT(camera_pose_ang.y, 0xc000);
            CHECK_INT(camera_pose_ang.z, 13);
        }
    }
}

/* the line's way as the searches give it is toward -x, which atan2f makes
 * 0xc000 */
static const struct turned {
    int flags, view_y, was;
    Bool backward;
} turned_cases[] = {
    {0, 0x4000, 0, FALSE},
    {PATH_CAMERA_BACKWARD, 0xc000, 0, TRUE},
    {PATH_CAMERA_ALIGN, 0xc000, TRACK_BACKWARD, FALSE},
    {PATH_CAMERA_ALIGN, 0x4000, 0, TRUE},
    {PATH_CAMERA_ALIGN, 0x8010, TRACK_BACKWARD, FALSE},
    {PATH_CAMERA_ALIGN, 0x7ff0, 0, TRUE},
    {PATH_CAMERA_ALIGN, 0xfff0, TRACK_BACKWARD, FALSE},
    {PATH_CAMERA_ALIGN, 0x0010, 0, TRUE},
    /* ALIGN decides over BACKWARD */
    {PATH_CAMERA_ALIGN | PATH_CAMERA_BACKWARD, 0xc000, 0, FALSE},
    {0, 0xc000, TRACK_BACKWARD, TRUE}, /* nothing clears it */
};
#define TURNED (int)(sizeof turned_cases / sizeof turned_cases[0])

TEST(the_take_turns_the_track_the_cameras_way)
{
    int i;

    for (i = 0; i < TURNED; i++) {
        begin_line(500);
        setting.flags = turned_cases[i].flags;
        view.ang.y = turned_cases[i].view_y;
        TRACK(WORK)->flags = turned_cases[i].was;
        CHECK(TAKE());
        CHECK_INT(TRACK(WORK)->flags,
                  turned_cases[i].backward ? TRACK_BACKWARD : 0);
        CHECK_FLOAT(TRACK(WORK)->direction.x,
                    turned_cases[i].backward ? 1.0F : -1.0F);
    }
}

/* ---- the follow --------------------------------------------------------- */

TEST(the_camera_sits_behind_and_looks_ahead)
{
    int flat;

    for (flat = 0; flat < 2; flat++) {
        begin_line(500);
        setting.flags = flat ? PATH_CAMERA_FLAT : 0;
        camera_pose_taken = TRUE;
        TRACK(WORK)->direction.x = -1.0F;
        TRACK(WORK)->direction.y = TRACK(WORK)->direction.z = 0.0F;
        view.pos.x = 0.0F;
        CHECK(FOLLOW());
        CHECK_NEAR(camera_pose_pos.x, 460.0F, 1e-2F);
        CHECK_NEAR(camera_pose_pos.y, 7.5F, 1e-3F); /* 0.75 of 10 */
        CHECK_NEAR(camera_pose_pos.z, 0.0F, 1e-3F);
        CHECK_INT(TRACK(WORK)->follow_index, 500);
        CHECK_INT(TRACK(WORK)->sit_index, 460);
        CHECK_INT(TRACK(WORK)->look_index, 560);
        CHECK_INT(camera_pose_taken, FALSE);
        /* the look point is 100 on, and 2.5 lower, a quarter turned to */
        CHECK_NEAR((Sint16)(camera_pose_ang.y - 0xc000), 0, 1.0F);
        CHECK_NEAR(camera_pose_ang.x, -65, 1.0F);
        CHECK_INT(camera_pose_ang.z, 0);
        CHECK_INT(sweeps, 0);
    }
}

TEST(a_backward_track_sits_on_the_other_side)
{
    begin_line(500);
    setting.flags = PATH_CAMERA_BACKWARD;
    CHECK(FOLLOW());
    CHECK_INT(TRACK(WORK)->sit_index, 540);
    CHECK_INT(TRACK(WORK)->look_index, 440);
    CHECK_NEAR(camera_pose_pos.x, 540.0F, 1e-2F);
}

TEST(the_offset_from_the_curve_is_shared_out)
{
    begin_line(500);
    hero.pos.z = 20.0F;
    setting.turn = 1.0F;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.y, 7.5F, 1e-3F);
    CHECK_NEAR(camera_pose_pos.z, 15.0F, 1e-3F);
    /* looking from (460, 7.5, 15) at (560, 5, 10) */
    CHECK_NEAR((Sint16)camera_pose_ang.y, atan2f(-100.0F, 5.0F) * 10430.378F,
               2.0F);
    CHECK_NEAR((Sint16)camera_pose_ang.x,
               atan2f(-2.5F, sqrtf(10025.0F)) * 10430.378F, 2.0F);
}

TEST(the_followed_point_is_up_his_own_axis)
{
    begin_line(500);
    setting.turn = 0.0F;
    hero.ang.z = 0x4000;
    CHECK(FOLLOW());
    CHECK_INT(TRACK(WORK)->follow_index, 490);
    CHECK_NEAR(camera_pose_pos.y, 0.0F, 1e-2F);
    begin_line(500);
    hero.ang.x = 0x4000;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.z, 7.5F, 1e-2F);
}

TEST(it_turns_a_share_of_the_short_way)
{
    static const struct {
        int from, to;
    } cases[] = {{0xc100, 0xc0c0},          {0xbf00, 0xbf40},
                 {0x3000, 0x1400},          {0x5000, 0x5000 + 0x1c00},
                 {0x4100, 0x4100 + 0x1fc0}, {0x1c100, 0x1c0c0}};
    int i;

    for (i = 0; i < 6; i++) {
        begin_line(500);
        view.ang.y = cases[i].from;
        CHECK(FOLLOW());
        CHECK_NEAR((Sint16)(camera_pose_ang.y - cases[i].to), 0, 1.0F);
    }
    begin_line(500);
    setting.look_share = 0.75F; /* level */
    view.ang.x = 0x1000;
    CHECK(FOLLOW());
    CHECK_NEAR((Sint16)camera_pose_ang.x, 0x0c00, 1.0F);
}

TEST(it_moves_a_share_of_the_way)
{
    begin_line(500);
    setting.ease = 0.25F;
    view.pos.x = 420.0F;
    view.pos.y = 107.5F;
    view.pos.z = 40.0F;
    CHECK(FOLLOW());
    CHECK_NEAR(camera_pose_pos.x, 430.0F, 1e-2F);
    CHECK_NEAR(camera_pose_pos.y, 82.5F, 1e-2F);
    CHECK_NEAR(camera_pose_pos.z, 30.0F, 1e-2F);
}

TEST(it_lets_go_far_from_the_curve_or_at_its_ends)
{
    static const struct {
        int flags;
        Float x, y;
        Bool stays;
    } cases[] = {{0, 500.0F, 59.9F, TRUE},
                 {0, 500.0F, 60.1F, FALSE},
                 {PATH_CAMERA_FLAT, 500.0F, 59.9F, TRUE},
                 {PATH_CAMERA_FLAT, 500.0F, 60.1F, FALSE},
                 {0, 0.0F, 0.0F, TRUE},
                 {PATH_CAMERA_ENDS, 0.0F, 0.0F, FALSE},
                 {PATH_CAMERA_ENDS, 1.0F, 0.0F, TRUE},
                 {PATH_CAMERA_ENDS, 998.0F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        begin_line(500);
        setting.flags = cases[i].flags;
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y;
        CHECK_INT(FOLLOW(), cases[i].stays);
        CHECK_INT(camera_pose_taken, FALSE);
    }
}

TEST(once_posed_it_searches_only_nearby)
{
    int flat;

    for (flat = 0; flat < 2; flat++) {
        begin_line(100);
        setting.flags = flat ? PATH_CAMERA_FLAT : 0;
        hero.pos.x = 900.0F;
        camera_pose_taken = TRUE;
        TRACK(WORK)->direction.x = -1.0F;
        TRACK(WORK)->direction.y = TRACK(WORK)->direction.z = 0.0F;
        FOLLOW();
        CHECK_INT(TRACK(WORK)->follow_index, 100 + SEARCH);
        CHECK_INT(TRACK(WORK)->sit_index, 100 + SEARCH);
        FOLLOW(); /* it wasn't posed: the whole curve */
        CHECK_INT(TRACK(WORK)->follow_index, 900);
        CHECK_INT(TRACK(WORK)->sit_index, 860);
    }
}

TEST(its_direction_nears_the_curves_nine_tenths_a_frame)
{
    static const Float length = 0.905538F; /* of (0.9, 0.1) */
    int backward;

    for (backward = 0; backward < 2; backward++) {
        begin_line(500);
        camera_pose_taken = TRUE;
        TRACK(WORK)->flags = backward ? TRACK_BACKWARD : 0;
        TRACK(WORK)->direction.x = TRACK(WORK)->direction.y = 0.0F;
        TRACK(WORK)->direction.z = 1.0F;
        FOLLOW();
        CHECK_NEAR(TRACK(WORK)->direction.x, (backward ? 0.9F : -0.9F) / length,
                   1e-4F);
        CHECK_NEAR(TRACK(WORK)->direction.y, 0.0F, 1e-6F);
        CHECK_NEAR(TRACK(WORK)->direction.z, 0.1F / length, 1e-4F);
    }
}

TEST(unposed_the_follow_turns_the_track_as_the_take_does)
{
    int i;

    for (i = 0; i < TURNED; i++) {
        begin_line(500);
        setting.flags = turned_cases[i].flags;
        view.ang.y = turned_cases[i].view_y;
        TRACK(WORK)->flags = turned_cases[i].was;
        CHECK(FOLLOW());
        CHECK_INT(TRACK(WORK)->flags,
                  turned_cases[i].backward ? TRACK_BACKWARD : 0);
        CHECK_NEAR(TRACK(WORK)->direction.x,
                   turned_cases[i].backward ? 1.0F : -1.0F, 1e-6F);
    }
}

TEST(a_wall_stops_the_camera)
{
    static const struct {
        int flags;
        Bool wall;
        Float z;
        int sweeps;
        Float after;
    } cases[] = {/* the place is 7.5 from the sit point */
                 {PATH_CAMERA_WALLS, TRUE, 7.4F, 1, 3.7F},
                 {PATH_CAMERA_WALLS, FALSE, 7.4F, 1, 0.0F},
                 {PATH_CAMERA_WALLS, TRUE, 7.6F, 0, 0.0F},
                 {0, TRUE, 7.4F, 0, 0.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_line(500);
        setting.flags = cases[i].flags;
        hits = cases[i].wall;
        view.pos.y = 0.0F;
        view.pos.z = cases[i].z;
        CHECK(FOLLOW());
        CHECK_INT(sweeps, cases[i].sweeps);
        CHECK_NEAR(camera_pose_pos.z, cases[i].after, 1e-3F);
        CHECK_NEAR(camera_pose_pos.y, cases[i].after != 0.0F ? 3.75F : 7.5F,
                   1e-3F);
        if (sweeps) {
            CHECK_FLOAT(swept_radius, 9.99F);
            CHECK_FLOAT(swept_from.z, 7.4F);
            CHECK_NEAR(swept_by.y, 7.5F, 1e-3F);
            CHECK_NEAR(swept_by.z, -7.4F, 1e-3F);
        }
    }
}

TEST(it_sets_its_adjust_after_a_wait)
{
    begin_line(500);
    WORK->timer = 99;
    FOLLOW();
    CHECK_INT(adjusts, 0);
    WORK->timer = 100;
    FOLLOW();
    CHECK_INT(adjusts, 1);
    CHECK_INT(last_adjust, 5);
}

#endif
