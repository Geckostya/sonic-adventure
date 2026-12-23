/* modules/stg09/obstacle.c: obstacles that sink when touched and rise again */
#include "check.h"

#include "stg09/obstacle.c"

#include "src/object/objects.h"

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

static const Uint32 downs[2] = {CASINO_SHOOGAI_L_DOWN, CASINO_SHOOGAI_R_DOWN};

static void begin(int side)
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    casino_flags = 0;
    pinball_countdown2_place = 1;
    WORK->flags = 0;
    WORK->timer = 0;
    WORK->pos.y = 8.0F;
    WORK->ang.y = 0x1000;
    (side ? obstacle_right_step : obstacle_left_step)(SELF);
    CHECK_FLOAT(WORK->collision->shapes->center.x, side ? -20.0F : 18.0F);
    WORK->collision->flags = 0;
}

/* a step, touched or not, whose log leaves out its child's */
static void step(Bool touched)
{
    if (touched) {
        touch(WORK->collision, &players[0].task);
    }
    world_log[0] = 0;
    SELF->step(SELF);
    WORK->collision->flags = 0;
    CHECK(strncmp(world_log, "step children;", 14) == 0);
    memmove(world_log, world_log + 14, strlen(world_log + 14) + 1);
}

TEST(a_touch_sinks_it_for_1500_steps)
{
    int side, i;

    for (side = 0; side < 2; side++) {
        begin(side);
        step(FALSE);
        CHECK_FLOAT(WORK->pos.y, 8.0F);
        casino_flags = downs[!side]; /* the other's leaves it be */
        step(FALSE);
        CHECK_FLOAT(WORK->pos.y, 8.0F);
        casino_flags = 0;
        step(TRUE);
        CHECK_LOG("rings 1;");
        CHECK_INT(casino_flags, downs[side]);
        CHECK_FLOAT(WORK->pos.y, 7.0F);
        for (i = 2; i <= 1500; i++) {
            step(FALSE);
            CHECK_FLOAT(WORK->pos.y, i < 17 ? 8.0F - i : -9.0F);
            CHECK_INT(casino_flags, i < 1500 ? downs[side] : 0);
        }
        for (i = 1; i <= 10; i++) {
            step(FALSE);
            CHECK_FLOAT(WORK->pos.y, i < 9 ? -9.0F + (2.0F * i) : 8.0F);
        }
        CHECK_LOG("%s", "");
        CHECK_PTR(drawn[0].what, &obstacle_model);
        CHECK_POPPED();
    }
}

TEST(each_touch_pays_once)
{
    begin(0);
    step(TRUE);
    CHECK_LOG("rings 1;");
    step(TRUE);
    CHECK_LOG("%s", "");
    CHECK_INT(WORK->timer, 1498);
    step(FALSE);
    step(TRUE); /* a touch while it's down pays, and sets no time anew */
    CHECK_LOG("rings 1;");
    CHECK_INT(WORK->timer, 1496);
}

TEST(a_countdown_pays_for_the_right_place)
{
    static const int places[2] = {0, 2}, rings[2] = {10, 40};
    int side, place;

    for (side = 0; side < 2; side++) {
        for (place = 0; place < 4; place++) {
            begin(side);
            pinball_countdown2_place = place;
            step(TRUE);
            CHECK_LOG("rings 1;"); /* none runs */
            step(FALSE);
            casino_flags |= CASINO_COUNTDOWN_ACT2_2;
            step(TRUE);
            if (place == places[side]) {
                CHECK_LOG("rings %d;rings 1;", rings[side]);
            } else {
                CHECK_LOG("rings 1;");
            }
            CHECK_INT(pinball_countdown2_place,
                      place + (place == places[side]));
        }
    }
}

TEST(its_child_follows_its_height)
{
    struct task *child;

    begin(0);
    child = &MADE(0)->task;
    CHECK_PTR(child->step, obstacle_child_run);
    CHECK_FLOAT(child->work->pos.x, 10.0F);
    CHECK_FLOAT(child->work->pos.z, 30.0F);
    CHECK_INT(child->work->ang.y, 0x1000);
    CHECK_FLOAT(child->work->collision->shapes->radius, 12.0F);
    WORK->pos.y = -3.0F;
    child->step(child);
    CHECK_FLOAT(child->work->pos.y, -3.0F);
    CHECK_INT(registers, 1);
    SELF->destructor(SELF); /* does nothing */
}
