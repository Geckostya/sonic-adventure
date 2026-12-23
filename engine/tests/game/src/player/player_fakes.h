/* the stand-ins and the player of src/player/player.c's tests, which
 * include it after player.c: a heap that never reuses a block, tasks made in
 * a ring of four, the story's flags, the util helpers the host lacks, a hit
 * normal and a panel and stage the test sets, and one player on a task of
 * its own, made by player_init */
#ifndef PLAYER_FAKES_H
#define PLAYER_FAKES_H

#include <math.h>
#include <string.h>

#include "../../fakes/xmtrx.h"

/* ---- the heap, the tasks and the story ------------------------------------- */

static char arena[1 << 18];
static int arena_used;
static void *freed[16];
static int frees;

void *heap_calloc(int count, int size)
{
    void *block = &arena[arena_used];

    arena_used += ((count * size) + 15) & ~15;
    CHECK(arena_used <= (int)sizeof arena);
    memset(block, 0, count * size);
    return block;
}

void heap_free(void *block)
{
    CHECK(block != NULL);
    freed[frees++ & 15] = block;
}

static Bool was_freed(void *block)
{
    int i;

    for (i = 0; i < frees && i < 16; i++) {
        if (freed[i] == block) {
            return TRUE;
        }
    }
    return FALSE;
}

static struct task made_tasks[4];
static struct task_work made_works[4];
static char made_extra[4][64];
static int made;
static void (*made_steps[4])(struct task *task);
static Uint16 made_flags[4];
static int made_levels[4];
static Bool tasks_refused;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    if (tasks_refused) {
        return NULL;
    }
    task = &made_tasks[made & 3];
    memset(task, 0, sizeof *task);
    task->work = &made_works[made & 3];
    memset(task->work, 0, sizeof *task->work);
    task->extra = made_extra[made & 3];
    memset(task->extra, 0, sizeof made_extra[0]);
    task->step = step;
    made_steps[made & 3] = step;
    made_flags[made & 3] = flags;
    made_levels[made & 3] = level;
    made++;
    return task;
}

static Bool story_flags[1024];

Bool event_flag_check(int flag)
{
    CHECK(flag >= 0 && flag < 1024);
    return story_flags[flag];
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 difference;

    from = (Uint16)from;
    to = (Uint16)to;
    difference = to - from;
    if (difference <= step && difference >= -step) {
        return to;
    }
    if (difference & 0x8000) {
        to = from - step;
    } else {
        to = from + step;
    }
    return (Uint16)to;
}

Angle angle_distance(Angle from, Angle to)
{
    Uint16 distance;

    from = (Uint16)from;
    to = (Uint16)to;
    distance = to - from;
    if ((Sint16)distance < 0) {
        distance = -distance;
    }
    return distance;
}

#undef angle_difference
Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)((Uint16)to - (Uint16)from);
}

/* to, moved by whole turns to the side of from its short turn goes */
Angle angle_unwrap(Angle from, Angle to)
{
    Angle turn = angle_difference(from, to);

    if (turn == 0) {
        return from;
    }
    while (turn > 0 && from > to) {
        to += 0x10000;
    }
    while (turn < 0 && from < to) {
        to -= 0x10000;
    }
    return to;
}

/* the angles about y and z dir points at, less those from does */
void vector_get_angles(const NJS_VECTOR *dir, const NJS_VECTOR *from,
                       Angle angles[3])
{
    Float across = sqrtf((dir->x * dir->x) + (dir->z * dir->z));

    angles[1] = (int)(atan2f(dir->x, -dir->z) * ANGLE_PER_RADIAN);
    angles[2] = (int)(atan2f(-dir->y, across) * ANGLE_PER_RADIAN);
    if (from != NULL) {
        across = sqrtf((from->x * from->x) + (from->z * from->z));
        angles[1] -= (int)(atan2f(from->x, -from->z) * ANGLE_PER_RADIAN);
        angles[2] -= (int)(atan2f(-from->y, across) * ANGLE_PER_RADIAN);
    }
}

Bool matrix_push_unit(void)
{
    if (!njPushMatrix(NULL)) {
        return FALSE;
    }
    njUnitMatrix(NULL);
    return TRUE;
}

/* the line where two planes meet, through the point of it nearest the first
 * plane's point, and 0. parallel planes give the distance between them and a
 * line of zeros, as the library's do: left unset, it once gave a player's
 * slide on a flat floor whatever the stack held */
