/* the second sweep of src/player/'s characters, included after
 * character_run.h: every request put to a character in every mode, then the
 * situations a plain run never meets, each in every mode: hits, events, a
 * wall it pushes, things to throw at, the items it finds, slopes, walls and
 * drops, edit mode, and long waits. each request and each situation folds
 * its runs into a fingerprint of its own, so a change names what it touched.
 * the tasks the character makes step along with it, and its draw runs */
#ifndef CHARACTER_SITUATIONS_H
#define CHARACTER_SITUATIONS_H

#include <signal.h>

#include "event/event.h"

#include "fakes/rounded_math.h"

/* by hand: check.h has used printf before stdio.h could name it anew */
char *getenv(const char *name);
int fflush(void *stream);

/* what it plays and stops, in order */
static Uint32 heard;

int sound_play(int se, int id, int priority, int volume)
{
    heard = (heard * 31U) + (Uint32)((se * 7) + id + priority + volume);
    return 0;
}

void sound_stop(int se)
{
    heard = (heard * 33U) + (Uint32)se;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    heard = (heard * 35U) + (Uint32)((se * 7) + priority + volume + (id != 0));
    heard = fold(fold(fold(heard, x), y), z);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    heard = (heard * 37U) +
            (Uint32)((se * 7) + priority + volume + updates + (id != 0));
    return 0;
}

void sound_play_later(int se)
{
    heard = (heard * 39U) + (Uint32)se;
}

/* the ids are tasks and works, whose addresses change */
void sound_stop_id(int id)
{
    (void)id;
    heard = (heard * 41U) + 1U;
}

/* what it draws and where: each call, the matrix it meets and the turns and
 * places of its object's first nodes */
static Uint32 shown;
static Bool paused;

static void show(int kind)
{
    NJS_MATRIX at;
    int i;

    njGetMatrix(&at);
    shown = (shown * 43U) + (Uint32)kind;
    for (i = 0; i < 16; i++) {
        shown = fold(shown, at[i]);
    }
}

static void show_nodes(const NJS_OBJECT *object, int depth)
{
    int i;

    for (; object != NULL && depth > 0; object = object->sibling, depth--) {
        for (i = 0; i < 3; i++) {
            shown = fold(shown, object->pos[i]);
            shown = fold(shown, (Float)(Uint16)object->ang[i]);
        }
        show_nodes(object->child, depth - 1);
    }
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    shown = fold(fold(fold(fold(shown, x), y), z), radius);
    return TRUE;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    show(1);
    shown = fold(shown, frame);
    if (action != NULL) {
        show_nodes(action->object, 4);
    }
}

void draw_tree(NJS_OBJECT *object)
{
    show(2);
    show_nodes(object, 3);
}

void draw_set_palette(int palette)
{
    shown = (shown * 47U) + (Uint32)palette;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    shown = fold(fold(fold(fold(shown, alpha), red), green), blue);
}

void shadow_draw_below(struct task_work *drawn_work, struct shadow *shadow)
{
    CHECK_PTR(drawn_work, &work);
    CHECK(shadow != NULL);
    show(3);
}

void shadow_update(struct task_work *drawn_work, struct shadow *shadow)
{
    CHECK(drawn_work != NULL);
    CHECK(shadow != NULL);
    show(4);
}

Bool stage_paused(void)
{
    return paused;
}

/* the same draws on every system, from the start in each run */
static Uint32 drawn;

int rand(void)
{
    drawn = (drawn * 1103515245U) + 12345U;
    return (int)((drawn >> 16) & 0x7fff);
}

#define REQUESTS (PLAYER_MODE_DOWN + 1)

