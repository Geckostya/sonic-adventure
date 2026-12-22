/* smoke runs of the game's tasks: a test includes the source whole, then
 * this header, which brings the real task system and heap (system/task.c)
 * and a player in slot 0 standing near the origin. smoke_run makes a task
 * whose step is one of the source's functions, starts it in a mode, and
 * steps and draws every task for some frames, children and all, then
 * destroys them. a run passes when nothing crashes, AddressSanitizer
 * included, and the root task's position stays finite.
 *
 * the host has none of the game's data: every model, motion and table the
 * disc would give is zeros. a function that walks such data faults on its
 * null pointers, so needs_data.txt names it and its case sets fault_zeros,
 * which reads zeros through them. left_out.txt names those zeros don't do
 * for */
#ifndef SMOKE_H
#define SMOKE_H

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "fakes/dreamcast_memory.h"
#include "fakes/fault.h"
#include "fakes/xmtrx.h"
#include "camera/camera.h"
#include "player/player.h"
#include "system/pad.h"
#include "system/task.c"
#include <kamui.h>

/* Kamui's vertex context, which the SDK's render state calls write: one of
 * zeros, and the calls that save and restore its buffers doing nothing */
static KMVERTEXCONTEXT smoke_context;

void njGetkmPointer(void)
{
}

void njSetkmPointer(void)
{
}

void present_run(struct task *task, void (*step)(struct task *task))
{
    step(task);
}

void present_draw(struct task *task, void (*draw)(struct task *task))
{
    if (draw != NULL) {
        draw(task);
    }
}

void present_forget(struct task *task)
{
    (void)task;
}

void collision_free(struct task_work *work)
{
    work->collision = NULL;
}

void event_free(struct task_work *work)
{
    work->event = NULL;
}

static struct collision_work smoke_player_collision;
static Bool smoke_hits; /* each registered record touches the player */

#ifndef SMOKE_OWN_COLLISION
/* collision.c's, without its lists: a record from the heap with its own
 * copy of the shapes, which collision_free forgets */
void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    struct collision_work *record = heap_calloc(1, sizeof *record);
    struct collision_shape *copy = heap_calloc(count, sizeof *copy);

    (void)unused;
    CHECK(record != NULL && copy != NULL);
    memcpy(copy, shapes, sizeof *copy * count);
    record->shapes = copy;
    record->count = count;
    record->kind = kind;
    record->owner = task;
    task->work->collision = record;
}

/* the record touches the player while smoke_hits is set */
void collision_register(struct task_work *work)
{
    if (work->collision == NULL) {
        return;
    }
    work->collision->flags &= ~COLLISION_HIT;
    work->collision->hit = NULL;
    if (smoke_hits) {
        work->collision->flags |= COLLISION_HIT;
        work->collision->hit = &smoke_player_collision;
        work->collision->own_shape = 0;
        work->collision->hit_shape = 0;
    }
}
#endif

#ifndef SMOKE_OWN_WORLD
/* world.c's: a cleared object from the heap */
NJS_OBJECT *world_object_alloc(void)
{
    NJS_OBJECT *object = heap_calloc(1, sizeof *object);

    CHECK(object != NULL);
    object->scl[0] = object->scl[1] = object->scl[2] = 1.0F;
    return object;
}

#ifndef SMOKE_OWN_ADD_WORLD
/* its world object, which copies the model's node */
NJS_OBJECT *object_add_world(NJS_OBJECT *model, struct task *task,
                             Sint32 flags)
{
    NJS_OBJECT *object = world_object_alloc();

    (void)flags;
    object->model = model->model;
    object->pos[0] = task->work->pos.x;
    object->pos[1] = task->work->pos.y;
    object->pos[2] = task->work->pos.z;
    return object;
}
#endif
#endif

#ifndef SMOKE_OWN_PLAYER
struct task *player_get_task(Uint8 player)
{
    return player_tasks[player];
}

struct player *player_get(Uint8 player)
{
    return player_records[player];
}

int player_get_character(Uint8 player)
{
    return player_tasks[player] != NULL ? CHARACTER_SONIC : -1;
}
#endif

#ifndef SMOKE_OWN_CAMERA
static struct camera_state smoke_camera_state;
struct camera_state *const camera_state = &smoke_camera_state;
#endif

static NJS_MATRIX smoke_matrices[16];
static struct task smoke_player_task;
static struct task_work smoke_player_work;
static struct task_motion smoke_player_motion;
static struct player smoke_player;
static struct task_work smoke_camera;
static PDS_PERIPHERAL smoke_pads[PAD_PORTS];

/* a fresh heap and task list, the matrix stack, a camera, and player 0
 * standing 20 ahead of the origin */
