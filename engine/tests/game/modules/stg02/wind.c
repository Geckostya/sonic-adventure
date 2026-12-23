/* modules/stg02/wind.c: Windy Valley's leaves, blown, rising, swarming and
 * flying along a path, and the winds that make them: a blower, a box and a
 * column, which lift player 0 */
#include "check.h"

#include "stg02/wind.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

static NJS_MATRIX stack[16];
static struct task hero_task;
static struct task_motion hero_motion;
static struct player hero_state;
static struct task_work camera;
static Bool editing, leaves;
static int trees, lines, updrafts;
static NJS_OBJECT *last_tree;
static Float lift_given;
static struct path_point points[20];
static struct path way = {.count = 20, .points = points, .length = 1900.0F};

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    trees++;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK(p != NULL);
    CHECK(n > 0);
    (void)attr;
    lines++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

struct task *player_get_task(Uint8 player)
{
    return player == 0 ? &hero_task : NULL;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

void player_updraft(Sint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(z, 0.0F);
    lift_given = y;
    updrafts++;
}

Float polygon_point_distance2_across(NJS_POINT3 *a, NJS_POINT3 *b)
{
    Float x = a->x - b->x, z = a->z - b->z;

    return (x * x) + (z * z);
}

Float polygon_point_distance2(NJS_POINT3 *a, NJS_POINT3 *b)
{
    Float y = a->y - b->y;

    return polygon_point_distance2_across(a, b) + (y * y);
}

/* the path runs along x, its points 100 apart */
Bool path_get_distance(struct path *path, Uint32 index, Float *distance)
{
    CHECK_PTR(path, &way);
    CHECK((int)index < path->count);
    *distance = index * 100.0F;
    return TRUE;
}

Bool path_sample(struct path *path, struct path_sample *sample)
{
    CHECK_PTR(path, &way);
    sample->pos.x = sample->distance;
    sample->pos.y = sample->pos.z = 0.0F;
    return sample->distance < way.length;
}

/* ---- the setting --------------------------------------------------------- */

static void begin(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero_task, 0, sizeof hero_task);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&hero_state, 0, sizeof hero_state);
    memset(&camera, 0, sizeof camera);
    hero_task.work = &hero;
    hero_task.motion = &hero_motion;
    hero_motion.record = &hero_state;
    player_motion[0] = &hero_motion;
    camera_work = &camera;
    hero.pos.x = 1000.0F;
    editing = leaves = FALSE;
    edit_mode = 0;
    frame_step = 0;
    trees = lines = updrafts = 0;
    last_tree = NULL;
    lift_given = 99.0F;
    for (i = 0; i < 20; i++) {
        points[i].pos.x = i * 100.0F;
    }
}

static struct task *place(void (*step)(struct task *task))
{
    return task_create(TASK_WORK, 1, step);
}

static int step_until_killed(struct task *task, int most)
{
    int steps = 0;

    while (killed == 0) {
        CHECK(steps < most);
        task->step(task);
        steps++;
    }
    return steps;
}

/* ---- the leaves ---------------------------------------------------------- */

TEST(a_leaf_is_one_of_three)
{
    static const struct {
        Float share;
        NJS_OBJECT *object;
    } kinds[] = {
        {0.05F, &dat_0c9bfa2c}, {0.15F, &dat_0c9bfb30}, {0.25F, &dat_0c9bfc34},
        {0.35F, &dat_0c9bfa2c}, {0.95F, &dat_0c9bfa2c},
    };
    static void (*const steps[])(struct task *task) = {
        leaf_blown_step,
        leaf_rise_step,
        leaf_swarm_step,
    };
    struct task *task;
    size_t i, j;

    for (j = 0; j < sizeof steps / sizeof steps[0]; j++) {
        for (i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
            begin();
            roll_all(kinds[i].share);
            task = place(steps[j]);
            LEAF_LIFE(task->work) = 5;
            LEAF(task->work)->around.player = &hero;
            task->step(task);
            CHECK_PTR(last_tree, kinds[i].object);
            CHECK_INT(LEAF_SIZE(task->work),
                      (int)((1.0F + (2.0F * kinds[i].share)) * 16.0F));
        }
    }
}

