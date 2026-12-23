/* modules/stg10/gacha_robot.c: Final Egg's robots, which stride toward
 * player 0 by their rank, light a fuse beside them and burst, setting off or
 * throwing one another; the walls that stop them; the list that ranks them;
 * and a burst's dome and pieces */
#include "check.h"

#include "stg10/gacha_robot.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/invert.h"
#include "modules/b_chaos0/reckon.h"

static NJS_MATRIX stack[16];
static struct task *robot;
static struct task_work *body;
static struct gacha_robot_motion *walk;
static struct collision_work toucher; /* what touches the robot */
static struct task toucher_task;
static struct task_work toucher_body, camera;
static int a_placement; /* only its address counts */
static Bool leaves, editing;
static int freed, shadows, models, sparks, lines, puffs;
static Float floor_height;
static NJS_OBJECT *drawn_object;
static NJS_MODEL *drawn_model;
static NJS_POINT3 drawn_at, shadow_at, line_from[64], line_to[64], tip;
static Float drawn_frame;
static NJS_VECTOR flashes[16], puffed[4];
static int flashed;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id | priority | volume, 0);
    say("sound %d at %g %g %g;", se, x, y, z);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(se, SE_ROBOT_WALK);
    CHECK_INT(id, WALK_ID);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    say("walk;");
    return 0;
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

void placement_kill(struct task *task)
{
    CHECK_PTR(task, robot);
    say("gone;");
}

void placement_stop(struct task *task)
{
    CHECK_PTR(task, robot);
    say("stop;");
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    freed++;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK(work != NULL);
    CHECK_FLOAT(scale, 1.0F);
    return floor_height;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 1, step);

    if (task != NULL) {
        task->parent = parent;
        task->motion = NULL; /* not asked for */
    }
    return task;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(motion, &gacha_robot_walk_motion);
    drawn_object = object;
    drawn_frame = frame;
    njCalcPoint(NULL, &origin, &drawn_at);
}

void draw_model(NJS_MODEL *model)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F}, up = {0.0F, 1.0F, 0.0F};

    drawn_model = model;
    models++;
    njCalcPoint(NULL, &origin, &drawn_at);
    njCalcPoint(NULL, &up, &tip);
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(object, shadow_object);
    shadows++;
    njCalcPoint(NULL, &origin, &shadow_at);
}

void draw_tree(NJS_OBJECT *object)
{
    njEasyDrawObject(object);
}

void sprite_draw_3d(NJS_SPRITE *sprite, Int entry, Uint32 attr)
{
    CHECK(attr & NJD_SPRITE_ALPHA);
    sparks++;
    say("spark %d %g;", (int)entry, sprite->p.y);
}

void njDrawLine3D(NJS_POINT3COL *line, Int count, Uint32 attr)
{
    CHECK_PTR(line, &gacha_wall_line);
    CHECK_INT(count, 1);
    CHECK_INT(attr, NJD_DRAW_NORMAL);
    CHECK(lines < 64);
    njCalcPoint(NULL, &gacha_wall_line_points[0], &line_from[lines]);
    njCalcPoint(NULL, &gacha_wall_line_points[1], &line_to[lines]);
    lines++;
}

Float njRoundOff(Float n)
{
    return (Float)(int)(n < 0.0F ? n - 0.5F : n + 0.5F);
}

void hit_create(NJS_POINT3 *pos, Float scale)
{
    say("hit %g %g %g %g;", pos->x, pos->y, pos->z, scale);
}

void hit_create_from(struct dust_params *params)
{
    CHECK(flashed < 16);
    CHECK(params ==
          (flashed < 3 ? &gacha_robot_flash_large : &gacha_robot_flash_small));
    CHECK_FLOAT(params->pos.y, body->pos.y + 5.0F);
    flashes[flashed++] = params->speed;
}

void final_puff_create(struct dust_params *params)
{
    CHECK(puffs < 4);
    CHECK_FLOAT(params->pos.y, body->pos.y + 5.0F);
    puffed[puffs++] = params->speed;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    say("blast %g %g %g %g;", x, y, z, scale);
}

/* ---- the setting --------------------------------------------------------- */

static void begin_world(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&toucher, 0, sizeof toucher);
    memset(&toucher_task, 0, sizeof toucher_task);
    memset(&toucher_body, 0, sizeof toucher_body);
    memset(&camera, 0, sizeof camera);
    toucher.owner = &toucher_task;
    toucher_task.work = &toucher_body;
    camera_work = &camera;
    leaves = editing = FALSE;
    edit_mode = 0;
    frame_step = 0;
    floor_height = 0.0F;
    freed = shadows = models = sparks = lines = puffs = flashed = 0;
    gacha_robot_count = gacha_wall_count = 0;
    drawn_object = NULL;
}

/* a robot not yet stepped, heading along x, where player 0 stands */
static struct task *make_robot(void)
{
    struct task *task = task_create(TASK_WORK, 1, gacha_robot_step);

    task->motion = NULL;
    task->placement = (struct placement *)(void *)&a_placement;
    return task;
}

/* one set up in mode, the nearest, 80 off player 0 */
static void begin_in(int mode)
{
    begin_world();
    robot = make_robot();
    body = robot->work;
    hero.pos.x = 80.0F;
    robot->step(robot);
    walk = (struct gacha_robot_motion *)robot->motion;
    walk->player_distance = 80.0F;
    body->mode = (Sint8)mode;
    fight_log[0] = 0;
    registered = 0;
}

static void touch(int shape, int kind, Float x)
{
    body->flags |= COLLISION_DAMAGED;
    body->collision->shapes[shape].hit = &toucher;
    toucher.kind = (Uint16)kind;
    toucher_body.pos.x = x;
}

/* ---- setting up ------------------------------------------------------------
 */

