/* modules/stg04/traffic.c: how the nine cars follow their route and one
 * another, stop for player 0, throw a player, carry one, and light up */
#include "check.h"

#include <ninja.h>
#include <stddef.h>
#include <string.h>

static void fog_on(void)
{
}

static void fog_off(void)
{
}

#define njFogEnable fog_on
#define njFogDisable fog_off
#include "stg04/traffic.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define STAGE_ACT 0x402
#define FRAMES 30

/* a car's child is made last row first */
#define CAR_CHILD(id) (CARS - (id))
#define CAR(id) ((struct car_work *)CHILD(CAR_CHILD(id)))
#define FORCE(id) (&forces[CAR_CHILD(id)])
#define MOTION(id) (&children[CAR_CHILD(id)].motion)

static NJS_MATRIX stack[16];
static struct task_work hero, second, camera;
static struct task_motion hero_motion, second_motion;
static struct task rider;
static struct collision_work toucher;
static struct task_force forces[CARS + 1];
static Float extras[CARS + 1][16];
static NJS_OBJECT worlds[CARS + 1];
static NJS_MOTION car_motion;
static int worlds_lent, added, removed, freed, orphans, stepped;
static int held, stopped_sounds, sounds, last_sound;
static int flown, flown_who, flown_steps;
static NJS_VECTOR flown_speed;
static Angle flown_ang[3];
static Uint16 stage_act;
static Bool route_found, near_player;
static Float near_radius;
static NJS_VECTOR route_ahead;
static Angle route_x, route_z;
static NJS_POINT3 nearest_point;
static Float nearest_along, nearest_distance;
static int sprites, materials, actions;
static NJS_POINT3 sprite_at, sprite_side;
static Float alphas[4];
static NJS_ACTION *drawn;
static Float drawn_frame;
static NJS_POINT3 drawn_at, drawn_back;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK_INT(flags, TASK_MOTION | TASK_WORK | TASK_FORCE | TASK_EXTRA);
    task->force = &forces[made - 1];
    task->extra = extras[made - 1];
    task->parent = parent;
    task->next = parent->child;
    parent->child = task;
    return task;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    orphans++;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    stepped++;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

NJS_OBJECT *world_object_alloc(void)
{
    return &worlds[worlds_lent++];
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    freed++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_MOVES);
    CHECK(task != NULL);
    CHECK(object != NULL);
    added++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK(task != NULL);
    CHECK(object != NULL);
    removed++;
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    CHECK_INT(se, SE_CARS_NEAR);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    held++;
    return 0;
}

void sound_stop_id(int id)
{
    (void)id;
    stopped_sounds++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id | priority | volume, 0);
    last_sound = se;
    sounds++;
    return 0;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK(pos != NULL);
    near_radius = radius;
    return near_player;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    flown_who = player;
    flown_speed = *speed;
    memcpy(flown_ang, ang, sizeof flown_ang);
    flown_steps = steps;
    flown++;
}

/* a straight route: a car stands at minus its distance along x */
Bool path_sample(struct path *path, struct path_sample *sample)
{
    CHECK_PTR(path, &traffic_route);
    if (!route_found) {
        return FALSE;
    }
    sample->pos.x = -sample->distance;
    sample->pos.y = 7.0F;
    sample->pos.z = 0.0F;
    sample->ahead = route_ahead;
    sample->smooth_x = route_x;
    sample->smooth_z = route_z;
    return TRUE;
}

Float path_find_nearest(struct path *path, NJS_POINT3 *pos, NJS_POINT3 *nearest,
                        Float *along)
{
    CHECK_PTR(pos, &hero.pos);
    CHECK(path == &traffic_route || path == &highway_act2_route);
    *nearest = nearest_point;
    *along = nearest_along;
    return nearest_distance;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    (void)red;
    (void)green;
    (void)blue;
    CHECK(materials < 4);
    alphas[materials++] = alpha;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, &traffic_glow);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    sprite_at = placed(0.0F, 0.0F, 0.0F);
    sprite_side = placed(0.0F, 1.0F, 0.0F);
    sprites++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    drawn = action;
    drawn_frame = frame;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_back = placed(1.0F, 0.0F, 0.0F);
    actions++;
}

static void clear_draws(void)
{
    sprites = materials = actions = 0;
}

