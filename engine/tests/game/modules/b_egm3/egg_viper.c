/* modules/b_egm3/egg_viper.c: the Egg Viper himself: his step, his scripts,
 * each of his modes from start to end, and the paths he flies */
#include "check.h"

#include "b_egm3/egg_viper.c"

#include "modules/b_egm3/viper.h"

/* ---- turning and flying -------------------------------------------------- */

TEST(an_angle_nears_another_the_short_way)
{
    CHECK_INT(egg_viper_angle_approach(0, 0x100, 0x200), 0x100);
    CHECK_INT(egg_viper_angle_approach(0, 0x200, 0x200), 0x200);
    CHECK_INT(egg_viper_angle_approach(0, 0x4000, 0x100), 0x100);
    CHECK_INT(egg_viper_angle_approach(0x4000, 0, 0x100), 0x3f00);
    CHECK_INT(egg_viper_angle_approach(0x100, 0xff00, 0x80), 0x80);
    CHECK_INT(egg_viper_angle_approach(0xff80, 0x4000, 0x100), 0x80);
    CHECK_INT(egg_viper_angle_approach(0xff80, 0x40, 0x100), 0x40);
    CHECK_INT(egg_viper_angle_approach(-0x80, 0x40, 0x100), 0x40);
    /* half a turn off, he goes toward 0 */
    CHECK_INT(egg_viper_angle_approach(0x8000, 0, 0x100), 0x8100);
    CHECK_INT(egg_viper_angle_approach(0, 0x8000, 0x100), 0xff00);
}

TEST(a_curve_goes_through_its_points)
{
    NJS_POINT3 pos;
    int i;

    egg_viper_spline_init(&entrance_path);
    CHECK_FLOAT(entrance_knots[0], 0.0F);
    CHECK_FLOAT(entrance_knots[4], 1.0F);
    CHECK_FLOAT(entrance_ddy[0], 0.0F);
    CHECK_FLOAT(entrance_ddy[4], 0.0F);
    for (i = 0; i < 5; i++) {
        CHECK(i == 0 || entrance_knots[i] > entrance_knots[i - 1]);
        egg_viper_spline_point(&entrance_path, entrance_knots[i], &pos);
        CHECK_FLOAT(pos.x, 0.0F);
        CHECK_NEAR(pos.y, entrance_y[i], 0.01F);
        CHECK_NEAR(pos.z, entrance_z[i], 0.01F);
    }
}

TEST(points_on_a_line_give_the_line)
{
    static Float x[4] = {0.0F, 10.0F, 20.0F, 40.0F};
    static Float y[4] = {5.0F, 5.0F, 5.0F, 5.0F};
    static Float knots[4], ddx[4], ddy[4], ddz[4];
    struct egg_viper_spline line = {x, y, y, knots, ddx, ddy, ddz, 4};
    NJS_POINT3 pos;
    int i;

    egg_viper_spline_init(&line);
    CHECK_FLOAT(knots[1], 0.25F);
    for (i = 0; i <= 10; i++) {
        egg_viper_spline_point(&line, i * 0.1F, &pos);
        CHECK_NEAR(pos.x, i * 4.0F, 1e-4F);
        CHECK_FLOAT(pos.y, 5.0F);
    }
}

TEST(he_moves_straight_and_stops_there)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F}, target = {0.0F, 3.0F, 4.0F};

    CHECK_INT(move_to(&pos, &target, 2.0F), 0);
    CHECK_NEAR(pos.y, 1.2F, 1e-5F);
    CHECK_NEAR(pos.z, 1.6F, 1e-5F);
    CHECK_INT(move_to(&pos, &target, 3.0F), 1);
    CHECK_FLOAT(pos.y, 3.0F);
    CHECK_FLOAT(pos.z, 4.0F);
    CHECK_INT(move_to(&pos, &target, 0.0F), 1);
}

