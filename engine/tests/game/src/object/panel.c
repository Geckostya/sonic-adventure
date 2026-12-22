/* src/object/panel.c: jump panels */
#include "check.h"

#include "object/panel.c"

#include "fakes/xmtrx.h"

static NJS_MATRIX stack[8];
static struct task tasks[PANEL_COUNT];
static struct task_work works[PANEL_COUNT], player, camera;
static struct collision_work records[PANEL_COUNT], touch_record;
static struct collision_shape shape;
static struct task_motion motion;
static struct player record;
static Bool editing, leaving;
static int registers, touch_clears, kills;

Float njRoundOff(Float n)
{
    return truncf(n);
}

Bool placement_editing(struct task *task)
{
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    return leaving;
}

void collision_register(struct task_work *work)
{
    registers++;
}

void object_clear_touch(struct task_work *work, struct task_motion *moved)
{
    CHECK_PTR(moved, NULL);
    touch_clears++;
}

void task_kill(struct task *task)
{
    kills++;
}

static const struct collision_shape *init_shapes;
static int init_count;

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(unused, 1);
    init_shapes = shapes;
    init_count = count;
    task->work->collision = &records[task - tasks];
}

static struct draw {
    const void *what;
    const NJS_TEXLIST *texlist;
    NJS_POINT3 at;
    NJS_VECTOR y, z;
    int frame;
} drawn[32];
static int draws;
static const NJS_TEXLIST *texlist_now;

static void draw_note(const void *what)
{
    struct draw *draw = &drawn[draws++];
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR y = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};

    CHECK(draws <= 32);
    draw->what = what;
    draw->texlist = texlist_now;
    njCalcPoint(NULL, &zero, &draw->at);
    njCalcVector(NULL, &y, &draw->y);
    njCalcVector(NULL, &z, &draw->z);
}

void draw_tree(NJS_OBJECT *object)
{
    draw_note(object);
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist_now = list;
    return 1;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_INT(attr, NJD_SPRITE_ALPHA);
    draw_note(sprite);
    drawn[draws - 1].texlist = sprite->tlist;
    drawn[draws - 1].frame = n;
}

void draw_attr_clear(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT(and_attr, 0);
    CHECK_INT(or_attr, NJD_FLAG_IGNORE_SPECULAR);
}

static void setup(void)
{
    int i;

    memset(tasks, 0, sizeof tasks);
    memset(works, 0, sizeof works);
    memset(records, 0, sizeof records);
    memset(&player, 0, sizeof player);
    memset(&camera, 0, sizeof camera);
    memset(&touch_record, 0, sizeof touch_record);
    memset(&motion, 0, sizeof motion);
    memset(&record, 0, sizeof record);
    memset(&shape, 0, sizeof shape);
    for (i = 0; i < PANEL_COUNT; i++) {
        tasks[i].work = &works[i];
        works[i].scl.x = (Float)i;
        works[i].pos.x = (Float)i * 100.0F;
        records[i].owner = &tasks[i];
    }
    player.collision = &touch_record;
    touch_record.shapes = &shape;
    camera_work = &camera;
    editing = leaving = FALSE;
    edit_mode = 0;
    frame_step = 0;
    registers = touch_clears = kills = draws = 0;
    texlist_now = NULL;
    njInitMatrix(stack, 8, 0);
    panel_reset();
}

/* the panels 0 to count - 1 */
static void setup_panels(int count)
{
    int i;

    setup();
    for (i = 0; i < count; i++) {
        panel_start(&tasks[i]);
    }
}

/* the player touches the panel's shape */
static void touch(int number, int touched_shape)
{
    touch_record.hit = number < 0 ? NULL : &records[number];
    touch_record.hit_shape = (Sint16)touched_shape;
}

static int marks(void)
{
    int i, all = 0;

    for (i = 0; i < PANEL_COUNT; i++) {
        all = (all * 3) + works[i].mode;
    }
    return all;
}