static void begin(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&second, 0, sizeof second);
    memset(&camera, 0, sizeof camera);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&second_motion, 0, sizeof second_motion);
    memset(forces, 0, sizeof forces);
    memset(extras, 0, sizeof extras);
    memset(worlds, 0, sizeof worlds);
    player_work[0] = &hero;
    player_work[1] = &second;
    player_motion[0] = &hero_motion;
    player_motion[1] = &second_motion;
    camera_work = &camera;
    worlds_lent = added = removed = freed = orphans = stepped = 0;
    held = stopped_sounds = sounds = last_sound = 0;
    flown = flown_who = flown_steps = 0;
    clear_draws();
    near_player = FALSE;
    route_found = TRUE;
    route_ahead.x = -1.0F;
    route_ahead.y = route_ahead.z = 0.0F;
    route_x = route_z = 0;
    nearest_along = nearest_distance = 0.0F;
    nearest_point.x = nearest_point.y = nearest_point.z = 0.0F;
    traffic_route_away = 1000;
    traffic_route_nearest.along = 0.0F;
    traffic_route.length = ROUTE_LENGTH;
    _nj_far_clip_ = 100000.0F;
    frame_step = 0;
    frame_redrawing = 0;
    car_motion.nbFrame = FRAMES;
    highway_car_0_action.motion = highway_car_1_action.motion = &car_motion;
    highway_car_2_action.motion = highway_car_3_action.motion = &car_motion;
    highway_car_2_model.r = 30.0F;
    hero.pos.y = 5000.0F;
    stage_act = STAGE_ACT;
    task_create(TASK_WORK, 3, traffic_step);
    VARS(CHILD(0))->stage_act = STAGE_ACT;
    STEP_CHILD(0);
    for (i = 1; i <= CARS; i++) {
        STEP_CHILD(i);
    }
}

/* car 0 driving at distance with its leader far ahead */
static struct car_work *drive_at(Float distance, Float speed)
{
    struct car_work *car;

    begin();
    car = CAR(0);
    car->mode = CAR_DRIVE;
    car->distance = distance;
    car->speed = speed;
    CAR(1)->distance = distance + 3000.0F;
    return car;
}

static void step(int id)
{
    clear_draws();
    STEP_CHILD(CAR_CHILD(id));
}

/* ---- the path task ------------------------------------------------------- */

TEST(it_makes_nine_cars_in_a_ring)
{
    static const int kinds[CARS] = {2, 3, 0, 1, 2, 1, 3, 3, 0};
    int i;

    begin();
    CHECK_INT(offsetof(struct car_work, collision),
              offsetof(struct task_work, collision));
    CHECK_INT(made, CARS + 1);
    CHECK_INT(added, CARS);
    for (i = 0; i < CARS; i++) {
        struct car_work *car = CAR(i);

        CHECK_INT(car->id, i);
        CHECK_INT(car->kind, kinds[i]);
        CHECK_INT(car->mode, CAR_BRAKE);
        CHECK_FLOAT(car->speed, 4.8F);
        CHECK_FLOAT(car->top_speed, 4.8F);
        CHECK_FLOAT(car->distance, traffic_cars[i].distance);
        CHECK_NEAR(car->pos.point.x, -traffic_cars[i].distance, 1e-3F);
        CHECK_PTR(car->ahead, CAR((i + 1) % CARS));
        CHECK_PTR(car->world->model, traffic_car_kinds[kinds[i]].model);
        CHECK_NEAR(car->world->pos[0], -traffic_cars[i].distance, 1e-3F);
        CHECK_FLOAT(car->world->scl[1], 1.0F);
        CHECK_INT(children[CAR_CHILD(i)].collision.count, 2);
        CHECK_INT(children[CAR_CHILD(i)].collision.kind, COLLISION_OBJECT);
    }
    CHECK_PTR(traffic_glow.tlist, &traffic_glow_texlist);
    CHECK_FLOAT(traffic_glow.sx, 0.2F);
}

TEST(a_car_takes_its_things_away_with_it)
{
    struct task *car;

    begin();
    car = &children[CAR_CHILD(3)].task;
    car->destructor(car);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CAR(3)->world = NULL;
    car->destructor(car);
    CHECK_INT(freed, 1);
}

