/* the cases of a cart's life, for modules/stg03/cart.c and
 * modules/minicart/e_cart.c, which has the same carts. include it after the
 * game's file */
#ifndef TESTS_GAME_STG03_CART_CASES_H
#define TESTS_GAME_STG03_CART_CASES_H

#include "modules/stg03/cart_parts.h"

/* ---- the start ----------------------------------------------------------- */

TEST(a_cart_starts_as_it_was_placed)
{
    static const struct {
        Float color, empty, look;
        int texture, mode, seen;
    } carts[] = {
        {0.0F, 0.0F, 0.0F, 68, CART_MONKEY_DRIVEN, LOOK_PLAIN},
        {6.0F, 1.0F, 1.0F, 93, CART_EMPTY, LOOK_BIG},
        {2.0F, 2.0F, 2.0F, 80, CART_MONKEY_DRIVEN, LOOK_E102},
        {1.9F, 1.9F, 3.0F, 70, CART_EMPTY, LOOK_PLAIN},
        {5.0F, 0.0F, -1.0F, 92, CART_MONKEY_DRIVEN, LOOK_PLAIN},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof carts / sizeof carts[0]; i++) {
        begin();
        task = place(cart_step, 1.0F, 2.0F, 3.0F);
        task->work->scl.x = carts[i].color;
        task->work->scl.y = carts[i].empty;
        task->work->scl.z = carts[i].look;
        cart_step(task);
        CHECK_INT(task->work->mode, carts[i].mode);
        CHECK_INT(CART(task)->color, carts[i].texture);
        CHECK_INT(CART(task)->look, carts[i].seen);
        CHECK_INT(CART(task)->vitality, 3);
        CHECK_INT(CART(task)->flags, 0); /* the block is cleared */
        CHECK_FLOAT(CART(task)->last_pos.z, 3.0F);
        CHECK_INT(task->work->id, CART_ID);
        CHECK_INT(children[0].collision.kind, COLLISION_ENEMY);
    }
    task->destructor(task);
    CHECK_INT(given_back, 1);
    CHECK_PTR(CART(task), NULL);
    task->destructor(task);
    CHECK_INT(given_back, 1);
}

TEST(on_the_circuit_the_driver_picks_the_cart)
{
    static const struct {
        int character, texture, look;
    } drivers[] = {
        {CHARACTER_SONIC, 70, LOOK_PLAIN},    {CHARACTER_TAILS, 90, LOOK_PLAIN},
        {CHARACTER_KNUCKLES, 85, LOOK_PLAIN}, {CHARACTER_AMY, 92, LOOK_PLAIN},
        {CHARACTER_E102, 68, LOOK_E102},      {CHARACTER_BIG, 80, LOOK_BIG},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof drivers / sizeof drivers[0]; i++) {
        begin();
        stage_act = STAGE_ACT(STAGE_CART, 1);
        character = drivers[i].character;
        task = cart(1);
        CHECK_INT(CART(task)->color,
                  cart_colors[cart_character_colors[character]]);
        CHECK_INT(CART(task)->look, drivers[i].look);
    }
}

TEST(on_the_circuit_he_boards_by_himself)
{
    struct task *task;
    int i;

    begin();
    stage_act = STAGE_ACT(STAGE_CART, 0);
    task = cart(1);
    task->work->pos.x = 50.0F;
    for (i = 0; i < 5; i++) {
        cart_step(task);
        CHECK(task->work->pos.x != 0.0F);
    }
    CART(task)->speed.x = 3.0F;
    cart_step(task); /* to the pose of its act, all 0 here */
    CHECK_FLOAT(task->work->pos.x, 0.0F);
    CHECK_FLOAT(CART(task)->speed.x, 0.0F);
    for (i = 6; i < BOARD_AT; i++) {
        cart_step(task);
        CHECK_INT(task->work->mode, CART_EMPTY);
    }
    CHECK_LOG("");
    cart_step(task);
    CHECK_INT(task->work->mode, CART_BOARDING);
    CHECK_INT(hero.submode, PLAYER_MODE_RIDE);
}

TEST(the_stage_starts_the_carts_common_state)
{
    int i;

    begin();
    camera_cart_action = 3;
    cart_ridden = &hero_task;
    cart_setup();
    CHECK_PTR(cart_ridden, NULL);
    CHECK_INT(camera_cart_action, 0);
    CHECK_FLOAT(cart_motions[CHARACTER_SONIC].hover_height, 5.0F);
    CHECK_INT(made, 2);
    for (i = 0; i < 11; i++) { /* both start at level 0 */
        STEP_CHILD(1);
    }
    CHECK_INT(killed, 0);
    STEP_CHILD(1);
    CHECK_INT(killed, 1);
    hero_collision.flags = COLLISION_HIT;
    STEP_CHILD(0);
    CHECK_INT(player_touched, 1);
    hero_collision.flags = 0;
    STEP_CHILD(0);
    CHECK_INT(player_touched, 0);
    stage_act = STAGE_ACT(STAGE_CART, 2);
    cart_start_routes[2].count = 12;
    cart_no_route.count = 34;
    cart_setup();
    CHECK_FLOAT(cart_motions[CHARACTER_SONIC].hover_height, 9.0F);
    CHECK_INT(cart_routes[2][0].count, 12);
    CHECK_INT(cart_routes[2][1].count, 34);
    CHECK_INT(cart_routes[2][ROUTES - 1].count, 34);
    CHECK_INT(cart_routes[1][0].count, 0);
    CHECK_INT(cart_routes[3][0].count, 2);
}

