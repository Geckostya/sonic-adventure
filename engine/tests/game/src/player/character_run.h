/* the runs of src/player/'s characters for their tests, included after
 * player_fakes.h, player_sweep.h and plane_world.h: a character started by
 * its step in a world of a floor and a wall, put in each of its modes from
 * the ground or the air, and stepped under a script of the pad. each run
 * checks what holds of every step, and folds the steps into a fingerprint */
#ifndef CHARACTER_RUN_H
#define CHARACTER_RUN_H

#include <math.h>

#include "modules/b_chaos0/invert.h"

/* the actions without their models: a change of action starts it at frame
 * 0, and each step adds a frame, done each 16th unless a run asks more */
int anim_steps;
int weld_updates;
static int anim_frames = 16; /* an action's */
static Bool anim_driven; /* the character moves its frame itself */

void player_anim_step(struct player_anim *anim)
{
    anim_steps++;
    anim->previous = anim->current;
    anim->flags = 0;
    if (anim->state == PLAYER_ANIM_FREE) {
        return;
    }
    if (anim->action != anim->current) {
        anim->current = anim->action;
        anim->updates = 0;
        anim->frame = anim_driven ? anim->start_frame : 0.0F;
        return;
    }
    if (anim_driven) {
        return;
    }
    anim->updates++;
    anim->frame += 1.0F;
    if (anim->frame >= (Float)anim_frames) {
        anim->frame = 0.0F;
        anim->flags |= PLAYER_ACTION_DONE;
    }
}

void player_update_welds(struct task_work *work, struct task_motion *motion,
                         struct player *record)
{
    (void)work;
    (void)motion;
    (void)record;
    weld_updates++;
}

/* collision.c's, without its lists: the record player_fakes.h keeps, its
 * shapes copied from the character's, at most two */
int collision_inits;

void collision_init(struct task *task, const struct collision_shape *from,
                    Uint8 kind, int unused, Uint8 count)
{
    (void)unused;
    collision_inits++;
    memset(&collision, 0, sizeof collision);
    memset(shapes, 0, sizeof shapes);
    memcpy(shapes, from, sizeof shapes[0] * (count < 8 ? count : 8));
    collision.shapes = shapes;
    collision.count = count < 8 ? count : 8;
    collision.kind = kind;
    collision.owner = task;
    task->work->collision = &collision;
}

/* util.c's, for the parts drawn between two shapes */
void points_blend(NJS_POINT3 *from, NJS_POINT3 *to, NJS_POINT3 *out,
                  Float blend, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        out[i].x = ((1.0F - blend) * from[i].x) + (blend * to[i].x);
        out[i].y = ((1.0F - blend) * from[i].y) + (blend * to[i].y);
        out[i].z = ((1.0F - blend) * from[i].z) + (blend * to[i].z);
    }
}

Float float_wrap(Float value, Float period)
{
    return period == 0.0F ? 0.0F
                          : value - (floorf(value / period) * period);
}

typedef void step_fn(struct task *task);

/* the pad scripts: let go, the stick ahead, jump pressed then held, the
 * action pressed then held, the stick back with jump, and all at once */
#define SCRIPTS 6

static void script_step(int script, int step)
{
    PDS_PERIPHERAL *pad = &pad_records[0];
    Bool first = step == 0 || step == 12;

    memset(pad, 0, sizeof *pad);
    memset(&pad_sticks[0], 0, sizeof pad_sticks[0]);
    switch (script) {
    case 1:
        pad_sticks[0].ang = 0;
        pad_sticks[0].stroke = 1.0F;
        pad->x1 = 127;
        break;
    case 2:
        pad->on = pad_jump_buttons;
        pad->press = first ? pad_jump_buttons : 0;
        break;
    case 3:
        pad->on = pad_action_buttons;
        pad->press = first ? pad_action_buttons : 0;
        break;
    case 4:
        pad_sticks[0].ang = (Angle)0x8000;
        pad_sticks[0].stroke = 0.7F;
        pad->x1 = -90;
        pad->on = pad_jump_buttons;
        pad->press = (step & 7) == 0 ? pad_jump_buttons : 0;
        break;
    case 5:
        pad_sticks[0].ang = 0x3000;
        pad_sticks[0].stroke = 1.0F;
        pad->y1 = 127;
        pad->on = pad_jump_buttons | pad_action_buttons;
        pad->press = (step & 3) == 0 ? pad->on : 0;
        break;
    }
}

