/* modules/stg01/springboard.c: how the board bends, pushes, sounds and
 * throws, and how it draws bent */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "stg01/springboard.c"

#define BAND_START beach_springboard_step
#define BEND(work) (SPRING(work)->deflection)
#define SLIDE(work) (SPRING(work)->apex)
#define HEADING(work) (SPRING(work)->aim)
#define ALIVE springboard_count
#define CHAINED springboards
#define BAND_OBJECT beach_springboard_object
#define BAND_X 4.12F
#define BAND_Y 8.4F
#define MARGIN 39.0F
#define PULL 0.001323F
#define STRING_PULL 0.0000875F
#define FLING(speed) (3.5F + (1.2F * (speed)))
#define FASTEST 7.0F
#define BAND_BEGIN() (active_springboard = NULL, sounds = 0, power_felt = 0)

static int sounds, power_felt;

#include "band_cases.h"

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_SPRINGBOARD);
    CHECK_INT(id + priority + volume, 0);
    sounds++;
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad + time, 0);
    CHECK_INT(freq, (power * 2) + 10);
    power_felt = power;
}

TEST(a_push_sounds_and_throws_once)
{
    begin(0, 0, 0);
    throw_at(-1.0F, 0.0F);
    CHECK_INT(sounds, 1);
    CHECK_INT(power_felt, 1);
    CHECK_INT(records_of[0].launch_steps, 30);
    press(0, 2.5F);
    CHECK_INT(bounces, 1);
    CHECK_INT(sounds, 1);
    step(); /* it lets go, and may again */
    step();
    BEND(BAND) = 0.0F;
    BAND->scl.z = 0.0F;
    going[0].speed.x = -1.0F;
    press(0, 3.0F);
    press(0, 1.0F);
    press(0, 2.0F);
    CHECK_INT(bounces, 2);
    CHECK_INT(sounds, 2);
}

TEST(a_deep_bend_shakes_harder)
{
    static const struct {
        Float x;
        int power;
    } bends[] = {{3.6F, 1}, {0.4F, 2}, {-8.0F, 4}, {-40.0F, 6}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(2, 0, 0);
        going[0].speed.x = -1.0F;
        press(0, 3.0F);
        press(0, bends[i].x - 1.0F);
        CHECK_INT(sounds, 0);
        press(0, bends[i].x);
        CHECK_INT(sounds, 1);
        CHECK_INT(power_felt, bends[i].power);
    }
    begin(2, 0, 0);
    going[0].speed.x = -1.0F;
    press(0, 4.0F);
    press(0, 3.75F);
    press(0, 3.8F);
    CHECK_INT(sounds, 0); /* too shallow */
}

TEST(one_board_pushes_at_a_time)
{
    begin(0, 0, 0);
    add(0, 0.0F, 0.0F);
    going[0].speed.x = -1.0F;
    press(0, 3.0F);
    CHECK_PTR(active_springboard, &children[0].task);
    active_springboard = &children[1].task;
    press(0, 1.0F);
    CHECK_INT(pushes, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_PTR(active_springboard, &children[1].task);
    children[1].task.destructor(&children[1].task);
    CHECK_PTR(active_springboard, NULL);
    begin(0, 0, 0);
    going[0].speed.x = -1.0F;
    press(0, 3.0F);
    step();
    CHECK_PTR(active_springboard, NULL);
}

TEST(it_pulls_aslant_toward_the_apex)
{
    begin(2, 0, 0);
    going[0].speed.x = -1.0F;
    heroes[0].pos.z = 10.0F;
    press(0, 3.0F);
    /* 1.5 across, and 2 back along the board */
    CHECK_NEAR(pushed.z / pushed.x, -2.0F / 1.5F, 1e-2F);
    CHECK_NEAR(SLIDE(BAND), 10.0F, 1e-3F);
}

TEST(it_draws_bent_as_it_is)
{
    static NJS_MODEL frame, rest, bent;
    static NJS_OBJECT rest_object, bent_object;
    static NJS_POINT3 flat[15], curved[15];

    begin(0, 0, 0);
    beach_springboard_object.model = &frame;
    beach_springboard_object.child = &rest_object;
    rest_object.model = &rest;
    rest_object.sibling = &bent_object;
    bent_object.model = &bent;
    rest.points = flat;
    bent.points = curved;
    curved[0].x = 10.0F;
    flat[0].z = curved[0].z = 3.4F;
    flat[1].y = 2.0F;
    curved[1].y = 6.0F;
    flat[1].z = curved[1].z = -3.6F;
    BAND->pos.x = 5.0F;
    BAND->ang.y = 0x4000;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_PTR(drawn[0], &frame);
    CHECK_PTR(drawn[1], &rest);
    CHECK_AT(drawn_at[0], 5.0F, 0.0F, 0.0F);
    CHECK_AT(drawn_at[1], 5.0F, 8.4F, -4.12F);
    CHECK_FLOAT(shape[0].x, 0.0F);
    BEND(BAND) = -4.95F * 0.5F;
    SLIDE(BAND) = 7.0F;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_AT(shape[0], 5.0F, 0.0F, 10.4F);
    CHECK_AT(shape[1], 0.0F, 4.0F, -3.6F);
    CHECK_PTR(rest.points, flat);
    leaves = TRUE;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 0);
}
