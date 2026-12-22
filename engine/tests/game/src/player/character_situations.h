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
    SITUATIONS
};

static Uint32 fold_character(Uint32 hash, const struct player *record)
{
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
    if (work.collision != NULL) {
        hash = fold(hash, (Float)shapes[0].levels);
        hash = fold(hash, shapes[0].radius);
        hash = fold_vector(hash, &shapes[0].center);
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

static void situation_begin(enum situation situation, struct player *record)
{
    switch (situation) {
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
                           int i)
{
    switch (situation) {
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
    heard = 0;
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
    situation_begin(situation, record);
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
        situation_step(situation, record, i);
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
        if (situation == SITUATION_ITS_TASKS_STEP) {
            step_made();
            if (player_task.draw != NULL) {
                player_task.draw(&player_task);
            }
        }
        hash = fold_character(hash, record);
    }
    if (situation == SITUATION_ITS_TASKS_STEP) {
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