TEST(a_panels_start)
{
    setup();
    panel_start(&tasks[0]);
    CHECK_PTR(init_shapes, &panel_shapes[3]);
    CHECK_INT(init_count, 1);
    CHECK_FLOAT(records[0].radius, 10.3F);
    CHECK_PTR(panel_tasks[0], &tasks[0]);
    CHECK_INT(works[0].id, 8);
    panel_start(&tasks[9]);
    CHECK_PTR(init_shapes, panel_shapes);
    CHECK_INT(init_count, 2);
    CHECK_FLOAT(records[9].radius, 10.3F);
    CHECK_PTR(panel_tasks[9], &tasks[9]);
    CHECK_PTR(tasks[9].step, panel_step);
    CHECK_PTR(tasks[9].draw, panel_draw);
    CHECK_PTR(tasks[9].destructor, panel_destroy);
    /* the set editor's own panel takes no slot */
    editing = TRUE;
    panel_start(&tasks[5]);
    CHECK_PTR(panel_tasks[5], NULL);
    CHECK_PTR(works[5].collision, NULL);
    CHECK_PTR(tasks[5].step, panel_step);
    CHECK_INT(works[5].id, 8);
}

TEST(a_panels_number_is_its_scale)
{
    static const Float scales[][2] = {
        {0.0F, 0.0F}, {0.9F, 0.0F},  {1.0F, 1.0F},   {3.99F, 3.0F},
        {9.5F, 9.0F}, {10.0F, 0.0F}, {-0.01F, 0.0F}, {500.0F, 0.0F}};
    int i;

    for (i = 0; i < 8; i++) {
        setup();
        works[4].scl.x = scales[i][0];
        panel_start(&tasks[4]);
        CHECK_INT(TASK_TIMER(&works[4]), (int)scales[i][1]);
        CHECK_PTR(panel_tasks[(int)scales[i][1]], &tasks[4]);
    }
    CHECK_FLOAT(works[4].scl.x, 0.0F);
}

TEST(a_panels_end_empties_its_own_slot)
{
    setup_panels(3);
    works[5].scl.x = 1.0F;
    panel_start(&tasks[5]); /* a second panel 1 takes the slot */
    tasks[1].destructor(&tasks[1]);
    CHECK_PTR(panel_tasks[1], &tasks[5]);
    tasks[5].destructor(&tasks[5]);
    CHECK_PTR(panel_tasks[1], NULL);
    CHECK_PTR(panel_tasks[2], &tasks[2]);
    panel_reset();
    CHECK_PTR(panel_tasks[0], NULL);
    CHECK_PTR(panel_tasks[2], NULL);
}

TEST(only_player_0_touches_a_panel)
{
    setup_panels(3);
    CHECK_INT(panel_touched(&player), FALSE);
    touch(2, 1);
    CHECK_INT(panel_touched(&player), TRUE);
    PLAYER_VARS(&player)->player = 1;
    CHECK_INT(panel_touched(&player), FALSE);
    PLAYER_VARS(&player)->player = 0;
    works[2].id = 7;
    CHECK_INT(panel_touched(&player), FALSE);
}

/* a jump is ready from a numbered panel's top alone, and any other result
 * clears the marks */
TEST(a_jump_is_ready)
{
    static const struct {
        int number, shape, touched, result;
        Bool kept;
    } cases[] = {{2, 1, 0, 1, TRUE},    {2, 1, 29, 1, TRUE},
                 {2, 1, 30, 0, FALSE},  {2, 0, 0, 0, FALSE},
                 {1, 1, 0, 1, TRUE},    {0, 1, 0, -1, FALSE},
                 {0, 0, 99, -1, FALSE}, {-1, 0, 0, 0, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        setup_panels(4);
        works[0].mode = PANEL_NEXT;
        works[3].mode = PANEL_LEFT;
        touch(cases[i].number, cases[i].shape);
        if (cases[i].number >= 0) {
            VARS(&works[cases[i].number])->touched = cases[i].touched;
        }
        CHECK_INT(panel_jump_ready_or_idle(&player), cases[i].result);
        CHECK_INT(marks() != 0, cases[i].kept);
    }
    /* player 1 off the panels leaves player 0's marks */
    setup_panels(4);
    works[3].mode = PANEL_LEFT;
    PLAYER_VARS(&player)->player = 1;
    CHECK_INT(panel_jump_ready_or_idle(&player), 0);
    CHECK_INT(works[3].mode, PANEL_LEFT);
}

TEST(a_jump_marks_the_next_panel)
{
    static const int jumps[][3] = {/* the panels, from and to */
                                   {4, 1, 2},
                                   {4, 2, 3},
                                   {4, 3, 0},
                                   {10, 8, 9},
                                   {10, 9, 0}};
    int i, j;

    for (i = 0; i < 5; i++) {
        setup_panels(jumps[i][0]);
        works[0].mode = works[1].mode = PANEL_NEXT;
        touch(jumps[i][1], 1);
        panel_jump(&player);
        for (j = 0; j < jumps[i][0]; j++) {
            CHECK_INT(works[j].mode, j == jumps[i][1]   ? PANEL_LEFT
                                     : j == jumps[i][2] ? PANEL_NEXT
                                                        : PANEL_IDLE);
        }
        CHECK_INT(panel_get_left(), jumps[i][1]);
    }
}

TEST(no_panel_is_left_at_rest)
{
    setup_panels(5);
    CHECK_INT(panel_get_left(), 0);
    panel_tasks[1] = NULL; /* past an empty slot too */
    works[4].mode = PANEL_LEFT;
    CHECK_INT(panel_get_left(), 4);
}

static int approaches;

/* takes the whole turn at once, to show the angle asked for */
Angle angle_approach(Angle from, Angle to, Angle step)
{
    CHECK_INT(step, 0x1000);
    CHECK_INT(from, 7);
    approaches++;
    return to;
}

void player_turn_back(struct task_work *work, NJS_VECTOR *vector)
{
    vector->x += 1000.0F;
}

static int clears;

void player_clear_speed(struct task_motion *moved, struct player *of)
{
    CHECK_PTR(moved, &motion);
    CHECK_PTR(of, &record);
    clears++;
}

static struct task spark;
static struct task_work spark_work;
static int sparks;
static Bool no_task;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 6);
    sparks++;
    spark.work = &spark_work;
    spark.step = step;
    return no_task ? NULL : &spark;
}

