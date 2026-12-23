/* src/camera/modes.c's steps from SURVEY on: the turn of a vector, the
 * pad's look round, the cart's views and its keys and orbit, the
 * KNUCKLES follow (its target, its trail start, the pitch, the triggers,
 * the distance and the camera above player 0), the short ease the triggers
 * take, the fishing point, TWO_HARES, the SONIC modes (their states, the
 * slide, the drift and the sweep that sets the slide), FIXED, NEWFOLLOW,
 * LEAVE, the work's view, FOLLOW_G by gravity, E103 and the US trail */
/* the US side of camera_step_board hands njPushMatrix _unit_matrix_ itself,
 * an array where the matrix's address is wanted (src/camera/modes.c:1076).
 * it decays to the same address, which SHC takes without a word; clang
 * makes the mismatch an error */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wincompatible-pointer-types"
#include "camera/modes.c"
#pragma clang diagnostic pop

#include "modes_fakes.h"

static struct camera_view view;

static void follow_setup(void)
{
    setup();
    memset(&view, 0, sizeof view);
    record.consts.eye_height = 10.0F;
}

/* ---- turn_vector ----------------------------------------------------------- */

static NJS_VECTOR turned(int x, int y, int z, Float vx, Float vy, Float vz)
{
    struct angles ang;
    NJS_VECTOR v;

    ang.x = x;
    ang.y = y;
    ang.z = z;
    v.x = vx;
    v.y = vy;
    v.z = vz;
    turn_vector(&ang, &v);
    return v;
}

TEST(a_vector_turns_about_y_then_x_then_z)
{
    NJS_VECTOR v;

    setup();
    v = turned(0, 0x4000, 0, 0.0F, 0.0F, 1.0F);
    CHECK_POINT(v, 1.0F, 0.0F, 0.0F);
    v = turned(0x4000, 0, 0, 0.0F, 0.0F, 1.0F);
    CHECK_POINT(v, 0.0F, -1.0F, 0.0F);
    v = turned(0, 0, 0x4000, 1.0F, 0.0F, 0.0F);
    CHECK_POINT(v, 0.0F, 1.0F, 0.0F);
    v = turned(0x4000, 0x4000, 0, 0.0F, 0.0F, 1.0F);
    CHECK_POINT(v, 1.0F, 0.0F, 0.0F);
    v = turned(0, 0x4000, 0x4000, 0.0F, 0.0F, 1.0F);
    CHECK_POINT(v, 0.0F, 1.0F, 0.0F);
    v = turned(0x4000, 0, 0x4000, 0.0F, 0.0F, 1.0F);
    CHECK_POINT(v, 1.0F, 0.0F, 0.0F);
    v = turned(0, 0, 0, 2.0F, 3.0F, 4.0F);
    CHECK_POINT(v, 2.0F, 3.0F, 4.0F);
}

TEST(a_vector_turns_from_the_unit_matrix_and_leaves_the_current_one)
{
    NJS_VECTOR v;
    NJS_VECTOR one = {1.0F, 2.0F, 3.0F};

    setup();
    njScale(NULL, 3.0F, 3.0F, 3.0F);
    v = turned(0, 0x4000, 0, 0.0F, 0.0F, 1.0F);
    CHECK_POINT(v, 1.0F, 0.0F, 0.0F);
    njCalcVector(NULL, &one, &one);
    CHECK_POINT(one, 3.0F, 6.0F, 9.0F);
}

/* ---- SURVEY ---------------------------------------------------------------- */

/* player 0 at 1, 2, 3, facing ang_y */
static void survey_setup(int ang_y)
{
    follow_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    player.ang.y = ang_y;
    record.consts.eye_height = 5.0F;
}

TEST(survey_starts_behind_and_above_the_eyes)
{
    survey_setup(0x4000);
    camera_state_record.ang_z = 7;
    camera_step_survey(&view);
    CHECK(traced("sweep:4@1,7,3+0,10,-10"));
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, -7.0F);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0x8000);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_at_angles, 1);
}

TEST(survey_starts_at_the_eyes_where_the_way_back_is_walled)
{
    survey_setup(0x4000);
    queue_sweep(TRUE, 0.5F);
    camera_step_survey(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, 3.2F);
    /* later steps keep the start's offset, and sweep no more */
    view.steps = 1;
    trace[0] = '\0';
    camera_step_survey(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, 3.2F);
    CHECK(!traced("sweep:4@1,7,3"));
    /* a new start looks again */
    view.steps = 0;
    camera_step_survey(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, -7.0F);
}

TEST(survey_starts_its_turn_over)
{
    survey_setup(0x4000);
    pads[0].on = PDD_DGT_KU | PDD_DGT_KL;
    camera_step_survey(&view);
    view.steps = 1;
    camera_step_survey(&view);
    CHECK_INT(camera_state_record.ang_x, 2 * SURVEY_TURN);
    CHECK_INT(camera_state_record.ang_y, 0x8000 + 2 * SURVEY_TURN);
    pads[0].on = 0;
    view.steps = 0;
    camera_step_survey(&view);
    CHECK_INT(camera_state_record.ang_x, 0);
    CHECK_INT(camera_state_record.ang_y, 0x8000);
}

TEST(survey_turns_the_way_player_0_faces)
{
    survey_setup(0);
    camera_step_survey(&view);
    CHECK(traced("sweep:4@1,7,3+-10,10,0"));
    CHECK_POINT(camera_state_record.pos, -9.0F, 17.0F, 3.0F);
    CHECK_INT(camera_state_record.ang_y, 0xc000);
    /* the way he faces each step, not as the mode began */
    player.ang.y = 0x4000;
    view.steps = 1;
    camera_step_survey(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, -7.0F);
    CHECK_INT(camera_state_record.ang_y, 0x8000);
    survey_setup(0x4000);
    player.ang.x = 0x4000;
    camera_step_survey(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 17.0F, 13.0F);
    survey_setup(0x4000);
    player.ang.z = 0x4000;
    camera_step_survey(&view);
    CHECK_POINT(camera_state_record.pos, -9.0F, 7.0F, -7.0F);
}

static void survey_pad(Uint32 on)
{
    survey_setup(0x4000);
    pads[0].on = on;
    camera_step_survey(&view);
}

TEST(survey_turns_by_the_d_pad)
{
    survey_pad(PDD_DGT_KU);
    CHECK_INT(camera_state_record.ang_x, SURVEY_TURN);
    survey_pad(PDD_DGT_KD);
    CHECK_INT(camera_state_record.ang_x, -SURVEY_TURN);
    survey_pad(PDD_DGT_KU | PDD_DGT_KD);
    CHECK_INT(camera_state_record.ang_x, SURVEY_TURN);
    survey_pad(PDD_DGT_KL);
    CHECK_INT(camera_state_record.ang_y, 0x8000 + SURVEY_TURN);
    CHECK_INT(camera_state_record.ang_x, 0);
    survey_pad(PDD_DGT_KR);
    CHECK_INT(camera_state_record.ang_y, 0x8000 - SURVEY_TURN);
    survey_pad(PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(camera_state_record.ang_y, 0x8000 + SURVEY_TURN);
    survey_pad(PDD_DGT_KU | PDD_DGT_KR);
    CHECK_INT(camera_state_record.ang_x, SURVEY_TURN);
    CHECK_INT(camera_state_record.ang_y, 0x8000 - SURVEY_TURN);
}

TEST(survey_pitches_no_more_than_89_degrees)
{
    int i;

    survey_pad(PDD_DGT_KU);
    view.steps = 1;
    for (i = 0; i < 43; i++) {
        camera_step_survey(&view);
    }
    CHECK_INT(camera_state_record.ang_x, 44 * SURVEY_TURN);
    camera_step_survey(&view);
    CHECK_INT(camera_state_record.ang_x, SURVEY_PITCH_MAX);
    camera_step_survey(&view);
    CHECK_INT(camera_state_record.ang_x, SURVEY_PITCH_MAX);
    pads[0].on = PDD_DGT_KD;
    camera_step_survey(&view);
    CHECK_INT(camera_state_record.ang_x, SURVEY_PITCH_MAX - SURVEY_TURN);
    for (i = 0; i < 100; i++) {
        camera_step_survey(&view);
    }
    CHECK_INT(camera_state_record.ang_x, -SURVEY_PITCH_MAX);
    pads[0].on = PDD_DGT_KU;
    camera_step_survey(&view);
    CHECK_INT(camera_state_record.ang_x, -SURVEY_PITCH_MAX + SURVEY_TURN);
}

TEST(survey_turns_round_without_bound)
{
    int i;

    survey_pad(PDD_DGT_KL);
    view.steps = 1;
    for (i = 0; i < 99; i++) {
        camera_step_survey(&view);
    }
    CHECK_INT((Uint16)camera_state_record.ang_y,
              (Uint16)(0x8000 + 100 * SURVEY_TURN));
}

#ifdef SA_US
TEST(us_survey_sweeps_its_move)
{
    survey_setup(0x4000);
    camera_step_survey(&view);
    CHECK(traced("sweep:8@0,0,0+1,17,-7 at_angles"));
}
#else
TEST(survey_does_not_sweep_its_move)
{
    survey_setup(0x4000);
    camera_step_survey(&view);
    CHECK_INT(count_traced("sweep:"), 1);
}
#endif

/* ---- CART ------------------------------------------------------------------ */

/* the cart at the origin, player 0 at 10, 0, 0 with eyes 8 up */
static void cart_setup(int steps, int cart_view)
{
    follow_setup();
    record.consts.eye_height = 8.0F;
    set_pos(&player.pos, 10.0F, 0.0F, 0.0F);
    camera_cart_action = 0;
    cart_rise = 0.0F;
    cart_key = 5;
    memset(cart_views, 0, sizeof cart_views);
    memset(&cart_last_pos, 0, sizeof cart_last_pos);
    memset(&cart_last_target, 0, sizeof cart_last_target);
    camera_state_record.view = cart_view;
    view.steps = steps;
}

TEST(cart_starts_at_view_1_easing_from_player_0)
{
    cart_setup(0, 2);
    camera_state_record.ang_z = 4;
    camera_step_cart(&view);
    CHECK_INT(camera_state_record.view, 1);
    CHECK_POINT(camera_state_record.pos, 8.0F, 8.0F, 0.0F);
    CHECK_POINT(camera_state_record.target, 8.0F, 0.0F, 0.0F);
    CHECK_POINT(cart_last_pos, 8.0F, 8.0F, 0.0F);
    CHECK_POINT(cart_last_target, 8.0F, 0.0F, 0.0F);
    CHECK_INT(camera_type_set, CAMERA_LOOK_AT);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(cart_key, 0);
    CHECK(!traced("adjust:"));
}

#ifdef SA_US
TEST(us_cart_starts_its_rise_over)
{
    cart_setup(0, 1);
    cart_rise = 6.0F;
    camera_step_cart(&view);
    CHECK_FLOAT(cart_rise, 0.0F);
}
#else
TEST(cart_keeps_its_rise_into_a_new_start)
{
    cart_setup(0, 1);
    cart_rise = 6.0F;
    camera_place.target.x = 16.0F;
    camera_step_cart(&view);
    CHECK_FLOAT(cart_rise, 6.5F);
}
#endif

TEST(cart_view_0_sits_low_and_eases_only_its_target)
{
    cart_setup(1, 0);
    set_pos(&camera_place.pos, 10.0F, 0.0F, 0.0F);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 10.0F, 2.0F, 0.0F);
    CHECK_POINT(camera_state_record.target, 2.0F, 0.0F, 0.0F);
    CHECK_POINT(cart_last_pos, 10.0F, 2.0F, 0.0F);
    CHECK_POINT(cart_last_target, 2.0F, 0.0F, 0.0F);
    CHECK_INT(camera_state_record.view, 0);
}