TEST(the_editor_changes_a_cart_as_it_looks_on)
{
    struct task *task;

    begin();
    editing = TRUE;
    task = place(cart_step, 0.0F, 0.0F, 0.0F);
    task->work->scl.x = 7.0F;
    task->work->scl.z = 3.0F;
    cart_step(task);
    CHECK_FLOAT(task->work->scl.x, 0.0F); /* round the colors */
    CHECK_INT(CART(task)->color, 68);
    CHECK_INT(CART(task)->look, LOOK_PLAIN);
    CHECK_INT(task->work->mode, CART_MONKEY_DRIVEN);
    CHECK_INT(CART(task)->flags, CART_MONKEY);
    CHECK_INT(trees, 1);
    task->work->scl.x = -1.0F;
    task->work->scl.y = 1.0F;
    task->work->scl.z = 2.0F;
    cart_step(task);
    CHECK_FLOAT(task->work->scl.x, 6.0F);
    CHECK_INT(CART(task)->look, LOOK_E102);
    CHECK_INT(task->work->mode, CART_EMPTY);
    CHECK_INT(CART(task)->flags, 0);
    CHECK_INT(trees, 1);
    CHECK_INT(allocated, 1);
    CHECK_PTR(task->work->collision, NULL);
}

TEST(a_far_cart_stands_still_unseen)
{
    struct task *task;

    begin();
    task = cart(0);
    CART(task)->speed.x = 5.0F;
    far = TRUE;
    cart_step(task);
    CHECK_PTR(task->draw, NULL);
    CHECK_FLOAT(task->work->pos.x, 0.0F);
    far = FALSE;
    cart_step(task);
    CHECK_PTR(task->draw, cart_draw);
    CHECK(task->work->pos.x > 0.0F);
    task->work->mode = CART_WRECKED;
    cart_step(task);
    CHECK_PTR(task->draw, cart_pieces_draw);
    task->work->mode = CART_END;
    cart_step(task);
    CHECK(strstr(fight_log, "gone;") != NULL);
}

/* ---- getting in and out -------------------------------------------------- */

TEST(he_boards_near_with_a)
{
    static const struct {
        Float x;
        int flags, submode;
        Uint32 press;
        Bool boards;
    } tries[] = {
        {39.0F, PLAYER_ON_LAND, 0, PDD_DGT_TA, TRUE},
        {41.0F, PLAYER_ON_LAND, 0, PDD_DGT_TA, FALSE},
        {39.0F, 0, 0, PDD_DGT_TA, FALSE},
        {39.0F, PLAYER_ON_LAND, PLAYER_MODE_RIDE, PDD_DGT_TA, FALSE},
        {39.0F, PLAYER_ON_LAND, 0, PDD_DGT_TB, FALSE},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof tries / sizeof tries[0]; i++) {
        begin();
        task = cart(1);
        hero.pos = task->work->pos;
        hero.pos.x = tries[i].x;
        hero.flags = tries[i].flags;
        hero.submode = (Sint8)tries[i].submode;
        cart_step(task); /* his flags are those of the step before */
        pad_records[0].press = tries[i].press;
        hero.flags = 0;
        cart_step(task);
        CHECK_INT(task->work->mode,
                  tries[i].boards ? CART_BOARDING : CART_EMPTY);
    }
}

TEST(he_leaps_in_and_lands_aligned)
{
    struct task *task;
    Float top = 0.0F;
    int steps;

    begin();
    task = cart(1);
    task->work->mode = CART_BOARDING;
    task->work->ang.y = 0x1000;
    hero.pos.x = -30.0F;
    hero.pos.y = 5.0F;
    hero.pos.z = 15.0F;
    hero.ang.y = 0xf000; /* short of 0x3000 by a quarter turn */
    fight_log[0] = 0;
    for (steps = 0; task->work->mode == CART_BOARDING; steps++) {
        CHECK(steps < 100);
        cart_step(task);
        if (steps == 0) {
            CHECK_FLOAT(CART(task)->board_speed.x, 1.0F);
            CHECK_FLOAT(CART(task)->board_speed.z, -0.5F);
            CHECK_INT(CART(task)->board_spin.y, 0x4000 / BOARD_STEPS);
            CHECK_FLOAT(CART(task)->board_speed.y, 4.5F - 0.3F);
        }
        top = hero.pos.y > top ? hero.pos.y : top;
    }
    CHECK(steps > BOARD_PEAK);
    CHECK_NEAR(top, 41.0F, 0.5F);
    CHECK_INT(task->work->mode, CART_RIDDEN);
    CHECK_FLOAT(hero.pos.x, 0.0F);
    CHECK_FLOAT(hero.pos.y, task->work->pos.y + 1.0F);
    CHECK_INT(hero.ang.y, 0x3000);
    CHECK_PTR(cart_ridden, task);
    CHECK_FLOAT(hero_shapes[0].radius, 10.0F);
    CHECK_INT(CART(task)->ring_loss_timer, 60);
    CHECK_LOG("camera 49;");
    CHECK_INT(hero_shapes[0].levels & SHAPE_GUARD, GUARD(3));
}

