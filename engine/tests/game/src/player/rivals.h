/* what the tests of the rivals share: a battle's two players, the world
 * round them, and a step of the task that drives the rival. include it
 * after the rival's own .c */
#ifndef ENGINE_TESTS_GAME_SRC_PLAYER_RIVALS_H
#define ENGINE_TESTS_GAME_SRC_PLAYER_RIVALS_H
#include <math.h>
#include <stdlib.h>

#include "check.h"

#define ACTION 0x4
#define JUMP 0x2
#define TASKS 48

/* the rival and its work's motion and record, then player 0's */
static struct task players[2];
static struct task_work player_works[2];
static struct task_motion player_motions[2];
static struct player player_records_of[2];
static struct collision_work collisions[2];
static struct battle battle;
/* the driver and what it made */
static struct task tasks[TASKS], *killed[4], *destroyed;
static struct task_work works[TASKS];
static struct task_motion motions[TASKS];
static struct lockon_target records[TASKS];
static struct collision_work own_collisions[TASKS];
static int made, room = TASKS, kills, destroys;
static struct rival *rival;

static int outcome = -1, cameras, kept, music, voice, shakes, resets, finishes;
static Bool in_event, clash;
static int mode_set, activity, stage_act;

static struct task *make(void (*step)(struct task *of))
{
    if (made >= room) {
        return NULL;
    }
    tasks[made].work = &works[made];
    tasks[made].motion = &motions[made];
    tasks[made].step = step;
    return &tasks[made++];
}

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    return make(step);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *of),
                               struct task *parent)
{
    struct task *child = make(step);

    if (child != NULL) {
        child->parent = parent;
    }
    return child;
}

void task_kill(struct task *of)
{
    killed[kills++ % 4] = of;
}

void task_destroy(struct task *of)
{
    destroyed = of;
    destroys++;
}

void *heap_calloc(int count, int size)
{
    return calloc(count, size);
}

struct lockon_target *enemy_alloc_record(struct task *of,
                                         struct task_work *work)
{
    struct lockon_target *record = &records[of - tasks];

    of->motion = (struct task_motion *)record;
    return record;
}

void collision_init(struct task *of, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_INT(kind, COLLISION_ITEM);
    CHECK_INT(count, 1);
    of->work->collision = &own_collisions[of - tasks];
}

void battle_set_outcome(enum battle_outcome now)
{
    outcome = now;
}

void camera_start_battle(struct task *of)
{
    CHECK_PTR(of, &tasks[0]);
    cameras++;
}

void camera_keep_battle(void)
{
    kept++;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_music(int which)
{
    music = which;
}

void stream_request_voice(int which)
{
    voice = which;
}

Bool event_in_control(void)
{
    return in_event;
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, 1);
    pad_records[1].on = pad_records[1].press = 0;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 1);
    mode_set = mode;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

void vibration_start(int pad, int power, int freq, int time)
{
    shakes++;
}

/* the ways and distances, as src/player/npc.c and src/system/math.c have
 * them */
Angle angle_arc_tan2(Float y, Float x)
{
    return (Angle)(atan2f(y, x) * 65536.0F / 6.2831853F);
}

Angle npc_angle_to(NJS_POINT3 *from, NJS_POINT3 *to, Float *distance,
                   Float *across)
{
    Float dx = to->x - from->x, dy = to->y - from->y, dz = to->z - from->z;

    if (distance != NULL) {
        *distance = sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    }
    if (across != NULL) {
        *across = sqrtf((dx * dx) + (dz * dz));
    }
    return angle_arc_tan2(dz, dx);
}

void npc_stick_against(NJS_VECTOR *speed, Float *stroke, Angle *ang)
{
    *stroke = 1.0F;
    *ang = angle_arc_tan2(speed->z, speed->x) + 0x8000;
}

