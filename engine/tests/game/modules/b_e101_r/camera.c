/* modules/b_e101_r/camera.c: the fight's camera: how it turns after the
 * boss, how far back it eases, and its two other views */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_e101_r/camera.c"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"
#include "modules/b_chaos0/reckon.h"

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct camera_state state;
struct camera_state *const camera_state = &state;
static NJS_POINT3 boss;

/* player 0 stands at the world's middle, and the boss 100 along x */
static void begin(void)
{
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&state, 0, sizeof state);
    player_work[0] = &hero;
    boss.x = 100.0F;
    boss.y = boss.z = 0.0F;
    e101_r_camera_reset();
    e101_r_camera_set_aim(0, 0.0F);
    e101_r_camera_set_target_rise(0.0F);
    e101_r_camera_start(&boss);
}

static void step(int count)
{
    while (count-- > 0) {
        e101_r_camera_step(NULL);
    }
}

/* ---- the following view ------------------------------------------------- */

TEST(it_starts_behind_player_0)
{
    begin();
    CHECK_INT(e101_r_camera_get_heading(), 0);
    step(1);
    CHECK_AT(state.target, 70.0F, 20.0F, 0.0F);
    CHECK_AT(state.pos, -20.08F, 23.0F, 0.0F);
    hero.pos.x = 5.0F;
    hero.pos.y = 10.0F; /* only its place follows the height */
    step(1);
    CHECK_AT(state.target, 75.0F, 20.0F, 0.0F);
    CHECK_NEAR(state.pos.y, 33.0F, 1e-3F);
}

TEST(it_backs_off_by_depth_speed_and_mode)
{
    static const struct {
        Float depth, speed;
        int mode;
        Bool wide;
        Float back;
    } cases[] = {{0.0F, 0.0F, E101_R_CAMERA_FOLLOW, FALSE, 22.0F},
                 {-40.0F, 0.0F, E101_R_CAMERA_FOLLOW, FALSE, 30.0F},
                 {10.0F, 0.0F, E101_R_CAMERA_FOLLOW, FALSE, 20.0F},
                 {20.0F, 0.0F, E101_R_CAMERA_FOLLOW, FALSE, 60.0F},
                 {30.0F, 0.0F, E101_R_CAMERA_FOLLOW, FALSE, 80.0F},
                 {100.0F, 0.0F, E101_R_CAMERA_FOLLOW, FALSE, 80.0F},
                 {0.0F, 1.0F, E101_R_CAMERA_FOLLOW, FALSE, 38.0F},
                 {0.0F, 0.0F, E101_R_CAMERA_BACK_OFF, FALSE, 122.0F},
                 {0.0F, 0.0F, E101_R_CAMERA_FOLLOW, TRUE, 150.0F},
                 {30.0F, 5.0F, E101_R_CAMERA_FOLLOW, TRUE, 160.0F}};
    int i;

    for (i = 0; i < 10; i++) {
        Float x, z;

        begin();
        hero.pos.z = cases[i].depth;
        e101_r_camera_set_aim(0, cases[i].speed);
        e101_r_camera_set_mode(cases[i].mode);
        e101_r_camera_set_wide(cases[i].wide);
        step(1);
        x = state.pos.x - hero.pos.x;
        z = state.pos.z - hero.pos.z;
        CHECK_NEAR(sqrtf((x * x) + (z * z)),
                   20.0F + ((cases[i].back - 20.0F) * 0.04F), 0.01F);
        CHECK_NEAR(state.pos.y, cases[i].wide ? 23.74F : 23.0F, 1e-3F);
        CHECK_NEAR(camera_distance, sqrtf((x * x) + (z * z)), 1e-3F);
    }
}

TEST(it_rises_as_asked)
{
    begin();
    e101_r_camera_set_target_rise(50.0F);
    step(1);
    CHECK_NEAR(state.target.y, 21.0F, 1e-3F);
    step(1);
    CHECK_NEAR(state.target.y, 21.98F, 1e-3F);
    step(400);
    CHECK_NEAR(state.target.y, 70.0F, 0.1F);
}