TEST(a_leap_turns_the_shorter_way)
{
    struct task *task;

    begin();
    task = cart(1);
    task->work->mode = CART_BOARDING;
    task->work->ang.x = 0x100;
    task->work->ang.z = 0xff00;
    CART(task)->slope.x = 0x100; /* it lies along the ground */
    CART(task)->slope.z = 0xff00;
    hero.ang.y = 0x5000; /* past 0x4000 */
    cart_step(task);
    CHECK_INT(CART(task)->board_spin.x, 0x100 / BOARD_STEPS);
    CHECK_INT(CART(task)->board_spin.y, -(0x1000 / BOARD_STEPS));
    CHECK_INT(CART(task)->board_spin.z, -(0x100 / BOARD_STEPS));
}

TEST(a_leap_that_misses_throws_him_off)
{
    struct task *task;
    int steps;

    begin();
    task = cart(1);
    task->work->mode = CART_BOARDING;
    hero.pos = task->work->pos;
    children[0].shapes[0].flags |= SHAPE_OFF;
    for (steps = 0; steps < 20; steps++) {
        cart_step(task);
    }
    task->work->pos.x = 30.0F; /* knocked away beneath him */
    fight_log[0] = 0;
    for (steps = 0; task->work->mode == CART_BOARDING; steps++) {
        CHECK(steps < 100);
        cart_step(task);
    }
    CHECK_INT(task->work->mode, CART_EMPTY);
    CHECK_LOG("off 0 0 0;");
    CHECK_INT(CART(task)->release_timer, RELEASE_STEPS);
    CHECK_INT(children[0].shapes[0].flags & SHAPE_OFF, 0);
    registered = 0; /* it can't be hit for a while */
    for (steps = 0; registered == 0; steps++) {
        CHECK(steps < 100);
        cart_step(task);
    }
    CHECK_INT(steps, RELEASE_STEPS);
}

TEST(the_stage_holds_places_and_releases_him)
{
    static NJS_POINT3 pos = {7.0F, 80.0F, 9.0F};
    static struct angles ang = {1, 2, 3};
    struct task *task;

    begin();
    CHECK_PTR(cart_hold(), NULL);
    task = ridden();
    cart_place(task, &pos, &ang); /* only once held */
    CHECK_FLOAT(task->work->pos.x, 0.0F);
    CHECK_PTR(cart_hold(), task);
    CHECK_INT(task->work->mode, CART_HELD);
    cart_place(task, &pos, &ang);
    CHECK_INT(task->work->ang.y, 2);
    CART(task)->speed.x = 5.0F;
    cart_step(task);
    CHECK_FLOAT(task->work->pos.x, 7.0F); /* it doesn't move itself */
    CHECK_FLOAT(hero.pos.y, 80.0F);
    CHECK_INT(hero.ang.y, 0x4000 - 2);
    fight_log[0] = 0;
    cart_release(task);
    CHECK_LOG("off 0 2 2;restore;");
    CHECK_INT(task->work->mode, CART_RELEASED);
    CHECK_FLOAT(hero_shapes[0].radius, 3.0F);
    CHECK_PTR(cart_ridden, NULL);
    hero.pos.y = 1.0F;
    cart_step(task);
    CHECK_FLOAT(hero.pos.y, 1.0F); /* and carries him no more */
    CHECK_INT(task->work->mode, CART_RELEASED);
}

/* ---- the pad ------------------------------------------------------------- */

