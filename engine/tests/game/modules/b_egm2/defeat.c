/* modules/b_egm2/defeat.c: the Egg Walker's end */
#include "check.h"

#include "b_egm2/defeat.c"

#include "modules/b_egm2/walker.h"

static NJS_POINT3 bomb_at;

void pad_disable(void)
{
    say("pads off;");
}

void time_stop(void)
{
    say("time off;");
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 0.5F);
    bomb_at = *pos;
    say("bomb;");
}

TEST(the_stage_clears_once_player_0_lands)
{
    walker_begin(EGG_WALKER_DEFEAT);
    hero.pos.y = 0.1F;
    egg_walker_defeat(&boss);
    egg_walker_defeat(&boss);
    CHECK_LOG("");
    hero.pos.y = 0.0F;
    egg_walker_defeat(&boss);
    CHECK_LOG("pads off;time off;");
    egg_walker_defeat(&boss);
    CHECK_LOG("");
    egg_walker_defeat(&boss);
    CHECK_LOG("clear;");
    egg_walker_defeat(&boss);
    egg_walker_defeat(&boss);
    CHECK_LOG("");
}

TEST(bombs_burst_about_him)
{
    walker_begin(EGG_WALKER_DEFEAT);
    hero.pos.y = 50.0F;
    roll_all(0.11F);
    egg_walker_defeat(&boss);
    CHECK_LOG("");
    rolls[0] = 0.09F;
    rolls[1] = 0.0F;
    rolls[2] = 0.5F;
    rolls[3] = 0.9999F;
    roll = 0;
    egg_walker_defeat(&boss);
    CHECK_LOG("sound 1e0;bomb;");
    CHECK_NEAR(bomb_at.x, boss_body.pos.x - 25.0F, 0.01F);
    CHECK_NEAR(bomb_at.y, boss_body.pos.y, 0.01F);
    CHECK_NEAR(bomb_at.z, boss_body.pos.z + 25.0F, 0.01F);
}