TEST(cart_view_1_rises_while_the_cart_is_in_the_air)
{
    cart_setup(1, 1);
    camera_place.target.x = 16.0F;
    cart_rise = 1.0F;
    set_pos(&cart_last_pos, 0.0F, 9.5F, 0.0F);
    camera_step_cart(&view);
    CHECK_FLOAT(cart_rise, 1.5F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 9.5F, 0.0F);
    camera_place.target.x = 0.0F;
    view.steps = 2;
    camera_step_cart(&view);
    CHECK_FLOAT(cart_rise, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 9.2F, 0.0F);
}

TEST(cart_view_2_holds_the_rise_view_1_left)
{
    cart_setup(1, 2);
    camera_place.target.x = 16.0F;
    cart_rise = 3.0F;
    set_pos(&camera_place.pos, 0.0F, 0.0F, 5.0F);
    camera_step_cart(&view);
    CHECK_FLOAT(cart_rise, 3.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 2.2F, 1.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 1.0F);
}

TEST(cart_views_move_by_their_offsets_turned_with_the_cart)
{
    cart_setup(1, 2);
    set_pos(&cart_views[2].pos, 0.0F, 0.0F, 10.0F);
    set_pos(&cart_views[2].target, 0.0F, 5.0F, -5.0F);
    camera_place.ang.y = 0x4000;
    set_pos(&cart_last_pos, 10.0F, 8.0F, 0.0F);
    set_pos(&cart_last_target, -5.0F, 5.0F, 0.0F);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 10.0F, 8.0F, 0.0F);
    CHECK_POINT(camera_state_record.target, -5.0F, 5.0F, 0.0F);
    cart_setup(1, 0);
    set_pos(&cart_views[0].pos, 1.0F, 2.0F, 3.0F);
    set_pos(&cart_views[0].target, 0.0F, 0.0F, 4.0F);
    set_pos(&cart_views[1].pos, 50.0F, 50.0F, 50.0F);
    set_pos(&cart_last_target, 0.0F, 0.0F, 4.0F);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 4.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 4.0F);
}

#ifdef SA_US
TEST(us_cart_view_0_has_its_own_offset_on_the_new_stage)
{
    cart_setup(1, 0);
    set_pos(&cart_views[0].pos, 1.0F, 2.0F, 3.0F);
    stage_8c04f698 = 7;
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 22.0F, 15.0F);
    cart_setup(1, 0);
    set_pos(&cart_views[0].pos, 1.0F, 2.0F, 3.0F);
    stage_8c04f698 = 6;
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 4.0F, 3.0F);
    cart_setup(1, 2);
    set_pos(&cart_views[2].pos, 0.0F, 0.0F, 10.0F);
    set_pos(&cart_last_pos, 0.0F, 8.0F, 10.0F);
    stage_8c04f698 = 7;
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 8.0F, 10.0F);
}
#endif

TEST(cart_sweeps_its_move_from_where_the_camera_was)
{
    cart_setup(1, 0);
    set_pos(&cam.pos, 0.0F, 30.0F, 0.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_cart(&view);
    CHECK(traced("sweep:"));
    CHECK_POINT(camera_state_record.pos, 0.0F, 16.0F, 0.0F);
    CHECK_POINT(cart_last_pos, 0.0F, 16.0F, 0.0F);
}

TEST(cart_with_a_view_out_of_range_takes_view_1_next_step)
{
    cart_setup(1, 5);
    set_pos(&camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&cart_last_pos, 4.0F, 4.0F, 4.0F);
    camera_state_record.ang_z = 9;
    camera_step_cart(&view);
    CHECK_INT(camera_state_record.view, 1);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(cart_last_pos, 4.0F, 4.0F, 4.0F);
    CHECK_INT(camera_state_record.ang_z, 9);
    CHECK(!traced("sweep:"));
}

static int cart_press(int from, Uint32 press)
{
    cart_setup(1, from);
    pads[0].press = press;
    camera_step_cart(&view);
    return camera_state_record.view;
}

TEST(cart_d_pad_steps_through_the_views)
{
    CHECK_INT(cart_press(0, PDD_DGT_KU), 1);
    CHECK_INT(cart_press(1, PDD_DGT_KU), 2);
    CHECK_INT(cart_press(2, PDD_DGT_KU), 0);
    CHECK_INT(cart_press(2, PDD_DGT_KD), 1);
    CHECK_INT(cart_press(1, PDD_DGT_KD), 0);
    CHECK_INT(cart_press(1, PDD_DGT_KU | PDD_DGT_KD), 2);
    CHECK_INT(cart_press(1, 0), 1);
}

TEST(cart_d_pad_down_from_view_0_lands_on_view_1_not_2)
{
    /* the view is unsigned: the wrap to 2 never runs, and the view out of
     * range puts view 1 a step later */
    CHECK_INT(cart_press(0, PDD_DGT_KD), 0xff);
    view.steps = 2;
    pads[0].press = 0;
    camera_step_cart(&view);
    CHECK_INT(camera_state_record.view, 1);
}

/* CART_PLAY with three keys, the last 2 */
static struct camera_key keys[3];

static void play_setup(int key)
{
    cart_setup(1, 2);
    camera_cart_action = CAMERA_CART_PLAY;
    set_pos(&keys[0].pos, 1.0F, 1.0F, 1.0F);
    set_pos(&keys[0].target, 2.0F, 2.0F, 2.0F);
    set_pos(&keys[2].pos, 5.0F, 5.0F, 5.0F);
    set_pos(&keys[2].target, 6.0F, 6.0F, 6.0F);
    camera_place.args[0].keys = keys;
    camera_place.args[1].last = 2;
    cart_key = key;
    set_pos(&camera_state_record.pos, 20.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.target, 0.0F, 0.0F, 40.0F);
}

TEST(cart_plays_its_keys_one_a_step)
{
    play_setup(0);
    adjust_mode = CAMERA_ADJUST_THREE1;
    camera_step_cart(&view);
    CHECK(traced("adjust:0"));
    CHECK_INT(camera_type_set, CAMERA_LOOK_AT);
    CHECK_POINT(camera_state_record.pos, 1.0F, 1.0F, 1.0F);
    CHECK_POINT(camera_state_record.target, 2.0F, 2.0F, 2.0F);
    CHECK_POINT(cart_last_pos, 1.0F, 1.0F, 1.0F);
    CHECK_INT(cart_key, 1);
    CHECK(!traced("sweep:"));
    play_setup(2);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 5.0F, 5.0F, 5.0F);
    CHECK_POINT(camera_state_record.target, 6.0F, 6.0F, 6.0F);
    CHECK_INT(cart_key, 3);
}

TEST(cart_holds_ten_steps_past_the_last_key)
{
    play_setup(3);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 20.0F, 0.0F, 0.0F);
    CHECK_POINT(cart_last_pos, 20.0F, 0.0F, 0.0F);
    CHECK_INT(cart_key, 4);
    play_setup(12);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 20.0F, 0.0F, 0.0F);
    CHECK_INT(camera_cart_action, CAMERA_CART_PLAY);
}