static void smoke_boot(void)
{
    /* the graphics chip's registers, the CPU's, the timers', the stage's
     * files and the work area */
    dreamcast_map(0xa05f0000, 0x10000);
    dreamcast_map(0xff000000, 0x10000);
    dreamcast_map(0xffd80000, 0x10000);
    dreamcast_map(0x0cb60000, 0x40000);
    dreamcast_map(0x0cd00000, 0x200000);
    memset(&smoke_context, 0, sizeof smoke_context);
    _nj_current_ctx_ = &smoke_context;
    heap_init();
    task_init();
    njInitMatrix(smoke_matrices, 16, 0);
    memset(&smoke_player_task, 0, sizeof smoke_player_task);
    memset(&smoke_player_work, 0, sizeof smoke_player_work);
    memset(&smoke_player_motion, 0, sizeof smoke_player_motion);
    memset(&smoke_player, 0, sizeof smoke_player);
    memset(&smoke_camera, 0, sizeof smoke_camera);
    smoke_player_task.work = &smoke_player_work;
    smoke_player_task.motion = &smoke_player_motion;
    smoke_player_motion.record = &smoke_player;
    smoke_player_work.pos.x = 20.0F;
    smoke_player_work.flags = PLAYER_ON_LAND;
    memset(&smoke_player_collision, 0, sizeof smoke_player_collision);
    smoke_player_collision.kind = COLLISION_PLAYER;
    smoke_player_collision.owner = &smoke_player_task;
    smoke_player_collision.own_shape = smoke_player_collision.hit_shape = -1;
    smoke_player_work.collision = &smoke_player_collision;
    smoke_hits = FALSE;
    smoke_player.consts.radius = 5.0F;
    smoke_player.consts.height = 10.0F;
    player_tasks[0] = &smoke_player_task;
    player_work[0] = &smoke_player_work;
    player_motion[0] = &smoke_player_motion;
    player_records[0] = &smoke_player;
    memset(smoke_pads, 0, sizeof smoke_pads);
    {
        int port;

        for (port = 0; port < PAD_PORTS; port++) {
            per_info[port] = &smoke_pads[port];
        }
    }
    smoke_camera.pos.y = 20.0F;
    smoke_camera.pos.z = 100.0F;
    camera_work = &smoke_camera;
}

/* what a smoke call passes for a pointer: zeros, room for any record */
static union {
    char bytes[1 << 14];
    double align;
} smoke_zeros;

static void smoke_noop(void)
{
}

/* the records a root task starts with. a function that makes its own when it
 * has none only sets itself up without */
static int smoke_records = TASK_MOTION | TASK_EXTRA;

/* a root task. a motion or an extra often holds a record of the source's own,
 * longer than task_create's, so each gets room for any */
static struct task *smoke_root(void (*step)(struct task *task))
{
    struct task *task = task_create(TASK_WORK | TASK_FORCE, 3, step);

    CHECK(task != NULL);
    if (smoke_records & TASK_MOTION) {
        task->motion = heap_calloc(1, 0x1000);
    }
    if (smoke_records & TASK_EXTRA) {
        task->extra = heap_calloc(1, 0x1000);
    }
    return task;
}

/* each block of the heap still leads to the next and back, so nothing wrote
 * past a block's end */
static void smoke_check_heap(void)
{
    struct heap_block *block = (struct heap_block *)heap_arena;
    struct heap_block *end = (struct heap_block *)(heap_arena + HEAP_SIZE);

    CHECK(block->before == NULL);
    while (block != end) {
        CHECK(block->after > block && block->after <= end);
        CHECK(block->after->before == block);
        block = block->after;
    }
}

/* step and draw every task for frames with the player 20 away, then for
 * frames with every registered record touching the player, then destroy
 * every task */
static void smoke_frames(int frames)
{
    int i;

    for (i = 0; i < 2 * frames; i++) {
        smoke_hits = i >= frames;
        task_step_all();
        task_draw_all();
    }
    smoke_check_heap();
    task_destroy_all();
}

/* a step that does nothing, for a task a call is given */
static void smoke_idle(struct task *task)
{
    (void)task;
}

/* a placed task with every record, a collision of one sphere touching
 * nothing, at the origin: what a smoke call passes for a task or a work */
static struct task *smoke_placed(void (*step)(struct task *task))
{
    static const struct collision_shape sphere = {0};
    struct task *task;
    struct placement *placement;

    task = smoke_root(step);
    placement = heap_calloc(1, sizeof *placement);
    placement->entry = heap_calloc(1, sizeof *placement->entry);
    placement->entry->scl.x = placement->entry->scl.y =
        placement->entry->scl.z = 1.0F;
    placement->task = task;
    task->placement = placement;
    task->work->scl.x = task->work->scl.y = task->work->scl.z = 1.0F;
    collision_init(task, &sphere, COLLISION_OBJECT, 1, 1);
    task->work->collision->shapes->radius = 5.0F;
    task->work->collision->own_shape = task->work->collision->hit_shape = -1;
    return task;
}

/* step as the root task's step, placed and from mode 0: for frames with
 * the player 20 away, then for frames with the player at the task and
 * every registered record touching it, then destroy every task */
static void smoke_run(void (*step)(struct task *task), int frames)
{
    struct task *task;
    int i;

    smoke_boot();
    task = smoke_root(step);
    {
        struct placement *placement = heap_calloc(1, sizeof *placement);

        placement->entry = heap_calloc(1, sizeof *placement->entry);
        placement->entry->scl.x = placement->entry->scl.y =
            placement->entry->scl.z = 1.0F;
        placement->task = task;
        task->placement = placement;
    }
    task->work->scl.x = task->work->scl.y = task->work->scl.z = 1.0F;
    for (i = 0; i < 2 * frames; i++) {
        if (i == frames) {
            smoke_hits = TRUE;
            if (task->work != NULL) {
                smoke_player_work.pos = task->work->pos;
            }
        }
        task_step_all();
        task_draw_all();
        if (task->step == NULL || task->work == NULL) {
            break;
        }
        CHECK(isfinite(task->work->pos.x) && isfinite(task->work->pos.y) &&
              isfinite(task->work->pos.z));
    }
    smoke_check_heap();
    task_destroy_all();
}

#endif