TEST(a_blown_leaf_falls_and_goes)
{
    struct task *task;
    struct task_work *work;

    begin();
    task = place(leaf_blown_step);
    work = task->work;
    LEAF_SPEED(work).x = 3.0F;
    task->step(task);
    CHECK_FLOAT(work->pos.x, 0.0F);
    CHECK_INT(LEAF_LIFE(work), LEAF_STEPS);
    CHECK_INT(work->ang.y, 0x8000);
    task->step(task);
    CHECK_FLOAT(work->pos.x, 3.0F);
    CHECK_NEAR(work->pos.y, -0.05F, 1e-5F);
    CHECK_INT(LEAF(work)->spin_x, 65536 - 384);
    CHECK_INT(work->ang.x, 0x8000 + 65536 - 384); /* @bug: a turn too many */
    CHECK_INT(step_until_killed(task, 200), LEAF_STEPS - 1);
    CHECK_FLOAT(LEAF_SPEED(work).y, -LEAF_FALL_MAX);
}

TEST(a_blown_leaf_rocks_as_it_falls)
{
    struct task *task;
    struct task_work *work;

    begin();
    task = place(leaf_blown_step);
    work = task->work;
    task->step(task);
    work->ang.x = 0x4000;
    work->ang.y = 0x4000;
    LEAF(work)->spin_x = 0;
    LEAF(work)->spin_y = 100;
    task->step(task);
    CHECK_INT(LEAF(work)->spin_x, 384);
    CHECK_INT(work->ang.x, 0x4000 + 384);
    CHECK_INT(work->ang.y, 0x4000 + 100);
    CHECK_NEAR(LEAF_SPEED(work).x, 0.5F, 2e-3F); /* the way it lies */
    LEAF_SPEED(work).y = 1.0F; /* one that rises tumbles over */
    work->ang.x = 0;
    task->step(task);
    CHECK_INT(LEAF(work)->spin_x, 0);
    CHECK_INT(work->ang.x, (int)(0.95F * 2048.0F));
}

TEST(he_pushes_a_leaf_away_and_up)
{
    NJS_VECTOR push;
    struct task_work leaf;

    begin();
    memset(&leaf, 0, sizeof leaf);
    hero.pos.x = -10.0F;
    CHECK_NEAR(leaf_push(&leaf, &push), 0.2F, 1e-4F);
    CHECK_NEAR(push.x, 0.2F, 1e-4F);
    CHECK_FLOAT(push.y, 0.2F);
    CHECK_FLOAT(push.z, 0.0F);
    hero.pos.x = 0.0F;
    hero.pos.z = 19.0F;
    CHECK_NEAR(leaf_push(&leaf, &push), 0.02F, 1e-4F);
    CHECK_NEAR(push.z, -0.02F, 1e-4F);
    hero.pos.z = 20.0F;
    CHECK_FLOAT(leaf_push(&leaf, &push), 0.0F);
    CHECK_FLOAT(push.y, 0.0F);
    player_work[0] = NULL;
    CHECK_FLOAT(leaf_push(&leaf, &push), 0.0F);
}

TEST(a_rising_leaf_floats_about_its_top)
{
    struct task *task;
    struct task_work *work;

    begin();
    task = place(leaf_rise_step);
    work = task->work;
    LEAF_LIFE(work) = 2;
    LEAF(work)->around.top = 10.0F;
    LEAF_SPEED(work).y = 6.0F;
    task->step(task);
    CHECK_FLOAT(work->pos.y, 6.0F); /* it moves from its first step */
    CHECK_INT(work->mode, LEAF_DRIFT);
    work->ang.x = 0x2000; /* up, the way it turns */
    work->ang.y = 0x4000;
    task->step(task);
    CHECK_FLOAT(LEAF_SPEED(work).y, 6.1F);
    CHECK_NEAR(LEAF_SPEED(work).x, 0.1F, 1e-4F);
    CHECK_FLOAT(work->pos.y, 12.1F);
    task->step(task);
    CHECK_INT(work->mode, LEAF_FALL);
    LEAF_SPEED(work).y = 0.05F;
    task->step(task);
    CHECK_NEAR(LEAF_SPEED(work).y, -0.05F, 1e-5F);
    work->pos.y = 9.0F;
    LEAF_SPEED(work).y = -0.95F;
    task->step(task);
    CHECK_FLOAT(LEAF_SPEED(work).y, -1.0F);
    CHECK_INT(work->mode, LEAF_DRIFT);
    frame_step = 1; /* a frame's second step only moves it on */
    work->ang.x = 0x2000;
    task->step(task);
    CHECK_FLOAT(LEAF_SPEED(work).y, -1.0F);
    frame_step = 0;
    CHECK_INT(step_until_killed(task, 200), LEAF_STEPS - 5);
}

