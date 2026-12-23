/* the cases of where a cart goes and how it looks, for modules/stg03/cart.c
 * and modules/minicart/e_cart.c, which has the same carts. include it after
 * the game's file */
#ifndef TESTS_GAME_STG03_CART_TRACK_CASES_H
#define TESTS_GAME_STG03_CART_TRACK_CASES_H

#include "modules/stg03/cart_parts.h"

/* ---- the monkeys --------------------------------------------------------- */

static NJS_POINT3 loop[4] = {{0.0F, 5.0F, 500.0F},
                             {500.0F, 5.0F, 500.0F},
                             {0.0F, 5.0F, 1000.0F},
                             {0.0F, 5.0F, 30.0F}};
static NJS_POINT3 second[2] = {{0.0F, 5.0F, 2000.0F}, {0.0F, 5.0F, 150.0F}};

/* a driven cart on two routes, player 0 out of its reach */
static struct task *driven(void)
{
    struct task *task;
    int act = stage_act & 0xff;

    cart_routes[act][0].points = loop;
    cart_routes[act][0].count = 4;
    cart_routes[act][1].points = second;
    cart_routes[act][1].count = 2;
    task = cart(0);
    hero.pos.x = 1000.0F;
    return task;
}

TEST(a_monkey_looks_for_a_route_three_points_a_step)
{
    struct task *task;

    begin();
    task = driven();
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route, 0);
    CHECK_INT(CART(task)->search.point, 3);
    CHECK_NEAR(CART(task)->drive.z, 0.125F, 1e-4F);
    cart_pilot(task, task->work); /* the fourth is within 200 */
    CHECK_INT(CART(task)->route, 1);
    CHECK_INT(CART(task)->route_point, 3);
}

TEST(the_search_goes_on_to_the_next_route_and_round)
{
    struct task *task;

    begin();
    task = driven();
    loop[3].z = 3000.0F;
    cart_find_route(task, 3);
    cart_find_route(task, 3);
    CHECK_INT(CART(task)->route, 2);
    CHECK_INT(CART(task)->route_point, 1);
    CART(task)->route = 0;
    second[1].z = 3000.0F;
    cart_find_route(task, 3); /* past the last, the first again */
    CHECK_INT(CART(task)->route, 0);
    CHECK_INT(CART(task)->search.route, 0);
    CHECK_INT(CART(task)->search.point, 2);
    second[1].z = 150.0F;
    loop[3].z = 30.0F;
}

TEST(a_monkey_drives_from_point_to_point)
{
    struct task *task;

    begin();
    task = driven();
    CART(task)->route = 1;
    CART(task)->route_point = 0;
    cart_pilot(task, task->work);
    CHECK_INT(task->work->ang.y, 0);
    CHECK_NEAR(CART(task)->drive.z, 0.5F, 1e-4F);
    task->work->pos.z = 461.0F; /* within 40 of it, so on to the next */
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route_point, 1);
    cart_pilot(task, task->work);
    CHECK_INT(task->work->ang.y, ROUTE_TURN);
    CHECK_NEAR(njScalor(&CART(task)->drive), 0.25F, 1e-3F); /* it brakes */
    CHECK(CART(task)->drive.z < 0.0F);
    CART(task)->route_point = 3;
    task->work->pos.z = 30.0F;
    cart_pilot(task, task->work); /* the last leads to the first */
    CHECK_INT(CART(task)->route_point, 0);
}

TEST(a_monkey_chases_him_within_100)
{
    struct task *task;

    begin();
    task = driven();
    CART(task)->route = 2;
    hero.pos = task->work->pos;
    hero.pos.x = 99.0F;
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route, 0);
    CHECK_INT(task->work->ang.y, CHASE_TURN);
    CHECK_NEAR(njScalor(&CART(task)->drive), 0.25F, 1e-3F);
    task->work->ang.y = 0x4000 - AIMED - CHASE_TURN + 8;
    cart_pilot(task, task->work);
    CHECK_NEAR(njScalor(&CART(task)->drive), 0.5F, 1e-3F);
    CHECK(CART(task)->drive.x > 0.4F);
    CART(task)->route = 2;
    CART(task)->rest_timer = 2; /* just hit him: it keeps to its route */
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route, 2);
    CHECK_INT(CART(task)->rest_timer, 1);
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->rest_timer, 0);
    hero.pos.x = 101.0F;
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route, 2);
    CHECK_INT(CART(task)->rest_timer, 0);
}

