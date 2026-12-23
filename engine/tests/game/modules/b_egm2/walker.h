/* the Egg Walker's fight for the tests of modules/b_egm2: his task, record
 * and shapes, where his parts are, and fakes that log what he asks. include
 * it after the game's file */
#ifndef TESTS_GAME_B_EGM2_WALKER_H
#define TESTS_GAME_B_EGM2_WALKER_H

#include "b_egm2/blast.h"
#include "b_egm2/egg_walker.h"
#include "enemy/enemy.h"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/playing.h"

#define PARTS_IN_ALL 20
static struct egg_walker walker;
static struct collision_shape walker_shapes[PARTS_IN_ALL];
static NJS_POINT3 part_at[PARTS_IN_ALL];
static NJS_MATRIX stack[16];
static int allocated, given_back, blasts;
static struct blast_params blast;
static NJS_POINT3 blast_pos;

/* his actions: 50 frames each, which his own code steps in most */
static NJS_MOTION motion_of_50 = {.nbFrame = 50};
#define ACTIONS 10
static NJS_ACTION shown[ACTIONS];
struct motion_entry egg_walker_actions[ACTIONS];

/* heap_alloc's blocks hold whatever they held */
void *heap_alloc(int size)
{
    static union {
        void *pointer;
        char room[128];
    } blocks[256];
    void *block = &blocks[allocated % 256];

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

#ifndef OWN_PARTS
NJS_POINT3 *egg_walker_part_pos(int part)
{
    CHECK(part >= 0);
    CHECK(part < PARTS_IN_ALL);
    return &part_at[part];
}
#endif

void egg_walker_blast_create(struct blast_params *params)
{
    blast = *params;
    blast_pos = *params->pos;
    blasts++;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 1);
    say("shake %d;", power);
}

void egg_walker_camera_shake(Uint8 power)
{
    say("camera %d;", power);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    whirls += se != 0;
    return 0;
}

void sound_stop(int se)
{
    say("stop %x;", se);
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    return NULL;
}

/* he stands in mode at the middle of his walk, his body 30 up */
static void walker_begin(int mode)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&walker, 0, sizeof walker);
    memset(walker_shapes, 0, sizeof walker_shapes);
    memset(part_at, 0, sizeof part_at);
    allocated = given_back = blasts = freed_motions = 0;
    for (i = 0; i < ACTIONS; i++) {
        shown[i].motion = &motion_of_50;
        egg_walker_actions[i].action = &shown[i];
        egg_walker_actions[i].mode = MOTION_LOOP;
        egg_walker_actions[i].blend = 0.25F;
    }
    boss.extra = &walker;
    boss_collision.shapes = walker_shapes;
    boss_body.mode = boss_next_mode = mode;
    boss_body.pos.x = -440.0F;
    boss_body.pos.y = STAND_Y;
    boss_body.pos.z = WALK_Z_MIDDLE;
    part_at[0] = boss_body.pos;
    part_at[0].y = 30.0F;
    walker.health = 5.0F;
    walker.pace = 0.7F;
    walker.motion.actions = egg_walker_actions;
    hero.pos = boss_body.pos;
    hero.pos.y = 0.0F;
}

#endif
