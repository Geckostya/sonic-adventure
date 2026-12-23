/* the tests Emerald Coast's springboard and Casinopolis' elastic fence share.
 * each is a band between two posts that bends under a player, pulls him back
 * and throws him off. include it after the game's file and these:
 * BAND_START, its first step; BEND, SLIDE and HEADING, a work's own; ALIVE and
 * CHAINED, the count and the numbered ones; BAND_X and BAND_Y, its middle;
 * BAND_OBJECT, what it draws; PULL and STRING_PULL, how it pulls at a bend of 1.5; and FLING(speed) */
#ifndef TESTS_GAME_STG01_BAND_CASES_H
#define TESTS_GAME_STG01_BAND_CASES_H

#include <math.h>
#include <stdio.h>

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define BAND CHILD(0)
#define REACH 4.5F /* the share of his radius the band meets */

static NJS_MATRIX stack[16];
static struct task_work heroes[2];
static struct task_motion going[2];
static struct player records_of[2];
static struct task hero_task[2];
static struct collision_work touch;
static Bool editing, leaves;
static int nearest, pushes, bounces, prints;
static int draws;
static char said[256];
static NJS_VECTOR pushed, bounced;
static int pushed_who, turned_to;
static NJS_OBJECT band_object;
static NJS_MODEL band_model;
static NJS_POINT3 band_points[15];
static NJS_MODEL *drawn[2];
static NJS_POINT3 drawn_at[2], drawn_z[2], shape[15];

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

struct player *player_get(Uint8 player)
{
    return &records_of[player];
}

int player_nearest(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &BAND->pos);
    return nearest;
}

void player_push(Sint8 player, Float x, Float y, Float z)
{
    pushed_who = player;
    pushed.x = x;
    pushed.y = y;
    pushed.z = z;
    pushes++;
}

void player_set_angles(Uint8 player, Angle x, Angle y, Angle z)
{
    CHECK_INT(player, pushed_who);
    CHECK_INT(x, 0);
    CHECK_INT(z, 0);
    turned_to = y;
}

void player_bounce(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, pushed_who);
    bounced.x = x;
    bounced.y = y;
    bounced.z = z;
    bounces++;
}

void njPrintC(Int loc, const char *text)
{
    (void)loc;
    snprintf(said + strlen(said), sizeof said - strlen(said), "%s;", text);
}

void njPrintD(Int loc, Int value, Int digits)
{
    (void)loc;
    CHECK_INT(digits, 2);
    prints = (int)value;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(draws < 2);
    drawn[draws] = model;
    drawn_at[draws] = placed(0.0F, 0.0F, 0.0F);
    drawn_z[draws] = placed(0.0F, 0.0F, 1.0F);
    if (draws == 1 && model->points != NULL) {
        memcpy(shape, model->points, sizeof shape);
    }
    draws++;
}

/* throwing and pulling: 0, 1 and 2 are the settings' kinds */
static void begin(int throwing, int pulling, int number)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(heroes, 0, sizeof heroes);
    memset(going, 0, sizeof going);
    memset(records_of, 0, sizeof records_of);
    memset(&touch, 0, sizeof touch);
    for (i = 0; i < 2; i++) {
        records_of[i].consts.radius = 5.0F;
        records_of[i].consts.gravity = 0.08F;
        player_work[i] = &heroes[i];
        player_motion[i] = &going[i];
        hero_task[i].work = &heroes[i];
    }
    touch.owner = &hero_task[0];
    editing = leaves = FALSE;
    nearest = pushes = bounces = prints = draws = 0;
    said[0] = 0;
    pushed_who = turned_to = 0;
    ALIVE = 0;
    band_model.points = band_points;
    band_object.model = &band_model;
    band_object.sibling = &band_object;
    BAND_OBJECT.model = &band_model;
    BAND_OBJECT.child = &band_object;
    BAND_BEGIN();
    task_create(TASK_WORK, 2, BAND_START);
    BAND->scl.x = (Float)throwing;
    BAND->scl.y = (Float)pulling;
    BAND->scl.z = (Float)number;
    STEP_CHILD(0);
}

/* one more, numbered, at a place */
static void add(int number, Float x, Float z)
{
    int i = made;

    task_create(TASK_WORK, 2, BAND_START);
    CHILD(i)->scl.z = (Float)number;
    CHILD(i)->pos.x = x;
    CHILD(i)->pos.z = z;
    STEP_CHILD(i);
}