Bool npc_players_clash(struct task *of, struct task *other)
{
    CHECK_PTR(of, &players[1]);
    CHECK_PTR(other, &players[0]);
    return clash;
}

int knuckles_get_activity(int player)
{
    CHECK_INT(player, 1);
    return activity;
}

Float vector_magnitude(NJS_VECTOR *v)
{
    return sqrtf((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
}

Float vector_unit(NJS_VECTOR *v, NJS_VECTOR *out)
{
    Float size = vector_magnitude(v);

    out->x = size == 0.0F ? 0.0F : v->x / size;
    out->y = size == 0.0F ? 0.0F : v->y / size;
    out->z = size == 0.0F ? 0.0F : v->z / size;
    return size;
}

Float point_distance_squared(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = to->x - from->x, y = to->y - from->y, z = to->z - from->z;

    return (x * x) + (y * y) + (z * z);
}

/* the shots at an aim */
static struct task shot, lockon, shooter_lockon, *let_go, *let_go_hit;
static struct collision_work shot_collision;
static NJS_VECTOR bounce;
static int bounces;

struct task *lockon_of_shot(struct task *of)
{
    CHECK_PTR(of, &shot);
    return shooter_lockon.extra;
}

void lockon_release(struct task *target)
{
    let_go = target;
}

void lockon_release_hit(struct task *target)
{
    let_go_hit = target;
}

void e102_release_shot(struct task *of, NJS_VECTOR *speed)
{
    CHECK_PTR(of, &shot);
    bounce = *speed;
    bounces++;
}

/* have a shot by at hit the task of */
static void hit_by(struct task *of, struct task *at)
{
    shot_collision.kind = COLLISION_ATTACK;
    shot_collision.owner = &shot;
    of->work->collision->hit = &shot_collision;
    of->work->collision->flags |= COLLISION_HIT;
    shooter_lockon.extra = (void *)at;
}

static void finish(struct task *of)
{
    finishes++;
}

/* the players 200 apart along x, the rival at the origin on the ground */
static void set_battle(int kind)
{
    int i;

    for (i = 0; i < 2; i++) {
        players[i].work = &player_works[i];
        players[i].motion = &player_motions[i];
        player_motions[i].record = &player_records_of[i];
        player_works[i].collision = &collisions[i];
        player_works[i].flags = PLAYER_ON_LAND;
        player_work[i] = &player_works[i];
    }
    player_works[0].pos.x = 200.0F;
    pad_action_buttons = ACTION;
    pad_jump_buttons = JUMP;
    battle.kind = kind;
    battle.player = &players[0];
    battle.rival = &players[1];
    battle.finish = finish;
}

/* the start function's task is tasks[0] */
static void begun(struct task *driver)
{
    CHECK_PTR(driver, &tasks[0]);
    rival = driver->extra;
}

static void step(void)
{
    kills = 0;
    voice = 0;
    pad_sticks[1].stroke = -1.0F;
    pad_sticks[1].ang = -1;
    tasks[0].step(&tasks[0]);
}

/* the pad the last step wrote */
static void pad(Uint32 on, Uint32 press, Float stroke, Angle ang)
{
    CHECK_INT(pad_records[1].on, on);
    CHECK_INT(pad_records[1].press, press);
    CHECK_NEAR(pad_sticks[1].stroke, stroke, 0.0001F);
    CHECK_NEAR(pad_sticks[1].ang, ang, 1);
    CHECK_FLOAT(rival->stroke, pad_sticks[1].stroke);
    CHECK_INT(rival->ang, pad_sticks[1].ang);
    CHECK_INT(rival->heading, pad_sticks[1].ang);
    CHECK_INT(rival->on, on);
    CHECK_INT(rival->press, press);
}

/* a step in mode, from a clear timer */
static void in(int mode)
{
    rival->mode = mode;
    rival->timer = 0;
    step();
}

/* put player 0 across along x */
static void far(Float across)
{
    player_works[0].pos.x = across;
}

#endif