enum situation {
    SITUATION_HURT,
    SITUATION_HURT_BEHIND_A_BARRIER,
    SITUATION_HURT_HOLDING,
    SITUATION_INVINCIBLE,
    SITUATION_EVENTS,
    SITUATION_EVENT_PATHS,
    SITUATION_PUSHING,
    SITUATION_HOLDING,
    SITUATION_NEAR_A_TARGET,
    SITUATION_WITH_EVERY_ITEM,
    SITUATION_SUPER,
    SITUATION_STEEP,
    SITUATION_CLINGING,
    SITUATION_NO_FLOOR,
    SITUATION_FAST,
    SITUATION_BACKWARD,
    SITUATION_ON_A_TASK,
    SITUATION_EDITING,
    SITUATION_EDITING_ON_A_BOARD_STAGE,
    SITUATION_PLAYER_1,
    SITUATION_LONG,
    SITUATION_ON_A_PATH,
    SITUATION_DROPPED, /* onto the floor, fast */
    SITUATION_TURNING, /* the stick one way, the other, let go, and again */
    SITUATION_SLOW_TURNING,
    SITUATION_UNDER_A_TASK,
    SITUATION_OVER_A_TASK,
    SITUATION_PUSHING_ASKEW,
    SITUATION_PULLING,
    SITUATION_ON_A_RAMP,
    SITUATION_ON_A_RAMP_FAST,
    SITUATION_HITTING_AN_ENEMY,
    SITUATION_HITTING_AN_ITEM,
    SITUATION_LATE, /* its counts of steps far on */
    SITUATION_ITS_TASKS_STEP, /* the tasks it made, its draw and its end */
    /* a thing at its side and the grab button: small, medium or shaken by
     * script */
    SITUATION_GRABBING,
    SITUATION_GRIPPING, /* the button held, the stick each way */
    SITUATION_THROWING,
    SITUATION_THROWING_AT_A_TARGET,
    SITUATION_THROWING_FAST,
    SITUATION_LOSING_WHAT_IT_HOLDS, /* touching something else */
    SITUATION_HANGING, /* swinging along, at each frame */
    SITUATION_LEANING, /* the stick to each side, and jump let go */
    SITUATION_CRASHING, /* into the wall, faster than any speed of its own */
    SITUATION_CRASHING_INTO_A_TASK,
    SITUATION_BY_A_PANEL, /* a jump panel ready */
    SITUATION_LANDING_STILL, /* with no speed ahead, soft or hard by script */
    SITUATION_LOOKING, /* its look task: at the camera and what events say */
    SITUATION_POSED, /* its models' nodes found */
    SITUATION_LONG_ACTIONS, /* each action 60 frames, its tasks stepping */
    SITUATION_OWN, /* what the character's test puts it through */
    SITUATION_OWN_B,
    SITUATION_OWN_C,
    SITUATIONS
};

/* what the three last put to it before each step, which a character's test
 * defines */
/* the situations that hold a thing from their start */
#define HOLDS_FROM_THE_START(situation)                                        \
    ((situation) == SITUATION_HOLDING || (situation) == SITUATION_GRIPPING ||  \
     (situation) == SITUATION_NEAR_A_TARGET ||                                 \
     (situation) == SITUATION_BY_A_PANEL ||                                    \
     (situation) == SITUATION_LANDING_STILL ||                                 \
     ((situation) >= SITUATION_THROWING &&                                     \
      (situation) <= SITUATION_LOSING_WHAT_IT_HOLDS))

#ifndef OWN_SITUATION_STEP
#define OWN_SITUATION_STEP(which, record, i) ((void)(which))
#endif

/* pose.c's: whether a node is found, and where: a turn and a place that
 * the frame moves */
static Bool pose_found;
static Float pose_frame;

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    if (!pose_found) {
        return FALSE;
    }
    njUnitMatrix(out);
    njTranslate(out, (Float)node * 0.5F, 3.0F + (pose_frame * 0.1F), 1.0F);
    njRotateY(out, (Angle)(pose_frame * 512.0F));
    return TRUE;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame,
                 Uint32 node, NJS_MATRIX *out)
{
    (void)base;
    (void)action;
    pose_frame = frame;
    return pose_get_matrix(node, out);
}

/* the situations that step the tasks it made and draw it */
static Bool tasks_step_in(enum situation situation)
{
    return situation == SITUATION_ITS_TASKS_STEP ||
           situation == SITUATION_LOOKING || situation == SITUATION_POSED ||
           situation == SITUATION_LONG_ACTIONS ||
           (situation >= SITUATION_OWN && situation < SITUATIONS);
}

static const Uint8 prop_kinds[3] = {CARRY_KIND_SMALL, CARRY_KIND_MEDIUM,
                                    CARRY_KIND_SHAKE};

/* the prop at its side, square ahead of it */
static void touch_prop(void)
{
    collision.flags |= COLLISION_HIT | COLLISION_HIT_SIDE;
    collision.hit = &prop_collision;
    hit_normal.x = -1.0F;
    hit_normal.z = 0.0F;
}