TEST(the_pad_drives_and_steers)
{
    static const struct {
        Uint32 on;
        Float drive;
        int turn; /* at no speed */
    } pads[] = {
        {PDD_DGT_TA, 0.5F, 184},
        {PDD_DGT_TB, -0.25F, 184},
        {PDD_DGT_TA | PDD_DGT_TB, 0.5F, 184},
        {0, 0.0F, 369},
    };
    struct task *task;
    size_t i;

    begin();
    task = ridden();
    for (i = 0; i < sizeof pads / sizeof pads[0]; i++) {
        pad_records[0].on = pads[i].on;
        push_stick(0x7f00);
        task->work->ang.y = 0;
        cart_steer(task, task->work);
        CHECK_NEAR(CART(task)->drive.z, pads[i].drive, 1e-3F);
        CHECK_NEAR(task->work->ang.y, -pads[i].turn, 1);
        push_stick(-0x7f00);
        task->work->ang.y = 0;
        cart_steer(task, task->work);
        CHECK_NEAR(task->work->ang.y, pads[i].turn, 1);
    }
    push_stick(0);
    task->work->ang.y = 0x4000; /* it drives the way it faces */
    pad_records[0].on = PDD_DGT_TA;
    cart_steer(task, task->work);
    CHECK_NEAR(CART(task)->drive.x, 0.5F, 1e-3F);
    CHECK_NEAR(CART(task)->drive.z, 0.0F, 1e-3F);
}

TEST(rings_raise_its_top_speed)
{
    static const struct {
        int rings;
        Float limit;
    } counts[] = {{0, 5.0F}, {50, 7.5F}, {99, 9.95F}, {500, 9.95F}};
    struct task *task;
    size_t i;

    begin();
    task = ridden();
    pad_records[0].on = PDD_DGT_TA;
    for (i = 0; i < sizeof counts / sizeof counts[0]; i++) {
        purse = counts[i].rings;
        CART(task)->speed.z = counts[i].limit - 0.01F;
        cart_steer(task, task->work);
        CHECK_NEAR(CART(task)->speed_limit, counts[i].limit, 1e-3F);
        CHECK_NEAR(CART(task)->drive.z, 0.5F, 1e-3F);
        CART(task)->speed.z = counts[i].limit + 0.01F;
        cart_steer(task, task->work);
        CHECK_FLOAT(CART(task)->drive.z, 0.0F);
    }
}

TEST(a_boost_adds_to_the_gas_and_fades)
{
    struct task *task;

    begin();
    task = ridden();
    cart_set_boost(0.015F);
    pad_records[0].on = PDD_DGT_TA;
    cart_steer(task, task->work);
    CHECK_NEAR(CART(task)->drive.z, 0.515F, 1e-4F);
    CHECK_NEAR(CART(task)->boost, 0.006F, 1e-5F);
    cart_steer(task, task->work);
    CHECK_FLOAT(CART(task)->boost, 0.0F);
}

/* ---- the drift ----------------------------------------------------------- */

/* hold A, a trigger and the stick, at speed */
static struct task *drift_begin(int stick_x, Float speed)
{
    struct task *task = ridden();

    pad_records[0].on = PDD_DGT_TA | PDD_DGT_TR;
    push_stick(stick_x);
    CART(task)->speed.z = speed;
    cart_steer(task, task->work);
    return task;
}

TEST(a_drift_wants_gas_trigger_speed_and_stick)
{
    struct task *task;

    begin();
    CHECK_INT(CART(drift_begin(0x7f00, 4.5F))->drift_state, DRIFT_READY);
    CHECK_INT(cart_current->flags & CART_DRIFT_PLUS, CART_DRIFT_PLUS);
    begin();
    CHECK_INT(CART(drift_begin(-0x7f00, 4.5F))->drift_state, DRIFT_READY);
    CHECK_INT(cart_current->flags & CART_DRIFT_MINUS, CART_DRIFT_MINUS);
    begin();
    CHECK_INT(CART(drift_begin(0x7f00, 3.9F))->drift_state, DRIFT_NONE);
    begin();
    CHECK_INT(CART(drift_begin(19968, 4.5F))->drift_state, DRIFT_NONE);
    begin();
    task = ridden();
    CART(task)->speed.z = 4.5F;
    push_stick(0x7f00);
    pad_records[0].on = PDD_DGT_TA;
    cart_steer(task, task->work);
    CHECK_INT(CART(task)->drift_state, DRIFT_NONE);
    pad_records[0].on = PDD_DGT_TL;
    cart_steer(task, task->work);
    CHECK_INT(CART(task)->drift_state, DRIFT_NONE);
    pad_records[0].on = PDD_DGT_TL | PDD_DGT_TA;
    cart_steer(task, task->work);
    CHECK_INT(CART(task)->drift_state, DRIFT_READY);
}

TEST(a_drift_takes_three_steps_to_catch)
{
    struct task *task;
    int side;

    for (side = -1; side <= 1; side += 2) {
        begin();
        task = drift_begin(side * 0x7f00, 4.5F);
        cart_steer(task, task->work);
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_state, DRIFT_READY);
        CHECK_INT(CART(task)->flags & CART_DRIFTING, 0);
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_state, DRIFT_TURN);
        CHECK_INT(CART(task)->flags & CART_DRIFTING, CART_DRIFTING);
        CHECK_NEAR(CART(task)->drift_turn, side * 184, 1);
        begin();
        task = drift_begin(side * 0x7f00, 4.5F);
        cart_steer(task, task->work);
        push_stick(-side * 0x7f00); /* the other way */
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_state, DRIFT_NONE);
        begin();
        task = drift_begin(side * 0x7f00, 4.5F);
        CART(task)->speed.z = 3.0F;
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_state, DRIFT_NONE);
    }
}