TEST(a_swarming_leaf_keeps_about_him)
{
    static const struct {
        Float away, pull;
    } places[] = {
        {9.0F, 0.2F},   {-9.0F, -0.2F}, {11.0F, -0.2F},
        {-29.0F, 0.2F}, {31.0F, 0.0F},
    };
    struct task *task;
    struct task_work *work;
    size_t i;

    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        begin();
        hero.pos.x = 0.0F;
        task = place(leaf_swarm_step);
        work = task->work;
        LEAF(work)->around.player = &hero;
        task->step(task);
        CHECK_FLOAT(work->pos.y, -10.0F); /* it starts below him */
        CHECK_INT(LEAF_LIFE(work), SWARM_STEPS - 1);
        work->ang.x = work->ang.y = 0;
        work->pos.x = places[i].away;
        work->pos.y = work->pos.z = 0.0F;
        LEAF_SPEED(work).x = LEAF_SPEED(work).y = LEAF_SPEED(work).z = 0.0F;
        task->step(task);
        CHECK_NEAR(LEAF_SPEED(work).x, places[i].pull, 1e-5F);
        CHECK_NEAR(LEAF_SPEED(work).z,
                   0.1F + (i < 2   ? -0.2F
                           : i < 4 ? 0.2F
                                   : 0.0F),
                   1e-5F);
    }
    CHECK_INT(step_until_killed(task, 400), SWARM_STEPS - 2);
}

TEST(a_leaf_far_below_him_only_falls)
{
    struct task *task;
    int i;

    begin();
    task = place(leaf_swarm_step);
    LEAF(task->work)->around.player = &hero;
    task->step(task);
    hero.pos.y = 21.0F;
    task->step(task);
    CHECK_INT(task->work->mode, LEAF_FALL);
    hero.pos.y = -10.0F;
    for (i = 0; i < 20; i++) {
        task->step(task);
    }
    CHECK_INT(task->work->mode, LEAF_FALL);
    CHECK_FLOAT(LEAF_SPEED(task->work).y, -1.0F);
}

TEST(leaves_leave_with_the_stage)
{
    static void (*const steps[])(struct task *task) = {
        leaf_blown_step,        leaf_rise_step,      leaf_swarm_step,
        windy_leaf_blower_step, windy_box_wind_step, windy_column_wind_step,
    };
    size_t i;

    begin();
    leaves = TRUE;
    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        struct task *task = place(steps[i]);

        task->step(task);
        CHECK_INT(task->work->mode, 0);
    }
    CHECK_INT(trees, 0);
}

/* ---- the path's leaves --------------------------------------------------- */

static struct task *path_leaf(int phase)
{
    struct task *task = place(windy_path_leaf_step);

    PATH_LEAF(task->work)->path = &way;
    PATH_LEAF(task->work)->phase = (Sint8)phase;
    task->step(task);
    return task;
}

TEST(a_path_leaf_gathers_behind_its_point)
{
    static const struct {
        int phase;
        Float x;
    } starts[] = {{0, 0.0F},     {1, 100.0F},   {7, 700.0F},
                  {18, 1800.0F}, {19, 1800.0F}, {20, 1800.0F}};
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof starts / sizeof starts[0]; i++) {
        begin();
        task = path_leaf(starts[i].phase);
        CHECK_NEAR(task->work->pos.x, starts[i].x - (0.6F * GATHER_SETBACK),
                   1e-2F);
        CHECK_FLOAT(task->work->pos.y, 0.0F);
        CHECK_INT(task->work->mode, LEAF_GATHER);
        CHECK_INT(PATH_LEAF(task->work)->model, 2);
    }
}