static Uint32 fold_character(Uint32 hash, const struct player *record)
{
    int i;

    hash = fold(hash, (Float)work.mode);
    hash = fold(hash, (Float)(work.flags & 0xffff));
    hash = fold(hash, (Float)work.submode);
    hash = fold(hash, (Float)work.timer);
    hash = fold_vector(hash, &work.pos);
    hash = fold_vector(hash, &record->speed);
    hash = fold_vector(hash, &motion.speed);
    hash = fold(hash, (Float)(Uint16)work.ang.x);
    hash = fold(hash, (Float)(Uint16)work.ang.y);
    hash = fold(hash, (Float)(Uint16)work.ang.z);
    hash = fold(hash, (Float)record->anim.action);
    hash = fold(hash, record->anim.frame);
    hash = fold(hash, record->action_speed);
    hash = fold(hash, (Float)record->effects);
    hash = fold(hash, (Float)(record->held != NULL));
    hash = fold(hash, (Float)event.action);
    hash = fold(hash, (Float)made);
    hash = fold(hash, (Float)(heard & 0xffff));
    hash = fold_vector(hash, &prop_work.pos);
    hash = fold_vector(hash, &prop_motion.speed);
    hash = fold(hash, (Float)prop_work.flags);
    hash = fold(hash, (Float)(Uint16)prop_work.ang.y);
    hash = fold(hash, (Float)prop_work.mode);
    hash = fold(hash, (Float)work.id);
    hash = fold(hash, (Float)work.tick);
    hash = fold(hash, (Float)record->jump_steps);
    hash = fold(hash, (Float)record->launch_steps);
    hash = fold(hash, (Float)record->underwater_steps);
    hash = fold(hash, (Float)record->idle_steps);
    hash = fold(hash, (Float)record->upgrades);
    hash = fold(hash, (Float)record->target_count);
    hash = fold(hash, record->path_distance);
    hash = fold(hash, record->level);
    hash = fold_vector(hash, &record->nudge);
    hash = fold_vector(hash, &record->accel);
    hash = fold(hash, (Float)record->anim.state);
    hash = fold(hash, (Float)record->anim.weld_mode);
    hash = fold(hash, (Float)record->anim.current);
    hash = fold(hash, (Float)record->anim.next);
    hash = fold_vector(hash, &motion.accel);
    hash = fold(hash, motion.drive);
    hash = fold(hash, motion.slip);
    hash = fold(hash, (Float)(Uint16)motion.aim.x);
    hash = fold(hash, (Float)(Uint16)motion.aim.y);
    hash = fold(hash, (Float)(Uint16)motion.aim.z);
    for (i = 0; i < 4; i++) {
        hash = fold(hash, (Float)((Uint8 *)&work.vars)[4 + i]);
        hash = fold(hash, (Float)made_levels[i]);
        hash = fold(hash, (Float)made_flags[i]);
    }
    hash = fold(hash, (Float)((Uint8 *)&work.vars)[2]);
    hash = fold(hash, (Float)((Uint8 *)&work.vars)[3]);
    for (i = 0; i < bents; i++) {
        int point;

        for (point = 0; point < CLOUD; point++) {
            hash = fold_vector(hash, &bent_points[i][point]);
        }
    }
    hash ^= shown;
    if (work.collision != NULL) {
        hash = fold(hash, (Float)collision.flags);
        hash = fold(hash, (Float)collision.kind);
        for (i = 0; i < collision.count; i++) {
            hash = fold(hash, (Float)shapes[i].flags);
            hash = fold(hash, (Float)shapes[i].levels);
            hash = fold(hash, (Float)shapes[i].push);
            hash = fold(hash, shapes[i].radius);
            hash = fold(hash, shapes[i].size_y);
            hash = fold_vector(hash, &shapes[i].center);
        }
    }
    return hash;
}

/* set by SWEEP_TRACE in the environment */
static Bool tracing;

static int editing_mode; /* the character's edit mode */

/* where an event turns or sends it */
static void place_event(void)
{
    event.move.pos.x = 0.4F;
    event.move.pos.y = 0.1F;
    event.move.pos.z = -0.3F;
    event.move.ang.y = 0x2345;
}

static struct task_force touched_force; /* what a ramp under it adds */
static struct camera_state trick_camera; /* what a trick off a ramp moves */
struct camera_state *const camera_state = &trick_camera;