TEST(cart_then_eases_a_twentieth_toward_view_1)
{
    play_setup(13);
    set_pos(&cart_views[1].pos, 0.0F, 0.0F, 20.0F);
    set_pos(&cart_views[1].target, 0.0F, 0.0F, 40.0F);
    set_pos(&cart_views[2].pos, 99.0F, 99.0F, 99.0F);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.4F, 1.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 2.0F);
    CHECK_INT(camera_state_record.view, 2);
    CHECK_INT(camera_cart_action, CAMERA_CART_PLAY);
    CHECK_INT(cart_key, 14);
    play_setup(71);
    camera_step_cart(&view);
    CHECK_INT(camera_cart_action, CAMERA_CART_PLAY);
}

TEST(cart_ends_its_play_70_steps_past_the_last_key)
{
    play_setup(72);
    camera_step_cart(&view);
    CHECK_INT(camera_cart_action, 0);
    CHECK_INT(camera_state_record.view, 1);
    CHECK_POINT(camera_state_record.pos, 1.0F, 0.0F, 0.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 2.0F);
    CHECK_INT(cart_key, 73);
}

/* CART_ORBIT, round a point at 0, 0, 100 */
static NJS_POINT3 orbit_out;
static NJS_POINT3 orbit_target;

static void orbit_setup(void)
{
    cart_setup(1, 1);
    camera_cart_action = CAMERA_CART_ORBIT;
    set_pos(&orbit_target, 0.0F, 0.0F, 100.0F);
    memset(&orbit_out, 0, sizeof orbit_out);
    camera_place.args[0].point = &orbit_out;
    camera_place.args[1].point = &orbit_target;
    camera_state_record.distance = 30.0F;
    camera_state_record.ang_z = 3;
}

TEST(cart_orbits_a_point_and_keeps_where_it_is)
{
    orbit_setup();
    adjust_mode = CAMERA_ADJUST_SLOW;
    camera_step_cart(&view);
    CHECK(traced("adjust:0"));
    CHECK_INT(camera_type_set, CAMERA_FROM_TARGET);
    CHECK_INT(cart_key, 0);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 100.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(placed_from_target, 1);
    CHECK_POINT(orbit_out, 0.0F, 0.0F, 130.0F);
}

TEST(cart_orbit_keeps_at_least_5_away)
{
    orbit_setup();
    camera_state_record.distance = 3.0F;
    camera_step_cart(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.0F);
    orbit_setup();
    camera_state_record.distance = 5.0F;
    camera_step_cart(&view);
    CHECK_FLOAT(camera_state_record.distance, 5.0F);
}

static void orbit_pad(Uint32 on, int x1, int y1)
{
    orbit_setup();
    camera_state_record.ang_x = 100;
    camera_state_record.ang_y = 200;
    pad_records[1].on = on;
    pads[1].x1 = x1;
    pads[1].y1 = y1;
    camera_step_cart(&view);
}

TEST(cart_orbit_turns_by_pad_1_while_start_is_held)
{
    orbit_pad(PDD_DGT_ST, 20, -20);
    CHECK_INT(camera_state_record.ang_y, 200 + 80);
    CHECK_INT(camera_state_record.ang_x, 100 - 80);
    orbit_pad(PDD_DGT_ST, -20, 20);
    CHECK_INT(camera_state_record.ang_y, 200 - 80);
    CHECK_INT(camera_state_record.ang_x, 100 + 80);
    orbit_pad(0, 20, 20);
    CHECK_INT(camera_state_record.ang_y, 200);
    CHECK_INT(camera_state_record.ang_x, 100);
}

TEST(cart_orbit_ignores_the_stick_near_the_middle)
{
    orbit_pad(PDD_DGT_ST, 19, -19);
    CHECK_INT(camera_state_record.ang_y, 200);
    CHECK_INT(camera_state_record.ang_x, 100);
    orbit_pad(PDD_DGT_ST, -19, 19);
    CHECK_INT(camera_state_record.ang_y, 200);
    CHECK_INT(camera_state_record.ang_x, 100);
    orbit_pad(PDD_DGT_ST, 19, 20);
    CHECK_INT(camera_state_record.ang_y, 200);
    CHECK_INT(camera_state_record.ang_x, 180);
}

TEST(cart_orbit_moves_out_and_in_by_the_triggers)
{
    orbit_pad(PDD_DGT_ST | PDD_DGT_TL, 0, 0);
    CHECK_FLOAT(camera_state_record.distance, 32.0F);
    orbit_pad(PDD_DGT_ST | PDD_DGT_TR, 0, 0);
    CHECK_FLOAT(camera_state_record.distance, 28.0F);
    orbit_pad(PDD_DGT_ST | PDD_DGT_TL | PDD_DGT_TR, 0, 0);
    CHECK_FLOAT(camera_state_record.distance, 32.0F);
    orbit_pad(PDD_DGT_TL, 0, 0);
    CHECK_FLOAT(camera_state_record.distance, 30.0F);
    orbit_pad(PDD_DGT_ST, 0, 0);
    CHECK_FLOAT(camera_state_record.distance, 30.0F);
}

TEST(cart_eases_from_where_it_was_on_every_axis)
{
    cart_setup(1, 0);
    set_pos(&camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.target, 10.0F, 20.0F, 30.0F);
    set_pos(&cart_last_pos, 7.0F, 7.0F, 7.0F);
    set_pos(&cart_last_target, 5.0F, 10.0F, 15.0F);
    cart_ease_target();
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 6.0F, 12.0F, 18.0F);
    cart_setup(1, 0);
    set_pos(&camera_state_record.pos, 10.0F, 20.0F, 30.0F);
    set_pos(&camera_state_record.target, 30.0F, 20.0F, 10.0F);
    set_pos(&cart_last_pos, 5.0F, 10.0F, 15.0F);
    set_pos(&cart_last_target, 15.0F, 10.0F, 5.0F);
    cart_ease_both();
    CHECK_POINT(camera_state_record.pos, 6.0F, 12.0F, 18.0F);
    CHECK_POINT(camera_state_record.target, 18.0F, 12.0F, 6.0F);
}

TEST(cart_play_eases_from_where_it_was_on_every_axis)
{
    play_setup(72);
    set_pos(&camera_state_record.pos, 25.0F, 30.0F, 35.0F);
    set_pos(&camera_state_record.target, 22.0F, 24.0F, 26.0F);
    set_pos(&cart_last_pos, 5.0F, 10.0F, 15.0F);
    set_pos(&cart_last_target, 2.0F, 4.0F, 6.0F);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 6.0F, 11.0F, 16.0F);
    CHECK_POINT(camera_state_record.target, 3.0F, 5.0F, 7.0F);
    play_setup(13);
    set_pos(&cart_views[1].pos, 0.0F, 0.0F, 20.0F);
    set_pos(&cart_views[1].target, 0.0F, 0.0F, 40.0F);
    set_pos(&cart_last_pos, 5.0F, 10.0F, 15.0F);
    set_pos(&cart_last_target, 2.0F, 4.0F, 6.0F);
    camera_step_cart(&view);
    CHECK_POINT(camera_state_record.pos, 4.75F, 9.9F, 15.25F);
    CHECK_POINT(camera_state_record.target, 1.9F, 3.8F, 7.7F);
}

/* ---- the KNUCKLES follow --------------------------------------------------- */

/* player 0 at the origin with eyes 10 up, the camera 50 behind along z, at
 * the pitch the step keeps */
static void knuckles_setup(int steps)
{
    follow_setup();
    camera_mode = CAMERA_MODE_KNUCKLES;
    view.steps = steps;
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 50.0F);
    cam.pos = camera_state_record.pos;
    cam.ang.x = KNUCKLES_PITCH;
}

TEST(follow_starts_its_target_at_player_0_and_eases_it_to_his_eyes)
{
    knuckles_setup(0);
    set_pos(&camera_state_record.target, 50.0F, 50.0F, 50.0F);
    camera_state_record.ang_z = 5;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.target, 0.0F, 1.0F, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 50.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK(traced("push:0,0,50"));
}

TEST(follow_leads_its_target_by_8_steps_of_speed)
{
    knuckles_setup(1);
    motion.speed.x = 1.0F;
    motion.speed.y = 0.5F;
    motion.speed.z = -1.0F;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.target, 0.8F, 1.4F, -0.8F);
}

static Float follow_from(Float z)
{
    knuckles_setup(1);
    camera_state_record.pos.z = z;
    cam.pos.z = z;
    camera_step_follow(&view);
    return camera_state_record.pos.z;
}

TEST(follow_keeps_between_35_and_60_away)
{
    CHECK_NEAR(follow_from(50.0F), 50.0F, 0.0001);
    CHECK_NEAR(follow_from(35.0F), 35.0F, 0.0001);
    CHECK_NEAR(follow_from(60.0F), 60.0F, 0.0001);
    CHECK_NEAR(follow_from(80.0F), 78.0F, 0.0001);
    CHECK_NEAR(follow_from(30.0F), 31.8F, 0.0001);
    CHECK_NEAR(follow_from(-30.0F), -31.8F, 0.0001);
}

TEST(follow_comes_no_further_than_90_nor_nearer_than_20)
{
    CHECK_NEAR(follow_from(100.0F), 90.0F, 0.0001);
    CHECK_NEAR(follow_from(93.0F), 89.7F, 0.0001);
    CHECK_NEAR(follow_from(10.0F), 20.0F, 0.0001);
    CHECK_NEAR(follow_from(19.0F), 20.14F, 0.0001);
}