static void setup_flight(void)
{
    setup_panels(3);
    works[2].mode = PANEL_NEXT;
    player.ang.x = player.ang.y = player.ang.z = 7;
    record.consts.center_y = 5.2F; /* so it aims 9 above the panel */
    clears = sparks = 0;
}

TEST(a_flight_goes_nowhere_without_a_mark)
{
    setup_flight();
    works[2].mode = PANEL_LEFT;
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_FLOAT(player.pos.x, 0.0F);
    setup_flight();
    panel_tasks[1] = NULL; /* a gap before the marked one */
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_FLOAT(player.pos.x, 0.0F);
    setup_flight();
    panel_tasks[0] = NULL; /* even with no first one */
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_FLOAT(player.pos.x, 0.0F);
    setup();
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    setup_panels(10); /* none marked in a full table */
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    works[9].mode = PANEL_NEXT;
    works[9].pos.x = 90.0F;
    record.consts.center_y = -3.8F;
    player.ang.x = player.ang.y = player.ang.z = 7;
    CHECK_INT(panel_fly(&player, &motion, &record), 10);
}

TEST(a_flight_speeds_up)
{
    static const Float speeds[][2] = {{0.0F, 9.0F},   {8.9F, 9.0F},
                                      {9.0F, 9.5F},   {14.9F, 15.4F},
                                      {15.0F, 15.0F}, {20.0F, 20.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        setup_flight();
        motion.speed.z = speeds[i][0];
        shape.center.x = 60.0F; /* 140 short of the panel */
        shape.center.y = 9.0F;
        approaches = 0;
        CHECK_INT(panel_fly(&player, &motion, &record), 15);
        CHECK_NEAR(player.pos.x, speeds[i][1], 0.001F);
        CHECK_NEAR(motion.speed.x, speeds[i][1], 0.001F);
        CHECK_NEAR(motion.speed.y, 0.0F, 0.001F);
        CHECK_NEAR(motion.speed.z, 0.0F, 0.001F);
        CHECK_NEAR(record.speed.x, 1000.0F + speeds[i][1], 0.001F);
        CHECK_INT(approaches, 3);
        CHECK_INT(player.ang.x, 0);
        CHECK_NEAR((Float)player.ang.y, 16384.0F, 4.0F);
        CHECK_NEAR((Float)player.ang.z, -16384.0F, 4.0F);
        CHECK_INT(works[2].mode, PANEL_NEXT);
        CHECK_INT(clears, 0);
    }
}

/* the way on each axis, and the angles it turns the player to */
TEST(a_flight_heads_for_the_panel)
{
    setup_flight();
    works[2].pos.x = 80.0F;
    works[2].pos.y = 71.0F;
    works[2].pos.z = 100.1F;
    shape.center.x = 20.0F;
    shape.center.y = 0.0F;
    shape.center.z = 100.0F;
    player.pos.x = 1.0F;
    player.pos.y = 2.0F;
    player.pos.z = 3.0F;
    CHECK_INT(panel_fly(&player, &motion, &record), 11);
    CHECK_NEAR(player.pos.x, 1.0F + 5.4F, 0.001F);
    CHECK_NEAR(player.pos.y, 2.0F + 7.2F, 0.001F);
    CHECK_NEAR(player.pos.z, 3.0F + 0.009F, 0.001F);
    /* the pitch's sine is z of the way times the speed */
    CHECK_NEAR((Float)player.ang.x, 0.009F * 10430.378F, 2.0F);
    CHECK_NEAR((Float)player.ang.z, -atan2f(0.6F, 0.8F) * 10430.378F, 3.0F);
    CHECK_NEAR((Float)player.ang.y, atan2f(60.0F, -0.1F) * 10430.378F, 3.0F);
}

/* the point it aims at stands off a turned panel along its up */
TEST(a_flight_aims_over_a_turned_panel)
{
    setup_flight();
    works[2].ang.z = 0x4000; /* its up is -x */
    works[2].pos.x = 109.0F;
    CHECK_INT(panel_fly(&player, &motion, &record), 11);
    CHECK_NEAR(motion.speed.x, 9.0F, 0.001F);
    CHECK_NEAR(motion.speed.y, 0.0F, 0.001F);
    setup_flight();
    works[2].ang.x = 0x4000; /* its up is z */
    works[2].pos.x = 0.0F;
    works[2].pos.y = 0.1F; /* the way isn't all z, whose sine would be 1 */
    works[2].pos.z = 10.0F;
    panel_fly(&player, &motion, &record);
    CHECK_NEAR(motion.speed.z / motion.speed.y, 190.0F, 1.0F);
}

/* as far as its speed, it lands off the panel along its up */
TEST(a_flight_lands_just_in_reach)
{
    setup_flight();
    works[2].pos.x = 0.0F;
    works[2].pos.y = 1.0F;
    motion.speed.y = 10.0F;
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_INT(clears, 1);
    CHECK_NEAR(player.pos.y, 1.0F + 3.3F, 0.001F);
    setup_flight();
    works[2].pos.x = 5.0F;
    works[2].ang.z = 0x4000; /* its up is -x */
    motion.speed.y = 10.0F;
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_NEAR(player.pos.x, 5.0F - 3.3F, 0.001F);
}

TEST(a_flight_lands)
{
    setup_flight();
    shape.center.x = 200.0F;
    shape.center.y = -1.0F; /* 10 to go */
    works[2].ang.x = 0x4000; /* its up is z */
    works[2].ang.y = 0x1234;
    shape.center.y = 0.0F;
    shape.center.z = -1.0F;
    motion.speed.y = 10.5F;
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_NEAR(player.pos.x, 200.0F, 0.001F);
    CHECK_NEAR(player.pos.y, 0.0F, 0.001F);
    CHECK_NEAR(player.pos.z, 3.3F, 0.001F);
    CHECK_INT(player.ang.x, 0x4000);
    CHECK_INT(player.ang.y, -0x1234);
    CHECK_INT(player.ang.z, 0);
    CHECK_INT(clears, 1);
    CHECK_INT(player.flags & PLAYER_ON_TASK, PLAYER_ON_TASK);
    CHECK_INT(marks(), 0);
    CHECK_INT(sparks, 1);
    CHECK_NEAR(spark_work.pos.z, 3.3F, 0.001F);
    CHECK_INT(spark_work.ang.y, 0x1234);
    CHECK_INT(_stack_size_, 1);
    /* the landing doesn't need the spark */
    works[2].mode = PANEL_NEXT;
    no_task = TRUE;
    CHECK_INT(panel_fly(&player, &motion, &record), 0);
    CHECK_INT(clears, 2);
}

TEST(a_spark_plays_and_ends)
{
    int i;

    setup();
    memset(&spark, 0, sizeof spark);
    memset(&spark_work, 0, sizeof spark_work);
    spark.work = &spark_work;
    spark_work.pos.y = 5.0F;
    panel_spark_start(&spark);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &panel_spark_sprite);
    CHECK_PTR(drawn[0].texlist, &panel_spark_textures[0]);
    CHECK_FLOAT(drawn[0].at.y, 5.0F);
    CHECK_NEAR(drawn[0].y.z, 1.0F, 0.001F); /* it lies flat */
    CHECK_NEAR(drawn[0].y.y, 0.0F, 0.001F);
    CHECK_PTR(spark.draw, panel_spark_draw);
#ifdef SA_US
    for (i = 1; i < 9; i++) {
#else
    for (i = 1; i < 10; i++) {
#endif
        draws = 0;
        spark.step(&spark);
        CHECK_INT(kills, 0);
        CHECK_INT(draws, 1);
        CHECK_INT(drawn[0].frame, i / 2);
        CHECK_PTR(drawn[0].texlist, &panel_spark_textures[i / 2]);
    }
    draws = 0;
    spark.step(&spark);
    CHECK_INT(kills, 1);
    CHECK_INT(draws, 0);
    frame_step = 1;
    spark.draw(&spark);
    CHECK_INT(draws, 0);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_panel_counts_the_players_touch)
{
    static struct task player_task;
    int i;

    setup_panels(3);
    player_task.work = &player;
    touch_record.owner = &player_task;
    touch_record.kind = COLLISION_PLAYER;
    for (i = 0; i < 3; i++) {
        records[i].hit = &touch_record;
        VARS(&works[i])->touched = 5;
        tasks[i].step(&tasks[i]);
        CHECK_INT(VARS(&works[i])->touched, i == 2 ? 6 : 0);
    }
    CHECK_INT(registers, 3);
    CHECK_INT(touch_clears, 3);
    VARS(&works[2])->touched = 3599;
    tasks[2].step(&tasks[2]);
    CHECK_INT(VARS(&works[2])->touched, 3600);
    tasks[2].step(&tasks[2]);
    CHECK_INT(VARS(&works[2])->touched, 3600);
    PLAYER_VARS(&player)->player = 1;
    tasks[2].step(&tasks[2]);
    CHECK_INT(VARS(&works[2])->touched, 0);
    PLAYER_VARS(&player)->player = 0;
    VARS(&works[2])->touched = 9;
    touch_record.kind = COLLISION_ENEMY;
    tasks[2].step(&tasks[2]);
    CHECK_INT(VARS(&works[2])->touched, 0);
    VARS(&works[2])->touched = 9;
    records[2].hit = NULL;
    tasks[2].step(&tasks[2]);
    CHECK_INT(VARS(&works[2])->touched, 0);
    VARS(&works[2])->touched = 9;
    works[2].collision = NULL;
    tasks[2].step(&tasks[2]);
    CHECK_INT(VARS(&works[2])->touched, 9);
}

TEST(a_panels_step)
{
    setup_panels(3);
    works[2].pos.x = 0.0F;
    works[2].mode = PANEL_LEFT;
    tasks[2].step(&tasks[2]);
    CHECK_INT(registers, 0);
    CHECK_INT(touch_clears, 1);
    CHECK_INT(draws, 2);
    works[2].mode = PANEL_NEXT;
    tasks[2].step(&tasks[2]);
    CHECK_INT(registers, 1);
    leaving = TRUE;
    draws = 0;
    tasks[2].step(&tasks[2]);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 1);
    /* in the set editor its scale is its number at once */
    leaving = FALSE;
    editing = TRUE;
    works[2].scl.x = 7.0F;
    tasks[2].step(&tasks[2]);
    CHECK_INT(TASK_TIMER(&works[2]), 7);
    CHECK_INT(registers, 1);
    CHECK_INT(stub_calls("njPrintC"), 4);
    CHECK_INT(draws, 2);
}

TEST(a_panel_draws_with_its_number)
{
    setup_panels(3);
    works[2].ang.x = 0x4000;
    works[2].pos.x = 0.0F;
    works[2].pos.y = 499.0F;
    tasks[2].draw(&tasks[2]);
    CHECK_INT(draws, 2);
    CHECK_PTR(drawn[0].what, &panel_object);
    CHECK_PTR(drawn[0].texlist, NULL);
    CHECK_PTR(drawn[1].what, &panel_number_object);
    CHECK_PTR(drawn[1].texlist, &panel_number_textures[2]);
    CHECK_FLOAT(drawn[1].at.y, 499.0F);
    CHECK_NEAR(drawn[1].y.z, 1.0F, 0.001F);
    CHECK_INT(_stack_size_, 1);
    works[2].pos.y = 500.0F;
    tasks[2].draw(&tasks[2]);
    CHECK_INT(draws, 2);
    /* panel 0 shows in the set editor alone */
    draws = 0;
    tasks[0].draw(&tasks[0]);
    CHECK_INT(draws, 0);
    edit_mode = 1;
    tasks[0].draw(&tasks[0]);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &panel_end_object);
}