static Bool finite_vector(const NJS_VECTOR *v)
{
    return isfinite(v->x) && isfinite(v->y) && isfinite(v->z);
}

/* the actions' motions, which the models' data would give: 30 frames each.
 * an action with none of its own takes this */
static NJS_MOTION action_motion = {NULL, 30, 0, 0};

static void actions_fill(struct player_action *actions, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        if (actions[i].action != NULL && actions[i].action->motion == NULL) {
            actions[i].action->motion = &action_motion;
        }
    }
}

/* the points of the parts a character bends: ears, tails, a skirt. each model
 * bent from takes the same cloud, which spans what the bends tell apart, and
 * each bent takes room of its own, which the sweep folds */
#define CLOUD 14
#define BENT 8

static NJS_POINT3 cloud[CLOUD] = {
    {-3.0F, 0.5F, 0.2F},  {0.0F, 1.0F, -1.0F},  {1.5F, -1.0F, 1.8F},
    {3.0F, -4.0F, 2.5F},  {4.5F, 2.0F, -2.5F},  {6.0F, 0.0F, 0.0F},
    {7.5F, -3.5F, -9.0F}, {8.5F, 1.5F, -8.5F},  {10.0F, -0.5F, 1.7F},
    {12.0F, 4.0F, -4.0F}, {16.0F, -2.0F, 3.0F}, {0.3F, 5.5F, 0.4F},
    {2.0F, -1.2F, 0.6F},  {-1.8F, 0.4F, -1.6F},
};
static NJS_POINT3 bent_points[BENT][CLOUD];
static int bents;

static void bend_from(NJS_MODEL *model)
{
    model->points = cloud;
    model->nbPoint = CLOUD;
}

static void bend_into(NJS_MODEL *model)
{
    CHECK(bents < BENT);
    model->points = bent_points[bents++];
    model->nbPoint = CLOUD;
}

/* the character, started by its step: a floor under it, and a wall 30 ahead
 * along x */
static struct player *character_start(step_fn *step, int character)
{
    static struct task_work camera_at;

    reset();
    memset(bent_points, 0, sizeof bent_points);
    camera_at.ang.x = 0x0400;
    camera_at.ang.y = 0;
    camera_work = &camera_at;
    world_gravity.x = 0.0F;
    world_gravity.y = -1.0F;
    world_gravity.z = 0.0F;
    memset(world_objects, 0, sizeof world_objects[0] * PLANES);
    memset(plane_objects, 0, sizeof plane_objects);
    planes = 0;
    add_plane(0.0F, 1.0F, 0.0F, 0.0F, WORLD_SOLID);
    add_plane(-1.0F, 0.0F, 0.0F, -30.0F, WORLD_SOLID);
    PLAYER_VARS(&work)->player = 0;
    PLAYER_VARS(&work)->character = (Uint8)character;
    work.mode = 0;
    /* a new task: no record yet, which its first step makes */
    work.collision = NULL;
    step(&player_task);
    return motion.record;
}

/* what the character holds, circles or dangles from, which a request would
 * give it: a medium thing it can carry, 3 ahead, with a sphere 2 wide */
static struct task prop_task;
static struct task_work prop_work;
static struct task_motion prop_motion;
static struct collision_work prop_collision;
static struct collision_shape prop_shapes[2]; /* Big reads the second */

