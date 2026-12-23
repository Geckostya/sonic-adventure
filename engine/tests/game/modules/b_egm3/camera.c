/* modules/b_egm3/camera.c: where each phase of the Egg Viper's camera stands
 * and looks, how it gets there, and its shake */
#include "check.h"

#include "b_egm3/camera.c"

#include <string.h>

static struct camera_state state;
struct camera_state *const camera_state = &state;
struct task *egg_viper_task;
Bool egg_viper_camera_next, egg_viper_camera_ready;

static struct task viper;
static struct task_work boss, hero;

/* the camera in a phase, from 0, with player 0 at 100, 20, 50 and the boss at
 * -260, 5, 120 */
static void begin(int phase)
{
    memset(&state, 0, sizeof state);
    memset(&boss, 0, sizeof boss);
    memset(&hero, 0, sizeof hero);
    viper.work = &boss;
    egg_viper_task = &viper;
    player_work[0] = &hero;
    hero.pos.x = 100.0F;
    hero.pos.y = 20.0F;
    hero.pos.z = 50.0F;
    boss.pos.x = -260.0F;
    boss.pos.y = 5.0F;
    boss.pos.z = 120.0F;
    boss.mode = (Sint8)phase;
    egg_viper_camera_next = egg_viper_camera_ready = TRUE;
    egg_viper_camera_reset();
    camera_restore_view();
    camera_save_view();
    steady_pos_x = steady_pos_y = steady_pos_z = 0.0F;
    steady_target_x = steady_target_y = steady_target_z = 0.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        eggmobile3_camera_step(NULL);
    }
}

static void check_point(const NJS_POINT3 *at, Float x, Float y, Float z)
{
    CHECK_NEAR(at->x, x, 0.05F);
    CHECK_NEAR(at->y, y, 0.05F);
    CHECK_NEAR(at->z, z, 0.05F);
}

/* where the camera comes to stand and look */
enum { BESIDE, IN_LINE, IN_LINE_LOW, BEHIND, WIDE, ABOVE, PAST, STANDS };
enum { LOW, HIGH, ALONG, AT_BOSS, AT_PLAYER, LOOKS };
static const NJS_POINT3 stands[STANDS] = {
    {160.0F, 43.0F, 50.0F},  {160.0F, 43.0F, 38.333F}, {160.0F, 33.0F, 38.333F},
    {100.0F, 28.0F, 0.0F},   {160.0F, 47.0F, 33.2F},   {20.0F, 140.0F, 50.0F},
    {-260.0F, 63.0F, -30.0F}};
static const NJS_POINT3 looks[LOOKS] = {{100.0F, 33.0F, 50.0F},
                                        {100.0F, 37.0F, 50.0F},
                                        {-236.0F, 47.0F, 50.0F},
                                        {-260.0F, 5.0F, 120.0F},
                                        {100.0F, 20.0F, 50.0F}};

static void check_view(int stand, int look)
{
    check_point(&state.pos, stands[stand].x, stands[stand].y, stands[stand].z);
    check_point(&state.target, looks[look].x, looks[look].y, looks[look].z);
}

/* ---- the phases ---------------------------------------------------------- */

TEST(each_phase_goes_through_its_views)
{
    static const struct {
        int phase, count, views[3][2];
    } cases[] = {{C_LASER2, 3, {{BESIDE, LOW}, {IN_LINE, LOW}, {BESIDE, LOW}}},
                 {C_LASER3, 2, {{BESIDE, LOW}, {BEHIND, LOW}}},
                 {C_ENERGY, 2, {{WIDE, HIGH}, {ABOVE, AT_PLAYER}}},
                 {C_BOOMP, 2, {{BESIDE, LOW}, {PAST, ALONG}}},
                 {C_BOOM, 2, {{PAST, ALONG}, {BESIDE, LOW}}},
                 {C_HAKAID, 2, {{BESIDE, LOW}, {IN_LINE, LOW}}},
                 {C_HAKAI, 2, {{BESIDE, LOW}, {PAST, ALONG}}},
                 {C_BREAK, 2, {{IN_LINE, AT_BOSS}, {IN_LINE_LOW, HIGH}}}};
    int i, j;

    for (i = 0; i < 8; i++) {
        begin(cases[i].phase);
        for (j = 0; j < cases[i].count; j++) {
            run(1);
            /* it is taken, and at the start it is only cleared */
            CHECK_INT(egg_viper_camera_next, FALSE);
            run(400);
            CHECK_INT(state.phase, cases[i].phase);
            check_view(cases[i].views[j][0], cases[i].views[j][1]);
            egg_viper_camera_next = TRUE;
        }
        run(400); /* the last view stays, whatever the boss asks */
        CHECK_INT(egg_viper_camera_next, TRUE);
        check_view(cases[i].views[j - 1][0], cases[i].views[j - 1][1]);
    }
}