static void situation_begin(enum situation situation, struct player *record,
                            int script)
{
    anim_frames = 16;
    anim_driven = FALSE;
    pose_found = situation == SITUATION_POSED ||
                 (situation >= SITUATION_OWN && situation < SITUATIONS);
    switch (situation) {
    case SITUATION_GRABBING:
        prop_work.id = prop_kinds[script % 3];
        break;
    case SITUATION_GRIPPING:
        work.flags |= PLAYER_HOLDING;
        prop_work.id = prop_kinds[(script / 2) % 3];
        break;
    case SITUATION_THROWING_AT_A_TARGET:
        near_tasks[0].work = &touched_work;
        near_tasks[0].distance = 40.0F;
        near_tasks[1].work = &touched_work;
        near_tasks[1].distance = 20.0F;
        /* fall through */
    case SITUATION_THROWING:
    case SITUATION_THROWING_FAST:
    case SITUATION_LOSING_WHAT_IT_HOLDS:
        anim_frames = 60;
        work.flags |= PLAYER_HOLDING;
        prop_work.flags |= CARRY_HELD;
        prop_work.id = CARRY_KIND_SMALL;
        if (situation == SITUATION_THROWING_FAST) {
            record->speed.x = motion.speed.x = 3.0F;
        }
        break;
    case SITUATION_HANGING:
        anim_driven = TRUE;
        on_path(&work, record);
        record->path_distance = script < 3 ? 96.0F : 3.0F;
        record->anim.start_frame = 0.0F;
        record->anim.frame = (Float)(script * 8);
        break;
    case SITUATION_CRASHING:
        work.pos.x = 20.0F;
        record->speed.x = motion.speed.x = script < 3 ? 18.0F : 6.0F;
        break;
    case SITUATION_CRASHING_INTO_A_TASK:
        record->speed.x = motion.speed.x = 5.0F;
        prop_shapes[0].push = PUSH_ALL;
        break;
    case SITUATION_BY_A_PANEL:
        panel_ready = 1;
        if (script >= 4) {
            work.flags |= PLAYER_HOLDING;
        }
        break;
    case SITUATION_LANDING_STILL:
        work.flags &= ~PLAYER_ON_GROUND;
        work.pos.y = 5.0F;
        record->speed.x = motion.speed.x = 0.0F;
        record->speed.y = motion.speed.y = (script & 1) ? -7.0F : -1.0F;
        if (script >= 4) {
            work.flags |= PLAYER_HOLDING;
        }
        break;
    case SITUATION_LOOKING:
        event.look_task = &prop_task;
        event.look_pos.x = 4.0F;
        event.look_pos.y = 6.0F;
        event.look_pos.z = -5.0F;
        event.look_ang.y = 0x700;
        event.look_ang.z = 0x300;
        break;
    case SITUATION_LONG_ACTIONS:
        anim_frames = 60;
        record->upgrades = 0x7fff;
        break;
    case SITUATION_HURT_BEHIND_A_BARRIER:
        record->effects |= PLAYER_BARRIER;
        break;
    case SITUATION_HURT_HOLDING:
    case SITUATION_HOLDING:
        work.flags |= PLAYER_HOLDING;
        prop_work.flags |= CARRY_HELD;
        break;
    case SITUATION_INVINCIBLE:
        record->effects |= PLAYER_INVINCIBLE;
        break;
    case SITUATION_NEAR_A_TARGET:
        near_tasks[0].work = &prop_work;
        near_tasks[0].distance = 40.0F;
        near_tasks[1].work = &touched_work;
        near_tasks[1].distance = 20.0F;
        work.flags |= PLAYER_HOLDING;
        break;
    case SITUATION_SUPER:
        stage_act = STAGE_ACT(STAGE_CHAOS7, 1);
        record->upgrades = -1;
        break;
    case SITUATION_WITH_EVERY_ITEM:
    case SITUATION_LONG:
        record->upgrades = 0x7fff;
        break;
    case SITUATION_STEEP:
        planes = 0;
        add_plane(-0.8F, 0.6F, 0.0F, 0.0F, WORLD_SOLID);
        break;
    case SITUATION_CLINGING:
        planes = 0;
        add_plane(0.6F, 0.8F, 0.0F, 0.0F, WORLD_SOLID | WORLD_CLING);
        break;
    case SITUATION_NO_FLOOR:
        planes = 0;
        add_plane(0.0F, 1.0F, 0.0F, -60.0F, WORLD_SOLID);
        work.pos.y = 0.0F;
        break;
    case SITUATION_FAST:
        record->speed.x = motion.speed.x = 5.5F;
        break;
    case SITUATION_BACKWARD:
        record->speed.x = motion.speed.x = -1.5F;
        record->speed.z = motion.speed.z = 0.4F;
        break;
    case SITUATION_EVENT_PATHS:
        event.paths = (void *)&event;
        break;
    case SITUATION_ON_A_PATH:
        on_path(&work, record);
        break;
    case SITUATION_EDITING:
        stage_act = STAGE_ACT(STAGE_HIGHWAY, 1);
        break;
    case SITUATION_EDITING_ON_A_BOARD_STAGE:
        stage_act = STAGE_ACT(STAGE_ICECAP, 2);
        break;
    case SITUATION_DROPPED:
        work.pos.y = 9.0F;
        work.flags &= ~PLAYER_ON_GROUND;
        record->speed.y = motion.speed.y = -7.0F;
        break;
    case SITUATION_UNDER_A_TASK:
        prop_work.id = CARRY_KIND_SMALL;
        prop_work.pos.y = work.pos.y + 14.0F;
        break;
    case SITUATION_OVER_A_TASK:
        prop_work.id = CARRY_KIND_SMALL;
        prop_work.pos.y = work.pos.y - 9.0F;
        break;
    case SITUATION_ON_A_RAMP_FAST:
        record->speed.x = motion.speed.x = 9.0F;
        /* fall through */
    case SITUATION_ON_A_RAMP:
        memset(&touched_task, 0, sizeof touched_task);
        memset(&touched_force, 0, sizeof touched_force);
        memset(&trick_camera, 0, sizeof trick_camera);
        touched_force.speed.x = 0.3F;
        touched_force.speed.y = 0.1F;
        touched_task.work = &touched_work;
        touched_task.force = &touched_force;
        touched_work.id = RAMP_ID;
        touched_work.ang.z = 0x800;
        touched_work.ang.y = 0x1000;
        break;
    default:
        break;
    }
}

