/* a set piece of Sky Deck's for the tests of modules/stg06/sky_deck.c: its
 * task, player 0, the camera and the stage, and fakes that log what the
 * piece asks. include it after the game's file */
#ifndef TESTS_GAME_STG06_DECK_H
#define TESTS_GAME_STG06_DECK_H

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

static NJS_MATRIX stack[16];
static struct task_work camera;
static struct task_motion hero_motion;
static struct player hero_state;
static int act, character;
static Bool editing, leaves, collapsed;
static int destroyed, child_runs, lent, allocated, given_back, trees;
static NJS_OBJECT lent_objects[16];
static NJS_OBJECT *last_tree;
static Bool switches[4];

Float float_approach(Float from, Float to, Float step)
{
    if (from < to) {
        return from + step > to ? to : from + step;
    }
    return from - step < to ? to : from - step;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 1, step);

    task->parent = parent;
    return task;
}

void task_step_children(struct task *task)
{
    int i;

    child_runs++;
    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task &&
            children[i].task.step != task_destroy) {
            STEP_CHILD(i);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK(task != NULL);
    say("orphans;");
}

/* the real one runs the destructor and unlinks the task */
void task_destroy(struct task *task)
{
    destroyed++;
    if (task->destructor != NULL) {
        task->destructor(task);
    }
    task->step = task_destroy;
}

/* heap_alloc's blocks hold whatever they held */
void *heap_alloc(int size)
{
    static union {
        void *pointer;
        char room[4096];
    } blocks[16];
    void *block = &blocks[allocated % 16];

    CHECK(size <= (int)sizeof blocks[0]);
    allocated++;
    memset(block, 0xcd, sizeof blocks[0]);
    return block;
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    given_back++;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x600 | act);
}

int get_character(void)
{
    return character;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaves;
}

void placement_kill(struct task *task)
{
    CHECK(task != NULL);
    say("gone;");
}

Bool collapse_reached(Float x, Float y, Float z)
{
    (void)x;
    (void)y;
    (void)z;
    return collapsed;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    Float x = pos->x - hero.pos.x, y = pos->y - hero.pos.y,
          z = pos->z - hero.pos.z;

    return (x * x) + (z * z) < radius * radius && y < radius && y > -radius;
}

NJS_OBJECT *world_object_alloc(void)
{
    CHECK(lent < 16);
    memset(&lent_objects[lent], 0, sizeof lent_objects[0]);
    return &lent_objects[lent++];
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object >= lent_objects);
    CHECK(object < lent_objects + 16);
    say("free;");
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK(task != NULL);
    CHECK(object != NULL);
    say("add %x;", flags);
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK(task != NULL);
    CHECK(object != NULL);
    say("remove;");
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return (x * x) + (y * y) + (z * z);
}

void switch_set(Uint32 id, Bool on)
{
    CHECK(id < 4);
    switches[id] = on;
    say("switch %d %d;", (int)id, on);
}

Bool switch_is_on(Uint32 id)
{
    CHECK(id < 4);
    return switches[id];
}

void player_fall(Uint8 player)
{
    CHECK_INT(player, 0);
    say("fall;");
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    last_tree = object;
    trees++;
}

/* the first act, Sonic at 100 along x and no piece yet */
static void deck_begin(void)
{
    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&camera, 0, sizeof camera);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&hero_state, 0, sizeof hero_state);
    memset(switches, 0, sizeof switches);
    camera_work = &camera;
    player_motion[0] = &hero_motion;
    player_work[1] = NULL;
    act = 0;
    character = CHARACTER_SONIC;
    editing = leaves = collapsed = FALSE;
    destroyed = child_runs = lent = allocated = given_back = trees = 0;
    last_tree = NULL;
    frame_step = 0;
    world_land_blocks = FIRST_BLOCK;
}

/* a placed piece whose step is start, at x, y, z */
static struct task *place(void (*start)(struct task *task), Float x, Float y,
                          Float z)
{
    struct task *task = task_create(TASK_WORK, 1, start);

    task->work->pos.x = x;
    task->work->pos.y = y;
    task->work->pos.z = z;
    task->work->scl.x = 1.0F;
    return task;
}

#endif
