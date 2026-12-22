/* Chaos 4 in his swamp: Chaos 0's fight.h with his own record, and what his
 * modes ask of the swamp. include it after the game's file */
#ifndef TESTS_GAME_B_CHAOS4_CHAOS4_H
#define TESTS_GAME_B_CHAOS4_CHAOS4_H

#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "b_chaos4/boss.h"
#include "b_chaos4/column.h"
#include "b_chaos4/swamp.h"

static struct chaos4 own;
static NJS_POINT3 column_at;
static NJS_VECTOR column_speed;

void column_create(NJS_POINT3 *pos, NJS_VECTOR *speed)
{
    column_at = *pos;
    say(speed ? "wave;" : "column;");
    if (speed) {
        column_speed = *speed;
    }
}

void swamp_ripple_add(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &boss_body.pos);
    say("ripple;");
}

void swamp_fade(int to_waves)
{
    say("fade %d;", to_waves);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    say("held %x;", se);
    return 0;
}

void sound_stop(int se)
{
    say("stop %x;", se);
}

#ifndef OWN_SET_SHAPES
void chaos4_set_shapes(struct task_work *work, int row)
{
    CHECK_PTR(work, &boss_body);
    say("shapes %d;", row);
}
#endif

static void swamp_begin(int mode)
{
    fight_begin();
    memset(&own, 0, sizeof own);
    CHAOS4_VARS(&boss_body)->record = &own;
    chaos.health = 5.0F;
    boss_body.mode = boss_next_mode = mode;
    roll_all(0.99F);
}

#define MODES(next, last)                                                      \
    do {                                                                       \
        CHECK_INT(boss_next_mode, next);                                       \
        CHECK_INT(boss_last_mode, last);                                       \
    } while (0)

#endif
