/* modules/stg09/pinball.c: the pinball tables' rings, history and countdowns */
#include "check.h"

#include "stg09/pinball.c"

#include "src/object/objects.h"

static Uint16 stage_act = STAGE_ACT(STAGE_CASINO, 2);
static int held;
static struct task_work camera;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

int ring_count(void)
{
    return held;
}

void ring_add(int count)
{
    held += count;
}

static struct collision_shape cleared;
static NJS_VECTOR flown;
static int flights;
static int digits[64], digit_count;

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(ang[1], 0x8000);
    flown = *speed;
    flights++;
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    work->collision->flags &= ~COLLISION_HIT;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    digits[digit_count++ % 64] = n;
}

static void begin(void)
{
    world_begin();
    camera_work = &camera;
    held = 0;
    (void)cleared;
}

/* steps until the task kills itself */
static int outlast(struct task *task)
{
    int steps = 0;

    while (strstr(world_log, "kill;") == NULL) {
        CHECK(steps++ < 10000);
        task->step(task);
    }
    return steps;
}

TEST(rings_are_given_one_by_one)
{
    begin();
    pinball_give_rings(3);
    MADE(0)->task.step(&MADE(0)->task);
    CHECK_INT(held, 0);
    CHECK_INT(outlast(&MADE(0)->task), 5 + (3 * 7));
    CHECK_INT(held, 3);
    CHECK_LOG("sound %d;sound %d;sound %d;kill;", SE_RING, SE_RING, SE_RING);
}

TEST(none_and_the_most_rings_given)
{
    begin();
    pinball_give_rings(0);
    outlast(&MADE(0)->task);
    CHECK_INT(held, 0);
    world_log[0] = 0;
    pinball_give_rings(255);
    for (; strstr(world_log, "kill;") == NULL; world_log[0] = 0) {
        MADE(1)->task.step(&MADE(1)->task);
        if (strstr(world_log, "kill;") != NULL) {
            break;
        }
    }
    CHECK_INT(held, 255);
}

TEST(rings_are_taken_one_a_step_while_he_has_any)
{
    begin();
    held = 10;
    pinball_take_rings(4);
    CHECK_INT(outlast(&MADE(0)->task), 5);
    CHECK_INT(held, 6);
    world_log[0] = 0;
    pinball_take_rings(100);
    CHECK_INT(outlast(&MADE(1)->task), 7);
    CHECK_INT(held, 0);
    CHECK_LOG("kill;");
}

TEST(speeds)
{
    begin();
    CHECK_FLOAT(pinball_cap_speed(8.5F), 8.0F);
    CHECK_FLOAT(pinball_cap_speed(7.5F), 7.5F);
    CHECK_FLOAT(pinball_cap_speed(-9.0F), -9.0F);
    their_records[0].speed.x = -3.0F;
    CHECK_FLOAT(pinball_player_speed(), 3.0F);
    their_records[0].speed.x = 3.0F;
    CHECK_FLOAT(pinball_player_speed(), 3.0F);
}

/* put him at the nth place, and record it */
static void record(int n)
{
    their_records[0].speed.y = n;
    PLAYER(0)->pos.x = n * 10.0F;
    PLAYER(0)->ang.z = n * 0x10;
    player_motion[0]->aim.y = n * 0x20;
    pinball_history_record();
}

/* it goes back 28 places, not the 29 the history holds */
TEST(he_goes_back_to_the_second_oldest_place)
{
    int n;

    begin();
    casino_flags = CASINO_HISTORY_RECORDING;
    for (n = 1; n <= 100; n++) {
        record(n);
    }
    pinball_history_restore();
    CHECK_FLOAT(PLAYER(0)->pos.x, 720.0F);
    CHECK_FLOAT(their_records[0].speed.y, 72.0F);
    CHECK_INT(PLAYER(0)->ang.z, 0x480);
    CHECK_INT(player_motion[0]->aim.y, 0x900);
    CHECK_INT(casino_flags & CASINO_HISTORY_RECORDING, 0);
    /* and it records no more */
    record(500);
    pinball_history_restore();
    CHECK_FLOAT(PLAYER(0)->pos.x, 720.0F);
}

/* a restore before the history has filled goes to 0, 0, 0 */
TEST(a_short_history_sends_him_to_the_origin)
{
    begin();
    casino_flags = CASINO_HISTORY_RECORDING;
    record(1);
    record(2);
    pinball_history_restore();
    CHECK_VEC(PLAYER(0)->pos, 0.0F, 0.0F, 0.0F, 0.0F);
}

static const struct {
    void (*step)(struct task *task);
    Uint32 flag;
    int act;
} countdowns[] = {
    {pinball_act2_countdown0_step, CASINO_COUNTDOWN_ACT2_0, 2},
    {pinball_act2_countdown1_step, CASINO_COUNTDOWN_ACT2_1, 2},
    {pinball_act2_countdown2_step, CASINO_COUNTDOWN_ACT2_2, 2},
    {pinball_act2_countdown3_step, CASINO_COUNTDOWN_ACT2_3, 2},
    {pinball_act2_countdown4_step, CASINO_COUNTDOWN_ACT2_4, 2},
    {pinball_act2_countdown5_step, CASINO_COUNTDOWN_ACT2_5, 2},
    {pinball_act3_countdown0_step, CASINO_COUNTDOWN_ACT3_0, 3},
    {pinball_act3_countdown1_step, CASINO_COUNTDOWN_ACT3_1, 3},
    {pinball_act3_countdown2_step, CASINO_COUNTDOWN_ACT3_2, 3},
    {pinball_act3_countdown3_step, CASINO_COUNTDOWN_ACT3_3, 3},
};