TEST(its_first_step_sets_it_up_to_chase)
{
    begin_world();
    floor_height = -3.0F;
    robot = make_robot();
    body = robot->work;
    body->ang.y = 0x1000;
    robot->step(robot);
    walk = (struct gacha_robot_motion *)robot->motion;
    CHECK_INT(body->mode, ROBOT_CHASE);
    CHECK_FLOAT(walk->ground, -3.0F);
    CHECK_INT(walk->aim.y, 0x1000);
    CHECK_INT(walk->turn.x, 16);
    CHECK_INT(walk->turn.y, 768);
    CHECK_FLOAT(body->scl.x, 1.0F);
    CHECK_FLOAT(body->scl.y, 1.0F);
    CHECK_INT(body->collision->kind, COLLISION_ENEMY);
    CHECK_INT(body->collision->count, 2);
    CHECK_FLOAT(body->collision->radius, 15.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(gacha_robot_count, 1);
    CHECK_INT(walk->player_ang & 0xffff, 0);
    CHECK_INT(walk->player_off, 0x1000);
    CHECK_INT(body->flags & ROBOT_GROUNDED, 0);
    CHECK_PTR(drawn_object, gacha_robot_object);
}

TEST(the_editor_and_leaving_hold_it)
{
    begin_world();
    robot = make_robot();
    leaves = TRUE;
    robot->step(robot);
    CHECK_INT(robot->work->mode, ROBOT_INIT);
    leaves = FALSE;
    editing = TRUE;
    robot->step(robot);
    CHECK_PTR(robot->work->collision, NULL);
    CHECK_INT(registered, 0);
    edit_mode = 1;
    shadows = 0;
    robot->step(robot);
    CHECK_INT(shadows, 1);
    CHECK_INT(gacha_robot_count, 1);
}

TEST(its_motion_is_freed_once)
{
    begin_in(ROBOT_WAIT);
    robot->destructor(robot);
    CHECK_PTR(robot->motion, NULL);
    robot->destructor(robot);
    CHECK_INT(freed, 1);
}

/* ---- its strides ------------------------------------------------------------
 */

TEST(waiting_it_rests_thirty_steps_between_slow_strides)
{
    int i, strides = 0, last = -100;

    begin_in(ROBOT_WAIT);
    hero.pos.x = 1000.0F;
    walk->player_distance = 1000.0F;
    for (i = 0; i < 120; i++) {
        Bool strode = (body->flags & ROBOT_STRIDING) != 0;

        robot->step(robot);
        CHECK_INT(body->mode, ROBOT_WAIT);
        if (!strode && (body->flags & ROBOT_STRIDING)) {
            /* 16 half frames, then 30 steps down to nought, then one more */
            CHECK(last < 0 || i - last == 46);
            last = i;
            strides++;
            CHECK_FLOAT(walk->frame_speed, 0.5F);
            CHECK_INT(walk->turn.y, 256);
        }
    }
    CHECK_INT(strides, 3);
    CHECK(body->pos.x > 3.0F);
}

TEST(a_stride_ends_at_the_walks_half_and_its_end)
{
    static const struct {
        Float frame, speed, after;
        Bool strides, still;
    } cases[] = {
        {0.0F, 1.0F, 1.0F, TRUE, TRUE},   {7.0F, 1.0F, 8.0F, TRUE, FALSE},
        {7.5F, 1.2F, 8.7F, TRUE, FALSE},  {8.0F, 1.0F, 9.0F, TRUE, TRUE},
        {15.0F, 1.2F, 0.2F, TRUE, FALSE}, {15.0F, 1.0F, 0.0F, TRUE, FALSE},
        {3.0F, 1.0F, 3.0F, FALSE, FALSE},
    };
    int i;

    for (i = 0; i < 7; i++) {
        begin_in(ROBOT_WAIT);
        body->flags = cases[i].strides ? ROBOT_STRIDING : 0;
        walk->frame = cases[i].frame;
        walk->frame_speed = cases[i].speed;
        gacha_robot_animate(body, walk);
        CHECK_NEAR(walk->frame, cases[i].after, 1e-5F);
        CHECK_INT((body->flags & ROBOT_STRIDING) != 0, cases[i].still);
    }
}

TEST(its_rank_paces_the_chase)
{
    static const struct {
        Float distance;
        int rank;
        int wait;
        Float speed;
        int turn;
    } cases[] = {{100.1F, 0, 5, 0.5F, 512}, {100.0F, 0, 0, 1.2F, 512},
                 {50.0F, 1, 0, 1.0F, 592},  {50.0F, 2, 0, 0.9F, 1024},
                 {50.0F, 3, 5, 0.5F, 1024}, {50.0F, 9, 5, 0.5F, 1024},
                 {50.0F, 10, 10, 0.2F, 512}};
    int i;

    for (i = 0; i < 7; i++) {
        begin_in(ROBOT_CHASE);
        walk->player_distance = cases[i].distance;
        walk->rank = cases[i].rank;
        gacha_robot_decide(robot, body, walk);
        CHECK_INT(body->mode, ROBOT_CHASE);
        CHECK_INT(ROBOT(body)->wait, cases[i].wait);
        CHECK_NEAR(walk->frame_speed, cases[i].speed, 1e-5F);
        CHECK_INT(walk->turn.y, cases[i].turn);
        CHECK(body->flags & ROBOT_STRIDING);
        body->flags &= ~ROBOT_STRIDING;
        ROBOT(body)->wait = 2;
        walk->frame_speed = 9.0F;
        gacha_robot_decide(robot, body, walk);
        CHECK_INT(ROBOT(body)->wait, 1);
        CHECK_FLOAT(walk->frame_speed, 9.0F);
    }
}

TEST(it_chases_a_player_ahead_within_two_hundred)
{
    static const struct {
        Float distance;
        int off;
        Bool chases;
    } cases[] = {
        {199.9F, 0x1fff, TRUE}, {200.0F, 0, FALSE}, {50.0F, 0x2000, FALSE}};
    int i, from;

    for (from = ROBOT_WAIT; from <= ROBOT_CHASE; from++) {
        for (i = 0; i < 3; i++) {
            begin_in(from);
            walk->rank = 5;
            walk->player_distance = cases[i].distance;
            walk->player_off = cases[i].off;
            walk->player_ang = 77;
            gacha_robot_decide(robot, body, walk);
            CHECK_INT(body->mode, cases[i].chases ? ROBOT_CHASE : ROBOT_WAIT);
            CHECK_INT(walk->aim.y, cases[i].chases ? 77 : 0);
        }
    }
}

TEST(a_stride_pushes_it_along_its_heading_and_drags_it)
{
    begin_in(ROBOT_CHASE);
    body->flags |= ROBOT_STRIDING;
    walk->frame_speed = 1.0F;
    walk->speed.x = 0.4F;
    walk->speed.y = 0.5F;
    walk->speed.z = 0.8F;
    walk->accel.y = 0.1F;
    gacha_robot_drive(body, walk);
    CHECK_NEAR(walk->accel.x, 0.2F - 0.1F, 1e-5F);
    CHECK_NEAR(walk->accel.y, 0.1F, 1e-5F);
    CHECK_NEAR(walk->accel.z, -0.2F, 1e-5F);
    gacha_robot_move(body, walk);
    CHECK_NEAR(walk->speed.x, 0.49F, 1e-5F);
    CHECK_NEAR(walk->speed.y, 0.5875F, 1e-5F);
    CHECK_NEAR(walk->speed.z, 0.58F, 1e-5F);
    CHECK_NEAR(body->pos.x, 0.49F, 1e-5F);
    CHECK_NEAR(body->pos.y, 0.5875F, 1e-5F);
    CHECK_NEAR(body->pos.z, 0.58F, 1e-5F);
    CHECK_FLOAT(walk->accel.x, 0.0F);
    CHECK_FLOAT(walk->accel.y, 0.0F);
    CHECK_FLOAT(walk->accel.z, 0.0F);
    body->ang.y = 0x4000;
    memset(&walk->speed, 0, sizeof walk->speed);
    gacha_robot_drive(body, walk);
    CHECK_NEAR(walk->accel.z, -0.2F, 1e-5F);
    body->flags = 0;
    gacha_robot_drive(body, walk);
    CHECK_FLOAT(walk->thrust, 0.0F);
}

TEST(it_turns_only_as_it_strides)
{
    int mode;

    for (mode = ROBOT_WAIT; mode <= ROBOT_CHASE; mode++) {
        begin_in(mode);
        hero.pos.x = 0.0F;
        hero.pos.z = -40.0F; /* a quarter turn on */
        body->flags = ROBOT_GROUNDED;
        ROBOT(body)->wait = 9;
        walk->player_ang = 0x4000;
        walk->player_off = 0x4000;
        gacha_robot_step(robot);
        CHECK_INT(walk->aim.y, 0x4000);
        CHECK_INT(body->ang.y, 0);
        body->flags |= ROBOT_STRIDING;
        gacha_robot_step(robot);
        CHECK_INT(body->ang.y, 768);
        CHECK_LOG("walk;walk;");
    }
}

/* ---- its falls -------------------------------------------------------------
 */

TEST(off_its_floor_it_falls_lands_with_puffs_and_wobbles)
{
    int i, steps;

    begin_in(ROBOT_CHASE);
    body->pos.y = 10.0F;
    body->flags &= ~ROBOT_GROUNDED;
    body->ang.x = 100;
    body->ang.z = -100;
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_FALL);
    CHECK_INT(body->ang.x, 84);
    CHECK_INT((Sint16)body->ang.z, -84);
    CHECK_NEAR(walk->speed.y, -0.08F, 1e-5F);
    for (steps = 1; body->mode == ROBOT_FALL; steps++) {
        CHECK(steps < 40);
        robot->step(robot);
    }
    CHECK_FLOAT(body->pos.y, 0.0F);
    CHECK_INT(body->mode, ROBOT_LAND);
    CHECK_INT(body->timer, 15);
    CHECK_INT(body->ang.x, 0);
    CHECK_INT(body->ang.z, 0);
    CHECK_INT(puffs, 4);
    CHECK_NEAR(puffed[0].x, -1.5F, 1e-3F); /* half a turn, then quarters */
    CHECK_NEAR(puffed[1].z, -1.5F, 1e-3F);
    CHECK_NEAR(puffed[2].x, 1.5F, 1e-3F);
    CHECK_NEAR(puffed[3].z, 1.5F, 1e-3F);
    CHECK(body->scl.y > 1.0F);
    CHECK_NEAR(body->scl.x + body->scl.y, 2.0F, 1e-5F);
    for (i = 0; i < 15; i++) {
        body->flags |= ROBOT_GROUNDED;
        robot->step(robot);
        CHECK_INT(body->mode, ROBOT_LAND);
    }
    body->flags |= ROBOT_GROUNDED;
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_WAIT);
}