TEST(it_finds_player_0_on_both_routes)
{
    begin();
    police_stretches[2][0] = 900.0F;
    police_stretches[2][1] = 700.0F;
    police_stretches[4][0] = 2000.0F;
    police_stretches[4][1] = 800.0F;
    nearest_along = 850.0F;
    nearest_distance = 12.0F;
    hero.pos.y = 25.9F;
    STEP_CHILD(0);
    CHECK_INT(traffic_act2_nearest.stretch, 2);
    CHECK_FLOAT(traffic_act2_nearest.distance, 12.0F);
    CHECK_FLOAT(traffic_route_nearest.along, 850.0F);
    CHECK_INT(traffic_route_away, 25);
    CHECK_INT(stepped, 1);
    nearest_along = 700.0F;
    STEP_CHILD(0);
    CHECK_INT(traffic_act2_nearest.stretch, 2);
    nearest_along = 1000.0F;
    STEP_CHILD(0);
    CHECK_INT(traffic_act2_nearest.stretch, 4);
    nearest_along = 3000.0F;
    STEP_CHILD(0);
    CHECK_INT(traffic_act2_nearest.stretch, -1);
}

static void round_of_cars(void)
{
    int i;

    for (i = 0; i < CARS; i++) {
        STEP_CHILD(0);
    }
}

