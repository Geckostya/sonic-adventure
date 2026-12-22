/* modules/b_chaos4/surface.c: Chaos 4 stands up in the swamp, open to hits */
#include "check.h"

#include "b_chaos4/surface.c"

#include "modules/b_chaos4/chaos4.h"

static int surface_until(int submode)
{
    int steps = 0;

    do {
        chaos4_surface(&boss_body, &boss_motion, &chaos);
        CHECK(++steps < 500);
    } while (boss_body.submode != submode && boss_next_mode == BOSS_SURFACE);
    return steps;
}

TEST(he_stands_377_steps_with_no_guard)
{
    int i;

    swamp_begin(BOSS_SURFACE);
    for (i = 0; i < CHAOS4_SHAPES; i++) {
        boss_shapes[i].levels = ATTACK(1) | GUARD(3) | SHAPE_HURTS_PLAYERS;
    }
    CHECK_INT(surface_until(SURFACE_UP), 61);
    CHECK_LOG("shapes 1;sound 178;ripple;column;");
    CHECK_FLOAT(chaos.target.y, 20.0F);
    CHECK_INT(chaos.motion.wanted, ACTION_RISE);
    CHECK(boss_collision.flags & COLLISION_TARGET);
    for (i = 0; i < CHAOS4_SHAPES; i++) {
        CHECK_INT(boss_shapes[i].levels, SHAPE_HURTS_PLAYERS);
    }
    CHECK_INT(own.turn, TURN_NONE);
    CHECK_INT(surface_until(SURFACE_SINK), 378);
    CHECK_LOG("sound 178;");
    CHECK_FLOAT(chaos.target.y, 0.0F);
    CHECK_INT(surface_until(SURFACE_RISE), 61);
    MODES(BOSS_SWIM, BOSS_SURFACE);
    CHECK(!(boss_collision.flags & COLLISION_TARGET));
    for (i = 0; i < CHAOS4_SHAPES; i++) {
        CHECK_INT(boss_shapes[i].levels,
                  ATTACK(1) | GUARD(3) | SHAPE_HURTS_PLAYERS);
    }
}

TEST(he_faces_player_0_until_he_is_up)
{
    swamp_begin(BOSS_SURFACE);
    chaos4_surface(&boss_body, &boss_motion, &chaos);
    CHECK_INT(own.turn, TURN_PLAYER);
}

TEST(cut_short_he_swims)
{
    swamp_begin(BOSS_SURFACE);
    boss_body.submode = MODE_DONE;
    chaos4_surface(&boss_body, &boss_motion, &chaos);
    MODES(BOSS_SWIM, BOSS_SURFACE);
    CHECK_LOG("");
}
