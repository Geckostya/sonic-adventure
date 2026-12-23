/* modules/stg09/water_drop.c: the drops' fall, their bounces off the floor
 * and player 0, and their splashes */
#include "check.h"

#include "stg09/water_drop.c"

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct collision_work hero_collision;
static struct collision_shape hero_shape;
static struct player hero_state;
static struct task_work lens;
static int freed, splashes, sprites, untimed;
static struct dust_params splash;
static NJS_SPRITE last_sprite;
static Sint32 blends[2];

void heap_free(void *block)
{
    CHECK(block != NULL);
    freed++;
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 0);
    return &hero_state;
}

void water_smoke_create_from(struct dust_params *params)
{
    CHECK_PTR(params, &water_drop_splash_params);
    splash = *params;
    splashes++;
}

void present_untimed(int begin)
{
    CHECK_INT(untimed, !begin);
    untimed = begin;
}

void njColorBlendingMode(Int target, Int mode)
{
    blends[target == NJD_DESTINATION_COLOR] = mode;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int number, Uint32 flags)
{
    CHECK_INT(untimed, TRUE);
    CHECK_INT(number, 0);
    CHECK_INT((int)flags,
              NJD_SPRITE_ANGLE | NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA);
    last_sprite = *sprite;
    sprites++;
}

/* player 0 stands far off, 20 tall, with a ball of 6 at the head and of 2.5
 * at each weld point */
static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&hero_collision, 0, sizeof hero_collision);
    memset(&hero_shape, 0, sizeof hero_shape);
    memset(&hero_state, 0, sizeof hero_state);
    memset(&lens, 0, sizeof lens);
    camera_work = &lens;
    hero.collision = &hero_collision;
    hero_collision.shapes = &hero_shape;
    hero_state.consts.radius = 10.0F;
    hero_state.consts.height = 20.0F;
    hero.pos.x = hero_shape.center.x = 1000.0F;
    player_work[0] = &hero;
    water_drop_task = NULL;
    water_drop_newest = NULL;
    freed = splashes = sprites = untimed = 0;
    frame_step = 0;
}

/* add a drop and set it to move from a place at a speed, 100 steps from its
 * own splash */
static struct drop *drop_at(Float x, Float y, Float z, Float vy, Float floor)
{
    NJS_POINT3 pos = {x, y, z};
    NJS_VECTOR speed = {0.0F, vy, 0.0F};

    CHECK_INT(water_drop_add(&pos, &speed, 0.0F, floor), TRUE);
    water_drop_newest->splash = 100;
    return water_drop_newest;
}

/* the drops' task runs one step */
static void step(void)
{
    if (TASK->step == water_drop_start) {
        TASK->step(TASK);
    }
    TASK->step(TASK);
}

/* ---- the list ------------------------------------------------------------ */

TEST(a_drop_starts_with_a_jittered_speed)
{
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};
    struct drop *drop;

    begin();
    rolls[0] = 0.0F;
    rolls[1] = 0.75F;
    rolls[2] = 0.25F;
    rolls[3] = 0.39F; /* of 0.4, a splash of its own */
    rolls[4] = 0.5F;
    CHECK_INT(water_drop_add(&pos, &speed, 2.0F, -7.0F), TRUE);
    CHECK_INT(made, 1);
    CHECK_FLOAT(CHILD(0)->pos.y, 2.0F);
    drop = water_drop_newest;
    CHECK_FLOAT(drop->pos.x, 1.0F);
    CHECK_FLOAT(drop->pos.y, 2.0F);
    CHECK_FLOAT(drop->pos.z, 3.0F);
    CHECK_NEAR(drop->speed.x, 2.0F, 1e-4F);
    CHECK_NEAR(drop->speed.y, 6.0F, 1e-4F);
    CHECK_NEAR(drop->speed.z, 5.0F, 1e-4F);
    CHECK_FLOAT(drop->floor, -7.0F);
    CHECK_INT(drop->life, 150);
    CHECK_INT(drop->ang, 0);
    CHECK_INT(drop->splash, 78); /* 150 * (0.475 + 0.05) */
    CHECK_PTR(drop->newer, NULL);
    CHECK_PTR(drop->older, NULL);
    CHECK_INT(water_drop_add(&pos, &speed, 0.0F, 0.0F), TRUE);
    CHECK_INT(made, 1);
    CHECK_PTR(water_drop_newest->older, drop);
    CHECK_PTR(drop->newer, water_drop_newest);
    CHECK_INT(water_drop_newest->splash, 300); /* 0.5 gives it none */
}

