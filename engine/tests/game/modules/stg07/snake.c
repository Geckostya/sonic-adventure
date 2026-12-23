/* modules/stg07/snake.c: the snake's rise with the water, how its segments
 * follow the curve, whom they carry, the head's floor and the draw */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg07/snake.c"

typedef Sint32 Wide; /* the Sint32 of the game's headers here */
#undef Sint32

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define SEG(i) CHILD(1 + (i))
#define SEG_TASK(i) (&children[1 + (i)].task)
#define SAMPLES 100
#define ACT 0x701

Float ruin_water_level;

static NJS_MATRIX stack[16];
static struct task_force forces[4];
static struct task_work hero;
static struct path path;
static struct path_point keys[40];
static NJS_OBJECT world_floor;
static NJS_MODEL models[7];
static int stage_act, sampled, spawned, stepped, orphaned, held, volume;
static int stopped, floors, floors_out, floors_freed, enabled, draws;
static NJS_MODEL *drawn;
static NJS_POINT3 drawn_at, drawn_x, drawn_y, drawn_z;

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage_act;
}

int path_curve_sample(struct path_curve *curve)
{
    int i;

    CHECK_PTR(curve->keys, keys);
    CHECK_INT(curve->count, 40);
    CHECK_STR(curve->format, "SSFFFF");
    CHECK_FLOAT(curve->step, 1.0F / 30);
    CHECK_PTR(curve->out, snake_samples);
    CHECK_INT(curve->kind, PATH_CURVE_BSPLINE);
    for (i = 0; i < SAMPLES; i++) {
        snake_samples[i].pos.x = 1000.0F + (Float)i;
        snake_samples[i].pos.y = -2800.0F;
        snake_samples[i].pos.z = 500.0F;
    }
    sampled++;
    return SAMPLES;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    CHECK_PTR(spec, snake_segments);
    CHECK_PTR(parent, TASK);
    spawned++;
    return NULL;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    stepped++;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    orphaned++;
}

int sound_play_held(int se, int id, int priority, int level)
{
    CHECK_INT(se, 196);
    CHECK_INT(id, (int)(size_t)TASK);
    CHECK_INT(priority, 1);
    CHECK_INT(level, 0);
    held++;
    return 0;
}

SOUND_DONE sound_set_volume(int id, int level)
{
    CHECK_INT(id, (int)(size_t)TASK);
    CHECK_INT(held, 1);
    volume = level;
#ifdef SA_US
    return 0;
#endif
}

void sound_stop_id(int id)
{
    CHECK_INT(id, (int)(size_t)TASK);
    stopped++;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_floor, 0x55, sizeof world_floor);
    return &world_floor;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_floor);
    CHECK_INT(floors_out, 1);
    floors_freed++;
}

void world_add(Wide flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT((int)flags, WORLD_SMALL | WORLD_MOVES | WORLD_SOLID);
    CHECK_PTR(task, SEG_TASK(0));
    CHECK_PTR(object, &world_floor);
    floors++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, SEG_TASK(0));
    CHECK_PTR(object, &world_floor);
    floors_out++;
}