TEST(it_stands_on_a_floor_within_a_tenth)
{
    begin_in(ROBOT_WAIT);
    body->pos.y = 0.09F;
    gacha_robot_sense(body, walk);
    CHECK_FLOAT(body->pos.y, 0.0F);
    CHECK(body->flags & ROBOT_GROUNDED);
    body->pos.y = 0.11F;
    gacha_robot_sense(body, walk);
    CHECK_FLOAT(body->pos.y, 0.11F);
    CHECK(!(body->flags & ROBOT_GROUNDED));
}

TEST(a_wobble_springs_back_to_its_height)
{
    int i;

    begin_in(ROBOT_LAND);
    WOBBLE(body) = 0.18F;
    gacha_robot_wobble(body, walk);
    CHECK_NEAR(WOBBLE(body), 0.18F * 0.88F, 1e-5F);
    CHECK_NEAR(body->scl.y, 1.0F + (0.18F * 0.88F), 1e-5F);
    CHECK_NEAR(body->scl.x, 1.0F - (0.18F * 0.88F), 1e-5F);
    gacha_robot_wobble(body, walk);
    CHECK_NEAR(WOBBLE(body), (0.1584F * 0.88F) - (0.1584F * 0.32F), 1e-5F);
    for (i = 0; i < 300; i++) {
        gacha_robot_wobble(body, walk);
    }
    CHECK_NEAR(body->scl.y, 1.0F, 1e-4F);
}