/* what the situation puts to it before each step */
static void situation_step(enum situation situation, struct player *record,
                           int script, int i)
{
    switch (situation) {
    case SITUATION_GRABBING:
        touch_prop();
        hit_normal.z = (script >= 3 && i >= 12) ? 0.9F : 0.0F;
        pad_records[0].press = i % 9 == 2 ? pad_grab_buttons : 0;
        pad_records[0].on |= i >= 20 ? pad_grab_buttons : 0;
        break;
    case SITUATION_GRIPPING:
        touch_prop();
        pad_records[0].on |= pad_grab_buttons;
        pad_sticks[0].stroke = i % 10 == 9 ? 0.0F : 1.0F;
        pad_sticks[0].ang = (Angle)((i / 10) * 0x2800);
        break;
    case SITUATION_THROWING:
    case SITUATION_THROWING_AT_A_TARGET:
    case SITUATION_THROWING_FAST:
        record->weld_point0.x = work.pos.x + 1.0F;
        record->weld_point0.y = 3.0F + ((Float)i * 0.1F);
        record->weld_point1.x = work.pos.x + 1.5F;
        record->weld_point1.y = 2.5F;
        record->weld_point1.z = 0.4F;
        record->weld_axis0.y = 0.8F;
        record->weld_axis0.z = 0.6F;
        touch_prop();
        pad_records[0].press = i == 4 ? pad_grab_buttons : 0;
        break;
    case SITUATION_LOSING_WHAT_IT_HOLDS:
        if (i < 5) {
            touch_prop();
        } else if (i == 5) {
            prop_work.id = CARRY_KIND_MEDIUM;
            collision.flags |= COLLISION_HIT;
            touched_collision.owner = &touched_task;
            touched_collision.shapes = prop_shapes;
            touched_task.work = &touched_work;
            collision.hit = &touched_collision;
        }
        break;
    case SITUATION_HANGING:
        pad_sticks[0].stroke = i % 20 < 14 ? 1.0F : 0.0F;
        pad_sticks[0].ang = ((i / 20) + script) & 1 ? (Angle)0x8000 : 0;
        break;
    case SITUATION_LEANING:
        pad_sticks[0].stroke = i % 13 > 9 ? 0.0F : i < 26 ? 1.0F : 0.4F;
        pad_sticks[0].ang = (i / 13) & 1 ? 0xe000 : 0xa000;
        pad_records[0].release = i % 13 == 12 ? pad_jump_buttons : 0;
        break;
    case SITUATION_CRASHING_INTO_A_TASK:
        touch_prop();
        break;
    case SITUATION_LANDING_STILL:
        pad_sticks[0].stroke = 0.0F;
        break;
    case SITUATION_LOOKING:
        event.look = (Uint8)(i < 12 ? EVENT_LOOK_NONE : (i / 6) % 5);
        event.look_task = i < 30 ? &prop_task : &touched_task;
        if (i < 8 || script >= 3) {
            pad_records[0].on |= PDD_DGT_TZ;
        }
        camera_work->pos.x = 20.0F - (Float)i;
        camera_work->pos.y = 12.0F - ((Float)i * 0.5F);
        camera_work->pos.z = (script & 1) ? 15.0F : -15.0F;
        break;
    case SITUATION_OWN:
    case SITUATION_OWN_B:
    case SITUATION_OWN_C:
        OWN_SITUATION_STEP(situation - SITUATION_OWN, record, i);
        break;
    case SITUATION_HURT:
    case SITUATION_HURT_BEHIND_A_BARRIER:
    case SITUATION_HURT_HOLDING:
    case SITUATION_INVINCIBLE:
        if (i == 1) {
            work.flags |= PLAYER_HURT;
        }
        break;
    case SITUATION_EVENTS:
        if (i % 4 == 0) {
            event.action = (Uint8)((i / 4) % (EVENT_ACTION_TURN_TO + 2));
            place_event();
        }
        break;
    case SITUATION_EVENT_PATHS:
        if (i == 10) {
            event.paths = NULL;
        }
        break;
    case SITUATION_PUSHING:
        collision.flags |= COLLISION_HIT | COLLISION_PUSHED |
                           COLLISION_HIT_SIDE;
        collision.hit = &prop_collision;
        hit_normal.x = -1.0F;
        break;
    case SITUATION_ON_A_TASK:
        work.flags |= COLLISION_ON_TOP;
        break;
    case SITUATION_TURNING:
    case SITUATION_SLOW_TURNING: {
        int turn = (i / (situation == SITUATION_TURNING ? 4 : 9)) % 4;

        pad_sticks[0].stroke = (turn & 1) ? 0.0F : 1.0F;
        pad_sticks[0].ang = turn == 2 ? (Angle)0x8000 : 0;
        pad_records[0].x1 = turn == 0 ? 120 : turn == 2 ? -120 : 0;
        pad_records[0].y1 = turn == 1 ? 120 : turn == 3 ? -120 : 0;
        break;
    }
    case SITUATION_PULLING:
        work.flags |= PLAYER_HOLDING;
        prop_work.flags |= CARRY_HELD;
        record->held = &prop_task;
        /* fall through */
    case SITUATION_PUSHING_ASKEW:
        collision.flags |= COLLISION_HIT | COLLISION_PUSHED |
                           COLLISION_HIT_SIDE;
        collision.hit = &prop_collision;
        hit_normal.x = i < 10 ? -1.0F : i < 20 ? -0.7F : 1.0F;
        hit_normal.z = i < 10 ? 0.0F : i < 20 ? 0.7F : 0.0F;
        break;
    case SITUATION_ON_A_RAMP:
    case SITUATION_ON_A_RAMP_FAST:
        if (i < 6) {
            work.flags |= COLLISION_ON_TOP | PLAYER_ON_TASK;
            record->ground_task = &touched_task;
        }
        break;
    case SITUATION_HITTING_AN_ENEMY:
    case SITUATION_HITTING_AN_ITEM:
        if (i % 5 == 2) {
            collision.flags |= COLLISION_HIT;
            collision.hit = &prop_collision;
            prop_collision.kind = situation == SITUATION_HITTING_AN_ENEMY
                                      ? COLLISION_ENEMY
                                      : COLLISION_ITEM;
        } else {
            collision.flags &= ~COLLISION_HIT;
        }
        break;
    case SITUATION_LATE:
        if (i == 5) {
            record->jump_steps = 200;
            record->idle_steps = 2000;
            work.timer = 1;
        }
        break;
    case SITUATION_EDITING:
    case SITUATION_EDITING_ON_A_BOARD_STAGE:
        edit_mode = i < 4;
        if (i == 6) {
            work.mode = (Sint8)editing_mode;
        }
        if (i >= 6) {
            pad_records[0].press = i == 6 ? PDD_DGT_TA : 0;
            pad_records[0].on =
                situation == SITUATION_EDITING ? PDD_DGT_TB : 0;
        }
        break;
    default:
        break;
    }
    (void)record;
}