TEST(the_wait_closes_in_from_200_off)
{
    begin(C_WAIT);
    run(1);
    /* a tenth of the way from 300, 70, 50 */
    CHECK_NEAR(state.pos.x, 286.0F, 0.01F);
    CHECK_NEAR(state.pos.y, 66.3F, 0.01F);
    check_point(&state.target, 100.0F, 33.0F, 50.0F);
    run(400);
    check_view(IN_LINE_LOW, LOW);
    CHECK_INT(egg_viper_camera_next, TRUE);
}

TEST(the_first_laser_waits_for_the_camera)
{
    begin(C_LASER1);
    steady_pos_x = 1000.0F;
    run(1);
    CHECK_INT(egg_viper_camera_ready, FALSE);
    run(50);
    CHECK_INT(egg_viper_camera_ready, TRUE);
    run(400);
    check_view(BESIDE, LOW);
    begin(C_LASER1);
    steady_pos_x = 150.0F; /* near enough already */
    steady_pos_y = 43.0F;
    steady_pos_z = 50.0F;
    run(1);
    CHECK_INT(egg_viper_camera_ready, TRUE);
}

TEST(a_phase_starts_over_with_the_bosss_mode)
{
    begin(C_LASER2);
    run(1);
    egg_viper_camera_next = TRUE;
    run(1);
    CHECK_INT(camera_subphase, 2);
    boss.mode = C_LASER3;
    egg_viper_camera_next = TRUE;
    run(1);
    CHECK_INT(camera_subphase, 1);
    CHECK_INT(egg_viper_camera_next, FALSE);
    boss.mode = C_INIT; /* no step: the view stays */
    state.pos.x = 1234.0F; /* but for what the last step left */
    run(1);
    CHECK_INT(camera_subphase, 0);
    CHECK_FLOAT(state.pos.x, steady_pos_x);
    CHECK(state.pos.x != 1234.0F);
}

TEST(the_energy_waits_a_step_then_keeps_the_bosss_z)
{
    begin(C_ENERGY);
    steady_pos_x = 7.0F;
    run(1);
    CHECK_FLOAT(state.pos.x, 7.0F);
    CHECK_FLOAT(state.target.x, 0.0F);
    run(1);
    CHECK_FLOAT(state.target.x, 100.0F);
    boss.pos.z = -500.0F;
    run(400);
    check_view(WIDE, HIGH);
    hero.pos.x = 10.0F;
    hero.pos.y = -20.0F; /* 19 is under 30, so it is 20 over him */
    run(400);
    CHECK_NEAR(state.pos.y, 0.0F, 0.05F);
}

TEST(the_other_half_turns_the_views_over)
{
    begin(C_ENERGY);
    hero.pos.x = -100.0F;
    run(402);
    check_point(&state.pos, -160.0F, 47.0F, 33.2F);
    egg_viper_camera_next = TRUE;
    run(402);
    check_point(&state.pos, -20.0F, 140.0F, 50.0F);
    begin(C_LASER3);
    hero.pos.x = -100.0F;
    boss.pos.z = -120.0F;
    run(401);
    check_point(&state.pos, -160.0F, 43.0F, 50.0F);
    egg_viper_camera_next = TRUE;
    run(402);
    check_point(&state.pos, -100.0F, 28.0F, 100.0F);
    begin(C_LASER3);
    hero.pos.x = 0.0F; /* the middle is the upper half */
    boss.pos.z = 0.0F;
    run(401);
    check_point(&state.pos, 60.0F, 43.0F, 50.0F);
    egg_viper_camera_next = TRUE;
    run(402);
    check_point(&state.pos, 0.0F, 28.0F, 0.0F);
}