TEST(no_room_adds_no_drop)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    begin();
    no_tasks = TRUE;
    CHECK_INT(water_drop_add(&pos, &pos, 1.0F, 0.0F), FALSE);
    CHECK_PTR(water_drop_task, NULL);
    no_tasks = FALSE;
    no_memory = TRUE;
    CHECK_INT(water_drop_add(&pos, &pos, 1.0F, 0.0F), FALSE);
    CHECK_PTR(water_drop_newest, NULL);
    step(); /* the task finds none, and ends */
    CHECK_INT(killed, 1);
}

TEST(a_drop_leaves_the_list_from_any_place)
{
    int gone;

    for (gone = 0; gone < 3; gone++) {
        struct drop *drops[3];
        int i, count = 0;
        struct drop *drop;

        begin();
        for (i = 0; i < 3; i++) {
            drops[i] = drop_at((Float)i, 50.0F, 0.0F, 0.0F, 0.0F);
        }
        drops[gone]->life = 0;
        step();
        CHECK_INT(freed, 1);
        for (drop = water_drop_newest; drop; drop = drop->older) {
            CHECK(drop != drops[gone]);
            CHECK(!drop->older || drop->older->newer == drop);
            count++;
        }
        CHECK_PTR(water_drop_newest->newer, NULL);
        CHECK_INT(count, 2);
        CHECK_INT(killed, 0);
    }
}

TEST(its_end_frees_every_drop)
{
    struct task other;

    begin();
    drop_at(0.0F, 50.0F, 0.0F, 0.0F, 0.0F);
    drop_at(0.0F, 50.0F, 0.0F, 0.0F, 0.0F);
    step();
    TASK->destructor(&other); /* an earlier task's leaves the newer's */
    CHECK_INT(freed, 2);
    CHECK_PTR(water_drop_newest, NULL);
    CHECK_PTR(water_drop_task, TASK);
    TASK->destructor(TASK);
    CHECK_PTR(water_drop_task, NULL);
    CHECK_INT(freed, 2);
}

/* ---- the fall ------------------------------------------------------------ */

TEST(a_drop_slows_and_falls)
{
    struct drop *drop;

    begin();
    drop = drop_at(10.0F, 50.0F, 20.0F, 1.0F, 0.0F);
    drop->speed.x = 2.0F;
    drop->speed.z = -1.0F;
    step();
    CHECK_NEAR(drop->speed.x, 1.86F, 1e-5F);
    CHECK_NEAR(drop->speed.y, 0.91F, 1e-5F);
    CHECK_NEAR(drop->speed.z, -0.93F, 1e-5F);
    CHECK_AT(drop->pos, 11.86F, 50.91F, 19.07F);
    CHECK_INT(drop->life, 149);
    CHECK_INT(drop->splash, 99);
}

TEST(a_drops_sprite_points_along_its_speed_across_the_screen)
{
    static const struct {
        Float vx, vy, vz;
        Angle camera;
        int ang;
    } cases[] = {{1.0F, 0.0F, 0.0F, 0, 0x4000},
                 {-1.0F, 0.0F, 0.0F, 0, 0xc000},
                 {0.0F, 1.0F, 0.0F, 0, 0x8000},
                 {0.0F, 0.0F, 1.0F, 0x4000, 0x4000},
                 {0.0F, 0.0F, -1.0F, 0x4000, 0xc000}};
    int i;

    for (i = 0; i < 5; i++) {
        struct drop *drop;

        begin();
        drop = drop_at(0.0F, 50.0F, 0.0F, 0.0F, 0.0F);
        drop->speed.x = cases[i].vx * 100.0F;
        drop->speed.y = (cases[i].vy * 100.0F) + (0.02F / 0.93F);
        drop->speed.z = cases[i].vz * 100.0F;
        lens.ang.y = cases[i].camera;
        step();
        CHECK_NEAR((Sint16)(drop->ang - cases[i].ang), 0, 4.0F);
    }
}

TEST(a_drop_ends_with_its_life_or_below_its_floor)
{
    struct drop *drop;

    begin();
    drop = drop_at(0.0F, 50.0F, 0.0F, 0.0F, 0.0F);
    drop->life = 1;
    step();
    CHECK_INT(freed, 0);
    step();
    CHECK_INT(freed, 1);
    CHECK_INT(killed, 0);
    step();
    CHECK_INT(killed, 1);
    begin();
    drop_at(0.0F, 0.01F, 0.0F, 0.0F, 0.0F);
    step(); /* too slow to bounce */
    CHECK_INT(freed, 1);
}