TEST(on_the_circuit_a_monkey_keeps_to_the_route)
{
    struct task *task;

    begin();
    stage_act = STAGE_ACT(STAGE_CART, 1);
    task = driven();
    hero.pos = task->work->pos;
    CART(task)->rest_timer = 1;
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route, 0);
    CHECK_INT(CART(task)->search.point, 3);
    CHECK_INT(CART(task)->rest_timer, 0);
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route, 1);
    CART(task)->route_point = 0;
    CART(task)->speed.z = 6.9F;
    cart_pilot(task, task->work);
    CHECK_NEAR(CART(task)->drive.z, 0.5F, 1e-4F);
    CART(task)->speed.z = 7.1F; /* fast enough */
    cart_pilot(task, task->work);
    CHECK_NEAR(CART(task)->drive.z, -0.25F, 1e-4F);
    CART(task)->speed.z = 0.0F;
    CART(task)->route_point = 1;
    cart_pilot(task, task->work); /* it isn't ahead */
    CHECK(CART(task)->drive.z < 0.0F);
    task->work->pos = loop[3];
    CART(task)->route_point = 3;
    cart_pilot(task, task->work);
    CHECK_INT(CART(task)->route_point, 0);
}

TEST(a_driven_cart_hums_as_it_goes)
{
    struct task *task;
    int i;

    begin();
    task = driven();
    for (i = 0; i < 60; i++) {
        cart_step(task);
    }
    CHECK_INT(whirls, 60);
    CHECK(task->work->pos.z > 50.0F);
    CHECK_FLOAT(task->work->pos.y, 5.0F);
    CHECK_INT(CART(task)->flags & CART_MONKEY, CART_MONKEY);
    CHECK_INT(trees, 60);
}

TEST(the_autopilot_takes_the_first_route)
{
    struct task *task;

    begin();
    cart_routes[3][0].points = loop;
    cart_routes[3][0].count = 4;
    task = ridden();
    cart_step(task);
    CHECK_INT(task->work->mode, CART_RIDDEN);
    cart_autopilot = 1;
    cart_step(task);
    CHECK_INT(task->work->mode, CART_AUTOPILOT);
    CHECK_INT(CART(task)->route, 1);
    CHECK_INT(CART(task)->route_point, 1);
    CART(task)->speed.z = 4.0F;
    CART(task)->rest_timer = 5;
    cart_step(task);
    CHECK(task->work->pos.z > 3.0F);
    CHECK_FLOAT(hero.pos.z, task->work->pos.z);
}

/* ---- the rails ----------------------------------------------------------- */

static NJS_POINT3 left[3] = {
    {-10.0F, 40.0F, 100.0F}, {-10.0F, 60.0F, 110.0F}, {-10.0F, 60.0F, 120.0F}};
static NJS_POINT3 right[3] = {
    {20.0F, 40.0F, 100.0F}, {20.0F, 60.0F, 110.0F}, {20.0F, 60.0F, 130.0F}};

TEST(the_first_act_ends_on_rails)
{
    static const struct {
        int act;
        Float y, z;
        int point;
        Bool enters;
    } tries[] = {
        {0, 31.0F, 101.0F, 0, TRUE},  {0, 29.0F, 101.0F, 0, FALSE},
        {0, 31.0F, 99.0F, 0, FALSE},  {0, 31.0F, 101.0F, 3, FALSE},
        {1, 31.0F, 101.0F, 0, FALSE},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof tries / sizeof tries[0]; i++) {
        begin();
        cart_routes[0][RAILS].points = left;
        cart_routes[0][RAILS].count = 3;
        task = ridden();
        stage_act = STAGE_ACT(STAGE_TWINKLE, tries[i].act);
        task->work->pos.y = tries[i].y;
        task->work->pos.z = tries[i].z;
        CART(task)->rail_point = tries[i].point;
        cart_enter_rails(task, task->work);
        CHECK_INT(task->work->mode, tries[i].enters ? CART_RAILS : CART_RIDDEN);
        CHECK_LOG(tries[i].enters ? "restore;" : "");
    }
}

