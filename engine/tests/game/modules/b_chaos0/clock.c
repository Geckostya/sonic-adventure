/* modules/b_chaos0/clock.c: the street clock: how its time runs, and where
 * its hands point */
#include "check.h"

#include <ninja.h>

#include "b_chaos0/clock.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_OBJECT face, minute, hour;
static NJS_MODEL models[3];
static NJS_POINT3 at[3], up[3];
static int draws;

void draw_model(NJS_MODEL *model)
{
    CHECK_PTR(model, &models[draws % 3]);
    at[draws % 3] = placed(0.0F, 0.0F, 0.0F);
    up[draws++ % 3] = placed(0.0F, 1.0F, 0.0F);
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&face, 0, sizeof face);
    memset(&minute, 0, sizeof minute);
    memset(&hour, 0, sizeof hour);
    face.model = &models[0];
    face.child = &minute;
    face.pos[1] = 2.0F;
    minute.model = &models[1];
    minute.sibling = &hour;
    minute.pos[2] = 3.0F;
    hour.model = &models[2];
    hour.pos[0] = 99.0F; /* which goes unused */
    draws = 0;
    task_create(TASK_WORK, 1, chaos0_clock_step);
    VARS(CHILD(0))->object = &face;
    CHILD(0)->pos.x = 10.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

#define TIME(hours, minutes)                                                   \
    do {                                                                       \
        CHECK_INT(VARS(CHILD(0))->time[CLOCK_HOUR], hours);                    \
        CHECK_INT(VARS(CHILD(0))->time[CLOCK_MINUTE], minutes);                \
    } while (0)

TEST(it_starts_at_ten)
{
    begin();
    step(1);
    TIME(10, 0);
    CHECK_INT(draws, 0);
    CHECK_INT(registered, 0);
    CHECK_INT(children[0].collision.count, 1);
    CHECK_INT(children[0].collision.kind, COLLISION_OBJECT);
    CHECK_INT(CHILD(0)->tick & CLOCK_LIVE, CLOCK_LIVE);
    step(1);
    CHECK_INT(draws, 3);
    CHECK_INT(registered, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(CHILD(0)->tick & CLOCK_LIVE, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(CHILD(0)->tick & CLOCK_LIVE, 0);
    begin();
    VARS(CHILD(0))->object = NULL;
    step(1);
    CHECK_PTR(VARS(CHILD(0))->object, &chaos0_clock_object);
}

TEST(a_minute_takes_361_steps)
{
    begin();
    step(361);
    TIME(10, 0);
    step(1);
    TIME(10, 1);
    step(360);
    TIME(10, 1);
    step(1);
    TIME(10, 2);
}

TEST(hours_run_past_their_ends)
{
    begin();
    step(1);
    VARS(CHILD(0))->time[CLOCK_MINUTE] = 59;
    step(361);
    TIME(10, 60); /* a known bug: sixty is a minute here */
    step(361);
    TIME(11, 0);
    VARS(CHILD(0))->time[CLOCK_MINUTE] = 60;
    step(361);
    TIME(12, 0);
    VARS(CHILD(0))->time[CLOCK_MINUTE] = 60;
    step(361);
    TIME(0, 0); /* and twelve an hour, as well as none */
}

TEST(its_hands_turn_clockwise)
{
    static const struct {
        int hour, minute;
        Float minute_x, minute_y, hour_x, hour_y;
    } cases[] = {{0, 0, 0.0F, 1.0F, 0.0F, 1.0F},
                 {3, 0, 0.0F, 1.0F, 1.0F, 0.0F},
                 {6, 15, 1.0F, 0.0F, -0.1305F, -0.9914F},
                 {9, 30, 0.0F, -1.0F, -0.9659F, 0.2588F},
                 {12, 45, -1.0F, 0.0F, 0.3827F, 0.9239F},
                 {10, 60, 0.0F, 1.0F, -0.5F, 0.866F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        step(1);
        VARS(CHILD(0))->time[CLOCK_HOUR] = (Sint16)cases[i].hour;
        VARS(CHILD(0))->time[CLOCK_MINUTE] = (Sint16)cases[i].minute;
        children[0].task.draw(&children[0].task);
        CHECK_INT(draws, 3);
        CHECK_AT(at[0], 10.0F, 2.0F, 0.0F);
        CHECK_AT(at[1], 10.0F, 2.0F, 3.0F);
        CHECK_AT(at[2], 10.0F, 2.0F, 3.0F);
        CHECK_AT(up[1], 10.0F + cases[i].minute_x, 2.0F + cases[i].minute_y,
                 3.0F);
        CHECK_AT(up[2], 10.0F + cases[i].hour_x, 2.0F + cases[i].hour_y, 3.0F);
        CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    }
}

TEST(it_faces_as_placed)
{
    begin();
    CHILD(0)->ang.y = 0x4000;
    step(2);
    CHECK_AT(at[1], 13.0F, 2.0F, 0.0F);
}