TEST(a_path_leaf_rides_to_its_end)
{
    struct task *task;
    struct task_work *work;
    int i;

    begin();
    task = path_leaf(10);
    work = task->work;
    task->step(task);
    CHECK_NEAR(LEAF_SPEED(work).x, CLOSE_ACCEL, 1e-5F);
    for (i = 0; i < GATHER_STEPS - 2; i++) {
        task->step(task);
        CHECK_INT(work->mode, LEAF_GATHER);
    }
    task->step(task);
    CHECK_INT(work->mode, LEAF_FLY);
    CHECK_FLOAT(PATH_LEAF(work)->distance, 1000.0F);
    CHECK_FLOAT(work->pos.x, 1000.0F);
    CHECK_INT(work->ang.z, (int)(1.75F * 256.0F));
    task->step(task);
    CHECK_FLOAT(PATH_LEAF(work)->distance, 1001.75F);
    CHECK_NEAR(work->pos.x, 1000.89F, 1e-2F);
    camera.pos.x = 1500.0F;
    for (i = 2; killed == 0; i++) {
        CHECK(i < 1000);
        CHECK(fabsf(work->pos.x - PATH_LEAF(work)->distance) < 30.0F);
        task->step(task);
    }
    CHECK_INT(i - 1, 515); /* the first at or past 1900 */
}

TEST(one_leaf_in_twenty_strays)
{
    struct task *task;

    begin();
    task = path_leaf(10);
    LEAF_LIFE(task->work) = 1;
    rolls[0] = 0.04F; /* the choice, then the place and the pace */
    rolls[1] = 1.0F - 0x1p-15F;
    rolls[2] = 0.0F;
    rolls[3] = 0.5F;
    roll = 0;
    task->step(task);
    CHECK_NEAR(task->work->pos.x, 1025.0F, 1e-2F);
    CHECK_NEAR(task->work->pos.y, -25.0F, 1e-2F);
    CHECK_INT(task->work->ang.z, (int)(3.5F * 256.0F));
}

TEST(a_path_leaf_shows_near_and_dies_far)
{
    static const struct {
        Float away;
        int trees, killed;
    } places[] = {
        {699.0F, 1, 0}, {701.0F, 0, 0}, {1399.0F, 0, 0}, {1401.0F, 0, 1}};
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        begin();
        camera.pos.x = -72.0F + places[i].away;
        task = path_leaf(0);
        CHECK_INT(trees, places[i].trees);
        CHECK_INT(killed, places[i].killed);
        CHECK(task != NULL);
    }
}

TEST(late_frames_end_a_path_leaf)
{
    struct task *task;
    int i;

    begin();
    task = path_leaf(0);
    LEAF_LIFE(task->work) = 1;
    task->step(task);
    frame_step = 1;
    for (i = 0; i < LATE_STEPS; i++) {
        task->step(task);
    }
    CHECK_FLOAT(PATH_LEAF(task->work)->distance, 0.0F);
    frame_step = 0;
    task->step(task);
    CHECK_INT(killed, 0);
    frame_step = 1;
    task->step(task);
    frame_step = 0;
    task->step(task);
    CHECK_INT(killed, 1);
}

/* ---- the blower ---------------------------------------------------------- */

TEST(a_blower_blows_two_leaves_of_sixteen_steps)
{
    struct task *task;
    int i;

    begin();
    task = place(windy_leaf_blower_step);
    task->work->scl.x = 4.0F;
    task->work->ang.x = 0x2000;
    task->work->ang.y = 0x4000;
    task->work->pos.z = 7.0F;
    task->step(task);
    TASK_TIMER(task->work) = 0;
    for (i = 1; i <= 32; i++) {
        task->step(task);
        CHECK_INT(made - 1, (i >= 2) + (i >= 16) + (i >= 18) + (i >= 32));
    }
    CHECK_NEAR(LEAF_SPEED(CHILD(1)).x, 4.0F * 0.70711F, 1e-3F);
    CHECK_NEAR(LEAF_SPEED(CHILD(1)).y, 4.0F * 0.70711F, 1e-3F);
    CHECK_NEAR(LEAF_SPEED(CHILD(1)).z, 0.0F, 1e-3F);
    CHECK_FLOAT(CHILD(1)->pos.z, 7.0F);
    CHECK_PTR(children[1].task.step, leaf_blown_step);
    no_tasks = TRUE;
    for (i = 0; i < 16; i++) {
        task->step(task);
    }
    CHECK_INT(made, 5);
}

