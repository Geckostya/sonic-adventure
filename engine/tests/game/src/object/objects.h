/* the world an object's test stands it in: tasks with their works and
 * records, two players, and fakes that note what the object draws and
 * registers, and log what it asks of the game. include it after the game's
 * file */
#ifndef TESTS_GAME_OBJECT_OBJECTS_H
#define TESTS_GAME_OBJECT_OBJECTS_H

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "collision/collision.h"
#include "debug/editor.h"
#include "fakes/xmtrx.h"
#include "object/placement.h"
#include "player/player.h"
#include "sound/sound.h"
#include "system/pad.h"
#include "system/task.h"
#include "vmu/vibration.h"

/* what the object asked, in order: each call's name and arguments, then a
 * semicolon */
static char world_log[4096];

__attribute__((format(printf, 1, 2))) static void say(const char *format, ...)
{
    size_t length = strlen(world_log);
    va_list args;

    va_start(args, format);
    vsnprintf(world_log + length, sizeof world_log - length, format, args);
    va_end(args);
}

/* check the log since the last check, whole, and clear it */
#define CHECK_LOG(...)                                                         \
    do {                                                                       \
        char expected_log[1024];                                               \
        snprintf(expected_log, sizeof expected_log, __VA_ARGS__);              \
        CHECK_STR(world_log, expected_log);                                    \
        world_log[0] = 0;                                                      \
    } while (0)

#define CHECK_VEC(v, vx, vy, vz, tolerance)                                    \
    do {                                                                       \
        CHECK_NEAR((v).x, vx, tolerance);                                      \
        CHECK_NEAR((v).y, vy, tolerance);                                      \
        CHECK_NEAR((v).z, vz, tolerance);                                      \
    } while (0)

/* tasks. the object is units[0], and those it makes come after */
#define UNITS 64
static struct unit {
    struct task task;
    union {
        struct task_work work;
        char room[256];
    } body;
    union {
        struct task_motion motion;
        char room[256];
    } motion;
    union {
        struct task_force forces[2];
        char room[128];
    } force;
    union {
        void *pointer;
        char room[64];
    } extra;
    struct collision_work collision;
    struct collision_shape shapes[8];
    Uint16 flags; /* as task_create was asked */
    int level;
} units[UNITS];
static int made = 1;
static Bool no_tasks;
static struct placement *placed_by;

#define SELF (&units[0].task)
#define WORK (&units[0].body.work)
#define MADE(i) (&units[1 + (i)])

static struct unit *unit_of(struct task *task)
{
    return (struct unit *)task;
}

static void unit_init(struct unit *unit)
{
    unit->task.work = &unit->body.work;
    unit->task.motion = &unit->motion.motion;
    unit->task.force = &unit->force;
    unit->task.extra = &unit->extra;
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct unit *unit;

    if (no_tasks) {
        return NULL;
    }
    CHECK(made < UNITS);
    unit = &units[made++];
    unit_init(unit);
    unit->task.step = step;
    unit->flags = flags;
    unit->level = level;
    return &unit->task;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *child = task_create(flags, 0, step);

    if (child != NULL) {
        child->next = parent->child;
        parent->child = child;
        child->parent = parent;
        child->work->pos = parent->work->pos;
        child->work->ang = parent->work->ang;
    }
    return child;
}

void task_step_children(struct task *task)
{
    say("step children;");
}

void task_destroy_children(struct task *task)
{
    say("destroy children;");
    task->child = NULL;
}

void task_kill(struct task *task)
{
    say("kill;");
}

void task_destroy(struct task *task)
{
    say("destroy;");
}

/* the object's place in the stage */
static Bool leaves, editing, used;
static int leave_asks;

Bool placement_try_leave(struct task *task)
{
    leave_asks++;
    return leaves;
}

Bool placement_editing(struct task *task)
{
    return editing;
}

void placement_kill(struct task *task)
{
    say("placement kill;");
}

int placement_used(struct task *task)
{
    return used;
}

void placement_set_used(struct task *task)
{
    say("used;");
}

void placement_keep(struct task *task)
{
    say("keep;");
}

#define PRINTS 32
static int print_columns[PRINTS], prints;

void njPrintC(Int loc, const char *text)
{
    say("print %d %s;", (int)(loc & 0xffff), text);
    print_columns[prints++ % PRINTS] = loc >> 16;
}

/* the last count prints all stand at column */
#define CHECK_COLUMNS(count, column)                                           \
    do {                                                                       \
        int back;                                                              \
        for (back = 1; back <= (count); back++) {                              \
            CHECK_INT(print_columns[(prints - back) % PRINTS], column);        \
        }                                                                      \
    } while (0)

/* collisions */
static int collision_unused = 1; /* what each init passes, and nothing reads */
static size_t collision_place = offsetof(struct task_work, collision);
static struct collision_work toucher; /* what may touch it */
static int registers;
static NJS_POINT3 registered_at;

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    struct unit *unit = unit_of(task);

    CHECK(count <= 8);
    CHECK_INT(unused, collision_unused);
    memcpy(unit->shapes, shapes, count * sizeof *shapes);
    memset(&unit->collision, 0, sizeof unit->collision);
    unit->collision.kind = kind;
    unit->collision.count = count;
    unit->collision.shapes = unit->shapes;
    unit->collision.owner = task;
    *(struct collision_work **)(unit->body.room + collision_place) =
        &unit->collision;
}