TEST(a_drift_turns_ever_tighter_and_boosts)
{
    struct task *task;
    int side, turn, i;

    for (side = -1; side <= 1; side += 2) {
        begin();
        task = drift_begin(side * 0x7f00, 4.5F);
        for (i = 0; i < 3; i++) {
            cart_steer(task, task->work);
        }
        turn = CART(task)->drift_turn;
        for (i = 0; i < 3; i++) {
            CHECK_INT(CART(task)->drift_state, DRIFT_TURN);
            cart_steer(task, task->work);
        }
        CHECK_INT(CART(task)->drift_turn, turn + (3 * side));
        CHECK_INT(CART(task)->drift_state, DRIFT_BOOST);
        CHECK_FLOAT(CART(task)->boost, 0.0F);
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_turn, turn + (6 * side));
        CHECK_NEAR(CART(task)->boost, 0.001F, 1e-5F);
        CHECK_FLOAT(CART(task)->drive.z, 0.0F);
        pad_records[0].on = PDD_DGT_TB;
        cart_steer(task, task->work);
        CHECK(CART(task)->drive.z < 0.0F);
        CHECK_INT(CART(task)->drift_state, DRIFT_BOOST);
        push_stick(side * 9984); /* eased off */
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_state, DRIFT_NONE);
        CHECK_INT(CART(task)->flags & CART_DRIFTING, CART_DRIFTING);
        cart_steer(task, task->work); /* the next step clears it */
        CHECK_INT(CART(task)->flags &
                      (CART_DRIFTING | CART_DRIFT_PLUS | CART_DRIFT_MINUS),
                  0);
    }
}

TEST(too_slow_a_drift_ends)
{
    struct task *task;
    int state;

    for (state = DRIFT_TURN; state <= DRIFT_BOOST; state++) {
        begin();
        task = drift_begin(0x7f00, 4.5F);
        CART(task)->drift_state = (Sint16)state;
        CART(task)->speed.z = 3.9F;
        cart_steer(task, task->work);
        CHECK_INT(CART(task)->drift_state, DRIFT_NONE);
    }
}

/* ---- the way it moves ---------------------------------------------------- */

TEST(friction_and_grip_slow_it)
{
    struct task *task;

    begin();
    task = cart(1);
    CART(task)->speed.x = 3.0F;
    CART(task)->speed.z = -3.0F;
    cart_move(task, task->work);
    CHECK_NEAR(CART(task)->speed.x, 3.0F - 0.125F - 0.5F, 1e-3F);
    CHECK_NEAR(CART(task)->speed.z, -3.0F + 0.125F, 1e-3F);
    CHECK_NEAR(task->work->pos.x, 2.375F, 1e-3F);
    CART(task)->speed.x = -0.6F;
    CART(task)->speed.z = 0.1F;
    cart_move(task, task->work);
    CHECK_FLOAT(CART(task)->speed.x, 0.0F);
    CHECK_FLOAT(CART(task)->speed.z, 0.0F);
    task->work->ang.y = 0x4000; /* now along x is ahead */
    CART(task)->speed.x = 3.0F;
    cart_move(task, task->work);
    CHECK_NEAR(CART(task)->speed.x, 2.875F, 1e-3F);
    CART(task)->flags |= CART_DRIFTING; /* and z is free of friction */
    task->work->ang.y = 0;
    CART(task)->speed.x = 0.0F;
    CART(task)->speed.z = 3.0F;
    cart_move(task, task->work);
    CHECK_NEAR(CART(task)->speed.z, 3.0F, 1e-3F);
}

TEST(it_falls_and_slides_down_a_slope)
{
    struct task *task;

    begin();
    task = cart(1);
    task->work->pos.y = 13.1F;
    cart_find_ground(task, task->work);
    cart_fall(task, task->work);
    CHECK_INT(CART(task)->flags & CART_AIRBORNE, CART_AIRBORNE);
    CHECK_FLOAT(CART(task)->pull.y, -0.25F);
    CHECK_FLOAT(CART(task)->pull.z, 0.0F);
    task->work->pos.y = 7.9F;
    CART(task)->slope.x = 0x1000;
    cart_fall(task, task->work);
    CHECK_INT(CART(task)->flags & CART_AIRBORNE, 0);
    CHECK_FLOAT(CART(task)->pull.y, -0.25F);
    CHECK_NEAR(CART(task)->pull.z, 0.5F * 0.38268F, 1e-3F);
    CHECK_NEAR(CART(task)->pull.x, 0.0F, 1e-3F);
}