TEST(the_editor_holds_a_blowers_speed)
{
    struct task *task;

    begin();
    editing = TRUE;
    task = place(windy_leaf_blower_step);
    task->step(task);
    CHECK_INT(task->work->mode, WIND_EDIT);
    task->work->scl.x = 0.05F;
    TASK_TIMER(task->work) = 3;
    task->step(task);
    CHECK_FLOAT(task->work->scl.x, 0.1F);
    CHECK_INT(trees, 8); /* 30 long, 4 apart */
    task->step(task);
    CHECK_INT(trees, 16);
    task->step(task);
    task->step(task);
    CHECK_INT(trees, 16 + 7 + 7);
    CHECK_INT(lines, 4);
    task->work->scl.x = 11.0F;
    editing = FALSE;
    task->step(task);
    CHECK_FLOAT(task->work->scl.x, 10.0F);
    CHECK_INT(task->work->mode, WIND_START);
}

/* ---- the box ------------------------------------------------------------- */

static struct task *box(Float x, Float y, Float z, int power)
{
    struct task *task = place(windy_box_wind_step);

    task->work->scl.x = x;
    task->work->scl.y = y;
    task->work->scl.z = z;
    task->work->ang.x = power;
    task->step(task);
    return task;
}

TEST(a_box_keeps_its_size_and_power_in_bounds)
{
    struct task *task;

    begin();
    task = box(9.0F, 201.0F, 50.0F, 0);
    CHECK_FLOAT(task->work->scl.x, 10.0F);
    CHECK_FLOAT(task->work->scl.y, 200.0F);
    CHECK_FLOAT(task->work->scl.z, 50.0F);
    CHECK_INT(task->work->ang.x, 1);
    CHECK_INT(task->work->mode, WIND_BLOW);
    CHECK(task->destructor != NULL);
    task->destructor(task);
    task = box(201.0F, 9.0F, 9.0F, 9);
    CHECK_FLOAT(task->work->scl.x, 200.0F);
    CHECK_FLOAT(task->work->scl.y, 10.0F);
    CHECK_FLOAT(task->work->scl.z, 10.0F);
    CHECK_INT(task->work->ang.x, 8);
    task = box(50.0F, 50.0F, 300.0F, 8);
    CHECK_FLOAT(task->work->scl.z, 200.0F);
}

TEST(a_box_lifts_him_after_two_steps)
{
    struct task *task;
    int i;

    begin();
    roll_all(0.9F); /* no leaves */
    hero.pos.x = 0.0F;
    hero_state.speed.y = 1.0F;
    task = box(100.0F, 100.0F, 100.0F, 5);
    task->step(task);
    task->step(task);
    CHECK_INT(updrafts, 2);
    CHECK_FLOAT(lift_given, 0.0F);
    task->step(task);
    CHECK_NEAR(lift_given, 0.4F, 1e-5F);
    CHECK_INT(whirls, 1); /* the sound, only once */
    for (i = 0; i < 300; i++) {
        task->step(task);
    }
    CHECK_INT(BOX(task->work)->dwell[0], DWELL_MAX);
    CHECK_INT(whirls, 1);
    CHECK_INT(made, 1);
    hero.pos.y = 51.0F; /* out over it, and he starts again */
    task->step(task);
    CHECK_INT(BOX(task->work)->dwell[0], 0);
    hero.pos.y = 0.0F;
    task->step(task);
    CHECK_FLOAT(lift_given, 0.0F);
}

TEST(a_box_reaches_to_its_sides)
{
    static const struct {
        Float x, y, z;
        Angle turn;
        Bool in;
    } places[] = {
        {49.0F, 0.0F, 0.0F, 0, TRUE},
        {51.0F, 0.0F, 0.0F, 0, FALSE},
        {-49.0F, 0.0F, 0.0F, 0, TRUE},
        {-51.0F, 0.0F, 0.0F, 0, FALSE},
        {0.0F, 0.0F, 9.0F, 0, TRUE},
        {0.0F, 0.0F, 11.0F, 0, FALSE},
        {0.0F, 0.0F, -9.0F, 0, TRUE},
        {0.0F, 0.0F, -11.0F, 0, FALSE},
        {0.0F, 14.0F, 0.0F, 0, TRUE},
        {0.0F, 16.0F, 0.0F, 0, FALSE},
        {0.0F, -14.0F, 0.0F, 0, TRUE},
        {0.0F, -16.0F, 0.0F, 0, FALSE},
        {0.0F, 0.0F, 49.0F, 0x4000, TRUE},
        {49.0F, 0.0F, 0.0F, 0x4000, FALSE},
        {30.0F, 0.0F, 30.0F, 0x2000, TRUE},
        {30.0F, 0.0F, -30.0F, 0x2000, FALSE},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        begin();
        hero.pos.x = places[i].x;
        hero.pos.y = places[i].y;
        hero.pos.z = places[i].z;
        task = box(100.0F, 30.0F, 20.0F, 5);
        task->work->ang.y = places[i].turn;
        BOX(task->work)->dwell[0] = 7;
        task->step(task);
        CHECK_INT(updrafts, places[i].in);
        CHECK_INT(BOX(task->work)->dwell[0], places[i].in ? 8 : 0);
    }
}