TEST(a_fallen_player_is_watched_from_above)
{
    begin(C_LASER2);
    hero.pos.y = -49.9F;
    run(1);
    CHECK_INT(state.phase, C_LASER2);
    hero.pos.y = -50.0F;
    run(1);
    CHECK_INT(state.phase, C_MAX);
    run(400);
    check_point(&state.pos, 20.0F, 70.0F, 50.0F);
    check_point(&state.target, 100.0F, -50.0F, 50.0F);
    hero.pos.y = -900.0F; /* the camera itself stops at -100 */
    run(400);
    CHECK_FLOAT(state.pos.y, -100.0F);
    check_point(&state.target, 100.0F, -900.0F, 50.0F);
}

/* ---- the bounds of the views --------------------------------------------- */

TEST(the_line_through_player_0_stays_within_200_of_him)
{
    static const struct {
        int phase, y;
        Float z, at;
    } cases[] = {
        {C_WAIT, 33, 2000.0F, -150.0F},  {C_WAIT, 33, -2000.0F, 250.0F},
        {C_WAIT, 33, 650.0F, -50.0F},    {C_BREAK, 43, 2000.0F, -150.0F},
        {C_BREAK, 43, -2000.0F, 250.0F}, {C_ENERGY, 47, 2000.0F, -150.0F},
        {C_ENERGY, 47, -2000.0F, 250.0F}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(cases[i].phase);
        boss.pos.z = cases[i].z;
        run(402);
        check_point(&state.pos, 160.0F, (Float)cases[i].y, cases[i].at);
    }
}

