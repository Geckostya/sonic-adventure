/* what the race's things touch: the Chao that finds them, the deal, the
 * scenery. include it after the game's own file. thing() is the first task
 * made, already started */
#ifndef TEST_AL_RACE_THINGS_H
#define TEST_AL_RACE_THINGS_H

#include "src/object/objects.h"
#include "system/task_desc.h"

static struct task *hitter; /* the Chao that touches it, or null */
static int hitter_lane = -1;
static int hears = 1; /* what its racer answers */
static Bool far_away;
static const struct task_desc *desc_of;
static union {
    size_t align;
    char bytes[256];
} records[8];
static int added;

static struct task *thing(int index)
{
    return &units[8 + index].task;
}

/* start a task by its desc, with a dirty record as the game's would be */
static struct task *begin_thing(struct task *task, const struct task_desc *desc,
                                void *arg)
{
    CHECK(desc->size <= sizeof records[0]);
    desc_of = desc;
    task->motion = (void *)&records[added % 8];
    memset(task->motion, 0xa5, desc->size);
    added++;
    task->step = desc->step;
    desc->init(task, arg);
    return task;
}

struct task *scenery_add(const struct task_desc *desc, void *arg)
{
    unit_init(&units[8 + (added % 8)]);
    return begin_thing(thing(added % 8), desc, arg);
}

struct task *task_apply_desc(struct task *task, const struct task_desc *desc,
                             void *arg)
{
    return begin_thing(task, desc, arg);
}

void object_collision_init(struct task *task, const struct collision_list *list,
                           const struct collision_kind *kind)
{
    static struct collision_work works[8];

    task->work->collision = &works[added % 8];
}

struct task *item_hit_chao(struct collision_work *collision)
{
    return hitter;
}

int race_lane_of_task(struct task *task)
{
    return task ? hitter_lane : -1;
}

int item_tell_chao(struct task *task, struct task *other, Sint8 command,
                   Sint8 kind)
{
    if (!task) {
        return 0;
    }
    say("ask %d %d;", command, kind);
    return hears;
}

void sound_play_near(int se, NJS_POINT3 *pos,
                     const struct sound_falloff *falloff)
{
    say("near %d;", se);
}

Bool placement_far_from_camera(struct task *task)
{
    return far_away;
}

#endif