#ifdef SA_US
TEST(us_follow_closes_right_in_where_the_way_to_player_0_is_walled)
{
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&cam.pos, 0.0F, 100.0F, 0.0F);
    queue_sweep(TRUE, 0.1F);
    camera_step_follow(&view);
    CHECK(traced("sweep:4@0,100,0+0,-20,0"));
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&cam.pos, 0.0F, 0.0F, 100.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_follow(&view);
    CHECK(strncmp(trace, "sweep:4@0,0,100+0,0,-10 ", 24) == 0);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 90.0F);
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&cam.pos, 0.0F, 0.0F, 100.0F);
    queue_sweep(TRUE, 0.29F);
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 20.0F);
}

TEST(us_follow_measures_the_wall_along_the_scaled_way)
{
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&cam.pos, 100.0F, 0.0F, 0.0F);
    queue_sweep(TRUE, 0.31F);
    camera_step_follow(&view);
    CHECK(traced("sweep:4@100,0,0+-10,0,0"));
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 90.0F);
}
#endif

TEST(follow_above_player_0_keeps_30_across)
{
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 40.0F, 10.0F);
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 40.0F, 30.0F);
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 10.0F, 40.0F, 0.0F);
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 30.0F, 40.0F, 0.0F);
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 40.0F);
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 40.0F);
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, -10.0F, 10.0F);
    camera_step_follow(&view);
    /* below him, the camera backs off to 20 along its way, 45 degrees
     * down */
    CHECK_NEAR(camera_state_record.pos.z, 14.142, 0.001);
    CHECK_NEAR(camera_state_record.pos.y, -14.142, 0.001);
}

TEST(follow_eases_its_target_from_where_it_was_on_every_axis)
{
    knuckles_setup(1);
    set_pos(&player.pos, 10.0F, 20.0F, 30.0F);
    set_pos(&motion.speed, 1.0F, 2.0F, 1.0F);
    set_pos(&camera_state_record.target, 8.0F, 16.0F, 28.0F);
    set_pos(&camera_state_record.pos, 10.0F, 20.0F, 80.0F);
    cam.pos = camera_state_record.pos;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.target, 9.0F, 19.0F, 29.0F);
}

TEST(follow_above_player_0_off_the_origin_keeps_30_across)
{
    knuckles_setup(1);
    set_pos(&player.pos, 100.0F, 0.0F, 200.0F);
    set_pos(&camera_state_record.pos, 110.0F, 40.0F, 200.0F);
    cam.pos = camera_state_record.pos;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 130.0F, 40.0F, 200.0F);
    knuckles_setup(1);
    set_pos(&player.pos, 100.0F, 0.0F, 200.0F);
    set_pos(&camera_state_record.pos, 100.0F, 40.0F, 210.0F);
    cam.pos = camera_state_record.pos;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 100.0F, 40.0F, 230.0F);
}

TEST(follow_straight_above_player_0_stays_put)
{
    /* the image's unit vector of no way across writes NaN into x and z;
     * this side skips the move */
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 40.0F, 0.0F);
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 40.0F, 0.0F);
}

TEST(knuckles2_starts_on_the_trail_behind_player_0)
{
    knuckles_setup(1);
    camera_mode = CAMERA_MODE_KNUCKLES2;
    camera_steps_now = 4;
    player.ang.y = 0x4000;
    camera_step_follow(&view);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.001);
    CHECK_NEAR(camera_state_record.pos.y, -47.5F * njSin(KNUCKLES_PITCH),
               0.001);
    CHECK_NEAR(camera_state_record.pos.z, -47.5F * njCos(KNUCKLES_PITCH),
               0.001);
    /* turn_vector turns about y before x, so the pitch turns about the
     * world's x axis: facing along x, player 0 has the camera start level
     * with his feet, the full 47.5 behind */
    knuckles_setup(1);
    camera_mode = CAMERA_MODE_COL_KNUCKLES2;
    player.ang.y = 0;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, -47.5F, 0.0F, 0.0F);
}

TEST(only_the_knuckles2_modes_take_the_trail)
{
    CHECK_NEAR(follow_from(50.0F), 50.0F, 0.0001);
    knuckles_setup(1);
    camera_mode = CAMERA_MODE_KNUCKLES2 - 1;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 50.0F);
    knuckles_setup(1);
    camera_mode = CAMERA_MODE_COL_KNUCKLES2 + 1;
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 50.0F);
}

static void knuckles2_drift(int player_y, int camera_y)
{
    knuckles_setup(1);
    camera_mode = CAMERA_MODE_KNUCKLES2 + 1;
    camera_steps_now = 5;
    player.ang.y = player_y;
    cam.ang.y = camera_y;
    camera_step_follow(&view);
}

TEST(knuckles2_then_drifts_toward_behind_player_0)
{
    knuckles2_drift(0x4000, 0);
    CHECK_NEAR(camera_state_record.pos.x, 0.2F, 0.0001);
    CHECK_NEAR(camera_state_record.pos.z, 50.0F, 0.001);
    knuckles2_drift(0x4000, 0x9000);
    CHECK_NEAR(camera_state_record.pos.x, -0.2F * njCos(0x9000), 0.0001);
    knuckles2_drift(0x4000, 0x7000);
    CHECK_NEAR(camera_state_record.pos.x, 0.2F * njCos(0x7000), 0.0001);
    knuckles2_drift(0x4000, 0x4000);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.0001);
    CHECK_NEAR(camera_state_record.pos.z, 49.8F, 0.001);
    knuckles2_drift(0x4000, 0xc000);
    CHECK_NEAR(camera_state_record.pos.z, 49.8F, 0.001);
    /* right behind him it drifts the else way; a unit past, the first */
    knuckles2_drift(0x4000, 0x8000);
    CHECK_NEAR(camera_state_record.pos.x, -0.2F, 0.0001);
    knuckles2_drift(0x4000, 0x8001);
    CHECK_NEAR(camera_state_record.pos.x, 0.2F, 0.0001);
}

static void knuckles_pitch(int pitch, Float y)
{
    knuckles_setup(1);
    cam.ang.x = pitch;
    camera_state_record.pos.y = y;
    camera_step_follow(&view);
}

TEST(follow_eases_a_pitch_far_off_back_and_lifts_the_camera)
{
    knuckles_pitch(0, 0.0F);
    CHECK_INT(cam.ang.x, (Uint16)(-PITCH_EASE));
    CHECK_NEAR(camera_state_record.pos.y, njSin(-PITCH_EASE - KNUCKLES_PITCH),
               0.0001);
    knuckles_pitch(KNUCKLES_PITCH + PITCH_SLACK, 0.0F);
    CHECK_INT(cam.ang.x, KNUCKLES_PITCH + PITCH_SLACK);
    CHECK_NEAR(camera_state_record.pos.y, 0.0F, 0.0001);
    knuckles_pitch(KNUCKLES_PITCH + PITCH_SLACK + 1, 0.0F);
    CHECK_INT((Uint16)cam.ang.x,
              (Uint16)(KNUCKLES_PITCH + PITCH_SLACK + 1 - PITCH_EASE));
    knuckles_pitch(KNUCKLES_PITCH - PITCH_SLACK - 1, 0.0F);
    CHECK_INT((Uint16)cam.ang.x,
              (Uint16)(KNUCKLES_PITCH - PITCH_SLACK - 1 + PITCH_EASE));
    CHECK(camera_state_record.pos.y < 0.0F);
    knuckles_pitch(KNUCKLES_PITCH - PITCH_SLACK, 0.0F);
    CHECK_NEAR(camera_state_record.pos.y, 0.0F, 0.0001);
}

TEST(follow_slides_sideways_by_the_triggers)
{
    knuckles_setup(1);
    pad_records[0].on = PDD_DGT_TR;
    adjust_mode = CAMERA_ADJUST_NORMAL;
    camera_step_follow(&view);
    CHECK_NEAR(camera_state_record.pos.x, 2.0F, 0.001);
    CHECK_INT(adjust_mode, CAMERA_ADJUST_RELATIVE1C);
    knuckles_setup(1);
    pad_records[0].on = PDD_DGT_TL;
    cam.ang.y = 0x4000;
    camera_step_follow(&view);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.001);
    CHECK_NEAR(camera_state_record.pos.z, 52.0F, 0.01);
    CHECK_NEAR(camera_state_record.pos.y, 0.0F, 0.001);
    knuckles_setup(1);
    pad_records[0].on = PDD_DGT_TL;
    camera_step_follow(&view);
    CHECK_NEAR(camera_state_record.pos.x, -2.0F, 0.001);
    knuckles_setup(1);
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TR;
    adjust_mode = CAMERA_ADJUST_SLOW;
    camera_step_follow(&view);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.001);
    CHECK_INT(count_traced("adjust:"), 1);
}

TEST(follow_turned_slides_along_its_own_side)
{
    knuckles_setup(1);
    set_pos(&camera_state_record.pos, 50.0F, 0.0F, 0.0F);
    cam.ang.y = 0x4000;
    pad_records[0].on = PDD_DGT_TR;
    camera_step_follow(&view);
    CHECK_NEAR(camera_state_record.pos.z, -2.0F, 0.01);
}