TEST(a_box_sends_leaves_up)
{
    struct task *task;
    int i;

    begin();
    task = box(200.0F, 200.0F, 200.0F, 5); /* the odds are .3 + 1 */
    task->work->pos.x = 10.0F;
    for (i = 0; i < 14; i++) {
        task->step(task);
        CHECK_INT(made - 1, (i >= 6) + (i >= 13));
    }
    CHECK_PTR(children[1].task.step, leaf_rise_step);
    CHECK_FLOAT(CHILD(1)->pos.x, 10.0F);
    CHECK_FLOAT(LEAF(CHILD(1))->around.top, 100.0F);
    CHECK_FLOAT(LEAF_SPEED(CHILD(1)).y, 5.0F);
    begin();
    roll_all(0.31F);
    task = box(10.0F, 10.0F, 10.0F, 5); /* .3 and hardly more */
    for (i = 0; i < 50; i++) {
        task->step(task);
    }
    CHECK_INT(made, 1);
    begin();
    roll_all(0.49F); /* half his steps in it, one joins the swarm */
    hero.pos.x = 0.0F;
    task = box(10.0F, 10.0F, 10.0F, 5);
    task->step(task);
    CHECK_INT(made, 2);
    CHECK_PTR(children[1].task.step, leaf_swarm_step);
    CHECK_PTR(LEAF(CHILD(1))->around.player, &hero);
}

TEST(the_editor_outlines_a_box)
{
    struct task *task;

    begin();
    task = box(100.0F, 200.0F, 100.0F, 5);
    edit_mode = 1;
    task->step(task);
    CHECK_INT(task->work->mode, WIND_EDIT);
    editing = TRUE;
    lines = 0;
    task->step(task);
    CHECK_INT(BOX(task->work)->slice_offset, 5);
    CHECK_INT(lines, 2 + 2); /* slices from -95 at each 128 */
    BOX(task->work)->slice_offset = 70;
    lines = 0;
    task->step(task);
    CHECK_INT(lines, 2 + 1);
    editing = FALSE;
    task->step(task);
    CHECK_INT(task->work->mode, WIND_START);
}

/* ---- the column ---------------------------------------------------------- */

static struct task *column(Float radius, Float height, Float power, int rises)
{
    struct task *task = place(windy_column_wind_step);

    task->work->scl.x = radius;
    task->work->scl.y = height;
    task->work->scl.z = power;
    task->work->ang.x = rises;
    task->step(task);
    return task;
}

TEST(a_column_keeps_its_size_in_bounds)
{
    struct task *task;

    begin();
    task = column(0.5F, 9.0F, 0.5F, 0);
    CHECK_FLOAT(task->work->scl.x, 1.0F);
    CHECK_FLOAT(task->work->scl.y, 10.0F);
    CHECK_FLOAT(task->work->scl.z, 1.0F);
    CHECK_INT(task->work->mode, WIND_REST);
    task = column(101.0F, 101.0F, 11.0F, 1);
    CHECK_FLOAT(task->work->scl.x, 100.0F);
    CHECK_FLOAT(task->work->scl.y, 100.0F);
    CHECK_FLOAT(task->work->scl.z, 10.0F);
    CHECK_INT(task->work->mode, WIND_LIFT);
}