/* step the tasks it made, where they still are */
static void step_made(void)
{
    static struct task_motion motions[4];
    int i;

    for (i = 0; i < 4 && i < made; i++) {
        if (made_tasks[i].motion == NULL) {
            memset(&motions[i], 0, sizeof motions[i]);
            made_tasks[i].motion = &motions[i];
        }
        if (made_tasks[i].step != NULL && made_tasks[i].work != NULL) {
            void (*was)(struct task *task) = made_tasks[i].step;

            was(&made_tasks[i]);
            if (made_tasks[i].draw != NULL && made_tasks[i].step == was) {
                made_tasks[i].draw(&made_tasks[i]);
            }
        }
    }
}

/* one run: request, or 0 for none, in situation, or SITUATIONS for none */
static Uint32 situation_run(step_fn *step, int character, int modes, int mode,
                            int request, enum situation situation, int script,
                            Bool airborne, int steps)
{
    struct player *record;
    Uint32 hash = 2166136261U;
    int i;

    edit_mode = 0;
    memset(near_tasks, 0, sizeof near_tasks[0] * 4);
    record = character_start(step, character);
    prop_setup(record);
    memset(&touched_work, 0, sizeof touched_work);
    touched_work.collision = &prop_collision;
    touched_work.pos.x = 9.0F;
    touched_work.pos.y = 2.0F;
    memset(near_rings, 0, sizeof near_rings[0] * 4);
    heard = 0;
    shown = 0;
    paused = FALSE;
    drawn = 1;
    work.mode = (Sint8)mode;
    work.pos.x = 1.0F;
    work.pos.y = airborne ? 6.0F : 0.0F;
    work.pos.z = 0.5F;
    work.flags =
        (work.flags & ~PLAYER_ON_GROUND) | (airborne ? 0 : PLAYER_ON_LAND);
    record->speed.x = airborne ? 0.5F : 1.2F;
    record->speed.y = airborne ? 1.0F : 0.0F;
    motion.speed = record->speed;
    situation_begin(situation, record, script);
    for (i = 0; i < steps; i++) {
        script_step(script, i);
        if (request != 0 && i == 1) {
            work.flags |= PLAYER_REQUEST;
            work.submode = (Sint8)request;
            if (request == PLAYER_MODE_CIRCLE ||
                request == PLAYER_MODE_DANGLE) {
                record->held = &prop_task;
            }
            if (request == PLAYER_MODE_HOLD) {
                PLAYER_VARS(&work)->arg.carry = &prop_task;
            } else if (request == PLAYER_MODE_PATH ||
                       request == PLAYER_MODE_PATH_SPIN ||
                       request == PLAYER_MODE_JOIN_PATH ||
                       request == PLAYER_MODE_PATH_SLIDE ||
                       request == PLAYER_MODE_HANG ||
                       request == PLAYER_MODE_LEDGE) {
                /* no others: some characters count in its place */
                PLAYER_VARS(&work)->arg.path = &straight_path;
            }
        }
        situation_step(situation, record, script, i);
        paused = situation == SITUATION_ITS_TASKS_STEP && i >= 20 && i < 24;
        step(&player_task);
        if (!finite_vector(&work.pos) || !finite_vector(&motion.speed) ||
            !finite_vector(&record->speed) ||
            (Uint8)work.mode >= (Uint8)modes) {
            printf("mode %d request %d situation %d script %d step %d: broke\n",
                   mode, request, (int)situation, script, i);
            printf("pos %g %g %g speed %g %g %g own %g %g %g mode %d\n",
                   work.pos.x, work.pos.y, work.pos.z, motion.speed.x,
                   motion.speed.y, motion.speed.z, record->speed.x,
                   record->speed.y, record->speed.z, (Uint8)work.mode);
            if (tracing) {
                return 0;
            }
            CHECK(FALSE);
        }
        if (tasks_step_in(situation)) {
            step_made();
            if (player_task.draw != NULL) {
                player_task.draw(&player_task);
            }
        }
        hash = fold_character(hash, record);
    }
    if (tasks_step_in(situation)) {
        for (i = 0; i < 4 && i < made; i++) {
            if (made_tasks[i].destructor != NULL) {
                made_tasks[i].destructor(&made_tasks[i]);
            }
        }
        player_task.destructor(&player_task);
        hash = fold(hash, (Float)(heard & 0xffff));
    }
    return hash;
}