TEST(it_hovers_and_bobs_at_rest)
{
    struct task *task;
    Float lowest = 100.0F, highest = 0.0F;
    int i;

    begin();
    task = ridden();
    for (i = 0; i < 720; i++) {
        cart_hover(task->work);
        CHECK(task->work->pos.y >= 5.0F + CART(task)->bob_offset - 1e-3F);
        lowest = fminf(lowest, CART(task)->bob_offset);
        highest = fmaxf(highest, CART(task)->bob_offset);
    }
    CHECK_NEAR(lowest, -0.5F, 1e-2F);
    CHECK_NEAR(highest, 1.5F, 1e-2F);
    CART(task)->bob_offset = 1.0F;
    CART(task)->speed.x = -0.5F;
    CART(task)->speed.z = 0.5F;
    cart_hover(task->work);
    CHECK_FLOAT(CART(task)->bob_phase, 0.0F);
    CHECK_FLOAT(CART(task)->bob_offset, 0.98F);
    task->work->mode = CART_EMPTY;
    CART(task)->speed.x = 0.0F;
    cart_hover(task->work);
    CHECK_FLOAT(CART(task)->bob_phase, 0.0F);
}

TEST(walls_stop_an_unridden_cart)
{
    static const struct {
        enum side side;
        Float speed_x, speed_z, x, z;
    } sides[] = {
        {SIDE_PLUS_X, 3.0F, 0.0F, 1.0F, 0.0F},
        {SIDE_MINUS_X, -3.0F, 0.0F, -1.0F, 0.0F},
        {SIDE_PLUS_Z, 0.0F, 3.0F, 0.0F, 1.0F},
        {SIDE_MINUS_Z, 0.0F, -3.0F, 0.0F, -1.0F},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof sides / sizeof sides[0]; i++) {
        Float away = i & 1 ? -1.0F : 1.0F;

        begin();
        task = cart(1);
        put_wall(0, sides[i].side, away * 20.0F);
        put_wall(1, sides[i].side, away * 11.0F); /* the nearer counts */
        put_wall(2, sides[i].side, away * 15.0F);
        CART(task)->speed.x = sides[i].speed_x;
        CART(task)->speed.z = sides[i].speed_z;
        cart_move(task, task->work);
        CHECK_NEAR(task->work->pos.x, sides[i].x, 1e-3F);
        CHECK_NEAR(task->work->pos.z, sides[i].z, 1e-3F);
    }
}

TEST(a_floor_below_lifts_it_by_its_radius)
{
    struct task *task;

    begin();
    task = cart(1);
    task->work->flags |= CART_ON_LAND;
    put_wall(0, SIDE_BELOW, 0.0F);
    cart_move(task, task->work);
    CHECK_FLOAT(task->work->pos.y, 10.0F);
    CHECK_INT(task->work->flags & CART_ON_LAND, 0);
}

TEST(a_crash_costs_it_its_speed)
{
    struct task *task;

    begin();
    task = ridden();
    stop_x = 2.5F;
    task->work->ang.y = 0x4000;
    CART(task)->speed.x = 6.0F;
    cart_move(task, task->work);
    CHECK_INT(collides, 1);
    CHECK_FLOAT(task->work->pos.x, 2.5F);
    /* moved over 2 but under .9 of its speed */
    CHECK_LOG("sound 4a;shake;");
    CHECK_INT(CART(task)->flags & CART_BUMPED, CART_BUMPED);
    CHECK_NEAR(CART(task)->speed.x, 5.875F * 0.98F, 1e-2F);
    CHECK_FLOAT(hero_motion.speed.x, 0.0F);
    cart_move(task, task->work); /* against the wall it hardly moves */
    CHECK_LOG("");
    CHECK_INT(puffs, 1);
    CHECK_INT(CART(task)->flags & CART_BUMPED, 0);
    stage_act = STAGE_ACT(STAGE_CART, 0);
    CART(task)->speed.x = 6.0F;
    cart_move(task, task->work);
    CHECK_NEAR(CART(task)->speed.x, 5.875F * 0.9F, 1e-2F);
}

TEST(on_the_circuit_a_crash_sounds_other)
{
    struct task *task;

    begin();
    task = cart(1);
    stage_act = STAGE_ACT(STAGE_CART, 0);
    put_wall(0, SIDE_PLUS_X, 12.5F);
    task->work->ang.y = 0x4000;
    CART(task)->speed.x = 6.0F;
    cart_move(task, task->work);
    CHECK_LOG("sound 295;"); /* and no shake: he isn't in it */
}