TEST(cars_near_him_are_heard)
{
    int i;

    begin();
    for (i = 0; i < CARS; i++) {
        CAR(i)->mode = CAR_DRIVE;
    }
    round_of_cars();
    CHECK_INT(held, 0);
    CHECK_PTR(VARS(CHILD(0))->car, &children[CAR_CHILD(0)].task);
    hero.pos = CAR(4)->pos.point;
    hero.pos.y += 79.0F;
    for (i = 0; i < CARS - 1; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(held, 0); /* only as the round ends */
    STEP_CHILD(0);
    CHECK_INT(held, 1);
    round_of_cars();
    CHECK_INT(held, 1);
    CHECK_INT(stopped_sounds, 0);
    CAR(4)->mode = CAR_BRAKE; /* a braking car is not counted */
    round_of_cars();
    CHECK_INT(stopped_sounds, 1);
    CAR(4)->mode = CAR_DRIVE;
    hero.pos.y += 2.0F;
    round_of_cars();
    CHECK_INT(held, 1);
    CHECK_INT(stopped_sounds, 1);
}

TEST(the_cars_end_with_their_act)
{
    begin();
    STEP_CHILD(0);
    CHECK_INT(orphans, 0);
    stage_act++;
    STEP_CHILD(0);
    CHECK_INT(orphans, 1);
    CHECK_INT(stopped_sounds, 0);
    CHILD(0)->submode = TRAFFIC_HELD;
    children[0].task.destructor(&children[0].task);
    CHECK_INT(stopped_sounds, 1);
}

/* ---- the drive ----------------------------------------------------------- */

TEST(a_car_eases_toward_its_speed)
{
    static const struct {
        Float distance, speed, top, after;
    } cases[] = {
        {1000.0F, 2.0F, 4.8F, 2.028F}, /* outside the zones, its top speed */
        {500.0F, 2.0F, 4.8F, 2.006F},  {899.0F, 2.6F, 4.8F, 2.6F},
        {900.0F, 2.6F, 4.8F, 2.622F},  {2000.0F, 3.0F, 4.8F, 3.005F},
        {4300.0F, 2.0F, 4.8F, 2.006F}, {6300.0F, 3.0F, 4.8F, 3.002F},
        {500.0F, 4.6F, 4.8F, 4.48F}, /* it slows six times as hard */
        {1000.0F, 0.0F, 20.0F, 0.08F}, /* never faster than this */
        {500.0F, 20.0F, 20.0F, 19.1F}, {1000.0F, 5.0F, 4.8F, 4.8F},
    };
    int i;

    for (i = 0; i < 11; i++) {
        struct car_work *car = drive_at(cases[i].distance, cases[i].speed);

        car->top_speed = cases[i].top;
        step(0);
        CHECK_NEAR(car->speed, cases[i].after, 1e-4F);
        CHECK_NEAR(car->distance, cases[i].distance + cases[i].after, 1e-2F);
        CHECK_INT(car->timer, cases[i].after < cases[i].speed ? 15 : 0);
        CHECK_INT(registered, 1);
    }
}

TEST(the_route_is_a_loop)
{
    struct car_work *car = drive_at(8111.0F, 4.0F);

    step(0);
    CHECK_NEAR(car->distance, 8111.0F + 4.008F - ROUTE_LENGTH, 1e-2F);
    car = drive_at(8111.0F, 4.0F);
    car->mode = CAR_BRAKE;
    step(0);
    CHECK_NEAR(car->distance, 8111.0F + 3.98F - ROUTE_LENGTH, 1e-2F);
}

TEST(a_car_keeps_behind_a_slower_one)
{
    struct car_work *car = drive_at(1000.0F, 2.0F);

    CAR(1)->distance = 1100.0F;
    CAR(1)->speed = 1.0F;
    step(0);
    CHECK_NEAR(car->speed, 2.0F - ((2.0F - 0.92F) * 0.06F), 1e-4F);
    /* the gap allowed grows with its speed, by its kind's row, not its own */
    car = drive_at(1000.0F, 1.0F);
    CAR(1)->distance = 1155.0F;
    CAR(1)->speed = 0.5F;
    step(0);
    CHECK(car->speed < 1.0F);
    car = drive_at(1000.0F, 1.0F);
    CAR(1)->distance = 1161.0F;
    CAR(1)->speed = 0.5F;
    step(0);
    CHECK_NEAR(car->speed, 1.038F, 1e-4F);
    /* across the loop's end */
    car = drive_at(8050.0F, 1.0F);
    CAR(1)->distance = 37.2749F;
    CAR(1)->speed = 0.5F;
    step(0);
    CHECK_NEAR(car->speed, 1.0F - ((1.0F - 0.42F) * 0.06F), 1e-4F);
    /* a faster one doesn't hold it */
    car = drive_at(1000.0F, 1.0F);
    CAR(1)->distance = 1050.0F;
    CAR(1)->speed = 4.8F;
    step(0);
    CHECK_NEAR(car->speed, 1.038F, 1e-4F);
}

TEST(a_car_stops_for_player_0)
{
    static const struct {
        Float distance, along, speed;
        int away;
        Bool stops, brakes;
    } cases[] = {
        {1000.0F, 1030.0F, 1.0F, 17, TRUE, FALSE},
        {1000.0F, 1030.0F, 1.5F, 17, TRUE, FALSE},
        {1000.0F, 1030.0F, 1.6F, 17, TRUE, TRUE},
        {1000.0F, 1030.0F, 1.6F, 18, FALSE, FALSE},
        {1000.0F, 1050.0F, 1.6F, 0, FALSE, FALSE},
        {1000.0F, 1000.0F, 1.6F, 0, FALSE, FALSE},
        {1000.0F, 990.0F, 1.6F, 0, FALSE, FALSE},
        {8100.0F, 10.0F, 1.6F, 0, TRUE, TRUE}, /* across the loop's end */
        {8000.0F, 10.0F, 1.6F, 0, FALSE, FALSE},
    };
    int i;

    for (i = 0; i < 9; i++) {
        struct car_work *car = drive_at(cases[i].distance, cases[i].speed);

        traffic_route_away = cases[i].away;
        traffic_route_nearest.along = cases[i].along;
        step(0);
        if (cases[i].stops) {
            CHECK_NEAR(car->speed, cases[i].speed * 0.94F, 1e-4F);
        } else {
            CHECK(car->speed > cases[i].speed);
        }
        CHECK_INT(car->mode, cases[i].brakes ? CAR_BRAKE : CAR_DRIVE);
        CHECK_INT(last_sound, cases[i].brakes ? SE_CAR_BRAKE : 0);
    }
}

TEST(a_braking_car_dips_and_drives_on)
{
    struct car_work *car = drive_at(1000.0F, 1.21F);
    int i;

    car->mode = CAR_BRAKE;
    step(0);
    CHECK_NEAR(car->speed, 1.19F, 1e-4F);
    CHECK_NEAR(car->distance, 1001.19F, 1e-2F);
    CHECK_INT(PITCH(MOTION(0)), 40);
    for (i = 1; i < 61; i++) {
        step(0);
    }
    CHECK_FLOAT(car->speed, 0.0F);
    CHECK_INT(PITCH(MOTION(0)), 0x828);
    step(0);
    CHECK_INT(PITCH(MOTION(0)), 0x828 - 200);
    for (i = 1; i < 19; i++) {
        step(0);
    }
    CHECK_INT(PITCH(MOTION(0)), 0);
    CHECK_INT(sounds, 0);
    step(0);
    CHECK_INT(sounds, 1);
    CHECK_INT(last_sound, SE_CAR_STOPPED);
    for (i = 20; i < 50; i++) {
        step(0);
    }
    CHECK_INT(car->mode, CAR_BRAKE);
    step(0);
    CHECK_INT(car->mode, CAR_DRIVE);
    CHECK_FLOAT(STOPPED(MOTION(0)), 0.0F);
    CHECK_INT(sounds, 1);
}

/* ---- the way it stands --------------------------------------------------- */

TEST(a_car_turns_as_fast_as_it_drives)
{
    struct car_work *car = drive_at(1000.0F, 4.0F);

    route_x = 0x123;
    route_z = 0x321;
    step(0); /* its row's offset across the route */
    CHECK_AT(car->pos.point, -1000.0F, 7.0F, -2.7F);
    CHECK_INT(car->ang.x, 0x123);
    CHECK_INT(car->ang.z, 0x321);
    CHECK_INT(car->ang.y, 0);
    route_ahead.x = 0.0F; /* to face -z */
    route_ahead.z = -1.0F;
    car->speed = 4.0F;
    step(0);
    CHECK_INT((Sint16)car->ang.y, -(int)(4.0F * TURN_RATE * ANGLE_PER_DEGREE));
    CHECK_NEAR(car->roll, (1.88F * 0.8F) - 0.3F, 1e-2F);
    car = drive_at(4500.0F, 4.0F);
    route_ahead.x = 0.0F;
    route_ahead.z = -1.0F;
    step(0);
    CHECK_INT((Sint16)car->ang.y,
              -(int)(4.0F * SHARP_TURN_RATE * ANGLE_PER_DEGREE));
    car->ang.y = 0;
    car->distance = 5000.0F;
    car->speed = 4.0F;
    step(0);
    CHECK_INT((Sint16)car->ang.y, -(int)(4.0F * TURN_RATE * ANGLE_PER_DEGREE));
}

TEST(a_cars_roll_is_held_and_eases_back)
{
    struct car_work *car = drive_at(1000.0F, 40.0F);

    car->mode = CAR_BRAKE;
    route_ahead.x = 0.0F;
    route_ahead.z = -1.0F;
    step(0);
    CHECK_NEAR(car->roll, 5.7F, 1e-3F);
    route_ahead.z = 1.0F;
    car->speed = 40.0F;
    step(0);
    step(0);
    step(0);
    CHECK_NEAR(car->roll, -5.7F, 1e-3F);
    car->ang.y = 0x4000 * 2; /* already the way the route runs */
    route_ahead.x = 1.0F;
    route_ahead.z = 0.0F;
    step(0);
    CHECK_NEAR(car->roll, -5.4F, 1e-3F);
    car->roll = -0.2F;
    step(0);
    CHECK_FLOAT(car->roll, 0.0F);
}

TEST(a_rider_goes_with_the_car)
{
    struct car_work *car = drive_at(1000.0F, 4.0F);
    Float turn;

    step(0);
    car->distance = 1003.0F;
    step(0);
    CHECK_NEAR(FORCE(0)->speed.x, -3.0F, 1e-2F);
    CHECK_NEAR(FORCE(0)->speed.y, 0.0F, 1e-3F);
    CHECK_NEAR(FORCE(0)->speed.z, 0.0F, 1e-3F);
    car->distance = 1003.0F;
    route_ahead.x = 0.0F;
    route_ahead.z = -1.0F;
    car->speed = 40.0F;
    car->mode = CAR_BRAKE;
    traffic_cars[0].offset = 0.0F;
    step(0);
    car->ang.y = 0;
    car->distance = 1003.0F;
    car->speed = 40.0F;
    hero.pos.x = -1003.0F + 10.0F;
    hero.pos.y = 7.0F;
    hero.pos.z = 0.0F;
    step(0);
    turn = 40.0F * TURN_RATE * (3.14159265F / 180.0F); /* to -z's side */
    CHECK_NEAR(FORCE(0)->speed.x,
               (10.0F * njCos((Angle)(turn * 10430.4F))) - 10.0F, 1e-2F);
    CHECK_NEAR(FORCE(0)->speed.z, 10.0F * njSin((Angle)(turn * 10430.4F)),
               1e-2F);
}

/* ---- the touch ----------------------------------------------------------- */

/* car 0 at speed, with player 1 on its nose */
static struct car_work *hit_at(Float speed)
{
    struct car_work *car = drive_at(1000.0F, speed);

    rider.work = &second;
    PLAYER_VARS(&second)->player = 1;
    toucher.owner = &rider;
    toucher.kind = COLLISION_PLAYER;
    car->flags |= COLLISION_TOUCHING;
    car->collision->own_shape = 1;
    car->collision->hit = &toucher;
    return car;
}

TEST(its_nose_throws_a_player)
{
    hit_at(2.0F);
    step(0);
    CHECK_INT(flown, 1);
    CHECK_INT(flown_who, 1);
    CHECK_INT(flown_steps, 60);
    CHECK_AT(flown_speed, 2.7F, 2.4F, 0.0F);
    CHECK_INT(flown_ang[1], -0x2000);
    CHECK_FLOAT(second.pos.y, 1.0F);
    CHECK_INT(last_sound, SE_CAR_HIT);
    CHECK_INT(second.flags & PLAYER_HURT, PLAYER_HURT);
    hit_at(1.2F); /* a slower one doesn't hurt */
    step(0);
    CHECK_INT(flown, 1);
    CHECK_INT(second.flags & PLAYER_HURT, 0);
    hit_at(0.9F);
    step(0);
    CHECK_INT(flown, 0);
}

TEST(a_player_facing_away_is_thrown_backward)
{
    hit_at(2.0F);
    second.ang.y = 0x8000;
    step(0);
    CHECK_FLOAT(flown_speed.x, -2.7F);
    CHECK_INT(flown_ang[1], 0x6000);
}

TEST(the_throw_needs_the_nose_and_a_player)
{
    hit_at(2.0F)->collision->own_shape = 0;
    step(0);
    CHECK_INT(flown, 0);
    hit_at(2.0F);
    toucher.kind = COLLISION_ENEMY;
    step(0);
    CHECK_INT(flown, 0);
    hit_at(2.0F)->flags &= ~COLLISION_TOUCHING;
    step(0);
    CHECK_INT(flown, 0);
    hit_at(0.5F);
    second_motion.speed.x = -5.0F;
    step(0);
    CHECK_INT(flown, 0);
}

TEST(a_player_moving_with_it_is_spared)
{
    hit_at(2.0F);
    second_motion.speed.x = 1.5F;
    step(0);
    CHECK_INT(flown, 0);
    hit_at(2.0F);
    second.ang.y = 0x4000;
    second_motion.speed.z = 1.5F;
    step(0);
    CHECK_INT(flown, 0);
    hit_at(0.6F);
    second_motion.speed.z = 1.5F;
    step(0);
    CHECK_INT(flown, 1);
    CHECK_INT(second.flags & PLAYER_HURT, PLAYER_HURT);
}

TEST(the_world_tests_it_near_a_player)
{
    struct car_work *car = drive_at(1000.0F, 1.0F);

    car->flags |= WORLD_TESTED;
    step(0);
    CHECK_INT(car->flags & WORLD_TESTED, 0);
    CHECK_FLOAT(near_radius, 50.0F);
    near_player = TRUE;
    route_x = 0x44;
    step(0);
    CHECK_INT(car->flags & WORLD_TESTED, WORLD_TESTED);
    CHECK_FLOAT(car->world->pos[0], car->pos.point.x);
    CHECK_FLOAT(car->world->pos[2], car->pos.point.z);
    CHECK_INT(car->world->ang[0], 0x44);
}

/* ---- the picture --------------------------------------------------------- */

static struct car_work *picture(void)
{
    struct car_work *car = drive_at(1000.0F, 2.0F);

    car->pos.point.x = car->pos.point.y = car->pos.point.z = 0.0F;
    clear_draws();
    return car;
}

static void draw(void)
{
    struct task *task = &children[CAR_CHILD(0)].task;

    clear_draws();
    task->draw(task);
}

TEST(its_headlights_shine_at_the_camera)
{
    struct car_work *car = picture();

    camera.pos.x = -100.0F;
    draw();
    CHECK_INT(sprites, 2);
    CHECK_NEAR(alphas[0], 1.1F, 1e-3F);
    CHECK_FLOAT(alphas[1], 0.0F);
    CHECK_AT(sprite_at, -16.0F, 0.0F, 0.0F);
    CHECK_NEAR(sprite_side.y, 1.21F, 1e-3F);
    camera.pos.x = 100.0F;
    draw();
    CHECK_FLOAT(alphas[0], 0.0F);
    CHECK_AT(sprite_at, 16.0F, 0.0F, 0.0F);
    CHECK_NEAR(sprite_side.y, 0.0F, 1e-3F);
    car->ang.y = 0x8000; /* turned about, its front is there again */
    draw();
    CHECK_NEAR(alphas[0], 1.1F, 1e-3F);
}

TEST(its_brake_lights_fade)
{
    struct car_work *car = picture();

    camera.pos.x = 100.0F;
    car->timer = 11;
    draw();
    CHECK_INT(sprites, 4);
    CHECK_INT(car->timer, 10);
    CHECK_NEAR(alphas[2], 1.1F * 0.7F, 1e-3F);
    CHECK_AT(sprite_at, 8.0F, 0.0F, 0.0F);
    CHECK_NEAR(sprite_side.y, (1.1F * 0.4F) + 0.15F, 1e-3F);
    draw();
    CHECK_NEAR(alphas[2], 0.99F * 0.7F, 1e-3F);
    camera.pos.x = -100.0F;
    draw();
    CHECK_FLOAT(alphas[2], 0.0F);
    CHECK_NEAR(sprite_side.y, 0.15F, 1e-3F);
    car->timer = 1;
    draw();
    CHECK_INT(sprites, 4);
    draw();
    CHECK_INT(sprites, 2);
}

TEST(only_a_braking_car_dips)
{
    struct car_work *car = picture();

    PITCH(MOTION(0)) = 0x4000;
    draw();
    CHECK_PTR(drawn, &highway_car_2_action);
    CHECK_AT(drawn_back, 1.0F, 0.0F, 0.0F);
    car->mode = CAR_BRAKE;
    draw();
    CHECK_AT(drawn_back, 0.0F, 1.0F, 0.0F);
    car->pos.point.x = 50.0F;
    draw();
    CHECK_AT(drawn_at, 50.0F, 0.0F, 0.0F);
}

TEST(a_car_is_drawn_up_to_the_far_clip)
{
    struct car_work *car = picture();

    _nj_far_clip_ = 100.0F;
    car->pos.point.x = 100.0F;
    draw();
    CHECK_INT(actions, 1);
    car->pos.point.x = 101.0F;
    draw();
    CHECK_INT(actions, 0);
    car->pos.point.x = 100.0F;
    frame_step = 1;
    draw();
    CHECK_INT(actions, 0);
    step(0);
    CHECK_INT(actions, 0);
    CHECK_FLOAT(extras[CAR_CHILD(0)][0], 0.0F);
}

TEST(its_action_runs_as_fast_as_it_drives)
{
    Float *frame;

    picture();
    frame = extras[CAR_CHILD(0)];
    step(0);
    CHECK_INT(actions, 1);
    CHECK_FLOAT(drawn_frame, 0.0F);
    CHECK_NEAR(*frame, 0.8F, 1e-4F);
    CAR(0)->speed = 2.0F;
    *frame = 29.5F;
    step(0);
    CHECK_FLOAT(drawn_frame, 29.5F);
    CHECK_NEAR(*frame, 0.3F, 1e-4F);
    draw();
    CHECK_NEAR(drawn_frame, 0.3F, 1e-4F);
    /* the second picture stands half a step back, across the wrap */
    frame_redrawing = 1;
    CAR(0)->speed = 2.0F;
    draw();
    CHECK_NEAR(drawn_frame, 29.9F, 1e-4F);
    *frame = 5.0F;
    draw();
    CHECK_NEAR(drawn_frame, 4.6F, 1e-4F);
}