Float njDistancePL2PL(NJS_PLANE *pl1, NJS_PLANE *pl2, NJS_LINE *l)
{
    NJS_VECTOR d, u;
    Float s;

    d.x = pl1->vy * pl2->vz - pl1->vz * pl2->vy;
    d.y = pl1->vz * pl2->vx - pl1->vx * pl2->vz;
    d.z = pl1->vx * pl2->vy - pl1->vy * pl2->vx;
    if (d.x == 0.0F && d.y == 0.0F && d.z == 0.0F) {
        memset(l, 0, sizeof *l);
        return fabsf((pl2->vx * (pl1->px - pl2->px)) +
                     (pl2->vy * (pl1->py - pl2->py)) +
                     (pl2->vz * (pl1->pz - pl2->pz)));
    }
    u.x = d.y * pl1->vz - d.z * pl1->vy;
    u.y = d.z * pl1->vx - d.x * pl1->vz;
    u.z = d.x * pl1->vy - d.y * pl1->vx;
    s = (pl2->vx * (pl2->px - pl1->px) + pl2->vy * (pl2->py - pl1->py) +
         pl2->vz * (pl2->pz - pl1->pz)) /
        (pl2->vx * u.x + pl2->vy * u.y + pl2->vz * u.z);
    l->px = pl1->px + s * u.x;
    l->py = pl1->py + s * u.y;
    l->pz = pl1->pz + s * u.z;
    l->vx = d.x;
    l->vy = d.y;
    l->vz = d.z;
    return 0.0F;
}

/* a turn by ang about the unit axis v, acting on a point ahead of what the
 * matrix held, right-handed as the fakes' njRotateX to Z turn */
void njRotate(NJS_MATRIX *m, NJS_VECTOR *v, Angle ang)
{
    NJS_MATRIX by;
    Float s = njSin(ang);
    Float c = njCos(ang);
    Float t = 1.0F - c;
    Float x = v->x;
    Float y = v->y;
    Float z = v->z;

    memset(by, 0, sizeof by);
    /* column j holds where the j-th axis goes */
    by[0] = (t * x * x) + c;
    by[1] = (t * x * y) + (s * z);
    by[2] = (t * x * z) - (s * y);
    by[4] = (t * x * y) - (s * z);
    by[5] = (t * y * y) + c;
    by[6] = (t * y * z) + (s * x);
    by[8] = (t * x * z) + (s * y);
    by[9] = (t * y * z) - (s * x);
    by[10] = (t * z * z) + c;
    by[15] = 1.0F;
    njMultiMatrix(m, &by);
}

int vector_angle(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *normal)
{
    NJS_VECTOR cross;
    int angle;

    angle = (int)(acosf(njInnerProduct(v1, v2)) * ANGLE_PER_RADIAN);
    njOuterProduct(v1, v2, &cross);
    if (normal != NULL && njInnerProduct(normal, &cross) < 0.0F) {
        angle = 0x10000 - angle;
    }
    return angle;
}

/* the hit's normal each collision_get_hit_normal gives, or none */
static NJS_VECTOR hit_normal;
static Bool hit_normal_found;

Sint8 collision_get_hit_normal(struct task_work *work, NJS_VECTOR *normal)
{
    (void)work;
    *normal = hit_normal;
    return hit_normal_found;
}

static int panel_ready;

int panel_jump_ready_or_idle(struct task_work *work)
{
    (void)work;
    return panel_ready;
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

/* ---- a player --------------------------------------------------------------- */

static NJS_MATRIX matrix_stack[16];
static struct task player_task;
static struct task_work work;
static struct task_motion motion;
static struct collision_work collision;
static struct collision_shape shapes[8];
static struct event_work event;

static void reset(void)
{
    njInitMatrix(matrix_stack, 16, 0);
    memset(arena, 0, sizeof arena);
    arena_used = 0;
    frees = 0;
    made = 0;
    tasks_refused = FALSE;
    memset(made_steps, 0, sizeof made_steps);
    memset(story_flags, 0, sizeof story_flags);
    memset(&player_task, 0, sizeof player_task);
    memset(&work, 0, sizeof work);
    memset(&motion, 0, sizeof motion);
    memset(&collision, 0, sizeof collision);
    memset(shapes, 0, sizeof shapes);
    memset(&event, 0, sizeof event);
    memset(pad_records, 0, sizeof pad_records);
    memset(pad_sticks, 0, sizeof pad_sticks);
    memset(player_history_index, 0, sizeof player_history_index);
    memset(player_history_pos, 0, sizeof player_history_pos);
    memset(player_history_ang, 0, sizeof player_history_ang);
    pad_debug_buttons = 0x100;
    pad_action_buttons = 0x4;
    pad_jump_buttons = 0x2;
    pad_grab_buttons = 0x200;
    debug_unlocked = FALSE;
    hit_normal_found = TRUE;
    hit_normal.x = hit_normal.y = hit_normal.z = 0.0F;
    panel_ready = 0;
    stage_act = 0;
    player_clear_slots();
    player_task.work = &work;
    player_task.motion = &motion;
    work.collision = &collision;
    work.event = &event;
    collision.shapes = shapes;
    collision.owner = &player_task;
}

/* the player in slot as character, made by player_init */
static struct player *start(int slot, int character)
{
    PLAYER_VARS(&work)->player = (Uint8)slot;
    PLAYER_VARS(&work)->character = (Uint8)character;
    player_init(slot, &player_task);
    return motion.record;
}

#endif
