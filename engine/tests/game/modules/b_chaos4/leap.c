/* modules/b_chaos4/leap.c: Chaos 4's leap and the waves it sends out */
#include "check.h"

#include "b_chaos4/leap.c"

#include "modules/b_chaos4/chaos4.h"

static void leap(void)
{
    chaos4_leap(&boss_body, &boss_motion, &chaos);
}

static void spring(Float x, Float z)
{
    swamp_begin(BOSS_LEAP);
    hero.pos.x = x;
    hero.pos.z = z;
    own.speed.x = 3.0F;
    leap();
    CHECK_LOG("shapes 1;");
    CHECK_FLOAT(own.speed.x, 0.0F);
    CHECK_INT(own.move, MOVE_STILL);
    CHECK_INT(chaos.motion.wanted, ACTION_LEAP);
    chaos.motion.frame = 9.2F; /* of another action */
    leap();
    CHECK_LOG("");
    chaos.motion.current = ACTION_LEAP;
    chaos.motion.frame = 9.0F;
    leap();
    CHECK_LOG("");
    chaos.motion.frame = 9.1F;
    leap();
    CHECK_LOG("sound 175;ripple;wave;");
    CHECK_INT(boss_body.submode, LEAP_RISE);
    CHECK_INT(own.move, MOVE_FALLS | MOVE_DRIFT);
    CHECK_FLOAT(own.speed.y, 2.68F);
}

TEST(his_first_wave_runs_at_player_0)
{
    spring(60.0F, 80.0F);
    CHECK_FLOAT(column_at.x, 30.0F);
    CHECK_FLOAT(column_at.y, 20.0F);
    CHECK_FLOAT(column_at.z, 40.0F);
    CHECK_NEAR(column_speed.x, 2.4F, 1e-5F);
    CHECK_NEAR(column_speed.y, 0.0F, 1e-5F);
    CHECK_NEAR(column_speed.z, 3.2F, 1e-5F);
    spring(0.0F, 0.0F); /* right over him, it stands */
    CHECK_FLOAT(column_speed.x, 0.0F);
    CHECK_FLOAT(column_speed.z, 0.0F);
}

TEST(he_sends_4_more_as_he_flies)
{
    int i;

    spring(60.0F, 0.0F);
    boss_body.pos.y = 50.0F;
    rolls[ROLLS - 1] = 0.21F;
    roll = ROLLS - 1;
    leap();
    CHECK_LOG("");
    rolls[0] = 0.2F;
    rolls[1] = 0.75F; /* 5 one way and 5 the other */
    rolls[2] = 0.25F;
    roll = 0;
    rolls[3] = 0.9F;
    leap();
    CHECK_LOG("wave;");
    CHECK_FLOAT(column_at.x, 5.0F);
    CHECK_FLOAT(column_at.y, 20.0F);
    CHECK_FLOAT(column_at.z, -5.0F);
    CHECK_NEAR(column_speed.x, 1.41421F, 1e-4F);
    CHECK_NEAR(column_speed.z, -1.41421F, 1e-4F);
    roll_all(0.1F);
    for (i = 0; i < 10; i++) {
        leap();
    }
    CHECK_LOG("wave;wave;wave;");
}

TEST(he_lands_in_the_swamp_and_swims)
{
    spring(60.0F, 0.0F);
    boss_body.pos.y = 19.0F; /* on his way up he is under it too */
    leap();
    CHECK_LOG("");
    own.speed.y = -1.0F;
    boss_body.pos.y = 20.0F;
    leap();
    CHECK_LOG("");
    boss_body.pos.y = 19.9F;
    leap();
    CHECK_LOG("sound 16e;ripple;");
    leap();
    CHECK_INT(boss_next_mode, BOSS_LEAP);
    chaos.motion.current = ACTION_REST;
    leap();
    MODES(BOSS_SWIM, BOSS_LEAP);
    CHECK_INT(boss_body.submode, LEAP_START);
}