TEST(the_triggers_take_the_short_ease)
{
    int adjust;

    for (adjust = 0; adjust < CAMERA_ADJUSTS; adjust++) {
        Bool kept = adjust == CAMERA_ADJUST_NONE ||
                    adjust == CAMERA_ADJUST_THREE1 ||
                    adjust == CAMERA_ADJUST_THREE1C ||
                    adjust == CAMERA_ADJUST_RELATIVE1 ||
                    adjust == CAMERA_ADJUST_RELATIVE1C;

        setup();
        adjust_mode = adjust;
        take_short_ease();
        CHECK_INT(adjust_mode, kept ? adjust : CAMERA_ADJUST_RELATIVE1C);
        CHECK_INT(traced("adjust:"), !kept);
    }
}

TEST(follow_pushes_out_and_sweeps_from_where_it_was)
{
    knuckles_setup(1);
    set_pos(&cam.pos, 0.0F, 0.0F, 45.0F);
    push_by.x = 3.0F;
    camera_step_follow(&view);
#ifdef SA_US
    CHECK(traced("push:0,0,50 swept:0,0,45>3,0,50 sweep:"));
#else
    CHECK(traced("push:0,0,50 sweep:"));
#endif
    CHECK(traced("sweep:8@0,0,45+3,0,5"));
    CHECK_POINT(camera_state_record.pos, 3.0F, 0.0F, 50.0F);
}

TEST(follow_stops_at_a_wall)
{
    knuckles_setup(1);
    set_pos(&cam.pos, 0.0F, 0.0F, 40.0F);
    queue_sweep(TRUE, 0.5F);
    camera_step_follow(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 45.0F);
}

TEST(follow_levels_the_roll_off_sky_deck)
{
    knuckles_setup(1);
    camera_state_record.ang_z = 0x123;
    stage_act = STAGE_ACT(STAGE_SKY_DECK, 1);
    camera_step_follow(&view);
    CHECK_INT(camera_state_record.ang_z, 0);
}

/* ---- the fishing point and TWO_HARES -------------------------------------- */

TEST(fishing_point_looks_at_the_lure_from_50_beyond_player_0)
{
    follow_setup();
    set_pos(&camera_place.target, 0.0F, 0.0F, 0.0F);
    set_pos(&player.pos, 30.0F, -20.0F, 40.0F);
    set_pos(&cam.pos, 7.0F, 8.0F, 9.0F);
    camera_state_record.ang_z = 6;
    camera_step_fishing_point(&view);
    CHECK_POINT(camera_state_record.target, 0.0F, 0.0F, 0.0F);
    CHECK(traced("push:60,0,80 ease:7,8,9>60,0,80 sweep:"));
    CHECK_POINT(camera_state_record.pos, 60.0F, 0.0F, 80.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
}

TEST(fishing_point_rises_20_above_the_line_from_the_lure)
{
    follow_setup();
    set_pos(&camera_place.target, 0.0F, -40.0F, 5.0F);
    set_pos(&player.pos, 0.0F, -20.0F, 5.0F);
    set_pos(&cam.pos, 0.0F, 70.0F, 5.0F);
    camera_step_fishing_point(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 50.0F, 5.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, -40.0F, 5.0F);
}

TEST(fishing_point_measures_from_the_lure_on_every_axis)
{
    follow_setup();
    set_pos(&camera_place.target, 10.0F, 5.0F, 7.0F);
    set_pos(&player.pos, 40.0F, -15.0F, 47.0F);
    camera_step_fishing_point(&view);
    CHECK_POINT(camera_state_record.pos, 70.0F, 5.0F, 87.0F);
}

TEST(two_hares_in_3d)
{
    follow_setup();
    set_pos(&camera_place.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_place.target, 5.0F, 8.0F, 15.0F);
    set_pos(&camera_state_record.pos, 5.0F, 8.0F, 15.0F);
    camera_step_two_hares(&view);
    CHECK_POINT(camera_state_record.target, 3.0F, 5.0F, 9.0F);
    CHECK_POINT(camera_state_record.pos, 11.0F, 17.0F, 33.0F);
}

TEST(two_hares_looks_between_them_from_twice_their_distance)
{
    follow_setup();
    set_pos(&camera_place.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&camera_place.target, 10.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.pos, 5.0F, 0.0F, 7.0F);
    camera_step_two_hares(&view);
    CHECK_POINT(camera_state_record.target, 5.0F, 0.0F, 0.0F);
    CHECK_POINT(camera_state_record.pos, 5.0F, 0.0F, 20.0F);
    set_pos(&camera_place.pos, 2.0F, 6.0F, 0.0F);
    set_pos(&camera_place.target, 2.0F, 0.0F, 8.0F);
    set_pos(&camera_state_record.pos, 2.0F, 3.0F, -6.0F);
    camera_step_two_hares(&view);
    CHECK_POINT(camera_state_record.target, 2.0F, 3.0F, 4.0F);
    CHECK_POINT(camera_state_record.pos, 2.0F, 3.0F, -16.0F);
}

/* ---- the SONIC modes ------------------------------------------------------- */

static void sonic_setup(int steps)
{
    follow_setup();
    view.steps = steps;
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 50.0F);
    cam.pos = camera_state_record.pos;
    cam.ang.x = KNUCKLES_PITCH;
    sonic_state = SONIC_FOLLOW;
    sonic_slide_steps = 0;
}

TEST(sonic_starts_at_player_0_and_follows)
{
    sonic_setup(0);
    sonic_state = SONIC_DRIFTED;
    sonic_slide_steps = 7;
    set_pos(&camera_state_record.target, 9.0F, 9.0F, 9.0F);
    camera_step_sonic(&view);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
    CHECK_INT(sonic_slide_steps, 0);
    CHECK_POINT(camera_state_record.target, 0.0F, 1.0F, 0.0F);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 50.0F);
    CHECK_FLOAT(sonic_far, 60.0F);
    CHECK_FLOAT(sonic_near, 35.0F);
    CHECK_FLOAT(sonic_far_limit, 90.0F);
    CHECK_FLOAT(sonic_near_limit, 20.0F);
    CHECK_INT(sonic_pitch, KNUCKLES_PITCH);
    CHECK_INT(sonic_drift, 0);
    CHECK(traced("sweep:4@0,0,50+0,10,-50 push:0,0,50"));
    CHECK_POINT(sonic_last_pos, 0.0F, 0.0F, 50.0F);
}

TEST(sonic_p_takes_its_numbers_from_the_view)
{
    sonic_setup(0);
    view.target.x = 40.0F;
    view.target.y = 30.0F;
    view.target.z = 45.0F;
    view.distance = 25.0F;
    view.ang_x = KNUCKLES_PITCH;
    view.ang_y = -1;
    camera_step_sonic_p(&view);
    CHECK_FLOAT(sonic_far, 40.0F);
    CHECK_FLOAT(sonic_near, 30.0F);
    CHECK_FLOAT(sonic_far_limit, 45.0F);
    CHECK_FLOAT(sonic_near_limit, 25.0F);
    CHECK_INT(sonic_pitch, (Uint16)KNUCKLES_PITCH);
    CHECK_INT(sonic_drift, 0xffff);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 45.0F);
    sonic_setup(1);
    sonic_state = SONIC_DRIFTED;
    camera_step_sonic_p(&view);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
    sonic_setup(1);
    sonic_state = SONIC_DRIFTED;
    camera_player_still = TRUE;
    camera_step_sonic(&view);
    CHECK_INT(sonic_state, SONIC_DRIFTED);
}

static void sonic_p_step(int state, Bool still)
{
    sonic_state = state;
    camera_player_still = still;
    view.target.x = 60.0F;
    view.target.y = 35.0F;
    view.target.z = 90.0F;
    view.distance = 20.0F;
    view.ang_x = KNUCKLES_PITCH;
    view.ang_y = 1;
    camera_step_sonic_p(&view);
}

TEST(sonic_drifts_while_player_0_stands_still)
{
    sonic_setup(1);
    sonic_p_step(SONIC_FOLLOW, TRUE);
    CHECK_INT(sonic_state, SONIC_DRIFT);
    sonic_setup(1);
    sonic_p_step(SONIC_FOLLOW, FALSE);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
    sonic_setup(1);
    sonic_p_step(SONIC_FOLLOW, 2);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
}

TEST(sonic_drift_moves_toward_y_angle_0)
{
    sonic_setup(1);
    cam.ang.y = 0x1000;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK_INT(sonic_state, SONIC_DRIFT);
    CHECK_NEAR(camera_state_record.pos.x, -0.5F * njCos(0x1000), 0.001);
    CHECK_NEAR(camera_state_record.pos.z, 50.19F, 0.01);
    sonic_setup(1);
    cam.ang.y = 0xf000;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK_NEAR(camera_state_record.pos.x, 0.5F * njCos(0xf000), 0.001);
    CHECK_NEAR(camera_state_record.pos.z, 50.19F, 0.01);
}

TEST(sonic_drift_stops_near_y_angle_0)
{
    sonic_setup(1);
    cam.ang.y = DRIFT_SLACK;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.0001);
    sonic_setup(1);
    cam.ang.y = DRIFT_SLACK + 1;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK(camera_state_record.pos.x < -0.4F);
    sonic_setup(1);
    cam.ang.y = -DRIFT_SLACK;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.0001);
}

TEST(sonic_without_the_drift_stays)
{
    sonic_setup(1);
    cam.ang.y = 0x1000;
    sonic_state = SONIC_DRIFT;
    camera_player_still = TRUE;
    camera_step_sonic(&view);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.0001);
    CHECK_INT(sonic_state, SONIC_DRIFT);
}