/* put player i at x and z in the band's own frame */
static void put(int i, Float x, Float z)
{
    int ang = BAND->ang.y;

    x += BAND_X;
    heroes[i].pos.x = BAND->pos.x + (x * njCos(ang)) + (z * njSin(ang));
    heroes[i].pos.y = BAND->pos.y + BAND_Y;
    heroes[i].pos.z = BAND->pos.z - (x * njSin(ang)) + (z * njCos(ang));
}

static void step(void)
{
    draws = 0;
    STEP_CHILD(0);
}

/* a step with player i against the band at x */
static void press(int i, Float x)
{
    touch.owner = &hero_task[i];
    put(i, x, heroes[i].pos.z);
    children[0].collision.hit = &touch;
    children[0].collision.own_shape = 2;
    children[0].collision.flags |= COLLISION_HIT;
    step();
    children[0].collision.flags &= ~COLLISION_HIT;
}

/* he comes in at this speed, bends the band and turns back with it */
static void throw_at(Float x, Float z)
{
    going[0].speed.x = x;
    going[0].speed.z = z;
    press(0, 3.0F);
    press(0, 1.0F);
    CHECK_INT(bounces, 0);
    press(0, 2.0F);
}

TEST(it_starts_at_rest)
{
    begin(0, 0, 0);
    CHECK_INT(children[0].collision.count, 3);
    CHECK_FLOAT(BEND(BAND), 0.0F);
    CHECK_FLOAT(BAND->scl.z, 0.0F);
    CHECK_INT(ALIVE, 1);
    step();
    CHECK_INT(registered, 1);
    CHECK_FLOAT(BEND(BAND), 0.0F);
    CHECK_INT(pushes, 0);
    leaves = TRUE;
    step();
    CHECK_INT(registered, 1);
    BAND->timer = 0x7fff;
    leaves = FALSE;
    step();
    CHECK_INT(BAND->timer, 0x7fff);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(ALIVE, 0);
}

TEST(the_numbered_ones_are_listed)
{
    int i;

    begin(0, 0, 3);
    CHECK_PTR(CHAINED[0], BAND);
    CHECK_INT(BAND->tick, 3);
    add(0, 0.0F, 0.0F);
    CHECK_PTR(CHAINED[1], NULL);
    for (i = 0; i < 20; i++) {
        add(4 + i, 0.0F, 0.0F);
    }
    CHECK_PTR(CHAINED[19], CHILD(20));
    children[5].task.destructor(&children[5].task);
    CHECK_PTR(CHAINED[4], NULL);
    add(9, 0.0F, 0.0F);
    CHECK_PTR(CHAINED[4], CHILD(22));
    begin(0, 0, 0); /* the first of a new act clears them */
    CHECK_PTR(CHAINED[19], NULL);
}

TEST(it_bends_to_the_side_he_came_from)
{
    static const struct {
        Float x, speed;
        Bool touches;
        Float bend;
    } cases[] = {{3.0F, -1.0F, TRUE, -1.5F}, {4.4F, -1.0F, TRUE, -0.1F},
                 {4.6F, -1.0F, FALSE, 0.0F}, {-3.0F, 1.0F, TRUE, 1.5F},
                 {-4.6F, 1.0F, FALSE, 0.0F}, {-0.5F, -1.0F, TRUE, -5.0F},
                 {-1.5F, -1.0F, TRUE, 3.0F}, {0.5F, 1.0F, TRUE, 5.0F}};
    int i;

    for (i = 0; i < 16; i++) {
        begin(2, 2, 0);
        BAND->ang.y = i < 8 ? 0 : 0x4000;
        BAND->pos.x = 30.0F;
        going[0].speed.x = i < 8 ? cases[i].speed : 0.0F;
        going[0].speed.z = i < 8 ? 0.0F : -cases[i - 8].speed;
        press(0, cases[i % 8].x);
        CHECK_INT(BAND->timer, cases[i % 8].touches ? 1 : 3);
        CHECK_NEAR(BEND(BAND), cases[i % 8].bend, 1e-3F);
    }
}