static void prop_setup(struct player *record)
{
    memset(&prop_task, 0, sizeof prop_task);
    memset(&prop_work, 0, sizeof prop_work);
    memset(&prop_motion, 0, sizeof prop_motion);
    memset(&prop_collision, 0, sizeof prop_collision);
    memset(prop_shapes, 0, sizeof prop_shapes);
    prop_task.work = &prop_work;
    prop_task.motion = &prop_motion;
    prop_work.collision = &prop_collision;
    prop_work.id = CARRY_KIND_MEDIUM;
    prop_work.flags = CARRY_HOLDABLE;
    prop_work.pos.x = 4.0F;
    prop_work.pos.y = 0.0F;
    prop_work.pos.z = 0.5F;
    prop_collision.shapes = prop_shapes;
    prop_collision.count = 1;
    prop_collision.owner = &prop_task;
    prop_shapes[0].radius = 2.0F;
    prop_shapes[0].size_y = 4.0F;
    prop_shapes[0].center.y = 2.0F;
    record->held = &prop_task;
}

/* run the character in mode for steps under script, from the ground or the
 * air, checking each step: its position and speeds stay finite and its mode
 * one of its own. the fingerprint of the run */
static Uint32 character_run(step_fn *step, int character, int modes, int mode,
                            int script, Bool airborne, int steps)
{
    struct player *record = character_start(step, character);
    Uint32 hash = 2166136261U;
    int i;

    CHECK(record != NULL);
    prop_setup(record);
    work.mode = (Sint8)mode;
    work.pos.x = 1.0F;
    work.pos.y = airborne ? 6.0F : 0.0F;
    work.pos.z = 0.5F;
    work.flags =
        (work.flags & ~PLAYER_ON_GROUND) | (airborne ? 0 : PLAYER_ON_LAND);
    record->speed.x = airborne ? 0.5F : 1.2F;
    record->speed.y = airborne ? 1.0F : 0.0F;
    motion.speed = record->speed;
    for (i = 0; i < steps; i++) {
        script_step(script, i);
        step(&player_task);
        if (!finite_vector(&work.pos) || !finite_vector(&motion.speed) ||
            !finite_vector(&record->speed)) {
            printf("mode %d script %d step %d: not finite\n", mode, script, i);
            CHECK(FALSE);
        }
        if ((Uint8)work.mode >= (Uint8)modes) {
            printf("mode %d script %d step %d: in mode %d\n", mode, script, i,
                   work.mode);
            CHECK(FALSE);
        }
        hash = fold(hash, (Float)work.mode);
        hash = fold(hash, (Float)work.flags);
        hash = fold_vector(hash, &work.pos);
        hash = fold_vector(hash, &record->speed);
        hash = fold(hash, (Float)(Uint16)work.ang.y);
        hash = fold(hash, (Float)record->anim.action);
    }
    return hash;
}

/* started, then stepped standing under a script for steps: the mode it
 * ends in */
static int character_after(step_fn *step, int character, int script,
                           int steps)
{
    struct player *record = character_start(step, character);
    int i;

    prop_setup(record);
    record->held = NULL;
    work.flags |= PLAYER_ON_LAND;
    for (i = 0; i < steps; i++) {
        script_step(script, i);
        step(&player_task);
    }
    return work.mode;
}

/* fingerprint every mode from 1, each from the ground and the air under
 * every script, into out[mode - 1] */
static void character_sweep(step_fn *step, int character, int modes,
                            Uint32 *out)
{
    int mode;

    for (mode = 1; mode < modes; mode++) {
        Uint32 hash = 2166136261U;
        int script;

        for (script = 0; script < SCRIPTS; script++) {
            int air;

            for (air = 0; air < 2; air++) {
                hash ^= character_run(step, character, modes, mode, script, air,
                                      40);
                hash *= 16777619U;
            }
        }
        out[mode - 1] = hash;
    }
}

#endif