TEST(a_drop_splashes_once_when_its_count_ends)
{
    struct drop *drop;

    begin();
    drop = drop_at(10.0F, 50.0F, 20.0F, 1.0F, 0.0F);
    drop->splash = 1;
    step();
    CHECK_INT(splashes, 0);
    step();
    CHECK_INT(splashes, 1);
    CHECK_FLOAT(splash.pos.x, 10.0F);
    CHECK_FLOAT(splash.pos.y, drop->pos.y);
    CHECK_FLOAT(splash.pos.z, 20.0F);
    CHECK_NEAR(splash.scale, 0.4F * drop->speed.y, 1e-6F);
    CHECK_FLOAT(splash.growth, 0.001F);
    CHECK_FLOAT(splash.rate, 0.07F);
    CHECK_FLOAT(splash.lift, 0.002F);
    CHECK_FLOAT(splash.speed.y, 0.03F);
    CHECK_FLOAT(splash.color.a, 0.15F);
    step();
    CHECK_INT(splashes, 1);
}

/* ---- the bounces --------------------------------------------------------- */

TEST(a_drop_bounces_off_its_floor)
{
    static const struct {
        Float roll;
        int splash, splashes;
    } cases[] = {{0.05F, 100, 1}, {0.15F, 100, 0}, {0.05F, 0, 0}};
    int i;

    for (i = 0; i < 3; i++) {
        struct drop *drop;

        begin();
        drop = drop_at(10.0F, 0.5F, 20.0F, -1.0F, 0.0F);
        drop->speed.x = 1.0F;
        drop->splash = (Sint16)cases[i].splash;
        roll_all(cases[i].roll);
        step();
        CHECK_NEAR(drop->speed.y, 0.665F, 1e-5F); /* 0.7 of 0.95 */
        CHECK_AT(drop->pos, 10.93F, 0.0F, 20.0F);
        CHECK_INT(freed, 0);
        /* a count at 0 makes the drop's own splash instead */
        CHECK_INT(splashes, cases[i].splashes || !cases[i].splash);
        if (cases[i].splashes) {
            CHECK_NEAR(splash.scale, 0.3F * 0.665F, 1e-5F);
            CHECK_FLOAT(splash.speed.y, 0.04F);
            CHECK_FLOAT(splash.color.a, 0.15F);
            CHECK_FLOAT(splash.pos.y, 0.0F);
            CHECK_INT(drop->splash, -2);
        }
    }
}

/* the drop hangs at a height by the hero, falling at 0.95 a step */
static struct drop *over_hero(Float x, Float y, Float z)
{
    struct drop *drop;

    begin();
    hero_state.weld_point0.x = hero_state.weld_point1.x = 500.0F;
    drop = drop_at(1000.0F + x, y, z, -1.0F, -100.0F);
    return drop;
}

