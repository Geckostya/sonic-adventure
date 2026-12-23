/* modules/stg09/lanes.c: the pinball tables' three lanes, and the right one */
#include "check.h"

#include "stg09/lanes.c"

#include "src/object/objects.h"

static PDS_PERIPHERAL pad;
static int act;

#define HOUDAIS (CASINO_HOUDAI_L_FIRES | CASINO_HOUDAI_R_FIRES)

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_34);
}

Uint16 stage_get_stage_act(void)
{
    return STAGE_ACT(STAGE_CASINO, act);
}

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK_PTR(motion, NULL);
    work->collision->flags &= ~COLLISION_HIT;
}

static void begin(void (*start)(struct task *task))
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    act = 2;
    casino_flags = 0;
    pinball_countdown2_place = 0;
    pinball_right_lane_touches = 1;
    WORK->flags = LANES_ALL_LIT | 1;
    WORK->ang.y = 0;
    WORK->timer = 0;
    WORK->tick = 3;
    start(SELF);
}

static void hit(struct task *task)
{
    touch(task->work->collision, &players[0].task);
    task->step(task);
}

static void part(struct task *task)
{
    task->step(task);
}

#define LANE_TASK(i) (&MADE(i)->task)

TEST(a_touch_lights_a_lane_once)
{
    static const int bits[3] = {LANE_0_LIT, LANE_1_LIT, LANE_2_LIT};
    int i;

    for (i = 0; i < 3; i++) {
        begin(lanes_step);
        CHECK_INT(made, 4);
        CHECK_INT(WORK->flags, 1);
        CHECK_FLOAT(MADE(i)->shapes[0].center.x, 20.5F * (Float)(i - 1));
        CHECK_FLOAT(MADE(i)->shapes[0].center.z, 1.5F * (Float)(i - 1));
        part(LANE_TASK(i));
        CHECK_LOG("%s", "");
        hit(LANE_TASK(i));
        CHECK_LOG("rings 1;");
        CHECK_INT(WORK->flags, 1 | bits[i]);
        hit(LANE_TASK(i));
        CHECK_LOG("%s", "");
        part(LANE_TASK(i));
        hit(LANE_TASK(i)); /* a lit lane still pays */
        CHECK_LOG("rings 1;");
        CHECK_INT(casino_flags, 0);
        CHECK_INT(registers, 5);
        registers = 0;
    }
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

TEST(the_first_lane_ends_the_third_countdowns_course)
{
    begin(lanes_step);
    pinball_countdown2_place = 3;
    hit(LANE_TASK(0)); /* the countdown isn't running */
    CHECK_LOG("rings 1;");
    part(LANE_TASK(0));
    casino_flags = CASINO_COUNTDOWN_ACT2_2;
    pinball_countdown2_place = 2;
    hit(LANE_TASK(0));
    CHECK_LOG("rings 1;");
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT2_2);
    part(LANE_TASK(0));
    pinball_countdown2_place = 3;
    hit(LANE_TASK(1)); /* no other lane does */
    CHECK_LOG("rings 1;");
    hit(LANE_TASK(0));
    CHECK_LOG("rings 82;rings 1;");
    CHECK_INT(pinball_countdown2_place, 4);
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT2_2 | HOUDAIS);
    /* an XOR, so past 16 it pays less */
    part(LANE_TASK(0));
    pinball_countdown2_place = 17;
    hit(LANE_TASK(0));
    CHECK_LOG("rings 64;rings 1;");
}

TEST(all_lit_they_pay_and_flash)
{
    int i;

    begin(lanes_step);
    WORK->flags = LANE_0_LIT | LANE_1_LIT;
    SELF->step(SELF);
    CHECK_LOG("step children;");
    WORK->flags = LANES_ALL_LIT | 1;
    SELF->step(SELF);
    CHECK_LOG("step children;rings 15;");
    CHECK_INT(casino_flags, 0);
    CHECK_INT(TASK_TIMER(WORK), 80);
    for (i = 79; i >= 0; i--) {
        SELF->step(SELF);
        CHECK_INT(TASK_TIMER(WORK), i);
        CHECK_INT(WORK->flags, i & 8 ? LANES_ALL_LIT | 1 : 1);
    }
    world_log[0] = 0;
    SELF->step(SELF); /* they end unlit, and wait */
    CHECK_LOG("step children;");
    CHECK_INT(TASK_TIMER(WORK), 0);
    casino_flags = CASINO_COUNTDOWN_ACT2_3;
    WORK->flags = LANES_ALL_LIT;
    SELF->step(SELF);
    CHECK_LOG("step children;rings 30;");
    CHECK_INT(casino_flags, CASINO_COUNTDOWN_ACT2_3 | HOUDAIS);
    /* on the second table they raise the right stopper too */
    begin(lanes_step);
    act = 3;
    WORK->flags = LANES_ALL_LIT;
    SELF->step(SELF);
    CHECK_LOG("step children;rings 15;");
    CHECK_INT(casino_flags, CASINO_STOPPER_R_UP);
}