TEST(the_rails_lead_it_between_them)
{
    struct task *task;

    begin();
    cart_routes[0][RAILS].points = left;
    cart_routes[0][RAILS].count = 3;
    cart_routes[0][RAILS + 1].points = right;
    cart_routes[0][RAILS + 1].count = 3;
    task = ridden();
    task->work->mode = CART_RAILS;
    task->work->pos.y = 30.0F;
    task->work->pos.z = 90.0F;
    task->work->ang.y = 0x1234;
    CART(task)->tilt.x = 5;
    cart_step(task);
    CHECK_FLOAT(task->work->pos.x, 5.0F);
    CHECK_FLOAT(task->work->pos.y, 35.0F); /* half way up to it */
    CHECK_FLOAT(task->work->pos.z, 100.0F);
    CHECK_INT(task->work->ang.y, 0);
    CHECK_NEAR(task->work->ang.x, -26.565F * PER_DEGREE, 2.0F);
    CHECK_INT(CART(task)->tilt.x, 0);
    CHECK_FLOAT(hero.pos.z, 100.0F);
    CHECK_INT(whirls, 1);
    cart_step(task);
    CHECK_FLOAT(task->work->pos.y, 47.5F);
    CHECK_LOG("");
    cart_step(task);
    CHECK_INT(task->work->mode, CART_RIDDEN); /* off with its last move */
    CHECK_FLOAT(CART(task)->speed.z, 15.0F);
    CHECK_FLOAT(CART(task)->speed.y, 6.25F);
    CHECK_LOG("camera 49;");
}

/* ---- the push ------------------------------------------------------------ */

TEST(a_panel_pushes_his_cart_with_him)
{
    static NJS_VECTOR way = {8.0F, 0.0F, 0.0F}, up = {0.0F, 6.0F, 6.0F};
    struct task *task;

    begin();
    task = ridden();
    CART(task)->last_pos.y = 20.0F;
    CART(task)->tilt.z = CART(task)->tilt.x = 9;
    cart_push(&hero_task, &way);
    CHECK_FLOAT(task->work->pos.x, 8.0F);
    CHECK_FLOAT(hero.pos.x, 8.0F);
    CHECK_FLOAT(hero.pos.y, 20.0F);
    CHECK_INT(task->work->ang.y, 0x4000); /* it faces along x */
    CHECK_INT(CART(task)->tilt.z, 0);
    CHECK_INT(CART(task)->tilt.x, 0);
    CHECK_LOG("shake;");
    CHECK_INT(made, 2);
    cart_push(&hero_task, &up);
    CHECK_INT((Uint16)task->work->ang.y, 0);
    CHECK_INT(CART(task)->tilt.z, LIFT_TILT);
    CHECK_INT(made, 2); /* its images trail it already */
}

TEST(a_panel_pushes_him_on_foot_and_a_monkey)
{
    static NJS_VECTOR way = {1.0F, 2.0F, 3.0F};
    struct task *task;

    begin();
    task = cart(0);
    cart_push(&hero_task, &way);
    CHECK_LOG("shake;");
    CHECK_FLOAT(thrown.z, 3.0F);
    CHECK_INT(made, 1);
    CART(task)->tilt.z = 9;
    cart_push(task, &way);
    CHECK_LOG("");
    CHECK_FLOAT(CART(task)->speed.y, 2.0F);
    CHECK_FLOAT(task->work->pos.z, 3.0F);
    CHECK_INT(CART(task)->tilt.z, 9);
    task->work->id = 0; /* nothing else is pushed */
    task->work->pos.z = 0.0F;
    cart_push(task, &way);
    CHECK_FLOAT(task->work->pos.z, 0.0F);
}

TEST(the_images_fade_out)
{
    struct task *task;
    int steps;

    begin();
    task = ridden();
    cart_afterimage_start(0.025F);
    cart_afterimage_start(1.0F);
    CHECK_INT(made, 2);
    CHECK_INT(cart_afterimages, AFTERIMAGES_START);
    CART(task)->flags |= CART_AIRBORNE;
    cart_carry_rider(task, task->work);
    CHECK_FLOAT(camera_place.target.x, 0.0F); /* the camera stays low */
    STEP_CHILD(1);
    CHECK_INT(cart_afterimages, AFTERIMAGES_ON);
    cart_carry_rider(task, task->work);
    CHECK_FLOAT(camera_place.target.x, 16.0F);
    CHECK_INT(made, 3);
    CHECK_FLOAT(AFTERIMAGE(CHILD(2))->strength, 0.025F);
    STEP_CHILD(1);
    STEP_CHILD(1);
    CHECK_INT(cart_afterimages, AFTERIMAGES_NONE);
    CHECK_INT(killed, 1);
    CHECK_INT(made, 5);
    AFTERIMAGE(CHILD(2))->strength = 0.1F;
    for (steps = 0; children[2].task.step != task_destroy; steps++) {
        CHECK(steps < 20);
        STEP_CHILD(2);
    }
    CHECK_INT(steps, 4);
    CHECK_INT(wheels, 8);
}