TEST(a_held_band_stays_on_its_side)
{
    begin(2, 2, 0);
    going[0].speed.x = -1.0F;
    press(0, 3.0F);
    press(0, -8.0F);
    CHECK_NEAR(BEND(BAND), -12.5F, 1e-3F);
    CHECK_NEAR(BAND->scl.z, -11.0F, 1e-3F);
    going[0].speed.x = 1.0F;
    press(0, 4.6F); /* past its reach, it lets go */
    CHECK_INT(BAND->timer, 2);
    begin(2, 2, 0);
    going[0].speed.x = 1.0F;
    press(0, -3.0F);
    press(0, 8.0F);
    CHECK_NEAR(BEND(BAND), 12.5F, 1e-3F);
}

TEST(only_its_band_is_touched)
{
    begin(2, 2, 0);
    put(0, 0.0F, 0.0F);
    children[0].collision.hit = &touch;
    children[0].collision.flags = COLLISION_HIT;
    children[0].collision.own_shape = 1; /* a post */
    step();
    CHECK_FLOAT(BEND(BAND), 0.0F);
    CHECK_INT(BAND->timer, 3);
}

TEST(it_holds_the_nearest_player)
{
    begin(2, 2, 0);
    going[1].speed.x = -1.0F;
    nearest = 1;
    press(1, 3.0F);
    CHECK_INT(BAND->submode, 1);
    CHECK_INT(pushed_who, 1);
    nearest = 0;
    press(0, 0.0F); /* another's hit does nothing */
    CHECK_INT(BAND->submode, 1);
    CHECK_INT(BAND->timer, 2);
    CHECK_INT(pushes, 1);
}

TEST(it_pulls_him_toward_its_middle)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin(2, i, 0);
        going[0].speed.x = -1.0F;
        press(0, 3.0F);
        CHECK_INT(pushes, 1);
        CHECK_NEAR(pushed.x, i == 1 ? STRING_PULL : PULL, 2e-5F);
        CHECK_FLOAT(pushed.y, 0.0F);
        CHECK_NEAR(pushed.z, 0.0F, 1e-6F);
        CHECK_FLOAT(going[0].accel.y, 0.0F);
        begin(2, i, 0);
        BAND->ang.y = 0x4000;
        records_of[0].consts.gravity = 0.00001F;
        going[0].speed.z = -1.0F;
        press(0, -3.0F);
        CHECK_NEAR(pushed.z, i == 1 ? STRING_PULL : PULL, 2e-5F);
        CHECK_NEAR(pushed.x, 0.0F, 1e-5F);
        /* a strong pull holds him up */
        CHECK_FLOAT(going[0].accel.y, 0.00001F);
    }
}

TEST(it_springs_back_to_rest)
{
    int count = 0;
    Bool over = FALSE;

    begin(2, 2, 0);
    going[0].speed.x = -1.0F;
    press(0, 3.0F);
    press(0, 0.0F);
    SLIDE(BAND) = 3.0F;
    /* the fence only nears 0, and never quite reaches it */
    while (fabsf(BEND(BAND)) > 1e-6F || fabsf(SLIDE(BAND)) > 1e-6F) {
        step();
        CHECK(fabsf(BEND(BAND)) < 10.0F);
        over |= BEND(BAND) > 1.0F;
        CHECK(++count < 400);
    }
    CHECK_INT(over, TRUE);
    CHECK(count > 20);
    CHECK_INT(pushes, 2);
}

TEST(its_shape_follows_it)
{
    begin(2, 2, 0);
    going[0].speed.x = -1.0F;
    heroes[0].pos.z = 2.0F;
    press(0, 3.0F);
    CHECK_NEAR(children[0].shapes[2].center.x, BAND_X - 1.5F, 1e-3F);
    CHECK_NEAR(children[0].shapes[2].center.z, 2.0F, 1e-3F);
    CHECK_NEAR(children[0].collision.radius,
               njSqrt(((BAND_X - 1.5F) * (BAND_X - 1.5F)) + 4.0F) + MARGIN,
               1e-3F);
}

