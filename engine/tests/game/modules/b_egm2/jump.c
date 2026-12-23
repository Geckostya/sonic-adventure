/* modules/b_egm2/jump.c: where the Egg Walker jumps, his flight, the bombs
 * he scatters and whether he jumps again */
#include "check.h"

#include "b_egm2/jump.c"

#include "modules/b_egm2/walker.h"

static int bombs;
static NJS_VECTOR bomb_speeds[BOMBS];

void egg_walker_bomb_create(NJS_POINT3 *pos, NJS_VECTOR *speed, int kind)
{
    CHECK_PTR(pos, &boss_body.pos);
    CHECK_INT(kind, BOMB_SCATTER);
    CHECK(bombs < BOMBS);
    bomb_speeds[bombs++] = *speed;
}

static void begin(int jump)
{
    walker_begin(EGG_WALKER_JUMP);
    walker.jump = jump;
    bombs = 0;
}

static int until(int submode)
{
    int steps = 0;

    while (boss_body.submode != submode) {
        egg_walker_jump(&boss);
        CHECK(++steps < 1000);
    }
    return steps;
}

TEST(he_jumps_to_the_further_end)
{
    begin(JUMP_TO_END);
    boss_body.pos.z = 1201.0F;
    egg_walker_jump(&boss);
    CHECK_FLOAT(walker.target.z, WALK_Z_MIN);
    CHECK_FLOAT(walker.target.x, -443.0F);
    begin(JUMP_TO_END); /* the middle counts as the near end */
    egg_walker_jump(&boss);
    CHECK_FLOAT(walker.target.z, WALK_Z_MAX);
}

TEST(he_jumps_to_any_of_three_spots)
{
    static const Float shares[3] = {0.1F, 0.5F, 0.9F};
    int i;

    for (i = 0; i < 3; i++) {
        begin(JUMP_TO_RANDOM);
        roll_all(shares[i]);
        egg_walker_jump(&boss);
        CHECK_FLOAT(walker.target.x, jump_spots[i].x);
        CHECK_FLOAT(walker.target.y, jump_spots[i].y);
        CHECK_FLOAT(walker.target.z, jump_spots[i].z);
    }
}

TEST(he_jumps_at_player_0_on_the_ground)
{
    begin(JUMP_TO_PLAYER);
    hero.pos.x = 10.0F;
    hero.pos.y = 77.0F;
    hero.pos.z = 20.0F;
    egg_walker_jump(&boss);
    CHECK_FLOAT(walker.target.x, 10.0F);
    CHECK_FLOAT(walker.target.y, STAND_Y);
    CHECK_FLOAT(walker.target.z, 20.0F);
}

TEST(he_first_stops_and_stands)
{
    begin(JUMP_TO_END);
    walker.walk = WALK_LOWER_Z;
    walker.motion.current = EGG_WALKER_ACTION_WALK_LOWER_Z;
    egg_walker_jump(&boss);
    CHECK_INT(walker.walk, WALK_STOPPED);
    CHECK_INT(walker.motion.wanted, EGG_WALKER_ACTION_STAND);
    egg_walker_jump(&boss);
    CHECK_INT(boss_body.submode, JUMP_STAND);
    walker.motion.current = EGG_WALKER_ACTION_STAND;
    egg_walker_jump(&boss);
    CHECK_INT(boss_body.submode, JUMP_CROUCH);
    CHECK_INT(walker.motion.wanted, EGG_WALKER_ACTION_JUMP);
}

TEST(he_flies_an_arc_72_steps_long)
{
    Float top = -1e9F;
    int steps = 0;

    begin(JUMP_TO_END);
    CHECK_NEAR(until(JUMP_FLY), 92, 1); /* 27 frames at .3 a step */
    CHECK_LOG("sound 1e2;");
    while (boss_body.submode == JUMP_FLY) {
        egg_walker_jump(&boss);
        top = boss_body.pos.y > top ? boss_body.pos.y : top;
        steps++;
        if (steps == 71) {
            /* by then all but there: no leap at the end */
            CHECK_NEAR(boss_body.pos.z, WALK_Z_MAX, 3.0F);
            CHECK_NEAR(boss_body.pos.y, STAND_Y, 50.0F);
        }
    }
    CHECK_INT(steps, 72);
    CHECK_NEAR(top, 423.0F + STAND_Y, 15.0F);
    CHECK_LOG("sound 1d5;shake 11;camera 3;");
    CHECK_FLOAT(boss_body.pos.x, -443.0F);
    CHECK_FLOAT(boss_body.pos.y, STAND_Y);
    CHECK_FLOAT(boss_body.pos.z, WALK_Z_MAX);
    CHECK_FLOAT(walker.velocity.y, 0.0F);
    CHECK_INT(bombs, 0);
    steps = 0;
    while (boss_next_mode == EGG_WALKER_JUMP) {
        egg_walker_jump(&boss);
        CHECK(walker.motion.frame <= 49.0F);
        steps++;
    }
    CHECK_INT(steps, LAND_TIME);
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
    CHECK_INT(boss_last_mode, EGG_WALKER_JUMP);
    CHECK_INT(boss_body.submode, 0);
    CHECK_FLOAT(walker.motion.frame, 0.0F);
}

TEST(once_hit_he_scatters_ten_bombs)
{
    int i;

    begin(JUMP_TO_END);
    walker.health = 4.0F;
    until(JUMP_FLY);
    for (i = 0; i < 72 - BOMB_TIME; i++) {
        egg_walker_jump(&boss);
        CHECK_INT(bombs, 0);
    }
    roll_all(0.0F);
    rolls[0] = 1.0F;
    rolls[1] = 0.25F;
    egg_walker_jump(&boss);
    CHECK_INT(bombs, 10);
    CHECK_NEAR(bomb_speeds[0].x, 0.5F, 1e-3F);
    CHECK_NEAR(bomb_speeds[0].y, -0.25F, 1e-3F);
    CHECK_NEAR(bomb_speeds[0].z, -0.5F, 1e-3F);
    until(JUMP_LAND); /* once a jump */
    CHECK_INT(bombs, 10);
}

TEST(weak_he_jumps_again_by_player_0)
{
    begin(JUMP_TO_END);
    walker.health = 3.0F;
    hero.pos.x = -443.0F;
    hero.pos.z = WALK_Z_MAX - 79.0F;
    until(JUMP_LAND);
    until(JUMP_AIM);
    CHECK_INT(boss_next_mode, EGG_WALKER_JUMP);
    bombs = 0;
    until(JUMP_LAND);
    CHECK_FLOAT(boss_body.pos.z, WALK_Z_MIN);
    CHECK_INT(bombs, 10); /* ten more */
    until(JUMP_AIM);
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK); /* far from him now */
}

TEST(strong_he_jumps_but_once)
{
    begin(JUMP_TO_END);
    walker.health = 4.0F;
    hero.pos.x = -443.0F;
    hero.pos.z = WALK_Z_MAX;
    until(JUMP_LAND);
    until(JUMP_AIM);
    CHECK_INT(boss_next_mode, EGG_WALKER_WALK);
}

TEST(from_a_spot_he_jumps_at_player_0)
{
    begin(JUMP_TO_RANDOM);
    until(JUMP_LAND);
    until(JUMP_AIM);
    CHECK_INT(boss_next_mode, EGG_WALKER_JUMP);
    CHECK_INT(walker.jump, JUMP_TO_PLAYER);
}
