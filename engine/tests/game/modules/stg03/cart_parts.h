/* the cart of modules/stg03/cart.c's tests: its data, whose numbers are
 * round here, its models and a cart at rest, empty, driven or ridden.
 * include it after the game's file */
#ifndef TESTS_GAME_STG03_CART_PARTS_H
#define TESTS_GAME_STG03_CART_PARTS_H

#include "modules/stg03/ride.h"

struct cart_motion cart_motions[CHARACTER_COUNT];
struct cart_settings cart_settings;
struct cart_route cart_routes[4][ROUTES];
struct cart_route cart_start_routes[4];
struct cart_route cart_no_route;
NJS_MODEL *cart_piece_models[CART_PIECES];

static Uint32 paint_texids[LOOKS] = {68, 68, 68};
static NJS_MATERIAL mats[LOOKS][4];
static NJS_MODEL bodies[LOOKS], wheel_model, piece_models[CART_PIECES];
NJS_OBJECT cart_wheel_2_object = {.model = &wheel_model};
NJS_OBJECT cart_wheel_1_object = {.model = &wheel_model,
                                  .sibling = &cart_wheel_2_object};
NJS_OBJECT cart_big_wheel_1_object = {.model = &wheel_model};
NJS_OBJECT cart_big_wheel_2_object = {.model = &wheel_model};
NJS_OBJECT cart_e102_wheel_1_object = {.model = &wheel_model};
NJS_OBJECT cart_e102_wheel_2_object = {.model = &wheel_model};
NJS_OBJECT cart_object = {.model = &bodies[0], .child = &cart_wheel_1_object};
NJS_OBJECT cart_big_object = {.model = &bodies[1]};
NJS_OBJECT cart_e102_object = {.model = &bodies[2]};
static NJS_POINT3 far_points[2] = {{0.0F, 5.0F, 9000.0F},
                                   {0.0F, 5.0F, 9900.0F}};
static NJS_OBJECT *drawn;
static int wheels, pieces;

void draw_object(NJS_OBJECT *object, const struct draw_override *overrides)
{
    int i;

    drawn = object;
    for (i = 0; i < 2; i++) {
        CHECK(overrides[i].object != NULL);
        overrides[i].draw(overrides[i].object);
    }
}

void draw_model(NJS_MODEL *model)
{
    if (model == &wheel_model) {
        wheels++;
    } else {
        CHECK(model >= piece_models);
        CHECK(model < piece_models + CART_PIECES);
        pieces++;
    }
}

static void begin(void)
{
    int i;

    ride_begin();
    for (i = 0; i < CHARACTER_COUNT; i++) {
        cart_motions[i] = (struct cart_motion){.max_speed = 10.0F,
                                               .min_speed = 5.0F,
                                               .slide = 0.5F,
                                               .gravity = 0.25F,
                                               .hover_height = 5.0F,
                                               .grip = 0.5F,
                                               .acceleration = 0.5F,
                                               .braking = 0.25F,
                                               .friction = 0.125F,
                                               .max_vitality = 3,
                                               .smoke_vitality = 1,
                                               .steering = 2.0F};
    }
    cart_settings = (struct cart_settings){.chase_distance = 10000.0F,
                                           .rest_time = 40,
                                           .enemy_acceleration = 0.5F,
                                           .enemy_braking = 0.25F,
                                           .search_acceleration = 0.125F,
                                           .explosion_speed = 4.0F,
                                           .explosion_spin = 20,
                                           .dead_wait_time = 5,
                                           .ring_loss_time = 60};
    memset(cart_routes, 0, sizeof cart_routes);
    cart_routes[3][0].points = far_points;
    cart_routes[3][0].count = 2;
    for (i = 0; i < CART_PIECES; i++) {
        cart_piece_models[i] = &piece_models[i];
    }
    for (i = 0; i < LOOKS; i++) {
        mats[i][0].attr_texId = 0x4000 | paint_texids[i];
        mats[i][1].attr_texId = TEXTURE_TENS;
        mats[i][2].attr_texId = TEXTURE_ONES;
        mats[i][3].attr_texId = 7;
        bodies[i].mats = mats[i];
        bodies[i].nbMat = 4;
    }
    cart_texids_found = 0;
    cart_autopilot = 0;
    cart_afterimages = AFTERIMAGES_NONE;
    cart_ridden = NULL;
    player_touched = 0;
    drawn = NULL;
    wheels = pieces = 0;
    hero.flags = PLAYER_ON_LAND;
}

/* a cart at rest on the floor, stepped once. empty is 1 for one without a
 * monkey */
static struct task *cart(int empty)
{
    struct task *task = place(cart_step, 0.0F, 5.0F, 0.0F);

    task->work->scl.y = (Float)empty;
    cart_step(task);
    return task;
}

/* one player 0 rides already */
static struct task *ridden(void)
{
    struct task *task = cart(1);

    task->work->mode = CART_RIDDEN;
    hero.submode = PLAYER_MODE_RIDE;
    hero.pos = task->work->pos;
    cart_ride_start(task);
    fight_log[0] = 0;
    return task;
}

#endif