void npc_set_disabled(Bool disabled)
{
    CHECK_INT(disabled, FALSE);
    enabled++;
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    drawn = model;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_x = placed(1.0F, 0.0F, 0.0F);
    drawn_y = placed(0.0F, 1.0F, 0.0F);
    drawn_z = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

/* the snake in mode, its curve sampled, with player 0 in its room and the
 * water at its level */
static void begin(int mode)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(forces, 0, sizeof forces);
    memset(snake_samples, 0, sizeof snake_samples);
    player_work[0] = &hero;
    hero.pos.x = ROOM_X;
    hero.pos.y = ROOM_Y;
    hero.pos.z = ROOM_Z;
    ruin_water_level = -2800.0F;
    stage_act = ACT;
    snake_climb = 0.0F;
    snake_carried = snake_touched = 0;
    sampled = spawned = stepped = orphaned = held = volume = 0;
    stopped = floors = floors_out = floors_freed = enabled = draws = 0;
    snake_head_object.model = &models[KIND_HEAD];
    snake_joint_object.model = &models[KIND_JOINT];
    snake_body_object.model = &models[KIND_BODY];
    snake_tail_object.model = &models[KIND_TAIL];
    snake_body_5_object.model = &models[KIND_BODY_5];
    snake_narrow_body_object.model = &models[KIND_NARROW_BODY];
    snake_floor_object.model = &models[4];
    path.points = keys;
    task_create(TASK_WORK, 2, ruin_path_snake_step);
    VARS(IT)->path = &path;
    VARS(IT)->stage_act = ACT;
    IT->pos.x = IT->pos.y = IT->scl.y = 0.0F;
    if (mode != SNAKE_START) {
        STEP_CHILD(0);
        IT->mode = (Sint8)mode;
    }
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* segment i, of a kind at a place from the head, not yet stepped */
static void add(int i, int kind, Float at)
{
    CHECK_INT(made, 1 + i);
    task_create(TASK_WORK, 2, snake_segment_step);
    SEG_TASK(i)->parent = TASK;
    SEG_TASK(i)->force = &forces[i];
    SEG(i)->flags = (Sint16)kind;
    SEG(i)->pos.y = at;
    SEGMENT(SEG(i))->floor_object = kind == KIND_HEAD;
}

/* a head and a segment of a kind, both swimming, along set */
static void begin_pair(int kind)
{
    begin(SNAKE_SWIM);
    add(0, KIND_HEAD, 0.0F);
    add(1, kind, 1.5F);
    STEP_CHILD(1);
    STEP_CHILD(2);
    ALONG(SEG(0)) = 20.0F;
    ALONG(SEG(1)) = 10.0F;
}

/* ---- the snake's task ---------------------------------------------------- */

TEST(the_snake_samples_its_curve_then_makes_its_segments)
{
    begin(SNAKE_START);
    run(1);
    CHECK_INT(sampled, 1);
    CHECK_FLOAT(SNAKE_COUNT(IT), (Float)SAMPLES);
    CHECK_FLOAT(SNAKE_START_Y(IT), -2800.0F);
    CHECK_INT(IT->mode, SNAKE_SPAWN);
    CHECK_INT(spawned, 0);
    run(1);
    CHECK_INT(spawned, 1);
    CHECK_INT(held, 1);
    CHECK_INT(volume, 90);
    CHECK_INT(IT->mode, SNAKE_SWIM);
    run(1);
    CHECK_INT(stepped, 1);
    CHECK_INT(sampled + spawned, 2);
    TASK->destructor(TASK);
    CHECK_INT(stopped, 1);
    CHECK_INT(orphaned, 1);
}

TEST(both_steps_end_with_their_act)
{
    begin(SNAKE_SWIM);
    stage_act++;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(stepped, 0);
    begin(SNAKE_SWIM);
    TASK->step = fun_0c907520;
    IT->mode = 0;
    stage_act++;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(IT->mode, 0);
}

TEST(the_unused_step_ends_on_its_third)
{
    begin(SNAKE_SWIM);
    TASK->step = fun_0c907520;
    IT->mode = 0;
    run(1);
    CHECK_INT(IT->mode, 2);
    run(1);
    CHECK_INT(IT->mode, 3);
    CHECK_INT(killed, 0);
    run(1);
    CHECK_INT(killed, 1);
    begin(SNAKE_SWIM);
    TASK->step = fun_0c907520;
    IT->mode = 1;
    run(3);
    CHECK_INT(IT->mode, 1);
    CHECK_INT(killed, 0);
}

TEST(the_snake_follows_the_water)
{
    static const struct {
        Float water, climb;
    } cases[] = {{-2790.0F, 0.0F},  {-2789.9F, 0.8F}, {-2810.0F, 0.0F},
                 {-2810.1F, -0.8F}, {0.0F, 0.0F},     {-1.0F, 0.8F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(SNAKE_SWIM);
        ruin_water_level = cases[i].water;
        run(1);
        CHECK_NEAR(IT->pos.y, cases[i].climb, 1e-6F);
        CHECK_NEAR(snake_climb, cases[i].climb, 1e-6F);
    }
    begin(SNAKE_SWIM);
    ruin_water_level = -2700.0F;
    run(500);
    CHECK(IT->pos.y >= 90.0F && IT->pos.y < 90.9F);
    CHECK_FLOAT(snake_climb, 0.0F);
    begin(SNAKE_DONE);
    ruin_water_level = -2700.0F;
    run(1);
    CHECK_FLOAT(IT->pos.y, 0.0F);
    CHECK_INT(stepped, 0);
}

TEST(the_segments_swim_with_player_0_near)
{
    begin(SNAKE_SWIM);
    snake_carried = snake_touched = 1;
    hero.pos.x += 800.0F;
    run(1);
    CHECK_INT(stepped, 0);
    CHECK_INT(snake_carried, 1);
    CHECK_INT(snake_touched, 0);
    snake_touched = 1;
    hero.pos.x -= 1.0F;
    run(1);
    CHECK_INT(stepped, 1);
    CHECK_INT(snake_carried, 0);
    CHECK_INT(snake_touched, 0);
}

TEST(the_snake_has_44_segments)
{
    int i;

    for (i = 0; snake_segments[i].step; i++) {
        CHECK(snake_segments[i].step == snake_segment_step);
        CHECK_INT(snake_segments[i].create, TASK_WORK | TASK_FORCE);
        CHECK_FLOAT(snake_segments[i].pos.y, i < 43 ? 0.75F * (Float)i : 33.0F);
        CHECK_INT(snake_segments[i].var != 0, i == 0);
    }
    CHECK_INT(i, 44);
    CHECK_INT(snake_segments[0].flags, KIND_HEAD);
    CHECK_INT(snake_segments[43].flags, KIND_TAIL);
}

/* ---- a segment ----------------------------------------------------------- */

TEST(each_kind_starts_with_its_shape)
{
    static const struct {
        int kind, shape;
    } cases[] = {{KIND_HEAD, 1},         {KIND_JOINT, -1},
                 {KIND_BODY, 0},         {KIND_TAIL, 2},
                 {KIND_BODY_5, 0},       {KIND_NARROW_BODY, 0},
                 {KIND_NARROW_JOINT, -1}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(SNAKE_SWIM);
        add(0, cases[i].kind, 30.0F);
        STEP_CHILD(1);
        CHECK_INT(SEG(0)->mode, SEGMENT_SWIM);
        CHECK_INT(KIND(SEG(0)), cases[i].kind);
        CHECK_FLOAT(ALONG(SEG(0)), 112.5F);
        CHECK_FLOAT(SEG(0)->pos.x, 1000.0F);
        CHECK_FLOAT(SEG(0)->pos.y, -2800.0F);
        CHECK_FLOAT(SEG(0)->pos.z, 500.0F);
        CHECK_INT(floors, i == 0);
        CHECK_PTR(VARS(IT)->head, i == 0 ? SEG_TASK(0) : NULL);
        if (cases[i].shape < 0) {
            CHECK_PTR(SEG(0)->collision, NULL);
        } else {
            CHECK_FLOAT(children[1].collision.radius, 600.0F);
            CHECK_FLOAT(children[1].shapes[0].radius,
                        snake_shapes[cases[i].shape].radius);
            CHECK_FLOAT(children[1].shapes[0].center.z,
                        cases[i].shape ? 20.0F : 0.0F);
        }
        SEG_TASK(0)->destructor(SEG_TASK(0));
        CHECK_INT(floors_freed, i == 0);
        CHECK_INT(enabled, i == 0);
    }
}

TEST(the_heads_floor_rises_with_the_snake)
{
    begin(SNAKE_SWIM);
    add(0, KIND_HEAD, 0.0F);
    STEP_CHILD(1);
    CHECK_FLOAT(world_floor.pos[0], 5533.0F);
    CHECK_FLOAT(world_floor.pos[1], -2798.0F);
    CHECK_FLOAT(world_floor.pos[2], 1341.0F);
    CHECK_FLOAT(world_floor.scl[0], 1.0F);
    CHECK_FLOAT(world_floor.scl[1], 1.0F);
    CHECK_FLOAT(world_floor.scl[2], 1.0F);
    CHECK_INT(world_floor.ang[0] | world_floor.ang[1] | world_floor.ang[2], 0);
    CHECK_PTR(world_floor.model, &models[4]);
    CHECK_PTR(world_floor.child, NULL);
    CHECK_PTR(world_floor.sibling, NULL);
    ALONG(SEG(0)) = 0.0F;
    IT->pos.y = 8.0F;
    STEP_CHILD(1);
    CHECK_FLOAT(world_floor.pos[1], -2790.0F);
    CHECK_FLOAT(children[1].shapes[0].center.y, 26.0F);
    begin(SNAKE_SWIM); /* a head whose spec has no floor */
    add(0, KIND_HEAD, 0.0F);
    SEGMENT(SEG(0))->floor_object = 0;
    STEP_CHILD(1);
    CHECK_INT(floors, 0);
}

TEST(a_segment_follows_the_curve)
{
    begin_pair(KIND_BODY);
    snake_samples[10].ang_x = 0x100;
    snake_samples[10].ang_z = -0x200;
    snake_samples[12].pos.x = 1010.0F;
    snake_samples[12].pos.z = 520.0F;
    IT->pos.y = 5.0F;
    STEP_CHILD(2);
    CHECK_FLOAT(SEG(1)->pos.x, 1010.0F);
    CHECK_FLOAT(SEG(1)->pos.y, -2800.0F);
    CHECK_FLOAT(SEG(1)->pos.z, 500.0F);
    CHECK_INT(SEG(1)->ang.x, 0x100);
    CHECK_INT(SEG(1)->ang.z, -0x200);
    CHECK_INT(SEG(1)->ang.y, 0); /* on toward +z */
    CHECK_FLOAT(ALONG(SEG(1)), 11.0F);
    CHECK_FLOAT(children[2].shapes[0].center.y, 23.0F);
    CHECK_INT(registered, 1);
    CHECK_INT(SEG(1)->timer, 1);
    CHECK_INT(draws, 1);
    STEP_CHILD(2);
    CHECK_FLOAT(SEG(1)->pos.x, 1011.0F);
    CHECK_INT(SEG(1)->ang.y, 0x4000); /* toward +x */
}

TEST(only_the_head_keeps_its_force)
{
    begin_pair(KIND_BODY);
    snake_samples[20].ang_x = 0x100;
    snake_samples[20].ang_z = 0x200;
    STEP_CHILD(1);
    CHECK_FLOAT(forces[0].speed.x, 20.0F);
    CHECK_FLOAT(forces[0].speed.y, 0.0F);
    CHECK_INT(forces[0].turn.x, 0x100);
    CHECK_INT(forces[0].turn.y, -0x4000);
    CHECK_INT(forces[0].turn.z, 0x200);
    STEP_CHILD(1);
    CHECK_FLOAT(forces[0].speed.x, 1.0F);
    CHECK_INT(forces[0].turn.x, -0x100);
    CHECK_INT(forces[0].turn.y, 0);
    snake_samples[10].ang_x = 0x100;
    snake_samples[10].ang_z = 0x200;
    STEP_CHILD(2);
    CHECK_FLOAT(forces[1].speed.x, 0.0F);
    CHECK_FLOAT(forces[1].speed.y, 0.0F);
    CHECK_FLOAT(forces[1].speed.z, 0.0F);
    CHECK_INT(forces[1].turn.x | forces[1].turn.y | forces[1].turn.z, 0);
    CHECK_FLOAT(forces[0].speed.x, 1.0F); /* untouched */
}

TEST(a_segment_goes_round_at_the_curves_end)
{
    begin_pair(KIND_BODY);
    ALONG(SEG(1)) = 97.0F;
    STEP_CHILD(2);
    CHECK_INT(SEG(1)->ang.y, 0x4000);
    CHECK_FLOAT(ALONG(SEG(1)), 98.0F);
    STEP_CHILD(2); /* it looks from the last to the first */
    CHECK_INT(SEG(1)->ang.y, -0x4000);
    CHECK_FLOAT(ALONG(SEG(1)), 99.0F);
    snake_samples[1].pos.x = 1099.0F;
    snake_samples[1].pos.z = 400.0F;
    STEP_CHILD(2);
    CHECK_FLOAT(SEG(1)->pos.x, 1099.0F);
    CHECK_FLOAT(ALONG(SEG(1)), 0.0F);
    CHECK_INT(SEG(1)->ang.y, 0x8000);
    ALONG(SEG(1)) = 100.0F; /* past the last, it is at the first */
    STEP_CHILD(2);
    CHECK_FLOAT(SEG(1)->pos.x, 1000.0F);
    CHECK_FLOAT(ALONG(SEG(1)), 0.0F);
}

TEST(the_first_touched_segment_gives_the_head_its_force)
{
    static const struct {
        int kind;
        Bool carries;
    } cases[] = {{KIND_BODY, TRUE},
                 {KIND_TAIL, TRUE},
                 {KIND_BODY_5, TRUE},
                 {KIND_NARROW_BODY, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_pair(cases[i].kind);
        snake_samples[10].ang_x = 0x100;
        snake_samples[10].ang_z = 0x200;
        children[2].collision.flags = COLLISION_HIT | 0x10;
        STEP_CHILD(2);
        CHECK_INT(children[2].collision.flags,
                  cases[i].carries ? 0x10 : COLLISION_HIT | 0x10);
        CHECK_INT(!!(SEG(0)->flags & WORLD_TESTED), cases[i].carries);
        CHECK_INT(snake_touched, cases[i].carries);
        CHECK_INT(snake_carried, cases[i].carries);
        CHECK_FLOAT(forces[0].speed.x, cases[i].carries ? 10.0F : 0.0F);
        CHECK_INT(forces[0].turn.x, cases[i].carries ? 0x100 : 0);
        CHECK_INT(forces[0].turn.y, cases[i].carries ? -0x4000 : 0);
        CHECK_INT(forces[0].turn.z, cases[i].carries ? 0x200 : 0);
        CHECK_FLOAT(forces[1].speed.x, 0.0F);
        if (cases[i].carries) {
            children[2].collision.flags = COLLISION_HIT;
            STEP_CHILD(2); /* a later one gives nothing */
            CHECK_FLOAT(forces[0].speed.x, 10.0F);
            STEP_CHILD(2);
            CHECK(SEG(0)->flags & WORLD_TESTED);
            snake_touched = 0; /* the next step, with none touched */
            STEP_CHILD(2);
            CHECK(!(SEG(0)->flags & WORLD_TESTED));
        }
    }
}

TEST(a_touched_head_carries_by_its_own_force)
{
    begin_pair(KIND_BODY);
    children[1].collision.flags = COLLISION_HIT;
    STEP_CHILD(1);
    CHECK_FLOAT(forces[0].speed.x, 20.0F);
    CHECK(SEG(0)->flags & WORLD_TESTED);
    CHECK_INT(snake_carried, 1);
}

/* ---- the draw ------------------------------------------------------------ */

TEST(each_kind_draws_its_model)
{
    static const struct {
        int kind, model;
        Float x, y;
    } cases[] = {{KIND_HEAD, KIND_HEAD, 1.0F, 1.0F},
                 {KIND_JOINT, KIND_JOINT, 1.0F, 1.0F},
                 {KIND_BODY, KIND_BODY, 1.0F, 1.0F},
                 {KIND_TAIL, KIND_TAIL, 1.0F, 1.0F},
                 {KIND_JOINT_4, KIND_JOINT, 1.0F, 1.0F},
                 {KIND_BODY_5, KIND_BODY_5, 1.0F, 1.0F},
                 {KIND_NARROW_BODY, KIND_NARROW_BODY, 1.0F, 1.0F},
                 {KIND_NARROW_JOINT, KIND_JOINT, 0.7F, 1.0F},
                 {KIND_NARROWER_JOINT, KIND_JOINT, 0.5F, 0.8F}};
    int i;

    for (i = 0; i < 9; i++) {
        begin_pair(KIND_BODY);
        KIND(SEG(1)) = (Uint8)cases[i].kind;
        IT->pos.y = 100.0F;
        SEG_TASK(1)->draw(SEG_TASK(1));
        CHECK_PTR(drawn, &models[cases[i].model]);
        CHECK_AT(drawn_at, 1000.0F, -2700.0F, 500.0F);
        CHECK_AT(drawn_x, 1000.0F + cases[i].x, -2700.0F, 500.0F);
        CHECK_AT(drawn_y, 1000.0F, -2700.0F + cases[i].y, 500.0F);
        CHECK_AT(drawn_z, 1000.0F, -2700.0F, 501.0F);
    }
}

TEST(a_segment_turns_about_z_then_x_then_y)
{
    begin_pair(KIND_BODY);
    SEG(1)->ang.z = 0x4000;
    SEG(1)->ang.x = 0x4000;
    SEG_TASK(1)->draw(SEG_TASK(1));
    /* x to y, y to z, and z to x */
    CHECK_AT(drawn_x, 1000.0F, -2799.0F, 500.0F);
    CHECK_AT(drawn_y, 1000.0F, -2800.0F, 501.0F);
    CHECK_AT(drawn_z, 1001.0F, -2800.0F, 500.0F);
    SEG(1)->ang.x = SEG(1)->ang.z = 0;
    SEG(1)->ang.y = 0x4000;
    SEG_TASK(1)->draw(SEG_TASK(1));
    CHECK_AT(drawn_z, 1001.0F, -2800.0F, 500.0F);
}

TEST(a_segments_timer_goes_round_at_30)
{
    begin_pair(KIND_BODY);
    ALONG(SEG(1)) = 0.0F;
    SEG(1)->timer = 28;
    STEP_CHILD(2);
    CHECK_INT(SEG(1)->timer, 29);
    STEP_CHILD(2);
    CHECK_INT(SEG(1)->timer, 0);
    SEG(1)->mode = SEGMENT_DONE;
    STEP_CHILD(2);
    CHECK_INT(SEG(1)->timer, 0);
    CHECK_INT(draws, 2);
}