/* ---- hits and bursts --------------------------------------------------------
 */

TEST(a_players_hit_throws_them_up_and_ends_it)
{
    int i;

    begin_in(ROBOT_WAIT);
    touch(1, COLLISION_PLAYER, 0.0F);
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_HIT);
    CHECK_INT(body->timer, 29);
    CHECK_LOG("hit 40 0 0 0.5;");
    CHECK_FLOAT(thrown.y, 1.2F);
    CHECK_INT(registered, 0);
    threw = FALSE;
    for (i = 0; i < 29; i++) {
        robot->step(robot); /* still touched, it takes no other */
    }
    CHECK(!threw);
    CHECK_LOG("");
    robot->step(robot);
    CHECK_LOG("blast 0 5 0 1.4;gone;");
    CHECK_INT(body->mode, ROBOT_GONE);
}

TEST(only_a_players_touch_of_its_ball_is_a_hit)
{
    begin_in(ROBOT_WAIT);
    body->flags |= COLLISION_DAMAGED;
    CHECK_INT(gacha_robot_take_hit(body, walk), FALSE);
    touch(1, COLLISION_OBJECT, 0.0F);
    CHECK_INT(gacha_robot_take_hit(body, walk), FALSE);
    touch(1, COLLISION_PLAYER, 0.0F);
    body->mode = ROBOT_GONE;
    CHECK_INT(gacha_robot_take_hit(body, walk), FALSE);
    body->mode = ROBOT_FUSE;
    body->flags = 0;
    CHECK_INT(gacha_robot_take_hit(body, walk), FALSE);
}

TEST(a_burst_sets_off_or_throws_its_neighbours_by_distance)
{
    static const int modes[] = {ROBOT_WAIT, ROBOT_CHASE, ROBOT_LAND,
                                ROBOT_FUSE};
    static const struct {
        Float x;
        int mode;
    } cases[] = {{-19.9F, ROBOT_BURST},
                 {-20.0F, ROBOT_THROWN},
                 {-29.9F, ROBOT_THROWN},
                 {-30.0F, 0}};
    int i, m;

    for (m = 0; m < 4; m++) {
        for (i = 0; i < 4; i++) {
            begin_in(modes[m]);
            body->timer = 10;
            walk->countdown = 30;
            walk->player_off = 0x4000;
            touch(0, COLLISION_OBJECT, cases[i].x);
            gacha_robot_decide(robot, body, walk);
            if (cases[i].mode) {
                CHECK_INT(body->mode, cases[i].mode);
            } else {
                CHECK(body->mode != ROBOT_BURST && body->mode != ROBOT_THROWN);
            }
            if (cases[i].mode == ROBOT_BURST) {
                CHECK_INT(walk->countdown, CHAIN_STEPS);
            }
            if (cases[i].mode == ROBOT_THROWN) {
                CHECK_NEAR(walk->accel.x, 1.5F, 1e-3F);
                CHECK_NEAR(walk->accel.y, 1.7F, 1e-3F);
                CHECK_NEAR(walk->accel.z, 0.0F, 1e-3F);
                CHECK_INT(body->ang.z, 0);
            }
        }
    }
    begin_in(ROBOT_WAIT);
    touch(0, COLLISION_ENEMY, 0.0F);
    CHECK_INT(gacha_robot_take_blast(body, walk), FALSE);
}

TEST(a_thrown_one_lands_without_puffs)
{
    begin_in(ROBOT_THROWN);
    body->flags &= ~ROBOT_GROUNDED;
    body->ang.z = 0x100;
    walk->accel.y = 1.0F;
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_THROWN);
    CHECK_NEAR(walk->speed.y, 0.92F, 1e-5F);
    CHECK_INT(body->ang.z, 0x100 - 16);
    body->pos.y = 0.0F;
    body->flags |= ROBOT_GROUNDED;
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_LAND);
    CHECK_INT(body->timer, 30);
    CHECK_INT(body->ang.z, 0);
    CHECK_INT(puffs, 0);
}

TEST(the_two_nearest_light_their_fuses_beside_the_player)
{
    static const struct {
        Float distance;
        int rank, off, tick;
        Bool lights;
        int after;
    } cases[] = {
        {29.9F, 0, 0, 15, TRUE, 16},      {29.9F, 1, 0x1fff, 15, TRUE, 16},
        {29.9F, 2, 0, 15, FALSE, 15},     {30.0F, 0, 0, 15, FALSE, 15},
        {29.9F, 0, 0x2000, 15, FALSE, 0}, {29.9F, 0, 0, 14, FALSE, 15}};
    int i;

    for (i = 0; i < 6; i++) {
        begin_in(ROBOT_CHASE);
        body->tick = cases[i].tick;
        walk->player_distance = cases[i].distance;
        walk->rank = cases[i].rank;
        walk->player_off = cases[i].off;
        walk->speed.x = walk->speed.z = 1.0F;
        CHECK_INT(gacha_robot_light_fuse(body, walk), cases[i].lights);
        CHECK_INT(body->tick, cases[i].after);
        CHECK_INT(body->mode, cases[i].lights ? ROBOT_FUSE : ROBOT_CHASE);
        CHECK_FLOAT(walk->speed.x, cases[i].lights ? 0.0F : 1.0F);
        CHECK_FLOAT(walk->speed.z, cases[i].lights ? 0.0F : 1.0F);
        CHECK_LOG(cases[i].lights ? "sound 127;" : "");
    }
}