TEST(a_column_rises_as_he_nears)
{
    struct task *task;
    int i;

    begin();
    roll_all(0.9F);
    task = column(20.0F, 50.0F, 5.0F, 1);
    CHECK_FLOAT(COLUMN(task->work)->model_y, MODEL_LOW);
    CHECK_INT(trees, 0); /* all the way down it's unseen */
    hero.pos.x = 51.0F;
    task->step(task);
    CHECK_FLOAT(COLUMN(task->work)->model_y, MODEL_LOW);
    hero.pos.x = 49.0F;
    for (i = 0; i < 10; i++) {
        task->step(task);
    }
    CHECK_FLOAT(COLUMN(task->work)->model_y, -40.0F);
    CHECK_INT(trees, 10);
    hero.pos.x = 51.0F;
    task->step(task);
    CHECK_FLOAT(COLUMN(task->work)->model_y, -40.5F);
    hero.pos.x = 49.0F;
    for (i = 0; task->work->mode == WIND_LIFT; i++) {
        CHECK(i < 100);
        CHECK_INT(task->work->tick, 1);
        task->step(task);
    }
    CHECK_INT(i, 40);
    task->step(task);
    CHECK_INT(task->work->tick, 0); /* at rest it no longer blows */
    CHECK_NEAR(COLUMN(task->work)->model_y, -0.9F, 1e-3F);
    hero.pos.x = 51.0F;
    task->step(task);
    CHECK_INT(task->work->mode, WIND_LIFT);
}

TEST(a_still_column_never_blows)
{
    struct task *task;
    int i;

    begin();
    hero.pos.x = 0.0F;
    task = column(20.0F, 50.0F, 5.0F, 0);
    for (i = 0; i < 20; i++) {
        task->step(task);
    }
    CHECK_INT(updrafts, 0);
    CHECK_INT(made, 1);
    CHECK_INT(task->work->mode, WIND_REST);
}

TEST(a_blowing_column_lifts_him)
{
    static const struct {
        Float x, y;
        Bool in;
    } places[] = {
        {19.0F, 0.0F, TRUE},  {21.0F, 0.0F, FALSE}, {0.0F, 49.0F, TRUE},
        {0.0F, 51.0F, FALSE}, {0.0F, -9.0F, TRUE},  {0.0F, -11.0F, FALSE},
    };
    struct task *task;
    size_t i;

    begin();
    roll_all(0.9F);
    for (i = 0; i < sizeof places / sizeof places[0]; i++) {
        task = column(20.0F, 50.0F, 5.0F, 1);
        hero.pos.x = places[i].x;
        hero.pos.y = places[i].y;
        hero_state.speed.y = 2.0F;
        COLUMN(task->work)->dwell[0] = 1;
        updrafts = 0;
        task->step(task);
        CHECK_INT(updrafts, places[i].in);
        CHECK_INT(COLUMN(task->work)->dwell[0], places[i].in ? 2 : 0);
        if (places[i].in) {
            CHECK_FLOAT(lift_given, 0.0F);
            task->step(task);
            CHECK_NEAR(lift_given, 0.3F, 1e-5F);
        }
    }
}

TEST(a_blowing_column_sends_leaves)
{
    struct task *task;

    begin();
    roll_all(0.25F);
    hero.pos.x = 0.0F;
    task = column(20.0F, 50.0F, 5.0F, 1);
    task->work->pos.y = 3.0F;
    task->step(task);
    CHECK_INT(made, 3);
    CHECK_PTR(children[1].task.step, leaf_rise_step);
    CHECK_FLOAT(CHILD(1)->pos.x, -5.0F);
    CHECK_FLOAT(CHILD(1)->pos.y, 3.0F + 15.0F); /* over its foot, not from it */
    CHECK_FLOAT(LEAF(CHILD(1))->around.top, 53.0F);
    CHECK_FLOAT(LEAF_SPEED(CHILD(1)).y, 5.0F);
    CHECK_PTR(children[2].task.step, leaf_swarm_step);
    CHECK_FLOAT(LEAF_SPEED(CHILD(2)).y, 5.0F);
    no_tasks = TRUE;
    task->step(task);
    CHECK_INT(made, 3);
}

TEST(the_editor_outlines_a_column)
{
    struct task *task;

    begin();
    editing = TRUE;
    task = column(20.0F, 50.0F, 5.0F, 0);
    CHECK_INT(task->work->mode, WIND_EDIT);
    trees = lines = 0;
    task->step(task);
    CHECK_INT(lines, 1 + 8 + 8);
    CHECK_INT(trees, 1);
    task->work->ang.x = 1;
    task->step(task);
    CHECK_INT(trees, 1);
    CHECK_INT(COLUMN(task->work)->slice_offset, 10);
    COLUMN(task->work)->slice_offset = 100; /* past its top */
    lines = 0;
    task->step(task);
    CHECK_INT(lines, 1 + 8);
    editing = FALSE;
    task->step(task);
    CHECK_INT(task->work->mode, WIND_START);
}