TEST(past_the_boss_it_stays_150_from_him)
{
    static const struct {
        Float player, boss, at;
    } cases[] = {{50.0F, 119.0F, -31.0F}, {50.0F, 200.0F, -30.0F},
                 {50.0F, 60.0F, -90.0F},  {50.0F, 50.0F, -100.0F},
                 {50.0F, 49.0F, 199.0F},  {50.0F, -90.0F, 130.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(C_BOOM);
        hero.pos.z = cases[i].player;
        boss.pos.z = cases[i].boss;
        run(402);
        check_point(&state.pos, -260.0F, 63.0F, cases[i].at);
    }
}

TEST(along_the_row_it_looks_within_the_row)
{
    static const struct {
        Float boss, player, at;
    } cases[] = {{260.0F, 100.0F, 236.0F},    {260.0F, 250.0F, 250.0F},
                 {260.0F, 290.0F, 284.0F},    {-260.0F, -100.0F, -236.0F},
                 {-260.0F, -250.0F, -250.0F}, {-260.0F, -290.0F, -284.0F},
                 {0.0F, 250.0F, -236.0F}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(C_BOOM);
        hero.pos.x = cases[i].player;
        boss.pos.x = cases[i].boss;
        run(402);
        check_point(&state.target, cases[i].at, 47.0F, 50.0F);
    }
}

TEST(the_broken_boss_is_followed_down_to_0)
{
    begin(C_BREAK);
    run(1); /* 8 a step */
    CHECK_NEAR((state.target.x * state.target.x) +
                   (state.target.y * state.target.y) +
                   (state.target.z * state.target.z),
               64.0F, 1e-2F);
    CHECK(state.target.x < 0.0F);
    run(35);
    CHECK_FLOAT(state.target.y, 5.0F);
    CHECK_FLOAT(state.target.x, -260.0F);
    boss.pos.y = -30.0F;
    run(1);
    CHECK_FLOAT(state.target.y, 0.0F);
}

/* ---- how the camera moves ------------------------------------------------ */

TEST(the_camera_moves_a_tenth_of_the_way)
{
    NJS_POINT3 to = {0.0F, 0.0F, 0.0F};

    begin(C_INIT);
    hero.pos.x = -5000.0F; /* it is no nearer to him than the place is */
    state.pos.x = 100.0F;
    CHECK_INT(camera_move(&to), FALSE);
    CHECK_NEAR(state.pos.x, 90.0F, 1e-3F);
    state.pos.x = 40.0F;
    CHECK_INT(camera_move(&to), FALSE);
    state.pos.x = 39.9F;
    CHECK_INT(camera_move(&to), TRUE);
    CHECK_NEAR(state.pos.x, 35.91F, 1e-3F);
    state.pos.x = 0.11F;
    CHECK_INT(camera_move(&to), TRUE);
    CHECK_NEAR(state.pos.x, 0.099F, 1e-5F);
    CHECK_INT(camera_move(&to), TRUE); /* near enough to be there */
    CHECK_FLOAT(state.pos.x, 0.0F);
}

TEST(the_camera_goes_round_player_0)
{
    NJS_POINT3 to = {0.0F, 0.0F, -10.0F};
    int i;

    for (i = 0; i < 2; i++) {
        begin(C_INIT);
        hero.pos.x = hero.pos.y = hero.pos.z = 0.0F;
        state.pos.x = 3.0F;
        state.pos.z = i ? 9.0F : 25.0F;
        if (i) {
            CHECK_INT(camera_move(&to), TRUE); /* to 2.7 and 7.1 */
            CHECK_NEAR(state.pos.x, 3.5544F, 1e-3F);
            CHECK_NEAR(state.pos.z, 9.3468F, 1e-3F);
        } else {
            CHECK_INT(camera_move_at(&to, 20.0F), FALSE);
            /* it comes 10 from him, as far as it is to end */
            CHECK_NEAR((state.pos.x * state.pos.x) +
                           (state.pos.z * state.pos.z),
                       100.0F, 1e-2F);
            CHECK(state.pos.z > 0.0F && state.pos.x > 0.0F);
        }
    }
    state.pos.x = 0.0F;
    state.pos.z = 10.0F; /* right through him, it isn't pushed */
    CHECK_INT(camera_move_at(&to, 10.0F), FALSE);
    CHECK_FLOAT(state.pos.z, 0.0F);
}

TEST(the_camera_moves_at_a_speed)
{
    NJS_POINT3 to = {30.0F, 40.0F, 0.0F};

    begin(C_INIT);
    hero.pos.x = 5000.0F;
    CHECK_INT(camera_move_at(&to, 10.0F), FALSE);
    CHECK_NEAR(state.pos.x, 6.0F, 1e-4F);
    CHECK_NEAR(state.pos.y, 8.0F, 1e-4F);
    state.pos.x = state.pos.y = 0.0F;
    CHECK_INT(camera_move_at(&to, 50.0F), TRUE);
    CHECK_FLOAT(state.pos.x, 30.0F);
    CHECK_FLOAT(state.pos.y, 40.0F);
}

TEST(the_camera_turns_a_tenth_of_the_way)
{
    NJS_POINT3 to = {0.0F, 0.0F, 0.0F};

    begin(C_INIT);
    state.target.z = 5.0F;
    CHECK_INT(camera_turn(&to), FALSE);
    CHECK_NEAR(state.target.z, 4.5F, 1e-5F);
    CHECK_INT(camera_turn(&to), TRUE);
    state.target.z = 0.0F;
    CHECK_INT(camera_turn(&to), TRUE);
    CHECK_FLOAT(state.target.z, 0.0F);
}

/* ---- its shake ----------------------------------------------------------- */

TEST(a_shake_lifts_the_view_and_lets_it_down)
{
    int i;

    begin(C_LASER1);
    run(400);
    egg_viper_camera_shake();
    run(1);
    CHECK_FLOAT(state.pos.y, 43.0F);
    for (i = 0; i < 26; i++) {
        run(1);
        CHECK_NEAR(state.pos.y, 43.0F + shake_heights[i], 1e-4F);
        CHECK_NEAR(state.target.y, 33.0F + shake_heights[i], 1e-4F);
        CHECK(shake_heights[i] != 0.0F);
        CHECK_FLOAT(steady_pos_y, 43.0F);
        if (i == 5) {
            egg_viper_camera_shake(); /* another waits for the end */
        }
    }
    run(1);
    CHECK_FLOAT(state.pos.y, 43.0F);
    run(1);
    CHECK_NEAR(state.pos.y, 53.0F, 1e-4F);
    egg_viper_camera_shake();
    egg_viper_camera_reset();
    run(3);
    CHECK_FLOAT(state.pos.y, 43.0F);
}
