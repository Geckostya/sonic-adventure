/* what the sky chase's foes ask of the stage, faked and logged. include it
 * after the game's file */
#ifndef TESTS_GAME_SHOOTING_FOES_H
#define TESTS_GAME_SHOOTING_FOES_H

#include "enemy/enemy.h"
#include "shooting/shooting.h"
#include "src/object/objects.h"

static Bool event; /* one plays */
static Float shown; /* the frame of the last action drawn */
static struct task_work *scorer; /* the last to score */
static NJS_POINT3 burst; /* where the last bomb went off */

Bool shooting_event_playing(void)
{
    return event;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    say("record;");
    return NULL;
}

void enemy_end(struct task *task, struct task_work *work,
               struct lockon_target *record)
{
    CHECK_PTR(work, task->work);
    CHECK_PTR(record, task->motion);
    say("end;");
}

void lock_release(struct task *task)
{
    say("let go;");
}

void shooting_score_hit(int points, struct task_work *work)
{
    scorer = work;
    say("score %d;", points);
}

void shooting_count_hit(void)
{
    say("count;");
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    burst = *pos;
    say("bomb %g;", scale);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    shown = frame;
    note_draw(action);
}

/* start the foe, and check what it asks as it starts */
static void foe_begin(void (*step)(struct task *task), int kind, int shapes)
{
    world_begin();
    memset(&WORK->vars, 0xa5, sizeof WORK->vars);
    WORK->mode = WORK->flags = 0;
    world_log[0] = 0;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    shooting_stage_mode = SHOOTING_FLY;
    SELF->step = step;
    SELF->step(SELF);
    CHECK(strncmp(world_log, "record;", 7) == 0);
    world_log[0] = 0;
    CHECK_INT(WORK->collision->kind, kind);
    CHECK_INT(WORK->collision->count, shapes);
    draws = registers = 0;
}

static void foe_step(int count)
{
    while (count--) {
        SELF->step(SELF);
    }
}

/* an event stops it where it is */
#define CHECK_HELD()                                                           \
    do {                                                                       \
        int drawn_before = draws, registered = registers;                      \
        event = TRUE;                                                          \
        foe_step(3);                                                           \
        CHECK_INT(draws, drawn_before);                                        \
        CHECK_INT(registers, registered);                                      \
        CHECK_LOG("%s", "");                                                   \
        event = FALSE;                                                         \
    } while (0)

#endif