TEST(sonic_drift_ends_at_a_slide)
{
    sonic_setup(1);
    pad_records[0].on = PDD_DGT_TR;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK_INT(sonic_state, SONIC_DRIFTED);
    sonic_setup(1);
    sonic_slide_steps = 5;
    sonic_p_step(SONIC_DRIFT, TRUE);
    CHECK_INT(sonic_state, SONIC_DRIFTED);
    sonic_setup(1);
    sonic_slide_steps = 5;
    sonic_p_step(SONIC_DRIFT, FALSE);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
    sonic_setup(1);
    sonic_p_step(SONIC_DRIFT, FALSE);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
}

TEST(sonic_drifted_holds_without_the_drift)
{
    sonic_setup(1);
    cam.ang.y = 0x1000;
    sonic_p_step(SONIC_DRIFTED, TRUE);
    CHECK_INT(sonic_state, SONIC_DRIFTED);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.0001);
    sonic_setup(1);
    sonic_p_step(SONIC_DRIFTED, FALSE);
    CHECK_INT(sonic_state, SONIC_FOLLOW);
}

TEST(each_sonic_state_follows_and_sweeps)
{
    int state;

    for (state = SONIC_FOLLOW; state <= SONIC_DRIFTED; state++) {
        sonic_setup(1);
        set_pos(&cam.pos, 1.0F, 2.0F, 3.0F);
        motion.speed.x = 1.0F;
        sonic_p_step(state, TRUE);
        CHECK_POINT(camera_state_record.target, 0.8F, 1.0F, 0.0F);
        CHECK_POINT(sonic_last_pos, 1.0F, 2.0F, 3.0F);
        CHECK(traced("push:"));
        CHECK(traced("sweep:4@0,0,50+0,10,-50"));
        CHECK(traced("sweep:8@1,2,3"));
#ifdef SA_US
        CHECK(traced("swept:1,2,3>"));
#endif
    }
}

TEST(sonic_slides_2_sideways_by_the_triggers)
{
    sonic_setup(1);
    pad_records[0].on = PDD_DGT_TR;
    camera_step_sonic(&view);
    CHECK_NEAR(camera_state_record.pos.x, 2.0F, 0.001);
    CHECK_INT(sonic_triggers_idle, 0);
    CHECK(!traced("sweep:4@2,0,50+"));
    sonic_setup(1);
    pad_records[0].on = PDD_DGT_TL;
    camera_step_sonic(&view);
    CHECK_NEAR(camera_state_record.pos.x, -2.0F, 0.001);
    CHECK_INT(sonic_triggers_idle, 0);
    sonic_setup(1);
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TR;
    camera_step_sonic(&view);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.001);
    sonic_setup(1);
    cam.ang.y = 0x4000;
    set_pos(&camera_state_record.pos, 50.0F, 0.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TR;
    camera_step_sonic(&view);
    CHECK_NEAR(camera_state_record.pos.z, -2.0F, 0.01);
    CHECK(!traced("adjust:"));
}

TEST(sonic_slide_steps_slide_and_rise)
{
    sonic_setup(1);
    sonic_slide_steps = 3;
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, 2);
    CHECK_INT(sonic_triggers_idle, 1);
    CHECK_NEAR(camera_state_record.pos.x, 2.0F, 0.001);
    CHECK_NEAR(camera_state_record.pos.y, 0.25F, 0.001);
    CHECK(!traced("sweep:4@"));
    sonic_setup(1);
    sonic_slide_steps = -3;
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, -2);
    CHECK_NEAR(camera_state_record.pos.x, -2.0F, 0.001);
    CHECK_NEAR(camera_state_record.pos.y, 0.25F, 0.001);
}

TEST(sonic_last_slide_step_with_the_other_trigger)
{
    sonic_setup(1);
    sonic_slide_steps = 1;
    pad_records[0].on = PDD_DGT_TL;
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, 0);
    CHECK_INT(sonic_triggers_idle, 0);
    CHECK_NEAR(camera_state_record.pos.x, 0.0F, 0.001);
    CHECK_NEAR(camera_state_record.pos.y, 0.25F, 0.001);
    sonic_setup(1);
    sonic_slide_steps = 1;
    pad_records[0].on = PDD_DGT_TR;
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, 0);
    CHECK_INT(sonic_triggers_idle, 1);
    CHECK_NEAR(camera_state_record.pos.x, 2.0F, 0.001);
}

TEST(sonic_slides_round_a_wall_between_it_and_player_0)
{
    sonic_setup(1);
    queue_sweep_to(1.0F, 0.0F, -50.0F);
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, 30);
    sonic_setup(1);
    queue_sweep_to(-1.0F, 0.0F, -50.0F);
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, -30);
    sonic_setup(1);
    queue_sweep(TRUE, 0.5F);
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, 30);
    sonic_setup(1);
    queue_sweep_to(0.0F, 0.0F, 50.0F);
    camera_step_sonic(&view);
    CHECK_INT(sonic_slide_steps, 30);
}

TEST(sonic_sweeps_toward_the_eyes_from_where_it_now_is)
{
    sonic_setup(1);
    set_pos(&player.pos, 2.0F, 3.0F, 4.0F);
    set_pos(&camera_state_record.pos, 2.0F, 3.0F, 44.0F);
    cam.pos = camera_state_record.pos;
    camera_step_sonic(&view);
    CHECK(traced("sweep:4@2,3,44+0,10,-40"));
}

TEST(sonic_target_eases_on_every_axis)
{
    sonic_setup(1);
    set_pos(&player.pos, 10.0F, 20.0F, 30.0F);
    set_pos(&motion.speed, 1.0F, 2.0F, 3.0F);
    set_pos(&camera_state_record.target, 8.0F, 16.0F, 24.0F);
    camera_target_follow();
    CHECK_POINT(camera_state_record.target, 9.0F, 19.0F, 27.0F);
}

TEST(sonic_slide_turned_moves_along_its_side)
{
    sonic_setup(1);
    cam.ang.y = 0x4000;
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TL;
    sonic_slide();
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 2.0F);
    sonic_setup(1);
    cam.ang.y = 0x4000;
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 0.0F);
    pad_records[0].on = PDD_DGT_TR;
    sonic_slide();
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, -2.0F);
}

TEST(sonic_slides_the_other_way_just_past_a_half_turn)
{
    sonic_setup(1);
    sonic_triggers_idle = 1;
    queue_sweep_to(-0.00719F, 0.0F, 50.0F);
    sonic_slide_if_blocked();
    CHECK_INT(sonic_slide_steps, -30);
}

static void sonic_distance_setup(void)
{
    sonic_setup(1);
    sonic_far = 60.0F;
    sonic_far_limit = 90.0F;
    sonic_near = 35.0F;
    sonic_near_limit = 20.0F;
}

TEST(sonic_above_player_0_off_the_origin_keeps_30_across)
{
    sonic_distance_setup();
    set_pos(&player.pos, 100.0F, 0.0F, 200.0F);
    set_pos(&camera_state_record.pos, 110.0F, 40.0F, 200.0F);
    sonic_keep_distance();
    CHECK_POINT(camera_state_record.pos, 130.0F, 40.0F, 200.0F);
    sonic_distance_setup();
    set_pos(&player.pos, 100.0F, 0.0F, 200.0F);
    set_pos(&camera_state_record.pos, 100.0F, 40.0F, 210.0F);
    sonic_keep_distance();
    CHECK_POINT(camera_state_record.pos, 100.0F, 40.0F, 230.0F);
}

#ifdef SA_US
TEST(us_sonic_sweeps_from_where_player_0_was)
{
    sonic_distance_setup();
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    set_pos(&sonic_last_pos, 30.0F, 0.0F, 40.0F);
    sonic_keep_distance();
    CHECK_STR(trace, "sweep:4@30,0,40+-6,0,-8");
}
#endif

static Float sonic_p_from(Float z)
{
    sonic_setup(1);
    camera_state_record.pos.z = z;
    cam.pos.z = z;
    view.target.x = 40.0F;
    view.target.y = 30.0F;
    view.target.z = 45.0F;
    view.distance = 25.0F;
    view.ang_x = KNUCKLES_PITCH;
    camera_step_sonic_p(&view);
    return camera_state_record.pos.z;
}

TEST(sonic_keeps_its_distances)
{
    CHECK_NEAR(sonic_p_from(35.0F), 35.0F, 0.0001);
    CHECK_NEAR(sonic_p_from(40.0F), 40.0F, 0.0001);
    CHECK_NEAR(sonic_p_from(30.0F), 30.0F, 0.0001);
    CHECK_NEAR(sonic_p_from(44.0F), 43.6F, 0.0001);
    CHECK_NEAR(sonic_p_from(50.0F), 45.0F, 0.0001);
    CHECK_NEAR(sonic_p_from(29.0F), 30.74F, 0.0001);
    CHECK_NEAR(sonic_p_from(20.0F), 25.0F, 0.0001);
    CHECK_NEAR(sonic_p_from(-29.0F), -30.74F, 0.0001);
}

