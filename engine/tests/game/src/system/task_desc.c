/* tasks made from descriptors, src/system/task_desc.c: the flags and level
 * each create passes on, the record's allocation and its size's edges, a
 * failed allocation killing the task, and the init call's order */
#include "check.h"

#include <string.h>

#include "system/task_desc.c"

/* ---- collaborators ------------------------------------------------------ */

static struct task made;
static Bool create_fails;
static Uint16 created_flags;
static int created_level;
static void (*created_step)(struct task *task);
static struct task *created_parent;
static int creates;

static char heap[256];
static Bool heap_fails;
static int heap_size = -1;
static int heap_calls;

static struct task *killed_task;
static int kills;

static struct task *init_task;
static void *init_arg;
static int inits;
/* the task's callbacks as init found them */
static void (*step_at_init)(struct task *task);

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    creates++;
    created_flags = flags;
    created_level = level;
    created_step = step;
    if (create_fails) {
        return NULL;
    }
    made.step = step;
    return &made;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    created_parent = parent;
    return task_create(flags, -1, step);
}

void *heap_alloc(int size)
{
    heap_calls++;
    heap_size = size;
    return heap_fails ? NULL : heap;
}

void task_kill(struct task *task)
{
    kills++;
    killed_task = task;
}

static void init(struct task *task, void *arg)
{
    inits++;
    init_task = task;
    init_arg = arg;
    step_at_init = task->step;
}

static void step_one(struct task *task)
{
    (void)task;
}

static void step_two(struct task *task)
{
    (void)task;
}

static void draw(struct task *task)
{
    (void)task;
}

static void destructor(struct task *task)
{
    (void)task;
}

static struct task_desc desc = {24, TASK_WORK | TASK_MOTION | TASK_FORCE, init,
                                step_one, draw, destructor};

/* ---- task_create_desc --------------------------------------------------- */

TEST(create_drops_motion_and_passes_level_and_step)
{
    int arg;

    CHECK_PTR(task_create_desc(4, &desc, &arg), &made);
    CHECK_INT(created_flags, TASK_WORK | TASK_FORCE);
    CHECK_INT(created_level, 4);
    CHECK(created_step == step_one);
}

TEST(create_allocates_the_record_into_motion)
{
    int arg;

    task_create_desc(1, &desc, &arg);
    CHECK_INT(heap_calls, 1);
    CHECK_INT(heap_size, 24);
    CHECK_PTR(made.motion, heap);
    CHECK(made.step == step_one);
    CHECK(made.draw == draw);
    CHECK(made.destructor == destructor);
}

TEST(create_calls_init_last_with_its_arg)
{
    int arg;

    made.step = step_two;
    task_create_desc(1, &desc, &arg);
    CHECK_INT(inits, 1);
    CHECK_PTR(init_task, &made);
    CHECK_PTR(init_arg, &arg);
    CHECK(step_at_init == step_one);
}

TEST(create_that_fails_applies_nothing)
{
    create_fails = TRUE;
    CHECK_PTR(task_create_desc(1, &desc, NULL), NULL);
    CHECK_INT(heap_calls, 0);
    CHECK_INT(inits, 0);
    CHECK_INT(kills, 0);
}

TEST(create_child_passes_the_parent)
{
    struct task parent;

    CHECK_PTR(task_create_desc_child(&parent, &desc, NULL), &made);
    CHECK_PTR(created_parent, &parent);
    CHECK_INT(created_flags, TASK_WORK | TASK_FORCE);
    CHECK(created_step == step_one);
    CHECK_PTR(made.motion, heap);
    CHECK_INT(inits, 1);
    CHECK_PTR(init_arg, NULL);
}

TEST(create_child_that_fails_applies_nothing)
{
    struct task parent;

    create_fails = TRUE;
    CHECK_PTR(task_create_desc_child(&parent, &desc, NULL), NULL);
    CHECK_INT(heap_calls, 0);
    CHECK_INT(inits, 0);
}

TEST(create_with_only_motion_asks_no_records)
{
    struct task_desc only = {0, TASK_MOTION, NULL, step_one, NULL, NULL};

    task_create_desc(0, &only, NULL);
    CHECK_INT(created_flags, 0);
}

/* ---- task_apply_desc ---------------------------------------------------- */

TEST(apply_size_0_keeps_motion)
{
    struct task_desc none = desc;
    struct task_motion motion;

    none.size = 0;
    made.motion = &motion;
    CHECK_PTR(task_apply_desc(&made, &none, NULL), &made);
    CHECK_INT(heap_calls, 0);
    CHECK_PTR(made.motion, &motion);
    CHECK_INT(inits, 1);
}

TEST(apply_size_1_allocates)
{
    struct task_desc tiny = desc;

    tiny.size = 1;
    task_apply_desc(&made, &tiny, NULL);
    CHECK_INT(heap_size, 1);
}

TEST(apply_replaces_motion_unfreed)
{
    struct task_motion motion;

    made.motion = &motion;
    task_apply_desc(&made, &desc, NULL);
    CHECK_PTR(made.motion, heap);
}

TEST(apply_size_over_int_passes_on_negative)
{
    /* a size of 2^31 or more tests above 0 as a Uint32, and heap_alloc
     * takes it as a negative int */
    struct task_desc huge = desc;

    huge.size = 0x80000000U;
    task_apply_desc(&made, &huge, NULL);
    CHECK_INT(heap_calls, 1);
    CHECK_INT(heap_size, -2147483647 - 1);
    huge.size = 0xffffffffU;
    task_apply_desc(&made, &huge, NULL);
    CHECK_INT(heap_size, -1);
}

TEST(apply_with_no_record_kills_the_task)
{
    struct task_motion motion;

    heap_fails = TRUE;
    made.motion = &motion;
    made.step = step_two;
    made.draw = NULL;
    CHECK_PTR(task_apply_desc(&made, &desc, NULL), NULL);
    CHECK_INT(kills, 1);
    CHECK_PTR(killed_task, &made);
    /* the task is left as it was, for task_kill's destroy */
    CHECK_PTR(made.motion, &motion);
    CHECK(made.step == step_two);
    CHECK(made.draw == NULL);
    CHECK_INT(inits, 0);
}

TEST(create_with_no_record_returns_null)
{
    heap_fails = TRUE;
    CHECK_PTR(task_create_desc(1, &desc, NULL), NULL);
    CHECK_INT(creates, 1);
    CHECK_INT(kills, 1);
}

TEST(apply_without_init)
{
    struct task_desc plain = desc;

    plain.init = NULL;
    CHECK_PTR(task_apply_desc(&made, &plain, NULL), &made);
    CHECK(made.step == step_one);
    CHECK_INT(inits, 0);
}

TEST(apply_sets_null_callbacks)
{
    struct task_desc empty = {0, 0, NULL, NULL, NULL, NULL};

    made.step = step_two;
    made.draw = draw;
    made.destructor = destructor;
    task_apply_desc(&made, &empty, NULL);
    CHECK(made.step == NULL);
    CHECK(made.draw == NULL);
    CHECK(made.destructor == NULL);
}