TEST(it_tilts_in_the_air_and_in_a_drift)
{
    struct task *task;
    int i;

    begin();
    task = ridden();
    CART(task)->flags |= CART_AIRBORNE;
    cart_move(task, task->work);
    CHECK_INT(CART(task)->tilt.z, AIR_TILT);
    for (i = 0; i < 100; i++) {
        cart_move(task, task->work);
    }
    CHECK_INT(CART(task)->tilt.z, AIR_TILT_MOST);
    CART(task)->flags = CART_DRIFTING | CART_DRIFT_PLUS;
    cart_move(task, task->work);
    CHECK_INT(CART(task)->tilt.z, AIR_TILT_MOST / 2);
    CHECK_INT(CART(task)->tilt.x, -DRIFT_LEAN);
    CART(task)->flags = CART_DRIFTING | CART_DRIFT_MINUS;
    cart_move(task, task->work);
    cart_move(task, task->work);
    CHECK_INT(CART(task)->tilt.x, DRIFT_LEAN);
    CART(task)->flags = 0;
    CART(task)->tilt.x = 1000;
    CART(task)->slope.x = 1000;
    CART(task)->slope.z = -50;
    cart_move(task, task->work);
    CHECK_INT(CART(task)->tilt.x, 700);
    CHECK_INT(task->work->ang.x, SLOPE_TURN);
    CHECK_INT((Sint16)task->work->ang.z, -50);
}

TEST(a_drift_sprays_every_fifth_step)
{
    struct task *task;
    int i;

    begin();
    task = cart(1);
    CART(task)->flags |= CART_DRIFTING;
    CART(task)->ground_height = -3.0F;
    for (i = 0; i < 11; i++) {
        cart_dust(task, task->work);
    }
    CHECK_INT(sprays, 3);
    CHECK_FLOAT(puff_at.y, -3.0F);
    CART(task)->flags = 0;
    for (i = 0; i < 11; i++) {
        cart_dust(task, task->work);
    }
    CHECK_INT(sprays, 3);
    CHECK_INT(CART(task)->spray_wait, 0);
}

/* ---- the hits ------------------------------------------------------------ */

TEST(a_struck_monkey_is_out)
{
    struct task *task;

    begin();
    task = cart(0);
    task->work->flags |= COLLISION_DAMAGED;
    cart_take_hits(task, task->work);
    CHECK_INT(task->work->mode, CART_MONKEY_DRIVEN); /* he stands: no hit */
    hero.flags = 0;
    cart_take_hits(task, task->work);
    CHECK_LOG("explode;shake;");
    CHECK_FLOAT(thrown.y, 2.0F);
    CHECK_INT(task->work->mode, CART_EMPTY);
    CHECK_INT(CART(task)->vitality, 3);
}

TEST(a_ridden_cart_rams_a_monkeys_to_pieces)
{
    struct task *task;

    begin();
    task = cart(0);
    hero.submode = PLAYER_MODE_RIDE;
    cart_take_hits(task, task->work);
    CHECK_LOG("");
    task->work->flags |= COLLISION_DAMAGED;
    cart_take_hits(task, task->work);
    CHECK_LOG("shake;sound 19;");
    CHECK_INT(task->work->mode, CART_WRECKED);
}

TEST(a_monkey_that_hit_him_rests)
{
    struct task *task;

    begin();
    task = cart(0);
    task->work->collision->flags |= COLLISION_HIT;
    task->work->collision->hit = &children[1].collision;
    cart_take_hits(task, task->work);
    CHECK_INT(CART(task)->rest_timer, 0);
    task->work->collision->hit = &hero_collision;
    cart_take_hits(task, task->work);
    CHECK_INT(CART(task)->rest_timer, 40);
    CHECK_INT(children[0].shapes[0].levels & SHAPE_ATTACK, ATTACK(1));
    CHECK_INT(children[0].shapes[0].levels & SHAPE_GUARD, 0);
}

TEST(an_empty_cart_hurts_nobody)
{
    struct task *task;

    begin();
    task = cart(1);
    task->work->collision->flags |= COLLISION_TARGET;
    cart_take_hits(task, task->work);
    CHECK_INT(task->work->collision->flags & COLLISION_TARGET, 0);
    CHECK_INT(children[0].shapes[0].levels & SHAPE_ATTACK, 0);
    CHECK_INT(children[0].shapes[0].levels & SHAPE_GUARD, GUARD(1));
    CHECK_INT(registered, 1);
}

TEST(hurt_at_the_wheel_he_loses_rings_then_the_cart)
{
    struct task *task;
    int i;

    begin();
    task = ridden();
    purse = 5;
    hero.timer = 1;
    CART(task)->speed.z = 8.0F;
    cart_take_hits(task, task->work);
    CHECK_LOG("lose rings;");
    CHECK_FLOAT(CART(task)->speed.z, 4.0F);
    CHECK_INT(CART(task)->damage_timer, 40);
    purse = 0;
    for (i = 0; i < 40; i++) { /* safe a while */
        cart_take_hits(task, task->work);
        CHECK_LOG("");
    }
    children[0].shapes[0].flags |= SHAPE_OFF;
    cart_take_hits(task, task->work);
    CHECK_LOG("down;restore;sound 19;");
    CHECK_INT(task->work->mode, CART_WRECKED);
    CHECK_INT(CART(task)->damage_timer, 0);
    CHECK_INT(children[0].shapes[0].flags & SHAPE_OFF, 0);
    CHECK_PTR(cart_ridden, NULL);
    CHECK_FLOAT(hero_shapes[0].radius, 3.0F);
}