TEST(a_lit_fuse_sparks_forty_steps_then_bursts)
{
    int i;

    begin_in(ROBOT_FUSE);
    walk->countdown = FUSE_STEPS;
    body->pos.x = 3.0F;
    robot->step(robot);
    CHECK_LOG("spark 3 5;"); /* 39 halved, by eights */
    robot->step(robot);
    CHECK_LOG("spark 3 5;");
    robot->step(robot);
    CHECK_LOG("spark 2 5;");
    for (i = 0; i < 37; i++) {
        robot->step(robot);
    }
    CHECK_INT(sparks, 40);
    CHECK_INT(body->mode, ROBOT_FUSE);
    fight_log[0] = 0;
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_BURST);
    CHECK_LOG("");
    robot->step(robot);
    CHECK_LOG("stop;sound 25 at 3 0 0;gone;");
    CHECK_INT(made, 1 + 1 + 3); /* its dome and its pieces */
    CHECK_FLOAT(CHILD(1)->pos.x, 3.0F);
}

TEST(a_set_off_one_waits_out_its_countdown_and_one_launched_is_killed)
{
    begin_in(ROBOT_BURST);
    robot->placement = NULL;
    walk->countdown = 2;
    robot->step(robot);
    robot->step(robot);
    CHECK_INT(body->mode, ROBOT_BURST);
    CHECK_INT(walk->countdown, 0);
    robot->step(robot);
    CHECK_LOG("sound 25 at 0 0 0;");
    CHECK_INT(killed, 1);
}

TEST(a_burst_without_tasks_only_flashes)
{
    begin_in(ROBOT_BURST);
    no_tasks = TRUE;
    robot->step(robot);
    CHECK_INT(made, 1);
    CHECK_INT(flashed, 11);
}

TEST(a_burst_flashes_three_large_and_eight_small)
{
    int i;

    begin_in(ROBOT_BURST);
    for (i = 0; i < ROLLS; i++) {
        rolls[i] = i % 3 == 0 ? 0.0F : i % 3 == 1 ? 0.25F : 0.75F;
    }
    roll = 0;
    gacha_robot_flash(body, walk);
    CHECK_INT(flashed, 11);
    CHECK_NEAR(flashes[0].x, -1.0F, 1e-3F);
    CHECK_NEAR(flashes[0].y, -0.25F, 1e-3F);
    CHECK_NEAR(flashes[0].z, 0.5F, 1e-3F);
    roll_all(0.75F);
    flashed = 3;
    gacha_robot_flash_small.pos.y = 5.0F;
    begin_in(ROBOT_BURST);
    roll_all(0.75F);
    gacha_robot_flash(body, walk);
    CHECK_NEAR(flashes[10].x, 1.5F, 1e-3F);
    CHECK_NEAR(flashes[10].y, 0.9F, 1e-3F);
    CHECK_NEAR(flashes[10].z, 1.5F, 1e-3F);
}

/* ---- its picture ------------------------------------------------------------
 */

TEST(it_loses_detail_with_its_distance_to_the_camera)
{
    static const struct {
        Float x;
        NJS_OBJECT *object;
    } cases[] = {{129.9F, gacha_robot_object},
                 {130.0F, &gacha_robot_mid_object},
                 {259.9F, &gacha_robot_mid_object},
                 {260.0F, &gacha_robot_far_object}};
    int i;

    begin_in(ROBOT_WAIT);
    walk->ground = -2.0F;
    walk->frame = 6.0F;
    for (i = 0; i < 4; i++) {
        camera.pos.x = cases[i].x;
        shadows = 0;
        robot->draw(robot);
        CHECK_PTR(drawn_object, cases[i].object);
        CHECK_FLOAT(drawn_frame, 6.0F);
        CHECK_NEAR(drawn_at.y, 3.0F, 1e-5F);
        CHECK_NEAR(shadow_at.y, -1.5F, 1e-5F);
        CHECK_INT(shadows, 1);
    }
    frame_step = 1;
    robot->draw(robot);
    CHECK_INT(shadows, 1);
}

/* ---- the dome
 * ---------------------------------------------------------------- */

TEST(the_dome_is_four_bands_of_a_half_ball)
{
    int i, band;

    begin_world();
    gacha_dome_made = FALSE;
    gacha_dome_init();
    for (i = 0; i < BANDS * SIDES * 2; i++) {
        NJS_POINT3 *p = &gacha_dome_points[i];

        CHECK_NEAR((p->x * p->x) + (p->y * p->y) + (p->z * p->z), 1.0F, 1e-3F);
        CHECK(p->y > -1e-3F);
    }
    CHECK_NEAR(gacha_dome_points[0].y, 1.0F, 1e-4F);
    CHECK_NEAR(gacha_dome_points[63].y, 0.0F, 1e-4F);
    /* a band's bottom ring is the next one's top */
    CHECK_NEAR(gacha_dome_points[1].x, gacha_dome_points[16].x, 1e-4F);
    for (band = 0; band < BANDS; band++) {
        Sint16 *strip = &gacha_dome_strips[band * (1 + STRIP_LENGTH)];

        CHECK_INT(strip[0], 18);
        for (i = 0; i < 16; i++) {
            CHECK_INT(strip[1 + i], (band * 16) + i);
        }
        CHECK_INT(strip[17], band * 16);
        CHECK_INT(strip[18], (band * 16) + 1);
    }
    gacha_dome_points[0].y = 5.0F;
    gacha_dome_init(); /* only once */
    CHECK_FLOAT(gacha_dome_points[0].y, 5.0F);
}

