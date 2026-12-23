/* the tasks a boss makes, each with a work, a record and shapes, and the
 * heap their records come from. define OWN_TASK_KILL before fight.h, and
 * include this after it */
#ifndef TESTS_GAME_B_CHAOS0_CHILDREN_H
#define TESTS_GAME_B_CHAOS0_CHILDREN_H

#include <string.h>

#include "collision/collision.h"
#include "system/task.h"

#define CHILDREN 256
/* a test whose tasks have no work defines 0 */
#ifndef CHILD_FLAGS
#define CHILD_FLAGS TASK_WORK
#endif
/* a test whose tasks have more shapes defines its own */
#ifndef CHILD_SHAPES
#define CHILD_SHAPES 8
#endif
static struct child {
    struct task task;
    union {
        struct task_work work;
        char room[256];
    } body;
    struct task_motion motion;
    union {
        void *pointer;
        char room[512];
    } record;
    struct collision_work collision;
    struct collision_shape shapes[CHILD_SHAPES];
} children[CHILDREN];
static int made, records, killed, registered;
static Bool no_tasks, no_memory;

#define CHILD(i) (&children[i].body.work)
#define STEP_CHILD(i) children[i].task.step(&children[i].task)

static void children_begin(void)
{
    memset(children, 0, sizeof children);
    made = records = killed = registered = 0;
    no_tasks = no_memory = FALSE;
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct child *child;

    CHECK_INT(flags & TASK_WORK, CHILD_FLAGS);
    CHECK(level >= 0);
    if (no_tasks) {
        return NULL;
    }
    CHECK(made < CHILDREN);
    child = &children[made++];
    child->task.work = &child->body.work;
    child->task.motion = &child->motion;
    child->task.step = step;
    return &child->task;
}

/* a test whose records are larger defines OWN_HEAP_CALLOC and its own */
#ifndef OWN_HEAP_CALLOC
void *heap_calloc(int count, int size)
{
    if (no_memory) {
        return NULL;
    }
    CHECK(records < CHILDREN);
    CHECK(count * size <= (int)sizeof children[0].record);
    return &children[records++].record;
}
#endif

/* a test whose tasks keep their records from heap_alloc defines
 * CHILD_HEAP_ALLOC. a record's bytes are junk until the game sets them */
#ifdef CHILD_HEAP_ALLOC
void *heap_alloc(int size)
{
    void *record;

    if (no_memory) {
        return NULL;
    }
    CHECK(records < CHILDREN);
    CHECK(size <= (int)sizeof children[0].record);
    record = &children[records++].record;
    memset(record, 0x55, (size_t)size);
    return record;
}
#endif

void task_kill(struct task *task)
{
    CHECK((struct child *)task >= children);
    CHECK((struct child *)task < children + CHILDREN);
    killed++;
    task->step = task_destroy;
}

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    struct child *child = (struct child *)task;

    (void)unused;
    CHECK(count <= CHILD_SHAPES);
    memcpy(child->shapes, shapes, count * sizeof *shapes);
    child->collision.kind = kind;
    child->collision.count = count;
    child->collision.shapes = child->shapes;
    child->body.work.collision = &child->collision;
}

void collision_register(struct task_work *work)
{
    CHECK(work != NULL);
    registered++;
}

#endif