TEST(a_drop_bounces_off_the_head)
{
    static const struct {
        Float x, y, z;
        Bool bounces;
    } cases[] = {{0.0F, 19.0F, 0.0F, TRUE},  {5.0F, 15.0F, 0.0F, TRUE},
                 {0.0F, 15.0F, -5.0F, TRUE}, {6.1F, 14.1F, 0.0F, FALSE},
                 {0.0F, 20.1F, 0.0F, FALSE}, /* over the top */
                 {0.0F, 13.9F, 0.0F, FALSE}, /* under the ball's center */
                 {4.5F, 18.5F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 7; i++) {
        struct drop *drop = over_hero(cases[i].x, cases[i].y, cases[i].z);

        roll_all(0.05F);
        step();
        CHECK_NEAR(drop->speed.y, cases[i].bounces ? 0.475F : -0.95F, 1e-5F);
        CHECK_INT(splashes, cases[i].bounces);
        CHECK_NEAR(drop->pos.y, cases[i].y + drop->speed.y, 1e-4F);
    }
}

TEST(a_slow_or_unlucky_bounce_off_the_head_makes_no_splash)
{
    struct drop *drop = over_hero(0.0F, 19.0F, 0.0F);

    roll_all(0.15F);
    step();
    CHECK_NEAR(drop->speed.y, 0.475F, 1e-5F);
    CHECK_INT(splashes, 0);
    drop = over_hero(0.0F, 19.0F, 0.0F);
    roll_all(0.05F);
    drop->speed.y = -0.18F; /* it leaves at 0.0937 */
    step();
    CHECK(drop->speed.y > 0.0F);
    CHECK_INT(splashes, 0);
    drop = over_hero(0.0F, 19.0F, 0.0F);
    roll_all(0.05F);
    drop->splash = -5;
    step();
    CHECK_INT(splashes, 0);
    drop = over_hero(0.0F, 19.0F, 0.0F);
    drop->speed.y = 0.5F; /* a rising drop passes */
    step();
    CHECK_NEAR(drop->speed.y, 0.445F, 1e-5F);
}

TEST(a_drop_bounces_off_a_weld_point)
{
    static const struct {
        Float x, y, z;
        Bool bounces;
    } cases[] = {{8.0F, 6.0F, 0.0F, TRUE},
                 {10.0F, 6.0F, 0.0F, TRUE},
                 {8.0F, 6.0F, 2.0F, TRUE},
                 {8.0F, 4.9F, 0.0F, FALSE},
                 {10.4F, 6.0F, 0.0F, FALSE}};
    int point, i;

    for (point = 0; point < 2; point++) {
        for (i = 0; i < 5; i++) {
            struct drop *drop = over_hero(cases[i].x, cases[i].y, cases[i].z);
            NJS_POINT3 *weld =
                point ? &hero_state.weld_point1 : &hero_state.weld_point0;

            weld->x = -8.0F; /* half round from the player's x axis */
            weld->y = 5.0F;
            roll_all(0.99F); /* it splashes at any roll */
            step();
            CHECK_NEAR(drop->speed.y, cases[i].bounces ? 0.665F : -0.95F,
                       1e-5F);
            CHECK_INT(splashes, cases[i].bounces);
        }
    }
}

TEST(a_weld_bounce_splashes_only_a_fast_drop_with_a_count)
{
    int point;

    for (point = 0; point < 2; point++) {
        struct drop *drop = over_hero(8.0F, 6.0F, 0.0F);
        NJS_POINT3 *weld =
            point ? &hero_state.weld_point1 : &hero_state.weld_point0;

        weld->x = -8.0F;
        weld->y = 5.0F;
        drop->speed.y = -0.12F; /* 0.0921 */
        step();
        CHECK(drop->speed.y > 0.0F);
        CHECK_INT(splashes, 0);
        drop = over_hero(8.0F, 6.0F, 0.0F);
        weld->x = -8.0F;
        weld->y = 5.0F;
        drop->splash = -5;
        step();
        CHECK(drop->speed.y > 0.0F);
        CHECK_INT(splashes, 0);
    }
}

TEST(the_weld_points_turn_with_the_player)
{
    static const struct {
        struct angles ang;
        NJS_POINT3 at0, at1;
    } cases[] = {
        {{0, 0, 0}, {-1.0F, 2.0F, -3.0F}, {-4.0F, 0.0F, 0.0F}},
        {{0, 0x8000, 0}, {1.0F, 2.0F, 3.0F}, {4.0F, 0.0F, 0.0F}},
        {{0, 0x4000, 0}, {3.0F, 2.0F, -1.0F}, {0.0F, 0.0F, -4.0F}},
        {{0, 0x8000, 0x4000}, {-2.0F, 1.0F, 3.0F}, {0.0F, 4.0F, 0.0F}},
        {{0x4000, 0x8000, 0}, {1.0F, -3.0F, 2.0F}, {4.0F, 0.0F, 0.0F}}};
    int i;

    for (i = 0; i < 5; i++) {
        NJS_POINT3 point0, point1;

        begin();
        hero_shape.center.x = 100.0F;
        hero_shape.center.y = 200.0F;
        hero_shape.center.z = 300.0F;
        hero.ang = cases[i].ang;
        hero_state.weld_point0.x = 1.0F;
        hero_state.weld_point0.y = 2.0F;
        hero_state.weld_point0.z = 3.0F;
        hero_state.weld_point1.x = 4.0F;
        water_drop_weld_points(0, &point0, &point1);
        CHECK_AT(point0, 100.0F + cases[i].at0.x, 200.0F + cases[i].at0.y,
                 300.0F + cases[i].at0.z);
        CHECK_AT(point1, 100.0F + cases[i].at1.x, 200.0F + cases[i].at1.y,
                 300.0F + cases[i].at1.z);
    }
}

/* ---- its drawing --------------------------------------------------------- */

TEST(each_drop_draws_a_sprite)
{
    begin();
    drop_at(1.0F, 50.0F, 3.0F, 0.0F, 0.0F)->ang = 0x123;
    drop_at(4.0F, 50.0F, 6.0F, 0.0F, 0.0F);
    TASK->step(TASK);
    TASK->draw(TASK);
    CHECK_INT(sprites, 2);
    CHECK_INT(untimed, FALSE);
    CHECK_FLOAT(last_sprite.p.x, 1.0F); /* the oldest last */
    CHECK_FLOAT(last_sprite.p.z, 3.0F);
    CHECK_INT(last_sprite.ang, 0x123);
    CHECK_FLOAT(last_sprite.sx, 0.2F);
    CHECK_FLOAT(last_sprite.sy, 0.2F);
    CHECK_PTR(last_sprite.tanim, &water_drop_texanim);
    CHECK_INT(blends[0], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1], NJD_COLOR_BLENDING_ONE);
    frame_step = 1;
    frame_later_draws = FALSE;
    TASK->draw(TASK);
    CHECK_INT(sprites, 2);
    frame_later_draws = TRUE;
    TASK->draw(TASK);
    CHECK_INT(sprites, 4);
}