TEST(its_texture_scrolls_down_along_each_band)
{
    int i;

    begin_world();
    gacha_dome_scroll(30);
    for (i = 0; i <= SIDES; i++) {
        CHECK_INT(gacha_dome_uvs[2 * i].tex.u, 64 * i);
        CHECK_INT(gacha_dome_uvs[2 * i].tex.v, 30 + (64 * i));
        CHECK_INT(gacha_dome_uvs[(2 * i) + 1].tex.u, 64 * i);
        CHECK_INT(gacha_dome_uvs[(2 * i) + 1].tex.v, 93 + (64 * i));
    }
    CHECK_INT(gacha_dome_uvs[STRIP_LENGTH].tex.u, 0);
    CHECK_INT(gacha_dome_uvs[STRIP_LENGTH].tex.v, 30 + (64 * 9));
}

TEST(a_fading_dome_thins_its_bands_from_the_top)
{
    begin_world();
    gacha_dome_made = FALSE;
    gacha_dome_init();
    gacha_dome_blend(1.0F);
    CHECK_NEAR(gacha_dome_points[0].y, 1.0F, 1e-4F);
    gacha_dome_blend(0.0F);
    CHECK_NEAR(gacha_dome_points[0].y, gacha_dome_points[1].y, 1e-4F);
    CHECK_NEAR(gacha_dome_points[48].x, gacha_dome_points[49].x, 1e-4F);
    gacha_dome_blend(0.5F);
    CHECK_NEAR(gacha_dome_points[0].y, (1.0F + 0.92388F) / 2.0F, 1e-3F);
}

TEST(a_dome_grows_a_second_and_its_ball_goes_as_it_fades)
{
    static NJS_MATERIAL material;
    struct task *task;
    struct task_work *work;
    int i;

    begin_world();
    gacha_dome_model.mats = &material;
    task = task_create(TASK_WORK, 3, gacha_blast_step);
    work = task->work;
    work->pos.y = 7.0F;
    task->step(task);
    CHECK_FLOAT(work->scl.x, 2.0F);
    CHECK_INT(work->collision->kind, COLLISION_OBJECT);
    CHECK_INT(material.diffuse.argb.a, 255);
    CHECK_NEAR(drawn_at.y, 7.0F, 1e-5F);
    CHECK_NEAR(tip.y, 9.0F, 1e-5F);
    task->step(task);
    CHECK_NEAR(work->scl.x, 2.0F + (5.1F * 0.8F), 1e-4F);
    CHECK_NEAR(work->collision->shapes[0].radius, 6.08F * 0.8F, 1e-4F);
    CHECK_INT(BLAST(work)->scroll, 10);
    for (i = 2; i < 30; i++) {
        task->step(task);
        CHECK(!(work->collision->shapes[0].flags & SHAPE_OFF));
        CHECK_FLOAT(FADE(work), 1.0F);
    }
    task->step(task);
    CHECK(work->collision->shapes[0].flags & SHAPE_OFF);
    CHECK_FLOAT(FADE(work), 1.0F);
    task->step(task);
    CHECK_NEAR(FADE(work), 0.967F, 1e-5F);
    CHECK_INT(material.diffuse.argb.a, 246);
    for (i = 32; i <= 60; i++) {
        task->step(task);
        CHECK_INT(killed, 0);
    }
    CHECK_INT(work->mode, BLAST_DONE);
    CHECK_INT(registered, 61);
    task->step(task);
    CHECK_INT(killed, 1);
    CHECK_INT(registered, 61);
}

/* ---- the list
 * ---------------------------------------------------------------- */

/* robots at the xs given, enlisted, with player 0 at the middle */
static void enlist_at(const Float *xs, int count)
{
    int i;

    begin_world();
    hero.pos.x = 0.0F;
    for (i = 0; i < count; i++) {
        struct task *task = make_robot();

        gacha_robot_init(task);
        task->work->pos.x = xs[i];
        gacha_robot_enlist(task);
    }
}

TEST(the_list_ranks_its_robots_by_distance)
{
    static const Float xs[] = {50.0F, -10.0F, 30.0F, 30.0F,
                               5.0F,  -70.0F, 20.0F};
    static const int ranks[] = {5, 1, 3, 3, 0, 6, 2};
    struct task *list;
    int i;

    enlist_at(xs, 7);
    list = task_create(TASK_WORK, 1, gacha_robot_list_step);
    list->work->mode = LIST_ON;
    list->step(list);
    for (i = 0; i < 7; i++) {
        struct gacha_robot_motion *motion =
            (struct gacha_robot_motion *)children[i].task.motion;

        CHECK_FLOAT(motion->player_distance, njAbs(xs[i]));
        if (xs[i] == 30.0F) { /* the two at 30 share ranks 3 and 4 */
            CHECK(motion->rank == 3 || motion->rank == 4);
        } else {
            CHECK_INT(motion->rank, ranks[i]);
        }
    }
    CHECK_INT(gacha_robot_count, 0);
    CHECK_INT(gacha_wall_count, 0);
}

TEST(the_lists_first_step_drops_what_came_before)
{
    static const Float xs[] = {5.0F};
    struct task *list;

    enlist_at(xs, 1);
    ((struct gacha_robot_motion *)children[0].task.motion)->player_distance =
        9.0F;
    list = task_create(TASK_WORK, 1, gacha_robot_list_step);
    list->step(list);
    CHECK_INT(list->work->mode, LIST_ON);
    CHECK_INT(gacha_robot_count, 0);
    list->step(list);
    CHECK_FLOAT(
        ((struct gacha_robot_motion *)children[0].task.motion)->player_distance,
        9.0F);
}

TEST(robots_and_walls_past_the_most_go_unlisted)
{
    int i;

    begin_world();
    robot = make_robot();
    for (i = 0; i < 110; i++) {
        gacha_robot_enlist(robot);
        gacha_wall_enlist(robot);
    }
    CHECK_INT(gacha_robot_count, 100);
    CHECK_INT(gacha_wall_count, 16);
}