TEST(images_wait_for_a_ridden_cart)
{
    struct task *image;

    begin();
    cart(1);
    cart_afterimage_start(0.5F);
    STEP_CHILD(1);
    CHECK_INT(made, 2);
    image = place(afterimage_step, 0.0F, 0.0F, 0.0F);
    AFTERIMAGE(image->work)->strength = 1.0F;
    afterimage_draw(image);
    CHECK_PTR(drawn, NULL);
    cart_ridden = &children[0].task;
    hidden = TRUE;
    afterimage_draw(image);
    CHECK_PTR(drawn, NULL);
    hidden = FALSE;
    purse = 42;
    CART(cart_ridden)->look = LOOK_BIG;
    afterimage_draw(image);
    CHECK_PTR(drawn, &cart_big_object);
    CHECK_INT(mats[LOOK_BIG][1].attr_texId, 58);
    CART(cart_ridden)->look = LOOK_E102;
    purse = -1;
    afterimage_draw(image);
    CHECK_PTR(drawn, &cart_e102_object);
    CHECK_INT(mats[LOOK_E102][1].attr_texId, 95);
    purse = 100;
    CART(cart_ridden)->look = LOOK_PLAIN;
    afterimage_draw(image);
    CHECK_PTR(drawn, &cart_object);
    CHECK_INT(mats[LOOK_PLAIN][2].attr_texId, 63);
}

/* ---- the rider ----------------------------------------------------------- */

TEST(he_aims_at_the_nearest_target)
{
    static struct collision_shape shapes[3];
    static struct collision_work records_of[3];
    static struct task_work targets[3];
    struct task *task;
    int i;

    begin();
    task = ridden();
    cart_carry_rider(task, task->work);
    CHECK_INT(turned, 1); /* none: the stick turns him */
    for (i = 0; i < 3; i++) {
        records_of[i].shapes = &shapes[i];
        targets[i].collision = &records_of[i];
        near_tasks[i].work = &targets[i];
    }
    near_tasks[0].distance = 300.0F;
    near_tasks[1].distance = 100.0F;
    near_tasks[2].distance = 200.0F;
    targets[1].pos.z = 10.0F;
    cart_carry_rider(task, task->work);
    CHECK_INT(turned, 1);
    CHECK_NEAR(hero_motion.aim.y, 0x4000, 1);
    shapes[1].center.x = 10.0F; /* the shape's middle, not the task's */
    cart_carry_rider(task, task->work);
    CHECK_NEAR(hero_motion.aim.y, 0x2000, 1);
    CHECK_INT(hero.ang.y, 0x3000);
    PLAYER_VARS(&hero)->player = 1; /* his own list, which is empty */
    cart_carry_rider(task, task->work);
    CHECK_INT(turned, 2);
}

TEST(the_camera_follows_his_cart)
{
    struct task *task;

    begin();
    task = ridden();
    task->work->pos.z = 12.0F;
    task->work->ang.y = 0x500;
    cart_carry_rider(task, task->work);
    CHECK_FLOAT(camera_place.pos.z, 12.0F);
    CHECK_INT(camera_place.ang.y, 0x500);
    CHECK_FLOAT(camera_place.target.x, 0.0F);
}