/* what a character can't be put through: a test defines it when the game
 * itself reads through NULL there */
#ifndef SWEEP_SKIPS
#define SWEEP_SKIPS(mode, request, situation) FALSE
#endif

/* SWEEP_TRACE set, a run that crashes is named and the next one follows. */
static void *before_run[5];

static void run_crashed(void)
{
    __builtin_longjmp(before_run, 1);
}

#if defined(_WIN64)
/* windows.h's names clash with the game's: only what this needs, by hand.
 * a crash resumes in run_crashed, so the next one can be caught too */
struct crash {
    unsigned int *record; /* its code first */
    char *context; /* the registers, rsp and rip among them */
};

void *AddVectoredExceptionHandler(unsigned int first,
                                  int (*handler)(struct crash *crash));

static int run_caught(struct crash *crash)
{
    unsigned long long *rsp = (void *)(crash->context + 0x98);
    unsigned long long *rip = (void *)(crash->context + 0xf8);

    if (crash->record[0] != 0xc0000005U && crash->record[0] != 0xc0000094U) {
        return 0;
    }
    {
        extern char __ImageBase;

        printf("crash at %llx\n",
               *rip - (unsigned long long)(size_t)&__ImageBase);
    }
    *rsp = (*rsp & ~15ULL) - 8;
    *rip = (unsigned long long)(size_t)run_crashed;
    return -1;
}