TEST(it_throws_him_off_as_it_turns_back)
{
    begin(0, 0, 0);
    throw_at(-1.0F, 0.0F);
    CHECK_INT(bounces, 1);
    CHECK_NEAR(bounced.x, FLING(1.0F), 1e-2F);
    CHECK_FLOAT(bounced.y, 0.0F);
    CHECK_NEAR(bounced.z, 0.0F, 1e-2F);
    CHECK(angle_distance(turned_to, 0x4000) <= 4);
    begin(0, 0, 0); /* the way he came, across the band */
    throw_at(-1.0F, 1.0F);
    CHECK_NEAR(bounced.x, FLING(1.41421F) * 0.70711F, 1e-2F);
    CHECK_NEAR(bounced.z, FLING(1.41421F) * 0.70711F, 1e-2F);
    CHECK(angle_distance(turned_to, 0x2000) <= 4);
    begin(0, 0, 0);
    throw_at(-30.0F, 0.0F);
    CHECK_NEAR(bounced.x, FASTEST, 1e-2F);
    begin(0, 0, 0);
    throw_at(-0.19F, 0.0F);
    CHECK_INT(bounces, 0); /* too slow */
}

TEST(from_the_other_side_he_goes_the_other_way)
{
    begin(0, 0, 0);
    going[0].speed.x = 1.0F;
    press(0, -3.0F);
    press(0, -1.0F);
    CHECK_INT(bounces, 0);
    press(0, -2.0F);
    CHECK_INT(bounces, 1);
    CHECK_NEAR(bounced.x, -FLING(1.0F), 1e-2F);
}

TEST(a_turned_band_throws_in_its_own_frame)
{
    begin(0, 0, 0);
    BAND->ang.y = 0x4000;
    going[0].speed.z = 1.0F;
    press(0, 3.0F);
    press(0, 1.0F);
    press(0, 2.0F);
    CHECK_INT(bounces, 1);
    CHECK_NEAR(bounced.x, 0.0F, 1e-2F);
    CHECK_NEAR(bounced.z, -FLING(1.0F), 1e-2F);
}

TEST(rubber_throws_nobody)
{
    begin(2, 0, 0);
    throw_at(-1.0F, 0.0F);
    CHECK_INT(bounces, 0);
}

TEST(eighths_round_the_throw)
{
    begin(1, 0, 0);
    throw_at(-1.0F, 0.6F); /* 149 degrees, taken as 135 */
    CHECK_INT(HEADING(BAND), 0x6000);
    CHECK_NEAR(bounced.x, bounced.z, 1e-3F);
    CHECK(bounced.x > 0.0F);
}

TEST(a_numbered_one_throws_to_the_next)
{
    Float length;

    begin(0, 0, 1);
    add(3, 50.0F, -50.0F);
    add(2, 56.0F, 40.0F);
    throw_at(-1.0F, 0.0F);
    length = FLING(1.0F);
    CHECK_INT(bounces, 1);
    /* toward it from where he stands */
    CHECK_NEAR(bounced.z / bounced.x, 40.0F / (54.0F - BAND_X), 1e-2F);
    CHECK_NEAR((bounced.x * bounced.x) + (bounced.z * bounced.z),
               length * length, 1e-1F);
    begin(0, 0, 1);
    add(2, 10.0F, 60.0F); /* too far round */
    throw_at(-1.0F, 0.0F);
    CHECK_NEAR(bounced.z, 0.0F, 1e-2F);
    begin(0, 0, 1);
    add(3, 56.0F, 40.0F); /* not the next */
    throw_at(-1.0F, 0.0F);
    CHECK_NEAR(bounced.z, 0.0F, 1e-2F);
}

TEST(the_editor_names_its_settings)
{
    static const char *const names[] = {
        "ReflectMode: BANE;Stretchmode: GOMU;ID:;",
        "ReflectMode: BANE45;Stretchmode: HIMO;ID:;",
        "ReflectMode: GOMU;Stretchmode: GOMU;ID:;"};
    int i;

    for (i = 0; i < 6; i++) {
        begin(0, 0, 0);
        editing = TRUE;
        BAND->scl.x = BAND->scl.y = (Float)i;
        BAND->scl.z = 12.0F;
        BEND(BAND) = 4.0F;
        step();
        CHECK_STR(said, names[i % 3]);
        CHECK_INT(prints, 12);
        CHECK_FLOAT(BEND(BAND), 0.0F);
        CHECK_INT(draws, 2);
        CHECK_INT(registered, 0);
    }
}

#endif
