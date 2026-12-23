/* modules/b_e101/camera.c: the fight's camera: its hold and its sweep */
#include "check.h"

#include <ninja.h>

#include "b_e101/camera.c"

#include "modules/b_chaos0/placed.h"
#include "modules/b_chaos0/reckon.h"

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct camera_state state;
struct camera_state *const camera_state = &state;
static void (*running)(struct camera_view *view);

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_INT(adjust, 0);
    CHECK_INT(type, CAMERA_LOOK_AT);
    running = step;
}

static void begin(void)
{
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&state, 0, sizeof state);
    player_work[0] = &hero;
    running = NULL;
}

TEST(it_holds_and_looks_between_them)
{
    static const struct {
        Float x, at;
    } cases[] = {{60.0F, 30.0F}, {-60.0F, -30.0F}, {79.0F, 39.5F},
                 {80.0F, 40.0F}, {500.0F, 40.0F},  {-500.0F, -40.0F},
                 {0.0F, 0.0F}};
    NJS_POINT3 target = {0.0F, 0.0F, 0.0F}, pos = {7.0F, 8.0F, 9.0F};
    int i;

    begin();
    e101_camera_hold_start(&target, &pos);
    pos.x = 1000.0F; /* this one it keeps */
    hero.pos.x = 100.0F;
    hero.pos.y = 20.0F;
    for (i = 0; i < 7; i++) {
        target.x = 100.0F + cases[i].x; /* this one it follows */
        target.y = 20.0F;
        running(NULL);
        CHECK_AT(state.pos, 7.0F, 8.0F, 9.0F);
        CHECK_AT(state.target, 100.0F + cases[i].at, 20.0F, 0.0F);
    }
    target.x = 100.0F;
    target.y = 520.0F;
    running(NULL);
    CHECK_AT(state.target, 100.0F, 60.0F, 0.0F);
    target.y = 20.0F;
    target.z = -30.0F;
    running(NULL);
    CHECK_AT(state.target, 100.0F, 20.0F, -15.0F);
}

TEST(it_sweeps_round_a_point)
{
    NJS_POINT3 target = {10.0F, 20.0F, 30.0F};
    int i;

    begin();
    e101_camera_sweep_start(&target, 0x4000, 100);
    target.x = 1000.0F;
    for (i = 1; i <= 100; i++) {
        Float ang = (Float)(0x4000 - 9102 + (182 * i)) * 3.14159265F / 32768.0F;

        running(NULL);
        CHECK_AT(state.target, 10.0F, 20.0F, 30.0F);
        CHECK_NEAR(state.pos.x, 10.0F + (43.301F * cosf(ang)), 0.02F);
        CHECK_NEAR(state.pos.y, 45.0F, 0.02F);
        CHECK_NEAR(state.pos.z, 30.0F - (43.301F * sinf(ang)), 0.02F);
    }
    e101_camera_sweep_set_reach(50.0F);
    running(NULL); /* past its steps it stays */
    CHECK_NEAR(state.pos.y, 45.0F, 0.02F);
}

TEST(its_reach_is_added)
{
    NJS_POINT3 target = {0.0F, 0.0F, 0.0F};

    begin();
    e101_camera_sweep_start(&target, 9102, 1); /* its turn is all at once */
    e101_camera_sweep_set_reach(50.0F);
    running(NULL);
    CHECK_NEAR(state.pos.y, 50.0F, 0.02F);
    CHECK_NEAR(state.pos.x, 86.603F * cosf(1.74533F), 0.05F);
    CHECK_NEAR(state.pos.z, -86.603F * sinf(1.74533F), 0.05F);
    e101_camera_sweep_start(&target, 9102, 1); /* a start resets it */
    running(NULL);
    CHECK_NEAR(state.pos.y, 25.0F, 0.02F);
}
