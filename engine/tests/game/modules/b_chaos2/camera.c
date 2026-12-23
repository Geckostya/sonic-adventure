/* modules/b_chaos2/camera.c: whom the fight's camera looks at, and how high
 * it goes */
#include "check.h"

#include "b_chaos2/camera.c"

static struct camera_state state;
struct camera_state *const camera_state = &state;
static struct task_work hero, body;
static Float moved_to;
static int calls;

void camera_boss_turn(int unbounded)
{
    CHECK_INT(unbounded, 0);
    CHECK_INT(calls++, 0);
}

void camera_boss_place_from_player(int below_only)
{
    CHECK_INT(below_only, 1);
    CHECK_INT(calls++, 1);
}

int camera_boss_move(int from_anchor)
{
    CHECK_INT(from_anchor, 0);
    CHECK_INT(calls++, 2);
    state.pos.y = moved_to;
    return 0;
}

static void step(Float hero_y, Float to)
{
    hero.pos.x = 1.0F;
    hero.pos.y = hero_y;
    hero.pos.z = 3.0F;
    body.pos.x = 100.0F;
    body.pos.y = 200.0F;
    body.pos.z = 300.0F;
    player_work[0] = &hero;
    boss_work = &body;
    camera_boss_target_offset.x = 10.0F;
    camera_boss_target_offset.y = 20.0F;
    camera_boss_target_offset.z = 30.0F;
    moved_to = to;
    calls = 0;
    chaos2_camera_step(NULL);
    CHECK_INT(calls, 3);
}

TEST(it_looks_at_him_until_the_player_climbs)
{
    step(29.9F, 10.0F);
    CHECK_FLOAT(state.target.x, 110.0F);
    CHECK_FLOAT(state.target.y, 220.0F);
    CHECK_FLOAT(state.target.z, 330.0F);
    step(30.0F, 10.0F);
    CHECK_FLOAT(state.target.x, 11.0F);
    CHECK_FLOAT(state.target.y, 50.0F);
    CHECK_FLOAT(state.target.z, 33.0F);
}

TEST(it_rises_no_higher_than_35)
{
    step(0.0F, 34.0F);
    CHECK_FLOAT(state.pos.y, 34.0F);
    step(0.0F, 80.0F);
    CHECK_FLOAT(state.pos.y, 35.0F);
}