#ifdef SA_US
TEST(us_sonic_holds_near_where_player_0_is_walled_off)
{
    sonic_setup(1);
    set_pos(&cam.pos, 0.0F, 100.0F, 0.0F);
    camera_state_record.pos.z = 50.0F;
    view.target.x = 40.0F;
    view.target.y = 30.0F;
    view.target.z = 45.0F;
    view.distance = 25.0F;
    view.ang_x = KNUCKLES_PITCH;
    queue_sweep(TRUE, 0.9F);
    camera_step_sonic_p(&view);
    CHECK(traced("sweep:4@0,100,0+0,-20,0"));
    CHECK_NEAR(camera_state_record.pos.z, 25.0F, 0.0001);
}
#endif

TEST(sonic_above_player_0_keeps_30_across)
{
    sonic_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 40.0F, 10.0F);
    camera_step_sonic(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 40.0F, 30.0F);
    sonic_setup(1);
    set_pos(&camera_state_record.pos, 10.0F, 40.0F, 0.0F);
    camera_step_sonic(&view);
    CHECK_POINT(camera_state_record.pos, 30.0F, 40.0F, 0.0F);
    sonic_setup(1);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 40.0F);
    camera_step_sonic(&view);
    CHECK_POINT(camera_state_record.pos, 0.0F, 10.0F, 40.0F);
}

static void sonic_pitch_from(int pitch, Float y)
{
    sonic_setup(1);
    cam.ang.x = pitch;
    camera_state_record.pos.y = y;
    camera_step_sonic(&view);
}

TEST(sonic_eases_its_pitch_and_comes_up_to_player_0)
{
    sonic_pitch_from(0, 0.0F);
    CHECK_INT((Uint16)cam.ang.x, (Uint16)(-PITCH_EASE));
    CHECK_NEAR(camera_state_record.pos.y, njSin(-PITCH_EASE - KNUCKLES_PITCH),
               0.0001);
    sonic_pitch_from(0, -5.0F);
    CHECK_NEAR(camera_state_record.pos.y, 0.0F, 0.0001);
    sonic_pitch_from(KNUCKLES_PITCH + PITCH_SLACK, -5.0F);
    CHECK(camera_state_record.pos.y < -4.0F);
    sonic_pitch_from(KNUCKLES_PITCH - PITCH_SLACK - 1, 0.0F);
    CHECK(camera_state_record.pos.y < 0.0F);
}

TEST(sonic_p_pitch_reads_as_unsigned_and_turns_the_same)
{
    sonic_setup(1);
    cam.ang.x = 0;
    view.target.x = 60.0F;
    view.target.y = 35.0F;
    view.target.z = 90.0F;
    view.distance = 20.0F;
    view.ang_x = KNUCKLES_PITCH;
    camera_step_sonic_p(&view);
    CHECK_INT((Uint16)cam.ang.x, (Uint16)(-PITCH_EASE));
    CHECK_NEAR(camera_state_record.pos.y, njSin(-PITCH_EASE - KNUCKLES_PITCH),
               0.0001);
}

/* ---- FIXED, NEWFOLLOW, LEAVE and the work's view --------------------------- */

TEST(fixed_sits_and_looks_where_the_view_says)
{
    follow_setup();
    set_pos(&view.pos, 1.0F, 2.0F, 3.0F);
    set_pos(&view.target, 4.0F, 5.0F, 6.0F);
    camera_state_record.ang_z = 8;
    camera_step_fixed_rolled(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 4.0F, 5.0F, 6.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_STR(trace, "");
}

static void newfollow_setup(Uint32 on)
{
    follow_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    view.distance = 40.0F;
    camera_state_record.ang_y = 0x100;
    camera_state_record.ang_z = 3;
    pad_records[0].on = on;
    set_pos(&cam.pos, 1.0F, 12.0F, 50.0F);
}

TEST(newfollow_looks_at_the_eyes_from_the_views_distance)
{
    newfollow_setup(0);
    camera_step_newfollow(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 12.0F, 3.0F);
    CHECK_FLOAT(camera_state_record.distance, 40.0F);
    CHECK_INT(placed_from_target, 1);
    CHECK_POINT(camera_state_record.pos, 1.0F, 12.0F, 43.0F);
    CHECK_INT(camera_state_record.ang_x, KNUCKLES_PITCH);
    CHECK_INT(camera_state_record.ang_y, 0x100);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK(traced("from_target sweep:4@1,12,50+0,0,-7"));
}

TEST(newfollow_turns_by_the_triggers)
{
    newfollow_setup(PDD_DGT_TR);
    camera_step_newfollow(&view);
    CHECK_INT(camera_state_record.ang_y, 0x100 + 0x222);
    newfollow_setup(PDD_DGT_TL);
    camera_step_newfollow(&view);
    CHECK_INT(camera_state_record.ang_y, 0x100 - 0x222);
    newfollow_setup(PDD_DGT_TL | PDD_DGT_TR);
    camera_step_newfollow(&view);
    CHECK_INT(camera_state_record.ang_y, 0x100 + 0x222);
}

TEST(newfollow_leaves_the_sweep_to_a_c_adjust)
{
    newfollow_setup(0);
    adjust_c = TRUE;
    camera_step_newfollow(&view);
    CHECK(!traced("sweep:"));
    newfollow_setup(0);
    queue_sweep(TRUE, 0.5F);
    camera_step_newfollow(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 12.0F, 46.5F);
}

TEST(leave_looks_at_player_0)
{
    follow_setup();
    set_pos(&player.pos, 4.0F, 5.0F, 6.0F);
    set_pos(&camera_state_record.pos, 1.0F, 1.0F, 1.0F);
    camera_step_leave(&view);
    CHECK_POINT(camera_state_record.target, 4.0F, 5.0F, 6.0F);
    CHECK_POINT(camera_state_record.pos, 1.0F, 1.0F, 1.0F);
}

TEST(work_view_sits_at_the_works_scale_and_looks_at_its_target)
{
    follow_setup();
    set_pos(&cam.scl, 1.0F, 2.0F, 3.0F);
    set_pos(&CAMERA_VARS(&cam)->target, 4.0F, 5.0F, 6.0F);
    camera_state_record.ang_z = 2;
    camera_step_work_view(&view);
    CHECK_POINT(camera_state_record.pos, 1.0F, 2.0F, 3.0F);
    CHECK_POINT(camera_state_record.target, 4.0F, 5.0F, 6.0F);
    CHECK_INT(camera_state_record.ang_z, 0);
}

/* ---- FOLLOW_G -------------------------------------------------------------- */

static void follow_g_setup(Float gx, Float gy, Float gz, Uint32 on)
{
    follow_setup();
    set_pos(&player.pos, 1.0F, 2.0F, 3.0F);
    world_gravity.x = gx;
    world_gravity.y = gy;
    world_gravity.z = gz;
    camera_state_record.distance = 100.0F;
    camera_state_record.ang_y = 0x1234;
    camera_state_record.ang_z = 5;
    pad_records[0].on = on;
    follow_g_distance = 50.0F;
}

TEST(follow_g_looks_above_the_eyes_at_its_distance)
{
    follow_g_setup(0.0F, -1.0F, 0.0F, 0);
    camera_step_follow_g(&view);
    CHECK_POINT(camera_state_record.target, 1.0F, 18.0F, 3.0F);
    CHECK_FLOAT(camera_state_record.distance, 50.0F);
    CHECK_INT(camera_state_record.ang_x, MANUAL_PITCH);
    CHECK_INT(camera_state_record.ang_y, 0x1234);
    CHECK_INT(camera_state_record.ang_z, 0);
    CHECK_INT(camera_state_record.flags, 0);
}

TEST(follow_g_turns_with_the_lean_of_gravity)
{
    follow_g_setup(1.0F, -1.0F, 0.0F, 0);
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0x4000);
    CHECK_INT(camera_state_record.ang_x, MANUAL_PITCH - 0x2000);
    follow_g_setup(0.0F, -1.0F, 1.0F, 0);
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0);
    CHECK_INT(camera_state_record.ang_x, MANUAL_PITCH - 0x2000);
    follow_g_setup(0.0F, -2.0F, -2.0F, 0);
    camera_step_follow_g(&view);
    CHECK_INT((Uint16)camera_state_record.ang_y, 0x8000);
    CHECK_INT(camera_state_record.ang_x, MANUAL_PITCH - 0x2000);
    follow_g_setup(-1.0F, 0.0F, 0.0F, 0);
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, -0x4000);
    CHECK_INT(camera_state_record.ang_x, MANUAL_PITCH - 0x4000);
}

TEST(follow_g_changes_its_distance_while_y_is_held)
{
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TY | PDD_DGT_TL);
    camera_step_follow_g(&view);
    CHECK_FLOAT(follow_g_distance, 52.0F);
    CHECK_FLOAT(camera_state_record.distance, 50.0F);
    CHECK_INT(camera_state_record.ang_y, 0x1234);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TY | PDD_DGT_TR);
    camera_step_follow_g(&view);
    CHECK_FLOAT(follow_g_distance, 48.0F);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TY | PDD_DGT_TL | PDD_DGT_TR);
    camera_step_follow_g(&view);
    CHECK_FLOAT(follow_g_distance, 52.0F);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TY);
    camera_step_follow_g(&view);
    CHECK_FLOAT(follow_g_distance, 50.0F);
    CHECK_INT(camera_state_record.flags, 0);
}

TEST(follow_g_turns_by_the_triggers)
{
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TL);
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1234 - 0x200);
    CHECK_INT(camera_state_record.flags, CAMERA_TURNED);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TR);
    camera_state_record.flags = 0x10;
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1234 + 0x200);
    CHECK_INT(camera_state_record.flags, 0x10 | CAMERA_TURNED);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TL | PDD_DGT_TR);
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1234 - 0x200);
    CHECK_FLOAT(follow_g_distance, 50.0F);
}