static void catch_crashes(void)
{
    AddVectoredExceptionHandler(1, run_caught);
}
#else
static void run_signalled(int number)
{
    (void)number;
    run_crashed();
}

static void catch_crashes(void)
{
    signal(SIGSEGV, run_signalled);
}
#endif

/* a fingerprint for each request, then for each situation */
static void situations_sweep(step_fn *step_given, int character_given, int modes_given,
                             int edit, Uint32 *out_given)
{
    /* a crash's jump back leaves only what's in memory */
    static volatile int at, mode, script;
    static volatile Uint32 hash;
    Uint32 run;
    static step_fn *volatile step;
    static volatile int character, modes;
    static Uint32 *volatile out;

    step = step_given;
    character = character_given;
    modes = modes_given;
    out = out_given;

    editing_mode = edit;
    tracing = getenv("SWEEP_TRACE") != NULL;
    if (tracing) {
        catch_crashes();
    }
    for (at = 1; at < REQUESTS + SITUATIONS; at++) {
        static volatile int request;
        static volatile enum situation situation;
        static volatile Bool lengthy;

        request = at < REQUESTS ? at : 0;
        situation = at < REQUESTS ? SITUATIONS : (enum situation)(at - REQUESTS);
        lengthy = situation == SITUATION_LONG;

        hash = 2166136261U;
        for (mode = 1; mode < modes; mode++) {
            if (SWEEP_SKIPS(mode, request, situation)) {
                continue;
            }
            for (script = 0; script < SCRIPTS; script++) {
                /* a request needs few pads: let go, and all at once */
                if (request != 0 && script != 0 && script != 5) {
                    continue;
                }
                if (tracing) {
                    if (__builtin_setjmp(before_run)) {
                        printf("mode %d request %d situation %d script %d "
                               "crashes\n",
                               mode, at < REQUESTS ? at : 0,
                               at < REQUESTS ? SITUATIONS : at - REQUESTS,
                               script);
                        fflush(NULL);
                        continue;
                    }
                }
                run = situation_run(step, character, modes, mode, request,
                                    situation, script, script & 1,
                                    request ? 12
                                    : lengthy ? 300
                                              : 40);
                if (tracing) {
                    printf("run %d %d %d 0x%08x\n", at, mode, script,
                           (unsigned)run);
                }
                hash ^= run;
                hash *= 16777619U;
            }
        }
        out[at] = hash;
    }
}

/* compare what a sweep gave with its pins, naming each that differs */
static Bool situations_match(const Uint32 *got, const Uint32 *pinned)
{
    Bool same = TRUE;
    int at;

    for (at = 1; at < REQUESTS + SITUATIONS; at++) {
        if (got[at] != pinned[at]) {
            printf("%s %d: 0x%08x, pinned 0x%08x\n",
                   at < REQUESTS ? "request" : "situation",
                   at < REQUESTS ? at : at - REQUESTS, (unsigned)got[at],
                   (unsigned)pinned[at]);
            same = FALSE;
        }
    }
    if (!same) { /* what handoff/pins.py reads */
        printf("entries %d requests %d\n", REQUESTS + SITUATIONS, REQUESTS);
    }
    return same;
}

#endif