TEST(each_countdown_ends_with_its_own_flag)
{
    struct task ring;
    int i;

    for (i = 0; i < 10; i++) {
        Bool second = countdowns[i].act == 3;

        begin();
        world_log[0] = 0;
        stage_act = STAGE_ACT(STAGE_CASINO, countdowns[i].act);
        casino_flags = 0x3ff0000;
        SELF->step = countdowns[i].step;
        SELF->child = &ring; /* the second's rings */
        WORK->timer = 100;
        SELF->step(SELF);
        CHECK_INT(casino_flags, 0x3ff0000);
        digit_count = 0;
        casino_flags |= CASINO_COUNTDOWNS_HELD;
        SELF->step(SELF);
        CHECK_INT(WORK->timer, 99);
        casino_flags &= ~CASINO_COUNTDOWNS_HELD;
        world_log[0] = 0;
        CHECK_INT(outlast(SELF), 99);
        CHECK_INT(casino_flags, (0x3ff0000 & ~countdowns[i].flag) |
                                    (second ? CASINO_BANJU_DOOR_OPEN : 0));
        CHECK_INT(strstr(world_log, "sound") != NULL, second);
    }
}

TEST(leaving_the_table_ends_a_countdown)
{
    int i;

    for (i = 0; i < 10; i++) {
        begin();
        world_log[0] = 0;
        stage_act = STAGE_ACT(STAGE_CASINO, 5 - countdowns[i].act);
        casino_flags = 0x3ff0001 | CASINO_COUNTDOWNS_HELD;
        WORK->timer = 100;
        countdowns[i].step(SELF);
        CHECK_LOG("kill;");
        CHECK_INT(casino_flags & countdowns[i].flag, 0);
        CHECK_INT(casino_flags & CASINO_BANJU_DOOR_OPEN,
                  countdowns[i].act == 3 ? CASINO_BANJU_DOOR_OPEN : 0);
        /* the fourth lets its stopper down */
        CHECK_INT(casino_flags & CASINO_STOPPER_C_UP,
                  i == 3 ? 0 : CASINO_STOPPER_C_UP);
    }
}

TEST(all_its_rings_taken_come_back_with_twenty_more)
{
    int i;

    begin();
    casino_flags = 0;
    WORK->timer = 100;
    for (i = 0; i < PINBALL_RING_PLACES; i++) {
        pinball_ring_places[i].x = i;
    }
    pinball_act2_countdown1_step(SELF);
    CHECK_INT(made, 1 + PINBALL_RING_PLACES + 1);
    CHECK_PTR(MADE(3)->task.step, ring_step);
    CHECK_FLOAT(MADE(3)->body.work.pos.x, 3.0F);
    CHECK_INT(MADE(PINBALL_RING_PLACES)->body.work.tick, 20);
    CHECK_INT(casino_flags, CASINO_HOUDAI_L_FIRES | CASINO_HOUDAI_R_FIRES);
    pinball_act2_countdown1_step(SELF);
    CHECK_INT(made, 1 + PINBALL_RING_PLACES + 1);
    CHECK_LOG("step children;");
}

TEST(a_countdown_shows_its_seconds)
{
    begin();
    casino_flags = 0;
    WORK->timer = (42 * 60) + 1;
    pinball_view = PINBALL_VIEW_MOVING | PINBALL_VIEW_TABLE;
    pinball_act2_countdown4_step(SELF);
    CHECK_INT(digit_count, 2);
    CHECK_INT(digits[0], 4);
    CHECK_INT(digits[1], 2);
    CHECK_VEC(drawn[0].at, 95.0F, 30.0F, -6.0F, 1e-3F);
    CHECK_POPPED();
    /* the first shows twice, but where a flag hides it */
    pinball_act2_countdown0_step(SELF);
    CHECK_INT(digit_count, 6);
    casino_flags = CASINO_COUNTDOWN0_HIDE_A;
    pinball_act2_countdown0_step(SELF);
    CHECK_INT(digit_count, 8);
    CHECK_FLOAT(drawn[3].at.x, 60.0F);
    casino_flags = 0;
    pinball_view = PINBALL_VIEW_TABLE;
    pinball_act2_countdown4_step(SELF);
    CHECK_INT(digit_count, 8);
    stage_act = STAGE_ACT(STAGE_CASINO, 3);
    pinball_act3_countdown3_step(SELF);
    CHECK_INT(digit_count, 10);
    frame_step = 1;
    pinball_act3_countdown3_step(SELF);
    CHECK_INT(digit_count, 10);
    CHECK_POPPED();
}

TEST(the_start_shot_fires_him_on)
{
    int i;

    begin();
    WORK->scl.y = 2.0F;
    WORK->scl.z = 5.0F;
    casino_flags = CASINO_UNK_100 | 1;
    start_shot_step(SELF);
    SELF->step(SELF);
    CHECK_INT(flights, 0);
    for (i = 0; i < 50; i++) {
        WORK->collision->flags |= COLLISION_HIT;
        SELF->step(SELF);
        CHECK(flown.x >= 5.0F && flown.x < 7.0F);
    }
    CHECK_INT(flights, 50);
    CHECK_INT(casino_flags, 1);
}