TEST(he_flies_the_way_he_faces_as_he_turns)
{
    NJS_POINT3 target = {100.0F, 0.0F, 0.0F};

    viper_begin(VIPER_LASER2);
    CHECK_INT(viper_fly_to(VIPER_BODY, &own, &target, 0x1000, 4.0F), 0);
    CHECK_INT(VIPER_BODY->ang.y, 0x1000); /* 0x4000 is the target's way */
    CHECK_NEAR(VIPER_BODY->pos.x, 4.0F * njSin(0x1000), 1e-4F);
    CHECK_NEAR(VIPER_BODY->pos.z, 4.0F * njCos(0x1000), 1e-4F);
    CHECK_FLOAT(own.moved.x, VIPER_BODY->pos.x);
    VIPER_BODY->pos.x = 93.0F;
    VIPER_BODY->pos.z = 0.0F;
    CHECK_INT(viper_fly_to(VIPER_BODY, &own, &target, 0x8000, 4.0F), 1);
    CHECK_NEAR(VIPER_BODY->pos.x, 97.0F, 1e-3F); /* within a step of it */
    target.x = 97.0F;
    target.y = 50.0F;
    viper_fly_to(VIPER_BODY, &own, &target, 0x8000, 4.0F);
    CHECK_INT(VIPER_BODY->ang.x & 0xffff, 0xc000); /* up */
    CHECK_NEAR(VIPER_BODY->pos.y, 4.0F, 1e-3F);
}

TEST(his_guns_turn_with_him)
{
    NJS_POINT3 pos;

    viper_begin(VIPER_LASER2);
    VIPER_BODY->pos.x = 100.0F;
    VIPER_BODY->ang.y = 0x4000;
    viper_muzzle(VIPER_BODY, &pos);
    CHECK_NEAR(pos.x, 159.4F, 1e-3F);
    CHECK_NEAR(pos.y, -8.27F, 1e-3F);
    viper_ball_point(VIPER_BODY, &pos);
    CHECK_NEAR(pos.x, 30.0F, 1e-3F);
    CHECK_NEAR(pos.y, 2.0F, 1e-3F);
}

/* ---- his scripts --------------------------------------------------------- */

static int next_mode(void)
{
    viper_next_mode(VIPER_BODY, &own);
    return VIPER_BODY->mode;
}

TEST(a_script_repeats_until_he_is_hit)
{
    viper_begin(VIPER_WAIT);
    own.step = 0;
    CHECK_INT(next_mode(), VIPER_LASER1);
    CHECK_INT(next_mode(), VIPER_ENERGY);
    CHECK_INT(next_mode(), VIPER_LASER1);
    CHECK_INT(next_mode(), VIPER_LASER1); /* its first mode, twice */
    CHECK_INT(next_mode(), VIPER_ENERGY);
    script_next = TRUE;
    CHECK_INT(next_mode(), VIPER_LASER1);
    CHECK_INT(own.script, 1);
    CHECK_INT(script_next, FALSE);
    CHECK_INT(next_mode(), VIPER_LASER1);
    CHECK_INT(next_mode(), VIPER_LASER2);
    CHECK_INT(next_mode(), VIPER_ENERGY);
}

TEST(the_scripts_go_on_and_round_to_the_first)
{
    static const Sint8 first[18] = {
        VIPER_LASER1, VIPER_LASER1, VIPER_LASER1, VIPER_LASER1, VIPER_LASER1,
        VIPER_HAKAID, VIPER_HAKAI,  VIPER_HAKAI,  VIPER_HAKAI,  VIPER_HAKAI,
        VIPER_HAKAI,  VIPER_HAKAI,  VIPER_HAKAI,  VIPER_HAKAI,  VIPER_HAKAI,
        VIPER_HAKAI,  VIPER_HAKAI,  VIPER_HAKAI};
    int i, calls;

    viper_begin(VIPER_WAIT);
    for (i = 1; i <= 18; i++) {
        script_next = TRUE;
        for (calls = 0; script_next; calls++) {
            next_mode();
            CHECK(calls < 6);
        }
        CHECK_INT(own.script, i % 18);
        CHECK_INT(VIPER_BODY->mode, first[i % 18]);
    }
}

/* ---- his step ------------------------------------------------------------ */

TEST(a_hit_on_eggman_costs_one)
{
    viper_begin(VIPER_MAX);
    VIPER_BODY->submode = 2;
    own.motion = &motion_of_41;
    own.flags = VIPER_HIT;
    egg_viper_step(VIPER);
    CHECK_INT(health, 6);
    CHECK_INT(last_health, 7);
    CHECK_FLOAT(life_gauge_health, 6.0F);
    CHECK_INT(own.flags, 0);
    CHECK_INT(hit_wait, 30);
    CHECK_INT(hit_burst, TRUE);
    CHECK_INT(script_next, TRUE);
    CHECK_INT(egg_viper_energy_time, 10);
    CHECK_PTR(children[FIRST].task.step, hit_flash_step);
    CHECK_LOG("voice 174;");
    CHECK_INT(registered, 1);
    own.flags = VIPER_HELD_OFF;
    VIPER_BODY->flags = COLLISION_DAMAGED; /* his own shapes */
    egg_viper_step(VIPER);
    CHECK_INT(health, 6);
    CHECK_INT(VIPER_BODY->flags, 0);
    CHECK_INT(registered, 1);
    CHECK_LOG("");
}

