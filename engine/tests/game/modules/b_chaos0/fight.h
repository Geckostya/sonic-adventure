/* the fight a Chaos boss's test stands him in: his task with its work, its
 * motion and his record, player 0, a floor, and fakes that log what he asks.
 * include it after the game's file */
#ifndef TESTS_GAME_B_CHAOS0_FIGHT_H
#define TESTS_GAME_B_CHAOS0_FIGHT_H

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "chaos/chaos.h"
#include "chaos/deform.h"
#include "chaos/effect.h"
#include "chaos/steer.h"
#include "collision/collision.h"
#include "collision/ground.h"
#include "draw/motion.h"
#include "player/player.h"
#include "sound/sound.h"
#include "system/task.h"

/* what he asked, in order, but what he asks each step */
static char fight_log[4096];

__attribute__((format(printf, 1, 2))) static void say(const char *format, ...)
{
    size_t length = strlen(fight_log);
    va_list args;

    va_start(args, format);
    vsnprintf(fight_log + length, sizeof fight_log - length, format, args);
    va_end(args);
}

/* check the log since the last check, whole, and clear it */
#define CHECK_LOG(expected)                                                    \
    do {                                                                       \
        CHECK_STR(fight_log, expected);                                        \
        fight_log[0] = 0;                                                      \
    } while (0)

static struct task boss;
static struct task_work boss_body;
static struct task_motion boss_motion;
static struct chaos chaos;
static struct collision_work boss_collision;
static struct collision_shape boss_shapes[16];
static struct task_work hero; /* player 0 */
static struct chaos_form form;
static Float floor_near, floor_far, floor_edge; /* far past x floor_edge */
static int faced, steered, whirls, probes;
static NJS_VECTOR thrown;
static Bool threw;

int sound_play(int se, int id, int priority, int volume)
{
    (void)id;
    (void)priority;
    (void)volume;
    say("sound %x;", se);
    return 0;
}

/* and one whose boss is another task, OWN_SOUND_AT and its own */
#ifndef OWN_SOUND_AT
int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_FLOAT(x, boss_body.pos.x);
    CHECK_FLOAT(y, boss_body.pos.y);
    CHECK_FLOAT(z, boss_body.pos.z);
    say("sound %x;", se);
    return 0;
}
#endif

/* and one that checks a held sound, OWN_SOUND_AT_FOR and its own */
#ifndef OWN_SOUND_AT_FOR
int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int steps)
{
    (void)se;
    (void)id;
    (void)priority;
    (void)volume;
    (void)x;
    (void)y;
    (void)z;
    (void)steps;
    whirls++;
    return 0;
}
#endif

Float ground_below(Float x, Float y, Float z, struct angles *slope)
{
    (void)y;
    (void)z;
    CHECK(slope != NULL);
    memset(slope, 0, sizeof *slope);
    probes++;
    return x > floor_edge ? floor_far : floor_near;
}

void chaos_face_player(struct task_work *work, void *record)
{
    CHECK_PTR(work, &boss_body);
    CHECK_PTR(record, &chaos);
    faced++;
}

void chaos_steer(struct task_work *work, void *unused, void *record)
{
    CHECK_PTR(work, &boss_body);
    CHECK_PTR(unused, &boss_motion);
    CHECK_PTR(record, &chaos);
    steered++;
}

void chaos_effect_splash(struct task_work *work, int count, Float size,
                         Float height)
{
    CHECK(work != NULL);
    say("splash %d %g %g;", count, size, height);
}

void chaos_effect_flash(NJS_POINT3 *target)
{
    CHECK(target != NULL);
    say("flash;");
}

/* the push, as given: the frame player 0 faces is the world's here */
void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    CHECK_PTR(work, &hero);
    CHECK(vector != NULL);
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    thrown.x = x;
    thrown.y = y;
    thrown.z = z;
    threw = TRUE;
}

void stage_clear(void)
{
    say("clear;");
}

/* a test that kills other tasks too defines OWN_TASK_KILL and its own */
#ifndef OWN_TASK_KILL
void task_kill(struct task *task)
{
    CHECK_PTR(task, &boss);
    say("kill;");
}
#endif

void evalflags_set_all(NJS_OBJECT **objects, Uint32 flags)
{
    for (; *objects != NULL; objects++) {
        (*objects)->evalflags |= flags;
    }
}

void evalflags_clear_all(NJS_OBJECT **objects, Uint32 flags)
{
    for (; *objects != NULL; objects++) {
        (*objects)->evalflags &= ~flags;
    }
}

/* he stands at the world's middle on a flat floor, and player 0 100 along
 * x. call it first in each case */
static void fight_begin(void)
{
    memset(&boss, 0, sizeof boss);
    memset(&boss_body, 0, sizeof boss_body);
    memset(&boss_motion, 0, sizeof boss_motion);
    memset(&chaos, 0, sizeof chaos);
    memset(boss_shapes, 0, sizeof boss_shapes);
    memset(&hero, 0, sizeof hero);
    memset(&form, 0, sizeof form);
    boss.work = &boss_body;
    boss.motion = &boss_motion;
    boss.extra = &chaos;
    boss_collision.shapes = boss_shapes;
    boss_body.collision = &boss_collision;
    chaos_params = &form;
    player_work[0] = &hero;
    hero.pos.x = 100.0F;
    floor_near = floor_far = 0.0F;
    floor_edge = 1e9F;
    motion_flags = 0;
    boss_next_mode = boss_last_mode = boss_return_mode = 0;
    boss_repeats = 0;
    boss_attack_checks = 0;
    chaos_travel = 0.0F;
    faced = steered = whirls = probes = 0;
    threw = FALSE;
    fight_log[0] = 0;
}

#endif