TEST(his_push_against_a_thing_is_the_carts_speed)
{
    struct task *task;

    begin();
    task = ridden();
    CART(task)->speed.x = 9.0F;
    hero.pos.x = 2.0F;
    cart_follow_rider(task, task->work);
    CHECK_FLOAT(task->work->pos.x, 2.0F);
    CHECK_FLOAT(CART(task)->speed.x, 9.0F);
    player_touched = 1;
    hero.pos.x = 5.0F;
    cart_follow_rider(task, task->work);
    CHECK_FLOAT(CART(task)->speed.x, 3.0F);
    CHECK_FLOAT(CART(task)->last_pos.x, 5.0F);
    player_touched = 0;
    CART(task)->speed.x = 31.0F;
    cart_follow_rider(task, task->work);
    CHECK_FLOAT(CART(task)->speed.x, 31.0F);
    character = CHARACTER_BIG; /* at over 30, he stops dead */
    cart_follow_rider(task, task->work);
    CHECK_FLOAT(CART(task)->speed.x, 0.0F);
    CART(task)->speed.x = 29.0F;
    cart_follow_rider(task, task->work);
    CHECK_FLOAT(CART(task)->speed.x, 29.0F);
}

/* ---- the drawing --------------------------------------------------------- */

TEST(its_plate_shows_his_rings)
{
    static const struct {
        int purse, mode, tens, ones;
    } plates[] = {
        {0, CART_RIDDEN, 95, 95},   {7, CART_RIDDEN, 95, 61},
        {42, CART_RAILS, 58, 56},   {99, CART_RIDDEN, 63, 63},
        {100, CART_RIDDEN, 63, 63}, {-3, CART_RIDDEN, 95, 95},
        {42, CART_EMPTY, 89, 89},   {42, CART_WRECKED, 89, 89},
    };
    struct task *task;
    size_t i;

    begin();
    task = cart(1);
    for (i = 0; i < sizeof plates / sizeof plates[0]; i++) {
        purse = plates[i].purse;
        task->work->mode = (Sint8)plates[i].mode;
        cart_draw(task);
        CHECK_INT(mats[0][1].attr_texId, plates[i].tens);
        CHECK_INT(mats[0][2].attr_texId, plates[i].ones);
        cart_pieces_draw(task);
        CHECK_INT(mats[0][1].attr_texId, plates[i].tens);
        CHECK_INT(mats[0][2].attr_texId, plates[i].ones);
    }
}

TEST(each_look_has_its_model_and_shadow)
{
    static const struct {
        int look;
        NJS_OBJECT *object;
        Float shadow;
    } looks[] = {
        {LOOK_PLAIN, &cart_object, 1.2F},
        {LOOK_BIG, &cart_big_object, 1.5F},
        {LOOK_E102, &cart_e102_object, 1.5F},
    };
    struct task *task;
    size_t i;

    begin();
    task = cart(1);
    for (i = 0; i < sizeof looks / sizeof looks[0]; i++) {
        CART(task)->look = (Sint8)looks[i].look;
        CART(task)->color = 85;
        cart_draw(task);
        CHECK_PTR(drawn, looks[i].object);
        CHECK_FLOAT(shadow_scale, looks[i].shadow);
        CHECK_INT(mats[looks[i].look][0].attr_texId, 0x4000 | 85);
        CHECK_INT(mats[looks[i].look][3].attr_texId, 7);
    }
    CHECK_INT(wheels, 6);
    drawn = NULL;
    hidden = TRUE;
    cart_draw(task);
    hidden = FALSE;
    stage_act = STAGE_ACT(STAGE_TWINKLE, 1); /* no cart shows there */
    cart_draw(task);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 2);
    cart_draw(task);
    CHECK_PTR(drawn, NULL);
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    cart_draw(task);
    CHECK_PTR(drawn, &cart_e102_object);
}

TEST(its_wheels_turn_with_its_speed)
{
    struct task *task;

    begin();
    task = cart(1);
    cart_draw(task); /* two wheels, each half of 3 degrees */
    CHECK_INT(CART(task)->wheel_phase, 2 * ((int)(3.0F * PER_DEGREE) / 2));
    CART(task)->wheel_phase = 0;
    CART(task)->speed.z = 4.0F;
    cart_draw(task);
    CHECK_INT(CART(task)->wheel_phase, 2 * ((int)(123.0F * PER_DEGREE) / 2));
}

TEST(a_worn_cart_smokes)
{
    struct task *task;
    int vitality;

    for (vitality = 0; vitality <= 2; vitality++) {
        begin();
        task = cart(1);
        CART(task)->vitality = (Sint8)vitality;
        for (clock_now = 1; clock_now <= 72; clock_now++) {
            cart_draw(task);
        }
        CHECK_INT(puffs, vitality == 0 ? 9 : vitality == 1 ? 8 : 0);
    }
}

#endif
