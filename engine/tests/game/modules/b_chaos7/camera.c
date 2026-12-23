/* modules/b_chaos7/camera.c: the fight's camera, its shots and the one that
 * watches the player */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_chaos7/camera.c"

#include "modules/b_chaos0/placed.h"

static struct camera_state state;
struct camera_state *const camera_state = &state;
Float chaos7_camera_height, chaos7_camera_back;
static struct task_work hero, body;
static void (*camera)(struct camera_view *view);
static struct camera_view seen;

void camera_override_high(void (*step)(struct camera_view *view), Uint8 adjust,
                          Sint8 type)
{
    CHECK_INT(adjust, CAMERA_ADJUST_NONE);
    CHECK_INT(type, CAMERA_LOOK_AT);
    camera = step;
}

static void begin(void)
{
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    body.pos.x = 100.0F;
    body.pos.y = 10.0F;
    body.pos.z = 200.0F;
    player_work[0] = &hero;
    boss_work = &body;
    camera_boss_target_offset.x = 1.0F;
    camera_boss_target_offset.y = 300.0F;
    camera_boss_target_offset.z = 3.0F;
    chaos7_camera_height = 40.0F;
    chaos7_camera_back = 50.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        camera(&seen);
    }
}

TEST(it_stands_behind_the_player)
{
    begin();
    hero.pos.x = 100.0F;
    hero.pos.y = 5.0F;
    hero.pos.z = 200.0F + 1300.0F;
    chaos7_camera_entry(&seen);
    CHECK_AT(state.pos, 100.0F, 45.0F, 1550.0F);
    CHECK_AT(state.target, 101.0F, 310.0F, 203.0F);
    hero.pos.z = 200.0F;
    hero.pos.x = 100.0F - 1200.1F;
    chaos7_camera_entry(&seen);
    CHECK_AT(state.pos, -1150.1F, 45.0F, 200.0F);
    CHECK_AT(state.target, 101.0F, 310.0F, 203.0F);
}

TEST(near_him_it_looks_lower)
{
    begin();
    hero.pos.x = 100.0F - 1199.0F;
    hero.pos.y = 9000.0F; /* his height doesn't count */
    hero.pos.z = 200.0F;
    chaos7_camera_entry(&seen);
    CHECK_AT(state.target, 101.0F, 110.0F, 203.0F);
}

static struct chaos7_shot shot = {
    {0.0F, 10.0F, 20.0F}, {40.0F, 50.0F, -20.0F}, 100.0F, 60.0F, 4.0F};

static void begin_shot(int mode)
{
    begin();
    shot_mode = (Sint8)mode;
    chaos7_shot_done = 9;
    chaos7_shot_held = 1;
    chaos7_shot_start(&shot);
    CHECK_INT(chaos7_shot_held, 0);
}

TEST(a_shot_moves_and_holds_its_end)
{
    int i;

    begin_shot(SHOT_ONCE);
    for (i = 1; i <= 4; i++) {
        step(1);
        CHECK_INT(chaos7_shot_done, 0);
        CHECK_AT(state.pos, 10.0F * (Float)i, 10.0F + (10.0F * (Float)i),
                 20.0F - (10.0F * (Float)i));
        CHECK_AT(state.target, 100.0F, 110.0F - (10.0F * (Float)i), 200.0F);
        body.pos.x = 999.0F; /* it looks where he was */
    }
    for (i = 0; i < 3; i++) {
        step(1);
        CHECK_INT(chaos7_shot_done, 1);
        CHECK_AT(state.pos, 40.0F, 50.0F, -20.0F);
        CHECK_AT(state.target, 100.0F, 70.0F, 200.0F);
    }
}

TEST(a_held_shot_stands_still)
{
    begin_shot(SHOT_ONCE);
    chaos7_shot_held = 1;
    step(5);
    CHECK_AT(state.pos, 0.0F, 10.0F, 20.0F);
    CHECK_AT(state.target, 100.0F, 110.0F, 200.0F);
    chaos7_shot_held = 0;
    step(1);
    CHECK_AT(state.pos, 10.0F, 20.0F, 10.0F);
    chaos7_shot_held = 1;
    step(5);
    CHECK_AT(state.pos, 10.0F, 20.0F, 10.0F);
}

TEST(a_looping_shot_starts_over)
{
    begin_shot(SHOT_LOOP);
    step(5);
    CHECK_INT(chaos7_shot_done, 1);
    CHECK_AT(state.pos, 40.0F, 50.0F, -20.0F);
    step(1);
    CHECK_INT(chaos7_shot_done, 0);
    CHECK_AT(state.pos, 10.0F, 20.0F, 10.0F);
}

TEST(a_fixed_camera_plays_none)
{
    begin_shot(SHOT_FIXED);
    shot_fixed_pos.y = 7.0F;
    shot_fixed_target.z = 8.0F;
    step(9);
    CHECK_AT(state.pos, 0.0F, 7.0F, 0.0F);
    CHECK_AT(state.target, 0.0F, 0.0F, 8.0F);
    CHECK_INT(chaos7_shot_done, 9);
}

TEST(one_watches_him_from_where_it_is)
{
    begin();
    hero.pos.x = 1.0F;
    hero.pos.y = 2.0F;
    hero.pos.z = 3.0F;
    seen.pos.x = 11.0F;
    seen.pos.y = 12.0F;
    seen.pos.z = 13.0F;
    chaos7_camera_watch_step(&seen);
    CHECK_AT(state.target, 1.0F, 2.0F, 3.0F);
    CHECK_AT(state.pos, 11.0F, 2.0F, 13.0F);
    CHECK_FLOAT(seen.pos.y, 2.0F);
}