/* a flipper's button passes the lamps round, all eight ways to be lit */
TEST(the_buttons_pass_the_lamps_round)
{
    static const Uint32 buttons[4] = {PDD_DGT_TL, PDD_DGT_TR, PDD_DGT_TA,
                                      PDD_DGT_TL | PDD_DGT_TR};
    int way, lit, i;

    for (way = 0; way < 4; way++) {
        int by = way == 1 || way == 2 ? 1 : 2; /* L passes them left */

        for (lit = 0; lit < 7; lit++) {
            int want = 0;

            begin(lanes_step);
            for (i = 0; i < 3; i++) {
                if (lit >> i & 1) {
                    want |= LANE_0_LIT << ((i + by) % 3);
                }
            }
            WORK->flags = 1 | (lit * LANE_0_LIT);
            pad.on = ~0U; /* held is not enough */
            SELF->step(SELF);
            CHECK_INT(WORK->flags, 1 | (lit * LANE_0_LIT));
            pad.press = buttons[way];
            SELF->step(SELF);
            CHECK_INT(WORK->flags, 1 | want);
        }
    }
    /* not while they flash */
    begin(lanes_step);
    WORK->timer = 9;
    WORK->flags = LANE_0_LIT;
    pad.press = PDD_DGT_TL;
    SELF->step(SELF);
    CHECK_INT(WORK->flags, LANES_ALL_LIT);
}

TEST(where_the_lamps_stand)
{
    int lit, i;

    begin(lanes_step);
    WORK->ang.y = 0x4000; /* x to -z, z to x */
    for (lit = 0; lit < 8; lit++) {
        draws = 0;
        WORK->flags = lit * LANE_0_LIT;
        SELF->draw(SELF);
        CHECK_INT(draws, 3);
        for (i = 0; i < 3; i++) {
            CHECK_PTR(drawn[i].what,
                      lit >> i & 1 ? &lane_lamp_lit_model : &lane_lamp_model);
            CHECK_VEC(drawn[i].at, 10.0F + (1.5F * (Float)(i - 1)), 20.0F,
                      30.0F - (20.5F * (Float)(i - 1)), 1e-4F);
        }
    }
    CHECK_POPPED();
}

TEST(the_right_lane_pays_each_touch)
{
    int i;

    begin(right_lane_step);
    CHECK_INT(TOUCHES(WORK), 0);
    WORK->flags = 0;
    for (i = 1; i <= 10; i++) {
        hit(SELF);
        CHECK_LOG("rings %d;", i % 5 ? 3 : 13);
        CHECK_INT(TOUCHES(WORK), i % 5);
        hit(SELF);
        CHECK_LOG("%s", "");
        part(SELF);
    }
    CHECK_INT(registers, 30);
    SELF->destructor(SELF); /* it has no children */
    CHECK_LOG("%s", "");
}

TEST(the_right_lane_in_the_countdowns)
{
    begin(right_lane_step);
    WORK->flags = 0;
    pinball_countdown2_place = 1;
    hit(SELF);
    CHECK_LOG("rings 3;");
    part(SELF);
    casino_flags = CASINO_COUNTDOWN_ACT2_2;
    hit(SELF);
    CHECK_LOG("rings 20;rings 3;");
    CHECK_INT(pinball_countdown2_place, 2);
    part(SELF);
    hit(SELF);
    CHECK_LOG("rings 3;");
    part(SELF);
    casino_flags = CASINO_COUNTDOWN_ACT3_0;
    hit(SELF);
    CHECK_LOG("rings 10;rings 3;");
    part(SELF);
    hit(SELF);
    CHECK_LOG("rings 15;rings 13;");
    part(SELF);
    pinball_right_lane_touches = 51; /* the rings are a byte: 260 */
    hit(SELF);
    CHECK_LOG("rings 4;rings 3;");
}