TEST(he_rams_only_the_way_he_looks)
{
    static const struct {
        Angle aim;
        Bool ahead;
    } aims[] = {
        {0x4000, TRUE}, {0x4000 + 0x1fff, TRUE}, {0x4000 + 0x2000, FALSE},
        {0x2001, TRUE}, {0x2000, FALSE},         {0xc000, FALSE},
    };
    struct task *task;
    size_t i;

    begin();
    task = ridden();
    for (i = 0; i < sizeof aims / sizeof aims[0]; i++) {
        hero_motion.aim.y = aims[i].aim;
        hero_shapes[0].levels = ATTACK(3) | GUARD(3);
        cart_take_hits(task, task->work);
        CHECK_INT(hero_shapes[0].levels & SHAPE_ATTACK,
                  aims[i].ahead ? ATTACK(2) : 0);
        CHECK_INT(hero_shapes[0].levels & SHAPE_GUARD,
                  aims[i].ahead ? GUARD(1) : 0);
    }
}

/* ---- the wreck ----------------------------------------------------------- */

TEST(a_wreck_flies_apart)
{
    struct task *task;
    struct cart *record;
    int i;

    begin();
    task = cart(1);
    record = CART(task);
    task->work->mode = CART_WRECKED;
    task->work->ang.y = 77;
    record->speed.x = 6.0F;
    record->speed.y = 2.0F;
    cart_step(task);
    CHECK_INT(puffs, CART_PIECES);
    CHECK_INT(pieces, CART_PIECES);
    for (i = 0; i < CART_PIECES; i++) {
        CHECK_FLOAT(record->piece_pos[i].y, 5.0F);
        CHECK_NEAR(record->piece_speed[i].x, 3.0F, 1e-3F); /* half its own */
        CHECK_NEAR(record->piece_speed[i].y, 2.0F, 1e-3F);
        CHECK_NEAR(record->piece_speed[i].z, 0.0F, 1e-3F);
        CHECK_INT(record->piece_ang[i].y, 77);
        CHECK_INT(record->piece_spin[i].x, 0);
    }
    cart_step(task);
    CHECK_NEAR(record->piece_pos[0].x, 3.0F, 1e-3F);
    CHECK_NEAR(record->piece_speed[0].y, 1.98F, 1e-3F);
    begin();
    roll_all(0.0F);
    task = cart(1);
    record = CART(task);
    task->work->mode = CART_WRECKED;
    cart_step(task);
    CHECK_FLOAT(record->piece_speed[4].x, -2.0F);
    CHECK_FLOAT(record->piece_speed[4].y, 0.0F);
    CHECK_INT(record->piece_spin[4].z, (int)(-10 * PER_DEGREE));
}

TEST(a_piece_bounces_then_lies_still)
{
    struct task *task;
    struct cart *record;

    begin();
    task = cart(1);
    record = CART(task);
    task->work->mode = CART_WRECKED;
    cart_step(task);
    puffs = 0;
    record->piece_pos[3].y = 1.0F;
    record->piece_speed[3].x = 4.0F;
    record->piece_speed[3].y = -2.0F;
    record->piece_spin[3].x = 100;
    cart_step(task);
    CHECK_INT(puffs, 1);
    CHECK_FLOAT(record->piece_pos[3].y, 0.0F);
    CHECK_FLOAT(record->piece_speed[3].x, 2.0F);
    CHECK_NEAR(record->piece_speed[3].y, 1.01F, 1e-4F);
    CHECK_INT(record->piece_spin[3].x, 50);
    CHECK_INT(record->piece_stopped[3], 0);
    record->piece_speed[3].x = 0.4F;
    record->piece_speed[3].y = -0.4F;
    record->piece_speed[3].z = 0.0F;
    cart_step(task);
    CHECK_INT(record->piece_stopped[3], 1);
    pieces = 0;
    cart_step(task);
    CHECK_INT(pieces, CART_PIECES - 1); /* a still one's gone from sight */
}

TEST(once_every_piece_lies_the_cart_goes)
{
    struct task *task;
    int steps;

    begin();
    task = cart(1);
    task->work->mode = CART_WRECKED;
    cart_step(task);
    memset(CART(task)->piece_stopped, 1, CART_PIECES);
    for (steps = 0; task->work->mode == CART_WRECKED; steps++) {
        CHECK(steps < 50);
        cart_step(task);
    }
    CHECK_INT(steps, 4); /* its timer from 1 to 5 */
    CHECK_INT(task->work->mode, CART_END);
}

#endif