/* ---- the walls
 * ---------------------------------------------------------------- */

/* a wall 20 each way and 30 high, turned by ang */
static struct task *make_wall(Angle ang)
{
    struct task *task = task_create(TASK_WORK, 1, gacha_wall_step);

    task->work->scl.x = 2.0F;
    task->work->scl.y = 3.0F;
    task->work->ang.y = ang;
    return task;
}

TEST(a_wall_keeps_the_place_of_its_first_step)
{
    struct task *task;
    struct gacha_wall *wall;

    begin_world();
    task = make_wall(0);
    task->work->pos.y = 5.0F;
    leaves = TRUE;
    task->step(task);
    CHECK_INT(records, 0);
    leaves = FALSE;
    task->step(task);
    wall = WALL(task->work)->wall;
    CHECK_FLOAT(wall->half_width, 20.0F);
    CHECK_NEAR(wall->min.x, -21.0F, 1e-3F);
    CHECK_FLOAT(wall->min.y, 4.0F);
    CHECK_NEAR(wall->min.z, -1.0F, 1e-3F);
    CHECK_NEAR(wall->max.x, 21.0F, 1e-3F);
    CHECK_FLOAT(wall->max.y, 36.0F);
    CHECK_NEAR(wall->max.z, 1.0F, 1e-3F);
    task->work->pos.y = 100.0F;
    task->step(task);
    CHECK_FLOAT(wall->pos.y, 5.0F);
    CHECK_INT(gacha_wall_count, 2);
    task->destructor(task);
    CHECK_INT(freed, 1);
    WALL(task->work)->wall = NULL;
    task->destructor(task);
    CHECK_INT(freed, 1);
}

TEST(a_wall_stops_a_robot_at_its_face_but_one_going_out)
{
    static const struct {
        Float x, y, z, speed;
        Bool stops;
    } cases[] = {
        {5.0F, 2.0F, 0.9F, -1.0F, TRUE},   {5.0F, 2.0F, -0.9F, -1.0F, TRUE},
        {5.0F, 2.0F, 1.1F, -1.0F, FALSE},  {5.0F, 2.0F, -1.1F, -1.0F, FALSE},
        {5.0F, 2.0F, 0.5F, 0.01F, TRUE},   {5.0F, 2.0F, 0.5F, 0.02F, FALSE},
        {19.9F, 2.0F, 0.0F, 0.0F, TRUE},   {20.5F, 2.0F, 0.0F, 0.0F, FALSE},
        {-20.5F, 2.0F, 0.0F, 0.0F, FALSE}, {-19.9F, 2.0F, 0.0F, 0.0F, TRUE},
        {5.0F, 30.9F, 0.0F, 0.0F, TRUE},   {5.0F, 31.1F, 0.0F, 0.0F, FALSE},
        {5.0F, -0.9F, 0.0F, 0.0F, TRUE},   {5.0F, -1.1F, 0.0F, 0.0F, FALSE},
    };
    int i;

    for (i = 0; i < 14; i++) {
        struct task *wall;

        begin_in(ROBOT_CHASE);
        wall = make_wall(0);
        wall->step(wall);
        body->pos.x = cases[i].x;
        body->pos.y = cases[i].y;
        body->pos.z = cases[i].z;
        walk->speed.x = 0.3F;
        walk->speed.z = cases[i].speed;
        CHECK_INT(gacha_wall_stop(robot, wall), cases[i].stops);
        CHECK_NEAR(body->pos.x, cases[i].x, 1e-3F);
        CHECK_NEAR(body->pos.y, cases[i].y, 1e-3F);
        CHECK_NEAR(body->pos.z, cases[i].stops ? 1.25F : cases[i].z, 1e-3F);
        CHECK_FLOAT(walk->speed.x, cases[i].stops ? 0.0F : 0.3F);
        CHECK_FLOAT(walk->speed.z, cases[i].stops ? 0.0F : cases[i].speed);
    }
}

TEST(a_turned_walls_front_turns_too)
{
    struct task *wall;

    begin_in(ROBOT_CHASE);
    wall = make_wall(0x4000);
    wall->work->pos.x = 100.0F;
    wall->step(wall);
    body->pos.x = 99.5F;
    body->pos.z = -7.0F;
    walk->speed.x = 0.5F; /* out by the front */
    CHECK_INT(gacha_wall_stop(robot, wall), FALSE);
    walk->speed.x = -0.5F;
    CHECK_INT(gacha_wall_stop(robot, wall), TRUE);
    CHECK_NEAR(body->pos.x, 101.25F, 1e-3F);
    CHECK_NEAR(body->pos.z, -7.0F, 1e-3F);
}

TEST(a_stopped_robot_stands_firm_and_the_last_wall_decides)
{
    struct task *near, *far;

    begin_in(ROBOT_CHASE);
    near = make_wall(0);
    far = make_wall(0);
    far->work->pos.z = 500.0F;
    near->step(near);
    far->step(far);
    gacha_wall_count = 0;
    gacha_wall_enlist(near);
    gacha_robot_stop_at_walls();
    CHECK(body->flags & ROBOT_AT_WALL);
    CHECK_INT(body->collision->shapes[0].push,
              PUSH_ENEMIES | PUSH_FIRM(PUSH_ALL));
    body->pos.z = 0.0F;
    gacha_wall_enlist(far);
    gacha_robot_stop_at_walls();
    CHECK(!(body->flags & ROBOT_AT_WALL));
    CHECK_INT(body->collision->shapes[0].push, PUSH_ENEMIES);
    CHECK_FLOAT(body->pos.z, 1.25F);
}