void collision_register(struct task_work *work)
{
    registers++;
    registered_at = work->pos;
}

/* players */
static struct unit players[2];
static struct player their_records[2];
static Bool present[2];
static NJS_POINT3 player_before; /* where a player stood a step ago */
static int character;
/* a player's own character, less one, or 0 where it is character */
static int own_character[2];

#define PLAYER(i) (&players[i].body.work)

struct task *player_get_task(Uint8 player)
{
    return present[player] ? &players[player].task : NULL;
}

struct player *player_get(Uint8 player)
{
    return present[player] ? &their_records[player] : NULL;
}

int get_character(void)
{
    return character;
}

int player_get_character(Uint8 player)
{
    return own_character[player] ? own_character[player] - 1 : character;
}

Bool player_get_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    if (!present[player]) {
        return FALSE;
    }
    if (pos != NULL) {
        *pos = steps ? player_before : PLAYER(player)->pos;
    }
    if (ang != NULL) {
        *ang = PLAYER(player)->ang;
    }
    return TRUE;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    say("mode %d %d;", player, mode);
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    say("place %d;", player);
    PLAYER(player)->pos.x = x;
    PLAYER(player)->pos.y = y;
    PLAYER(player)->pos.z = z;
}

void player_clear_speed(struct task_motion *motion, struct player *record)
{
    int player = motion == player_motion[1];

    say("stop %d;", player);
    CHECK(record == NULL || record == &their_records[player]);
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    say("sound %d;", se);
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    say("vibrate %d %d %d %d;", pad, power, freq, time);
}

/* what it draws: a model or an object, where its middle and its axes'
 * points go */
#define DRAWS 64 /* the last place holds the last draw past them */
static struct drawn {
    const void *what;
    NJS_POINT3 at;
    NJS_VECTOR x, y, z;
} drawn[DRAWS];
static int draws;
static Bool out_of_view;

static void note_draw(const void *what)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};
    NJS_VECTOR y = {0.0F, 1.0F, 0.0F};
    NJS_VECTOR z = {0.0F, 0.0F, 1.0F};
    struct drawn *draw;

    draw = &drawn[draws < DRAWS ? draws : DRAWS - 1];
    draws++;
    draw->what = what;
    njCalcPoint(NULL, &zero, &draw->at);
    njCalcVector(NULL, &x, &draw->x);
    njCalcVector(NULL, &y, &draw->y);
    njCalcVector(NULL, &z, &draw->z);
}

void draw_model(NJS_MODEL *model)
{
    note_draw(model);
}

void draw_tree(NJS_OBJECT *object)
{
    note_draw(object);
}

/* each call names bits to keep or bits to add, never both */
#ifndef OWN_DRAW_ATTRS
void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK((and_attr == 0) != (or_attr == 0));
}

void draw_attr_clear(Uint32 and_attr, Uint32 or_attr)
{
    CHECK((and_attr == 0) != (or_attr == 0));
}
#endif

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    return !out_of_view;
}

static NJS_MATRIX stack[24];
#define DEPTH 4 /* the matrix stack's, as each test starts */

static void place(NJS_POINT3 *point, Float x, Float y, Float z)
{
    point->x = x;
    point->y = y;
    point->z = z;
}

/* the value that a step of plus takes to just sum */
__attribute__((unused)) static Float just_before(Float sum, Float plus)
{
    volatile Float value = sum - plus, after;
    int i;

    value = nextafterf(nextafterf(value, -1.0e9F), -1.0e9F);
    for (i = 0; i < 5; i++) {
        after = value + plus;
        if (after == sum) {
            return value;
        }
        value = nextafterf(value, 1.0e9F);
    }
    CHECK(FALSE);
    return 0.0F;
}

/* call first in each case. the object stands at 10, 20, 30 and player 0
 * far off */
static void world_begin(void)
{
    int i;

    njInitMatrix(stack, 24, 0);
    while (_stack_size_ < DEPTH) {
        njPushMatrix(NULL);
    }
    unit_init(&units[0]);
    for (i = 0; i < 2; i++) {
        unit_init(&players[i]);
        player_work[i] = PLAYER(i);
        player_motion[i] = &players[i].motion.motion;
        place(&PLAYER(i)->pos, 5000.0F, 0.0F, 0.0F);
    }
    present[0] = TRUE;
    place(&WORK->pos, 10.0F, 20.0F, 30.0F);
}

/* have player touch the object, which has a collision record */
__attribute__((unused)) static void touch(struct collision_work *collision,
                                          struct task *by)
{
    collision->flags |= COLLISION_HIT;
    collision->hit = &toucher;
    toucher.kind = COLLISION_PLAYER;
    toucher.owner = by;
}

/* the matrix stack is as it began */
#define CHECK_POPPED()                                                         \
    do {                                                                       \
        NJS_MATRIX left;                                                       \
        CHECK_INT(_stack_size_, DEPTH);                                        \
        njGetMatrix(&left);                                                    \
        CHECK_MEM(&left, &_unit_matrix_, sizeof left);                         \
    } while (0)

#endif