TEST(the_last_hit_breaks_him)
{
    viper_begin(VIPER_BOOMP);
    VIPER_BODY->submode = 2;
    own.flags = VIPER_HIT;
    health = 1;
    egg_viper_step(VIPER);
    CHECK_LOG("voice 177;");
    CHECK_INT(VIPER_BODY->mode, VIPER_BREAK);
    CHECK_INT(VIPER_BODY->submode, 0);
}

TEST(his_step_keeps_his_nodes_places)
{
    static NJS_OBJECT child, sibling, grandchild, body;

    viper_begin(VIPER_MAX);
    memset(&body, 0, sizeof body);
    body.scl[0] = body.scl[1] = body.scl[2] = 1.0F;
    child = grandchild = sibling = body;
    body.child = &child;
    child.pos[0] = 10.0F;
    child.ang[1] = 0x4000;
    child.child = &grandchild;
    child.sibling = &sibling;
    grandchild.pos[2] = 5.0F;
    sibling.pos[1] = 7.0F;
    njUnitMatrix(NULL);
    egg_viper_tree_matrices(&body, egg_viper_matrices);
    CHECK_FLOAT(egg_viper_matrices[1][12], 10.0F);
    CHECK_NEAR(egg_viper_matrices[2][12], 15.0F, 1e-5F); /* in child's turn */
    CHECK_NEAR(egg_viper_matrices[3][12], 0.0F, 1e-5F);
    CHECK_FLOAT(egg_viper_matrices[3][13], 7.0F);
    CHECK_INT(_stack_size_, 1); /* as it was */
    egg_viper_tree_matrices(&grandchild, egg_viper_matrices);
    CHECK_FLOAT(egg_viper_matrices[0][14], 5.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(eggman_keeps_quiet_under_a_hint)
{
    int i;

    viper_begin(VIPER_WAIT);
    eggman_say_once(LINE_RIDDEN);
    eggman_say_once(LINE_RIDDEN);
    eggman_say(LINE_LEAVE);
    eggman_say(LINE_LEAVE);
    CHECK_LOG("voice 179;voice 175;voice 175;");
    hint_show(HINT_GATHER);
    CHECK_LOG("hint 864;");
    STEP_CHILD(FIRST);
    eggman_say(LINE_LEAVE);
    eggman_say_once(LINE_OPEN);
    CHECK_LOG("");
    for (i = 1; i < 120; i++) {
        CHECK_INT(killed, 0);
        STEP_CHILD(FIRST);
    }
    CHECK_INT(killed, 1);
    children[FIRST].task.destructor(&children[FIRST].task);
    eggman_say_once(LINE_OPEN); /* not lost */
    CHECK_LOG("voice 788;");
}

/* ---- the start ----------------------------------------------------------- */

TEST(he_comes_in_once_the_camera_is_round)
{
    int steps;

    viper_begin(VIPER_INIT);
    egg_viper_start_ang = 0x1000;
    health = 0;
    viper_modes[VIPER_INIT](VIPER);
    CHECK_INT(VIPER_BODY->mode, VIPER_WAIT);
    CHECK_INT(health, 7);
    CHECK_FLOAT(VIPER_BODY->pos.y, 100.0F);
    CHECK_INT(VIPER_BODY->ang.y, 0x1000);
    CHECK(children[0].shapes[2].flags & SHAPE_OFF);
    CHECK(!(children[0].shapes[1].flags & SHAPE_OFF));
    camera_swing_done = 0;
    viper_modes[VIPER_WAIT](VIPER);
    viper_modes[VIPER_WAIT](VIPER);
    CHECK_LOG("");
    CHECK_INT(pads_on, 0);
    camera_swing_done = 1;
    viper_modes[VIPER_WAIT](VIPER);
    CHECK_LOG("sound 1eb;");
    CHECK_INT(pads_on, 1);
    steps = viper_until(4);
    CHECK_NEAR(steps, 240, 1);
    CHECK_NEAR(VIPER_BODY->pos.y, -300.0F, 5.0F);
    CHECK_INT(viper_until(-1), 120);
    CHECK_INT(VIPER_BODY->mode, VIPER_LASER1);
}

/* ---- the lasers ---------------------------------------------------------- */

TEST(laser1_passes_twice_and_arcs_over_player_0)
{
    Float top = -999.0F;
    int steps = 0, firing = 0;

    viper_begin(VIPER_LASER1);
    hero.pos.x = 50.0F;
    viper_modes[VIPER_LASER1](VIPER);
    CHECK_INT(VIPER_BODY->submode, 1); /* the camera first */
    egg_viper_camera_ready = TRUE;
    viper_modes[VIPER_LASER1](VIPER);
    CHECK_INT(egg_viper_camera_ready, FALSE);
    CHECK_FLOAT(VIPER_BODY->pos.x, 100.0F);
    CHECK_FLOAT(VIPER_BODY->pos.y, -150.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, -550.0F);
    CHECK_INT(viper_until(5), 22); /* 16 a step to within 200 */
    CHECK_FLOAT(VIPER_BODY->pos.z, -198.0F);
    while (VIPER_BODY->mode == VIPER_LASER1) {
        viper_modes[VIPER_LASER1](VIPER);
        firing += (own.flags & VIPER_FIRING) != 0;
        if (VIPER_BODY->pos.y > top) {
            top = VIPER_BODY->pos.y;
        }
        CHECK(++steps < 2000);
    }
    CHECK_NEAR(top, 90.0F, 0.1F);
    CHECK_INT(firing, 240); /* 121 steps an arc, but its last */
    CHECK_LOG("sound 1eb;voice 176;sound 1eb;voice 176;");
    CHECK_INT(VIPER_BODY->mode, VIPER_ENERGY);
    CHECK(VIPER_BODY->pos.y < -550.0F);
}

TEST(laser1_comes_from_player_0s_side)
{
    viper_begin(VIPER_LASER1);
    hero.pos.x = -1.0F;
    hero.pos.z = 1.0F;
    egg_viper_camera_ready = TRUE;
    viper_modes[VIPER_LASER1](VIPER);
    CHECK_FLOAT(VIPER_BODY->pos.x, -100.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, 550.0F);
    viper_until(5);
    CHECK_FLOAT(own.moved.z, -16.0F);
}

TEST(laser2_rises_beside_player_0_and_aims_one)
{
    viper_begin(VIPER_LASER2);
    hero.pos.x = -1.0F;
    hero.pos.y = 15.0F;
    hero.pos.z = 33.0F;
    CHECK_INT(viper_until(3), 120);
    viper_modes[VIPER_LASER2](VIPER);
    CHECK_FLOAT(VIPER_BODY->pos.z, 33.0F);
    CHECK_NEAR(VIPER_BODY->pos.x, -50.1F, 1e-3F);
    CHECK_INT(VIPER_BODY->ang.y, 0xc000);
    CHECK_INT(egg_viper_camera_next, TRUE);
    egg_viper_camera_next = FALSE;
    viper_until(5);
    CHECK_FLOAT(VIPER_BODY->pos.y, 80.0F);
    CHECK_LOG("sound 1eb;");
    viper_until(9);
    CHECK_INT(VIPER_BODY->ang.y, own.target_ang_y); /* faces player 0 */
    CHECK_NEAR(VIPER_BODY->ang.y, 0x4000, 0x10);
    CHECK_INT(made, FIRST);
    CHECK_INT(viper_until(11), 30);
    CHECK_PTR(children[FIRST].task.step, charge_step);
    CHECK_INT(viper_until(13), 120);
    CHECK_PTR(children[FIRST + 1].task.step, laser_step);
    CHECK_INT(CHILD(FIRST + 1)->tick, LASER_AIMED);
    CHECK_LOG("sound 1e8;");
    CHECK_INT(egg_viper_camera_next, FALSE);
    viper_until(-1);
    CHECK_LOG("voice 175;");
    CHECK_INT(egg_viper_camera_next, TRUE);
    CHECK_NEAR(VIPER_BODY->pos.x, -500.0F, 16.0F);
    CHECK_NEAR(VIPER_BODY->pos.y, -550.0F, 16.0F);
}

TEST(laser3_fires_every_20_steps_on_its_pass)
{
    int i;

    viper_begin(VIPER_LASER3);
    hero.pos.x = 100.0F; /* side 2: from z -640 to 360 */
    hero.pos.z = -1.0F;
    viper_until(9);
    CHECK_INT(own.side, 2);
    CHECK_INT(VIPER_BODY->ang.x, 0);
    CHECK_LOG("sound 1eb;");
    CHECK_NEAR(VIPER_BODY->pos.x, 260.0F, 4.0F);
    CHECK_NEAR(VIPER_BODY->pos.z, -640.0F, 4.0F);
    viper_until(11);
    CHECK_NEAR(VIPER_BODY->pos.z, 0.0F, 5.0F); /* past player 0 */
    CHECK_LOG("voice 180;");
    CHECK_NEAR(made - FIRST, 580 / 80, 1);
    for (i = FIRST; i < made; i++) {
        CHECK_PTR(children[i].task.step, laser_step);
        CHECK_INT(CHILD(i)->tick, LASER_PASSING);
    }
    viper_until(-1);
    CHECK_NEAR(VIPER_BODY->pos.x, 660.0F, 8.0F);
    CHECK_NEAR(VIPER_BODY->pos.y, -400.0F, 8.0F);
}

TEST(laser3_comes_from_any_of_four_corners)
{
    int side;

    for (side = 0; side < 4; side++) {
        viper_begin(VIPER_LASER3);
        hero.pos.x = side & 2 ? 0.0F : -1.0F;
        hero.pos.z = side & 1 ? 0.0F : -1.0F;
        viper_until(5);
        CHECK_INT(own.side, side);
        CHECK_FLOAT(VIPER_BODY->pos.x, side & 2 ? 260.0F : -260.0F);
        CHECK_FLOAT(VIPER_BODY->pos.z, side & 1 ? 680.0F : -680.0F);
    }
}

/* ---- the energy ball ----------------------------------------------------- */

static void open_his_back(void)
{
    viper_begin(VIPER_ENERGY);
    hero.pos.z = 40.0F;
    viper_until(9);
    CHECK_LOG("sound 1eb;sound 1ed;");
    CHECK_FLOAT(VIPER_BODY->pos.x, 100.0F);
    CHECK_FLOAT(VIPER_BODY->pos.y, 40.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, 40.0F);
    CHECK_INT(VIPER_BODY->ang.x, 0);
    CHECK_INT(VIPER_BODY->ang.y, 0xc000); /* his back to player 0 */
    viper_modes[VIPER_ENERGY](VIPER);
    CHECK_LOG("voice 788;");
    CHECK_PTR(children[FIRST].task.step, eggman_energy_step);
    CHECK_INT(own.flags, VIPER_BACK_OPEN | VIPER_GENTLE_THROW);
    CHECK(children[0].shapes[1].flags & SHAPE_OFF);
    CHECK_INT(energy_misses, 1);
}

TEST(unhit_he_gathers_a_ball_and_throws_it)
{
    open_his_back();
    children[0].shapes[2].flags = SHAPE_OFF;
    CHECK_INT(viper_until(11), 239);
    viper_until(13);
    CHECK_LOG("sound 1eb;");
    CHECK_NEAR(VIPER_BODY->pos.x, -90.0F, 3.0F); /* across to the other side */
    CHECK_INT(own.flags, VIPER_BACK_OPEN);
    CHECK_INT(viper_until(15), 420);
    CHECK_LOG("held 1ef;voice 789;");
    CHECK_PTR(children[FIRST + 1].task.step, gather_step);
    CHECK_INT(own.flags,
              VIPER_BACK_OPEN | VIPER_GATHERING | VIPER_SEGMENTS_HANG);
    CHECK_INT(viper_until(17), 10);
    CHECK_PTR(children[FIRST + 2].task.step, ball_step);
    CHECK_INT(own.flags, VIPER_BACK_OPEN | VIPER_SEGMENTS_HANG);
    viper_until(-1);
    CHECK_LOG("stop;");
    CHECK(children[0].shapes[2].flags & SHAPE_OFF);
    CHECK(!(children[0].shapes[1].flags & SHAPE_OFF));
    CHECK_INT(own.flags, 0);
    CHECK_INT(egg_viper_camera_next, FALSE);
    CHECK_NEAR(VIPER_BODY->pos.y, -400.0F, 4.0F);
    CHECK_INT(energy_misses, 1);
}

TEST(a_hit_at_any_time_makes_him_withdraw)
{
    static const struct {
        int submode, count;
        Bool camera;
    } cases[] = {
        {10, 60, FALSE}, {12, 0, TRUE}, {14, 150, TRUE}, {16, 150, TRUE}};
    int i, tasks;

    for (i = 0; i < 4; i++) {
        open_his_back();
        if (cases[i].submode > 10) {
            viper_until(cases[i].submode);
        }
        CHECK_INT(VIPER_BODY->submode, cases[i].submode);
        tasks = made;
        own.flags |= VIPER_HIT;
        viper_modes[VIPER_ENERGY](VIPER);
        CHECK_INT(VIPER_BODY->submode, 17);
        CHECK_INT(energy_misses, 0);
        CHECK_INT(egg_viper_camera_next, cases[i].camera);
        CHECK_INT(made, tasks + (cases[i].count != 0));
        if (cases[i].count) {
            CHECK_PTR(children[tasks].task.step, pads_hold_step);
            CHECK_INT(CHILD(tasks)->vars.l[0], cases[i].count);
        }
        own.flags &= ~VIPER_HIT;
        viper_modes[VIPER_ENERGY](VIPER);
        CHECK(own.flags & VIPER_HELD_OFF);
        viper_until(-1);
        CHECK_INT(own.flags & VIPER_HELD_OFF, 0);
    }
}

TEST(after_three_misses_and_a_retry_a_hint_shows)
{
    open_his_back();
    retries = 1;
    energy_misses = 3;
    viper_until(15);
    CHECK_LOG("sound 1eb;held 1ef;hint 864;"); /* for his line */
    open_his_back();
    retries = 1;
    energy_misses = 2;
    viper_until(15);
    CHECK_LOG("sound 1eb;held 1ef;voice 789;");
}

/* ---- the needles' attack ------------------------------------------------- */

TEST(boomp_takes_his_place_over_an_end)
{
    int side;

    for (side = 0; side < 4; side++) {
        viper_begin(VIPER_BOOMP);
        VIPER_BODY->flags = COLLISION_DAMAGED;
        hero.pos.x = side & 2 ? 0.0F : -1.0F;
        hero.pos.z = side & 1 ? 0.0F : 1.0F;
        viper_until(-1);
        CHECK_INT(VIPER_BODY->flags, 0);
        CHECK_NEAR(VIPER_BODY->pos.x, side & 2 ? 260.0F : -260.0F, 4.0F);
        CHECK_NEAR(VIPER_BODY->pos.y, 80.0F, 4.0F);
        CHECK_NEAR(VIPER_BODY->pos.z, side & 1 ? 580.0F : -580.0F, 4.0F);
        CHECK_LOG("sound 1eb;");
        CHECK_INT(egg_viper_camera_next, TRUE);
    }
}

/* his nose open over the row, player 0 300 ahead of him */
static void open_his_front(void)
{
    viper_begin(VIPER_BOOM);
    VIPER_BODY->pos.x = 260.0F;
    VIPER_BODY->pos.z = -400.0F;
    VIPER_BODY->ang.x = 0x300;
    hero.pos.x = 260.0F;
    hero.pos.z = -100.0F;
    CHECK_INT(viper_until(4), 4); /* he levels first, 0x16c a step */
    CHECK(needle_own[0].flags & PART_GO);
    CHECK(needle_own[1].flags & PART_GO);
    viper_modes[VIPER_BOOM](VIPER);
    needle_own[0].flags = 0;
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(VIPER_BODY->submode, 4); /* both out */
    needle_own[1].flags = 0;
    CHECK_INT(viper_until(7), 21); /* 0.5 a step */
    CHECK_PTR(children[FIRST].task.step, eggman_boom_step);
    CHECK_LOG("sound 1ed;");
    CHECK(own.flags & VIPER_FRONT_OPEN);
}

TEST(his_needles_strike_in_turn_ahead)
{
    int i;

    open_his_front();
    CHECK_INT(own.side, 3);
    for (i = 0; i < 4; i++) {
        viper_modes[VIPER_BOOM](VIPER);
        CHECK_INT(needle_own[i & 1].flags, PART_GO);
        CHECK_INT(needle_own[!(i & 1)].flags, 0);
        CHECK_INT(VIPER_BODY->submode, 9);
        needle_own[i & 1].flags = 0; /* it has struck */
        viper_modes[VIPER_BOOM](VIPER);
        CHECK_INT(VIPER_BODY->submode, 8);
    }
    CHECK_LOG("voice 180;");
    CHECK_FLOAT(VIPER_BODY->pos.z, -392.0F); /* 1 a step */
    hero.pos.z = VIPER_BODY->pos.z + 150.0F; /* too near to strike */
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(needle_own[0].flags, 0);
    own.flags |= VIPER_RIDDEN;
    viper_modes[VIPER_BOOM](VIPER);
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_LOG("voice 179;");
}

TEST(he_leaves_as_the_floor_ends_or_he_is_hit)
{
    open_his_front();
    floor_to = VIPER_BODY->pos.z + 120.0F; /* the panel ahead */
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(VIPER_BODY->submode, 12);
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(needle_own[0].flags & PART_RETURN, PART_RETURN);
    CHECK_INT(own.flags & VIPER_FRONT_OPEN, 0);
    CHECK_LOG("voice 180;sound 1ed;");
    viper_until(15);
    CHECK_INT(egg_viper_camera_next, FALSE);
    viper_until(17);
    CHECK_INT(egg_viper_camera_next, TRUE);
    viper_until(-1);
    CHECK_FLOAT(VIPER_BODY->pos.x, 560.0F);
    CHECK_FLOAT(VIPER_BODY->pos.y, -400.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, -480.0F);
    open_his_front();
    own.flags |= VIPER_HIT;
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(VIPER_BODY->submode, 12);
}

TEST(passed_he_waits_out_a_hit)
{
    open_his_front();
    viper_modes[VIPER_BOOM](VIPER);
    hero.pos.z = VIPER_BODY->pos.z - 5.0F;
    needle_own[0].flags = 0;
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(VIPER_BODY->submode, 10);
    hit_wait = 2;
    viper_modes[VIPER_BOOM](VIPER);
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(VIPER_BODY->submode, 11);
    hit_wait = 0;
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_INT(VIPER_BODY->submode, 12);
}

TEST(with_one_left_eggman_says_so_once)
{
    viper_begin(VIPER_BOOM);
    health = 1;
    viper_modes[VIPER_BOOM](VIPER);
    VIPER_BODY->submode = 0;
    viper_modes[VIPER_BOOM](VIPER);
    CHECK_LOG("voice 178;");
}

/* ---- the floor's end ----------------------------------------------------- */

TEST(hakaid_sweeps_the_other_row)
{
    int breaks = 0, steps = 0;

    viper_begin(VIPER_HAKAID);
    own.script = 5;
    hero.pos.x = 1.0F;
    VIPER_BODY->pos.z = -1.0F;
    CHECK_INT(viper_until(3), 60);
    CHECK_LOG("voice 173;");
    CHECK_INT(egg_viper_camera_next, TRUE);
    CHECK_PTR(hakaid_path.z, hakaid_z_up);
    while (VIPER_BODY->mode == VIPER_HAKAID) {
        viper_modes[VIPER_HAKAID](VIPER);
        breaks += strncmp(fight_log, "break -260", 10) == 0;
        fight_log[0] = 0;
        CHECK_NEAR(VIPER_BODY->pos.x, -260.0F, 0.01F);
        CHECK(++steps < 500);
    }
    CHECK_NEAR(steps, 300, 1);
    CHECK_INT(breaks, steps);
    CHECK_NEAR(VIPER_BODY->pos.z, 840.0F, 10.0F);
    CHECK_INT(own.script, 6); /* on without a hit */
    CHECK_INT(VIPER_BODY->mode, VIPER_HAKAI);
}

TEST(hakai_breaks_two_panels_from_below)
{
    viper_begin(VIPER_HAKAI);
    own.script = 6;
    hero.pos.x = 1.0F;
    hero.pos.z = -10.0F; /* before the row's middle: from its far end */
    floor_to = 200.0F;
    viper_until(3);
    CHECK_FLOAT(VIPER_BODY->pos.x, 260.0F);
    CHECK_FLOAT(VIPER_BODY->pos.y, -200.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, 180.0F); /* the last one standing */
    CHECK_INT(viper_until(5), 90);
    viper_until(9);
    CHECK_FLOAT(VIPER_BODY->pos.y, -100.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, 120.0F);
    CHECK_LOG("sound 1eb;");
    viper_until(-1);
    CHECK_LOG("break 260 180;break 260 60;");
    CHECK_FLOAT(VIPER_BODY->pos.y, 80.0F);
    CHECK_INT(VIPER_BODY->mode, VIPER_BOOM);
}

TEST(hakai_comes_from_the_end_away_from_player_0)
{
    viper_begin(VIPER_HAKAI);
    hero.pos.x = -1.0F;
    hero.pos.z = 10.0F;
    viper_until(3);
    CHECK_FLOAT(VIPER_BODY->pos.x, -260.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, -420.0F);
}

TEST(with_no_floor_hakai_is_passed_over)
{
    viper_begin(VIPER_HAKAI);
    own.script = 6;
    row_middle = FLOOR_NONE_STANDING;
    CHECK_INT(viper_until(-1), 1);
    CHECK_INT(VIPER_BODY->mode, VIPER_BOOM);
    viper_begin(VIPER_HAKAI);
    own.script = 6;
    floor_to = floor_from - 1.0F; /* none under him either */
    CHECK_INT(viper_until(-1), 1);
}

/* ---- his end ------------------------------------------------------------- */

TEST(broken_he_flies_twice_round_and_dives_at_player_0)
{
    viper_begin(VIPER_BREAK);
    hero.pos.x = 100.0F;
    hero.pos.z = 10.0F;
    VIPER_BODY->pos.x = -260.0F; /* over a row, as the last hit finds him */
    VIPER_BODY->pos.y = 80.0F;
    VIPER_BODY->pos.z = -100.0F;
    CHECK_INT(viper_until(3), 60);
    CHECK_PTR(children[FIRST].task.step, parts_fall_step);
    CHECK_PTR(children[FIRST + 1].task.step, defeat_flash_step);
    CHECK_INT(own.flags, VIPER_BREAKING);
    CHECK_INT(pads_off, 1);
    CHECK_INT(VIPER_BODY->ang.z, (60 * 0x800) & 0xffff);
    viper_until(5);
    CHECK_INT(pads_on, 1);
    viper_until(7);
    CHECK_PTR(children[FIRST + 2].task.step, segments_fall_step);
    CHECK_LOG("hint 863;"); /* at the second end */
    CHECK_FLOAT(VIPER_BODY->pos.z, 480.0F);
    CHECK_INT(viper_until(9), 120);
    CHECK_FLOAT(VIPER_BODY->pos.x, 260.0F);
    CHECK_FLOAT(VIPER_BODY->pos.y, 15.0F);
    CHECK_FLOAT(VIPER_BODY->pos.z, 120.0F); /* the panel's end past him */
    CHECK_LOG("sound 1eb;break 260 120;");
    CHECK_INT(viper_until(11), 180);
    CHECK_NEAR(VIPER_BODY->pos.x, 0.0F, 0.1F);
    CHECK_NEAR(VIPER_BODY->pos.y, -400.0F, 12.0F);
    CHECK_INT(own.flags & VIPER_GONE, 0);
    CHECK_INT(viper_until(13), 300);
    CHECK(own.flags & VIPER_GONE);
    CHECK_LOG("held 1fa;");
    viper_modes[VIPER_BREAK](VIPER);
    viper_modes[VIPER_BREAK](VIPER);
    CHECK_LOG("clear;"); /* once */
    CHECK_INT(pads_on, 2);
    CHECK_INT(pads_off, 2);
}

TEST(a_place_inside_his_turning_circle_is_never_reached)
{
    NJS_POINT3 target = {0.0F, 0.0F, 0.0F};
    int i, came = 0;

    viper_begin(VIPER_BREAK);
    VIPER_BODY->pos.x = 15.0F; /* 4 a step and 10 degrees turn in 23 */
    for (i = 0; i < 2000; i++) {
        came += viper_fly_to(VIPER_BODY, &own, &target, 0x71c, 4.0F);
    }
    CHECK_INT(came, 0);
}

TEST(the_debug_mode_plays_his_motions_round)
{
    viper_begin(VIPER_MAX);
    CHECK_INT(viper_until(3), 10);
    CHECK_PTR(own.shape, &motion_of_11);
    CHECK_INT(viper_until(5), 10);
    CHECK_PTR(own.shape, NULL);
    CHECK_INT(viper_until(7), 10);
    viper_modes[VIPER_MAX](VIPER);
    CHECK_INT(VIPER_BODY->submode, 0);
}