TEST(it_turns_as_its_mode_says)
{
    static const struct {
        int mode;
        Float speed;
        int turn; /* toward a boss a quarter turn off */
    } cases[] = {
        {E101_R_CAMERA_FOLLOW, 0.0F, 455}, {E101_R_CAMERA_FOLLOW, 2.0F, 91},
        {E101_R_CAMERA_FOLLOW, 2.6F, 0},   {E101_R_CAMERA_BACK_OFF, 0.0F, 455},
        {E101_R_CAMERA_TURN, 0.0F, 546},   {E101_R_CAMERA_TURN, 9.0F, 546},
        {E101_R_CAMERA_TRACK, 0.0F, 364},  {E101_R_CAMERA_TRACK, 0.5F, 273},
        {E101_R_CAMERA_TRACK, 9.0F, 182}};
    int i;

    for (i = 0; i < 9; i++) {
        begin();
        boss.x = 0.0F;
        boss.z = 100.0F;
        e101_r_camera_set_aim(0, cases[i].speed);
        e101_r_camera_set_mode(cases[i].mode);
        step(1);
        CHECK_INT(e101_r_camera_get_heading(), cases[i].turn);
        CHECK_INT(e101_r_camera_get_turn(), 0x4000 - cases[i].turn);
        begin();
        boss.x = 0.0F;
        boss.z = -100.0F;
        e101_r_camera_set_aim(0, cases[i].speed);
        e101_r_camera_set_mode(cases[i].mode);
        step(1);
        CHECK_INT((Sint16)e101_r_camera_get_heading(), -cases[i].turn);
        CHECK_INT(e101_r_camera_get_turn(), 0x4000 - cases[i].turn);
    }
}

TEST(a_near_aim_takes_a_share)
{
    static const struct {
        int mode, turn;
    } cases[] = {{E101_R_CAMERA_FOLLOW, 104},
                 {E101_R_CAMERA_TURN, 52},
                 {E101_R_CAMERA_TRACK, 52}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        boss.z = 10.0F; /* 1040 round */
        e101_r_camera_set_mode(cases[i].mode);
        step(1);
        CHECK_NEAR(e101_r_camera_get_heading(), cases[i].turn, 1.0F);
    }
}

TEST(it_coasts_on_by_its_last_turn)
{
    begin();
    boss.x = 0.0F;
    boss.z = 100.0F;
    e101_r_camera_set_mode(E101_R_CAMERA_TURN);
    step(1);
    boss.x = 100.0F;
    boss.z = 0.0F;
    e101_r_camera_set_mode(E101_R_CAMERA_COAST);
    step(1);
    CHECK_INT(e101_r_camera_get_heading(), 546 + 535);
    step(1);
    CHECK_INT(e101_r_camera_get_heading(), 546 + 535 + 524);
}

TEST(a_turned_camera_looks_along_its_heading)
{
    begin();
    boss.x = 0.0F;
    boss.z = 100.0F;
    e101_r_camera_start(&boss);
    CHECK_INT(e101_r_camera_get_heading(), 0x4000);
    step(1);
    CHECK_AT(state.target, 0.0F, 20.0F, 70.0F);
    CHECK_AT(state.pos, 0.0F, 23.0F, -camera_distance);
}

/* ---- the other views ---------------------------------------------------- */

TEST(it_eases_past_the_boss)
{
    begin();
    step(1); /* at (-20.08, 23, 0), looking at (70, 20, 0) */
    e101_r_camera_set_mode(E101_R_CAMERA_BEHIND);
    step(1);
    CHECK_AT(state.pos, -20.08F + (195.08F * 0.04F), 24.08F, 0.0F);
    CHECK_AT(state.target, 67.2F, 19.2F, 0.0F);
    step(400);
    CHECK_AT(state.pos, 175.0F, 50.0F, 0.0F);
    CHECK_AT(state.target, 0.0F, 0.0F, 0.0F);
}

TEST(it_circles_the_boss)
{
    begin();
    boss.y = 10.0F;
    e101_r_camera_set_blast_size(100.0F); /* a step forgets it */
    e101_r_camera_set_mode(E101_R_CAMERA_ORBIT);
    step(1);
    CHECK_INT(e101_r_camera_get_heading(), 182);
    CHECK_AT(state.target, 100.0F, 10.0F, 0.0F);
    CHECK_AT(state.pos, 100.0F + 20.0F, 60.0F, 0.349F);
    CHECK_NEAR(camera_distance, 24.0F, 1e-3F);
    step(89);
    CHECK_INT(e101_r_camera_get_heading(), 90 * 182);
    CHECK_AT(state.pos, 100.0F + (60.0F * cosf(1.57042F)), 60.0F, 60.0F);
}

TEST(its_circle_runs_down)
{
    begin();
    e101_r_camera_set_mode(E101_R_CAMERA_ORBIT);
    step(1);
    e101_r_camera_set_mode(E101_R_CAMERA_ORBIT_END);
    step(1);
    CHECK_INT(e101_r_camera_get_heading(), 364);
    CHECK_NEAR(camera_distance, 24.0F + (36.0F * 0.03F), 1e-3F);
    step(1);
    CHECK_INT(e101_r_camera_get_heading(), 364 + 178);
    step(600);
    CHECK_NEAR(e101_r_camera_get_heading(), 50 * 182, 200.0F);
    CHECK_NEAR(camera_distance, 60.0F, 1e-2F);
    CHECK_NEAR(orbit_speed, 0.0F, 1e-3F);
}