TEST(follow_g_turns_behind_knuckles_as_he_pushes)
{
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TL | PDD_DGT_TY);
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y,
              0x1234 + ((Sint16)(0xc000 - 0x1234) >> 2));
    CHECK_INT(camera_state_record.flags, 0);
    CHECK_FLOAT(follow_g_distance, 50.0F);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TL);
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH + 1;
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1234 - 0x200);
    follow_g_setup(0.0F, -1.0F, 0.0F, PDD_DGT_TL);
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES - 1;
    player.mode = KNUCKLES_PUSH;
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y, 0x1234 - 0x200);
    follow_g_setup(0.0F, -1.0F, 0.0F, 0);
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    player.ang.y = 0x1000;
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y,
              0x1234 + ((Sint16)(0xc000 - 0x1000 - 0x1234) >> 2));
    follow_g_setup(0.0F, -1.0F, 0.0F, 0);
    PLAYER_VARS(&player)->character = CHARACTER_KNUCKLES;
    player.mode = KNUCKLES_PUSH;
    player.ang.y = 1;
    camera_step_follow_g(&view);
    CHECK_INT(camera_state_record.ang_y,
              0x1234 + ((Sint16)(0xc000 - 1 - 0x1234) >> 2));
}

/* ---- E103 ------------------------------------------------------------------ */

static struct task_work e103;
static NJS_POINT3 e103_points[2];

static void e103_setup(Float x, Float line_y, Float line_z)
{
    follow_setup();
    memset(&e103, 0, sizeof e103);
    set_pos(&e103.pos, x, 0.0F, 0.0F);
    set_pos(&e103_points[0], 0.0F, line_y, line_z);
    set_pos(&e103_points[1], 10.0F, line_y, line_z);
    camera_set_e103(&e103, e103_points);
}

TEST(e103_keeps_both_in_view_from_its_line)
{
    e103_setup(200.0F, 0.0F, 50.0F);
    CHECK_PTR(e103_target, &e103);
    CHECK_PTR(e103_line, e103_points);
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.target, 100.0F, 0.0F, 0.0F);
    CHECK_POINT(camera_state_record.pos, 100.0F, 14.0F, 200.0F);
}

TEST(e103_stays_100_to_350_away)
{
    e103_setup(50.0F, 0.0F, 50.0F);
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.pos, 25.0F, 14.0F, 100.0F);
    e103_setup(1000.0F, 0.0F, 50.0F);
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.pos, 500.0F, 14.0F, 350.0F);
    e103_setup(300.0F, 0.0F, -50.0F);
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.pos, 150.0F, 14.0F, -300.0F);
}

TEST(e103_sits_above_14_over_player_0_only_when_its_line_does)
{
    e103_setup(200.0F, 300.0F, 0.0F);
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.pos, 100.0F, 200.0F, 0.0F);
    e103_setup(200.0F, -300.0F, 0.0F);
    player.pos.y = 10.0F;
    e103.pos.y = 10.0F;
    e103_points[0].y = -300.0F;
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.pos, 100.0F, 24.0F, 0.0F);
    CHECK_POINT(camera_state_record.target, 100.0F, 10.0F, 0.0F);
}

TEST(e103_takes_the_middle_in_3d)
{
    e103_setup(0.0F, 0.0F, 0.0F);
    set_pos(&player.pos, 2.0F, 4.0F, 6.0F);
    set_pos(&e103.pos, 4.0F, 8.0F, 12.0F);
    set_pos(&e103_points[0], 0.0F, 100.0F, 0.0F);
    set_pos(&e103_points[1], 1.0F, 100.0F, 0.0F);
    camera_step_e103(&view);
    CHECK_POINT(camera_state_record.target, 3.0F, 6.0F, 9.0F);
    CHECK(camera_state_record.pos.y > 6.0F);
}

TEST(e103_sits_toward_a_line_in_3d)
{
    NJS_POINT3 t = {3.0F, 6.0F, 9.0F};
    NJS_VECTOR v = {10.0F, 20.0F, 30.0F};
    NJS_POINT3 p0 = {50.0F, 0.0F, 20.0F};
    NJS_VECTOR n;
    Float k;
    Float length;

    e103_setup(0.0F, 0.0F, 0.0F);
    /* 2, 132, 6 apart: 132.2 out, held to no less than 100 */
    set_pos(&player.pos, 2.0F, -60.0F, 6.0F);
    set_pos(&e103.pos, 4.0F, 72.0F, 12.0F);
    e103_points[0] = p0;
    set_pos(&e103_points[1], 60.0F, 20.0F, 50.0F);
    camera_step_e103(&view);
    k = (((t.x - p0.x) * v.x) + ((t.y - p0.y) * v.y) + ((t.z - p0.z) * v.z)) /
        ((v.x * v.x) + (v.y * v.y) + (v.z * v.z));
    n.x = p0.x + (v.x * k) - t.x;
    n.y = p0.y + (v.y * k) - t.y;
    n.z = p0.z + (v.z * k) - t.z;
    length = sqrtf((n.x * n.x) + (n.y * n.y) + (n.z * n.z)) /
             sqrtf((2.0F * 2.0F) + (132.0F * 132.0F) + (6.0F * 6.0F));
    CHECK_POINT(camera_state_record.target, 3.0F, 6.0F, 9.0F);
    CHECK(camera_state_record.pos.y > -46.0F);
    CHECK_POINT(camera_state_record.pos, t.x + (n.x / length),
                t.y + (n.y / length), t.z + (n.z / length));
}

/* ---- the US trail ---------------------------------------------------------- */

#ifdef SA_US
static void trail_setup(int steps, int count)
{
    follow_setup();
    view.steps = steps;
    trail_state = 1;
    trail_steps = count;
    set_pos(&player.pos, 0.0F, 0.0F, 1000.0F);
}

TEST(us_trail_starts_where_the_camera_is)
{
    trail_setup(0, 33);
    trail_state = 2;
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    camera_step_trail(&view);
    CHECK(traced("back:50 back:51"));
    CHECK_POINT(camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    CHECK_POINT(camera_state_record.target, 0.0F, 10.0F, 1000.0F);
    CHECK_INT(trail_state, 1);
    CHECK_INT(trail_steps, 1);
}

TEST(us_trail_eases_along_player_0s_trail)
{
    trail_setup(1, 45);
    set_pos(&trail[25], 10.0F, 0.0F, 0.0F);
    set_pos(&trail[26], 20.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 0.0F, 100.0F);
    camera_step_trail(&view);
    CHECK(traced("back:25 back:26"));
    CHECK_POINT(camera_state_record.pos, 2.5F, 0.0F, 50.0F);
    trail_setup(1, 45);
    set_pos(&trail[25], 10.0F, 20.0F, 30.0F);
    set_pos(&trail[26], 20.0F, 40.0F, 70.0F);
    set_pos(&camera_state_record.pos, 2.0F, 4.0F, 100.0F);
    camera_step_trail(&view);
    CHECK_POINT(camera_state_record.pos, 3.5F, 7.0F, 55.0F);
    CHECK_INT(trail_state, 1);
    CHECK_INT(trail_steps, 46);
}

TEST(us_trail_ends_near_the_eyes_or_after_90_steps)
{
    trail_setup(1, 10);
    set_pos(&player.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 5.0F);
    memset(trail, 0, sizeof trail);
    trail_steps = 0;
    camera_step_trail(&view);
    CHECK_INT(trail_state, 2);
    trail_setup(1, 0);
    set_pos(&player.pos, 0.0F, 0.0F, 0.0F);
    set_pos(&camera_state_record.pos, 0.0F, 10.0F, 20.0F);
    camera_step_trail(&view);
    CHECK_INT(trail_state, 1);
    trail_setup(1, 0);
    set_pos(&player.pos, 100.0F, 50.0F, 200.0F);
    set_pos(&camera_state_record.pos, 110.0F, 65.0F, 205.0F);
    camera_step_trail(&view);
    CHECK_INT(trail_state, 2);
    trail_setup(1, 0);
    set_pos(&player.pos, 100.0F, 50.0F, 200.0F);
    set_pos(&camera_state_record.pos, 110.0F, 80.0F, 205.0F);
    camera_step_trail(&view);
    CHECK_INT(trail_state, 1);
    trail_setup(1, 89);
    camera_step_trail(&view);
    CHECK_INT(trail_state, 2);
    trail_setup(1, 88);
    camera_step_trail(&view);
    CHECK_INT(trail_state, 1);
}

static void trail_ends(int mode)
{
    trail_setup(1, 0);
    trail_state = 2;
    camera_mode = mode;
    camera_step_trail(&view);
}

TEST(us_trail_hands_over_to_the_matching_knuckles_mode)
{
    trail_ends(CAMERA_MODE_A_TRAIL);
    CHECK_STR(trace, "switch:5");
    trail_ends(CAMERA_MODE_A_TRAIL + 1);
    CHECK_STR(trace, "switch:6");
    trail_ends(CAMERA_MODE_A_TRAIL + 2);
    CHECK_STR(trace, "switch:7");
    trail_ends(CAMERA_MODE_A_TRAIL - 1);
    CHECK_STR(trace, "switch:4 adjust:23");
    trail_ends(CAMERA_MODE_A_TRAIL + 3);
    CHECK_STR(trace, "switch:4 adjust:23");
}
#endif
