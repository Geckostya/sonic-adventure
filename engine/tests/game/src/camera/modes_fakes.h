/* the fakes the tests of src/camera/modes.c share. each test includes
 * modes.c whole, then this header, and covers its own part of the file:
 * modes_adjust.c the adjust modes and the mode list, modes_follow.c the
 * steps from SURVEY on, and so on. the camera's own functions, which
 * camera.c defines, are fakes here that trace their calls and hand back
 * what a case sets */
#ifndef ENGINE_TESTS_GAME_SRC_CAMERA_MODES_FAKES_H
#define ENGINE_TESTS_GAME_SRC_CAMERA_MODES_FAKES_H

#include "check.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* ---- the trace ------------------------------------------------------------ */

static char trace[16384];

static void add(const char *format, ...)
{
    size_t used = strlen(trace);
    va_list args;

    if (used + 128 > sizeof trace) {
        return;
    }
    if (used != 0) {
        trace[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(trace + used, sizeof trace - used, format, args);
    va_end(args);
}

static Bool traced(const char *text)
{
    return strstr(trace, text) != NULL;
}

static int count_traced(const char *text)
{
    int count = 0;
    const char *at = trace;

    while ((at = strstr(at, text)) != NULL) {
        count++;
        at += strlen(text);
    }
    return count;
}

/* ---- the game's records --------------------------------------------------- */

struct camera_state camera_state_record;
struct camera_state *const camera_state = &camera_state_record;
struct task_work *camera_work;
struct camera_place camera_place;
Bool camera_player_still;
NJS_VECTOR camera_moved;
NJS_VECTOR world_gravity;
Angle world_gravity_ang_x;
Angle world_gravity_ang_z;
struct task_work *player_work[8];
struct task_motion *player_motion[8];
PDS_PERIPHERAL pad_records[8];
PDS_PERIPHERAL *per_info[PAD_PORTS];

static struct task_work cam;
static struct task_work player;
static struct task_motion motion;
static struct player record;
static PDS_PERIPHERAL pads[PAD_PORTS];
static NJS_POINT3 history[4];
static NJS_MATRIX matrix_stack[16];

/* ---- the angles, as util.c has them --------------------------------------- */

Angle angle_difference(Angle from, Angle to)
{
    Sint16 turn;

    from = (Uint16)from;
    to = (Uint16)to;
    turn = to - from;
    return turn;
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

Float float_approach(Float from, Float to, Float step)
{
    if (from > to) {
        return from - step < to ? to : from - step;
    }
    if (to > from) {
        return from + step > to ? to : from + step;
    }
    return from;
}

/* the nearest point of the line to the point, and the distance to it */
Float njDistanceP2L(NJS_POINT3 *p, NJS_LINE *l, NJS_POINT3 *cp)
{
    Float length = (l->vx * l->vx) + (l->vy * l->vy) + (l->vz * l->vz);
    Float t = 0.0F;
    NJS_VECTOR d;

    if (length != 0.0F) {
        t = (((p->x - l->px) * l->vx) + ((p->y - l->py) * l->vy) +
             ((p->z - l->pz) * l->vz)) /
            length;
    }
    cp->x = l->px + (l->vx * t);
    cp->y = l->py + (l->vy * t);
    cp->z = l->pz + (l->vz * t);
    d.x = p->x - cp->x;
    d.y = p->y - cp->y;
    d.z = p->z - cp->z;
    return sqrtf((d.x * d.x) + (d.y * d.y) + (d.z * d.z));
}

/* ---- camera.c's functions -------------------------------------------------- */

static int adjust_mode;
static int camera_mode;
static Uint32 camera_steps_now;
static Bool adjust_c;
static int camera_type_set = -1;
static int placed_at_angles;
static int placed_from_target;
static int placed_look_at;

void camera_set_adjust(int adjust)
{
    add("adjust:%d", adjust);
    adjust_mode = adjust;
}

int camera_get_adjust(void)
{
    return adjust_mode;
}

int camera_get_mode(void)
{
    return camera_mode;
}

Uint32 camera_get_steps(void)
{
    return camera_steps_now;
}

Bool camera_adjust_is_c(void)
{
    return adjust_c;
}

void camera_set_type(int type)
{
    add("type:%d", type);
    camera_type_set = type;
}

void camera_place_at_angles(struct task_work *work)
{
    add("at_angles");
    placed_at_angles++;
    work->pos = camera_state->pos;
    work->ang.x = camera_state->ang_x;
    work->ang.y = camera_state->ang_y;
    work->ang.z = camera_state->ang_z;
}

/* the camera distance behind the target along z, which is enough to tell
 * where the steps read the work's pos from */
void camera_place_from_target(struct task_work *work)
{
    add("from_target");
    placed_from_target++;
    work->pos.x = camera_state->target.x;
    work->pos.y = camera_state->target.y;
    work->pos.z = camera_state->target.z + camera_state->distance;
    work->ang.x = camera_state->ang_x;
    work->ang.y = camera_state->ang_y;
    work->ang.z = camera_state->ang_z;
}

void camera_place_look_at(struct task_work *work)
{
    add("look_at");
    placed_look_at++;
    work->pos = camera_state->pos;
}

/* push_by moves the pos camera_push_out is handed */
static NJS_VECTOR push_by;

int camera_push_out(NJS_POINT3 *pos)
{
    add("push:%g,%g,%g", pos->x, pos->y, pos->z);
    pos->x += push_by.x;
    pos->y += push_by.y;
    pos->z += push_by.z;
    return 0;
}

#ifdef SA_US
int camera_push_out_swept(NJS_POINT3 *from, NJS_POINT3 *pos)
{
    add("swept:%g,%g,%g>%g,%g,%g", from->x, from->y, from->z, pos->x, pos->y,
        pos->z);
    return 0;
}
#endif

void camera_ease(NJS_POINT3 *from, NJS_POINT3 *pos)
{
    add("ease:%g,%g,%g>%g,%g,%g", from->x, from->y, from->z, pos->x, pos->y,
        pos->z);
}

/* the sweeps' answers, in order: a hit scales the speed by its scale, or
 * turns it to its own vector. a sweep past the queue misses */
static struct {
    Bool hit;
    Float scale;
    Bool turns;
    NJS_VECTOR to;
} sweeps[16];
static int sweeps_queued;
static int sweeps_taken;

static void queue_sweep(Bool hit, Float scale)
{
    sweeps[sweeps_queued].hit = hit;
    sweeps[sweeps_queued].scale = scale;
    sweeps[sweeps_queued].turns = FALSE;
    sweeps_queued++;
}

static void queue_sweep_to(Float x, Float y, Float z)
{
    sweeps[sweeps_queued].hit = TRUE;
    sweeps[sweeps_queued].turns = TRUE;
    sweeps[sweeps_queued].to.x = x;
    sweeps[sweeps_queued].to.y = y;
    sweeps[sweeps_queued].to.z = z;
    sweeps_queued++;
}

Bool camera_sweep_hits(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                       Float radius)
{
    Bool hit = FALSE;

    add("sweep:%g@%g,%g,%g+%g,%g,%g", radius, pos->x, pos->y, pos->z, speed->x,
        speed->y, speed->z);
    CHECK_PTR(ang, NULL);
    if (sweeps_taken < sweeps_queued) {
        hit = sweeps[sweeps_taken].hit;
        if (hit && sweeps[sweeps_taken].turns) {
            *speed = sweeps[sweeps_taken].to;
        } else if (hit) {
            speed->x *= sweeps[sweeps_taken].scale;
            speed->y *= sweeps[sweeps_taken].scale;
            speed->z *= sweeps[sweeps_taken].scale;
        }
    }
    sweeps_taken++;
    return hit;
}

#ifdef SA_US
static int stage_8c04f698;

int us_stage_get_8c04f698(void)
{
    return stage_8c04f698;
}

void camera_switch_mode(int mode)
{
    add("switch:%d", mode);
}

static NJS_POINT3 trail[64];

NJS_POINT3 *camera_trail_back(int steps)
{
    add("back:%d", steps);
    return &trail[steps & 63];
}
#endif

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    add("override:%d:%d", adjust, type);
}

void camera_restore(void)
{
    add("restore");
}

static Bool pad_enabled;

Bool pad_is_enabled(void)
{
    return pad_enabled;
}

int sound_play(int se, int id, int priority, int volume)
{
    add("play:%d:%d:%d:%d", se, id, priority, volume);
    return 0;
}

void sound_stop(int se)
{
    add("stop:%d", se);
}

/* ---- the stage and the players ------------------------------------------- */

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

struct player *player_get(Uint8 n)
{
    CHECK_INT(n, 0);
    return &record;
}

Bool player_get_history(Uint8 n, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    CHECK_INT(n, 0);
    CHECK_PTR(ang, NULL);
    add("history:%d", steps);
    *pos = history[steps & 3];
    return TRUE;
}

/* ---- helpers -------------------------------------------------------------- */

static void setup(void)
{
    njInitMatrix(matrix_stack, 16, 0);
    memset(&camera_state_record, 0, sizeof camera_state_record);
    memset(&cam, 0, sizeof cam);
    memset(&player, 0, sizeof player);
    memset(&motion, 0, sizeof motion);
    memset(&record, 0, sizeof record);
    memset(pads, 0, sizeof pads);
    memset(pad_records, 0, sizeof pad_records);
    memset(history, 0, sizeof history);
    memset(&camera_place, 0, sizeof camera_place);
    memset(&push_by, 0, sizeof push_by);
    memset(&world_gravity, 0, sizeof world_gravity);
    world_gravity_ang_x = 0;
    world_gravity_ang_z = 0;
    camera_work = &cam;
    player_work[0] = &player;
    player_motion[0] = &motion;
    per_info[0] = &pads[0];
    per_info[1] = &pads[1];
    camera_player_still = FALSE;
    memset(&camera_moved, 0, sizeof camera_moved);
    adjust_mode = 0;
    camera_mode = 0;
    camera_steps_now = 0;
    adjust_c = FALSE;
    camera_type_set = -1;
    placed_at_angles = 0;
    placed_from_target = 0;
    placed_look_at = 0;
    sweeps_queued = 0;
    sweeps_taken = 0;
    stage_act = 0;
    pad_enabled = TRUE;
#ifdef SA_US
    stage_8c04f698 = 0;
    memset(trail, 0, sizeof trail);
#endif
    trace[0] = '\0';
}

static void set_pos(NJS_POINT3 *p, Float x, Float y, Float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

#define CHECK_POINT(point, want_x, want_y, want_z)                             \
    do {                                                                       \
        CHECK_NEAR((point).x, (want_x), 0.001);                                \
        CHECK_NEAR((point).y, (want_y), 0.001);                                \
        CHECK_NEAR((point).z, (want_z), 0.001);                                \
    } while (0)

#endif