TEST(in_the_set_editor_a_wall_is_a_grid_with_an_arrow)
{
    struct task *wall;

    begin_world();
    edit_mode = 1;
    wall = make_wall(0);
    wall->work->pos.x = 100.0F;
    wall->step(wall);
    CHECK_INT(gacha_wall_count, 0);
    CHECK_INT(lines, 5 + 4 + 2);
    CHECK_NEAR(line_from[0].x, 80.0F, 1e-3F);
    CHECK_NEAR(line_to[0].y, 30.0F, 1e-3F);
    CHECK_NEAR(line_from[4].x, 120.0F, 1e-3F);
    CHECK_NEAR(line_from[5].x, 80.0F, 1e-3F);
    CHECK_NEAR(line_to[5].x, 120.0F, 1e-3F);
    CHECK_NEAR(line_from[8].y, 30.0F, 1e-3F);
    CHECK_NEAR(line_from[9].z, 10.0F, 1e-3F);
    CHECK_NEAR(line_to[9].x, 80.0F, 1e-3F);
    CHECK_NEAR(line_to[10].x, 120.0F, 1e-3F);
    CHECK_INT(gacha_wall_line_colors[0].color, ARROW_COLOR);
}

/* ---- launches and pieces
 * ------------------------------------------------------- */

TEST(a_machine_launches_a_falling_robot)
{
    struct gacha_launch launch = {
        LAUNCH_DROP, {1.0F, 20.0F, 3.0F}, {0.5F, 0.6F, 0.7F}, 0x2000, -4.0F};
    struct gacha_robot_motion *motion;
    int kind;

    for (kind = LAUNCH_DROP; kind <= LAUNCH_WITH_SPEED + 1; kind++) {
        begin_world();
        launch.kind = kind;
        gacha_robot_launch(&toucher_task, &launch);
        CHECK_INT(made, 1);
        CHECK_PTR(children[0].task.parent, &toucher_task);
        CHECK_PTR(children[0].task.step, gacha_robot_step);
        motion = (struct gacha_robot_motion *)children[0].task.motion;
        if (kind > LAUNCH_WITH_SPEED) {
            CHECK_INT(CHILD(0)->mode, ROBOT_INIT);
            continue;
        }
        CHECK_INT(CHILD(0)->mode, ROBOT_FALL);
        CHECK_FLOAT(CHILD(0)->pos.y, 20.0F);
        CHECK_INT(CHILD(0)->ang.y, 0x2000);
        CHECK_FLOAT(motion->ground, -4.0F);
        CHECK_FLOAT(motion->accel.x, kind == LAUNCH_DROP ? 0.0F : 0.5F);
        CHECK_FLOAT(motion->accel.z, kind == LAUNCH_DROP ? 0.0F : 0.7F);
    }
    begin_world();
    no_tasks = TRUE;
    gacha_robot_launch(&toucher_task, &launch);
    CHECK_INT(made, 0);
}

TEST(a_burst_robot_throws_three_pieces)
{
    int i;

    begin_in(ROBOT_BURST);
    body->pos.z = 6.0F;
    rolls[0] = 0.25F; /* a quarter turn */
    rolls[1] = 0.5F;
    rolls[2] = 0.0F;
    rolls[3] = 0.0F;
    rolls[4] = 1.0F;
    roll = 0;
    gacha_robot_break(body);
    CHECK_INT(made, 4);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(PIECE(CHILD(1 + i))->model, gacha_robot_pieces[i]);
        CHECK_FLOAT(CHILD(1 + i)->pos.z, 6.0F);
    }
    {
        struct gacha_piece_motion *motion =
            (struct gacha_piece_motion *)children[1].task.motion;

        CHECK_INT(CHILD(1)->ang.y, 0x4000);
        CHECK_NEAR(motion->speed.x, 0.0F, 1e-3F);
        CHECK_NEAR(motion->speed.y, 2.0F, 1e-3F);
        CHECK_NEAR(motion->speed.z, 4.0F, 1e-3F);
        CHECK_INT(motion->spin_x, -0x800);
        CHECK_INT(motion->spin_z, 0x800);
    }
}

TEST(a_piece_bounces_four_times_rests_and_goes)
{
    struct task *task;
    struct gacha_piece_motion *motion;
    int steps, bounces = 0, rested = 0;

    begin_world();
    task = task_create(TASK_WORK | TASK_MOTION, 3, gacha_piece_step);
    motion = (struct gacha_piece_motion *)task->motion;
    PIECE(task->work)->model = &gacha_robot_body_model;
    task->work->pos.y = 10.0F;
    motion->speed.x = 1.0F;
    motion->speed.y = 2.0F;
    motion->spin_x = 1000;
    motion->spin_z = -1000;
    task->step(task);
    CHECK_FLOAT(motion->ground, 10.0F);
    CHECK_NEAR(task->work->pos.y, 11.9F, 1e-4F);
    CHECK_INT(task->work->ang.x, 1000);
    CHECK_INT((Sint16)task->work->ang.z, -1000);
    CHECK_PTR(drawn_model, &gacha_robot_body_model);
    CHECK_NEAR(shadow_at.y, 10.5F, 1e-4F);
    task->step(task);
    CHECK_NEAR(motion->speed.y, (1.9F - 0.1F) * 0.95F, 1e-4F);
    for (steps = 2; killed == 0; steps++) {
        int before = task->work->tick;
        int spin = motion->spin_x;
        Float speed = motion->speed.y;

        CHECK(steps < 200);
        task->step(task);
        if (task->work->tick != before) {
            bounces++;
            CHECK(speed < 0.0F);
            CHECK_NEAR(motion->speed.y, ((speed * -0.8F) - 0.1F) * 0.95F,
                       1e-4F);
            CHECK_INT(motion->spin_x, (int)(spin * 0.6F));
        }
        if (task->work->mode == PIECE_REST && !rested) {
            rested = steps;
            CHECK_INT(motion->spin_x | motion->spin_z, 0);
        }
    }
    CHECK_INT(bounces, 4);
    CHECK(rested > 0);
    CHECK_INT(steps, 102);
}
