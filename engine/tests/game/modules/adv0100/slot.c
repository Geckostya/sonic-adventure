/* modules/adv0100/slot.c: the slot machine that plays itself */
#include "check.h"

#include "adv0100/slot.c"

#include "src/object/objects.h"

int debug_print(Int loc, const char *format, ...)
{
    say("label;");
    return 0;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

/* the machine past its first step, its first wait of wait steps */
static void begin(Float wait)
{
    world_begin();
    WORK->scl.x = wait;
    egg_carrier_slot_step(SELF);
}

static void step(int steps)
{
    while (steps--) {
        egg_carrier_slot_step(SELF);
    }
}

/* the steps until the play reaches a phase */
static int steps_to(int phase)
{
    int steps;

    for (steps = 0; WORK->submode != phase; steps++) {
        CHECK(steps < 70000);
        step(1);
    }
    return steps;
}

#define LEVER VARS(WORK)->lever
#define DRUM VARS(WORK)->drum

TEST(it_starts_on_its_first_face)
{
    begin(5.0F);
    CHECK_INT(WORK->mode, SLOT_RUN);
    CHECK_INT(WORK->submode, PLAY_WAIT);
    CHECK_INT(TASK_TIMER(WORK), 5);
    CHECK_INT(LEVER, 0);
    CHECK_INT(DRUM, DRUM_FIRST_FACE);
    CHECK_INT(WORK->collision->count, 2);
    CHECK_INT(draws, 0);
}

TEST(the_first_wait_counts_its_scale_down)
{
    begin(0.0F);
    CHECK_INT(steps_to(PLAY_PULL), 1);
    WORK->mode = SLOT_INIT;
    WORK->scl.x = 5.0F;
    step(1);
    CHECK_INT(steps_to(PLAY_PULL), 6);
}

/* the clamp tests the timer unsigned (a known @bug) */
TEST(a_wait_below_none_lasts_eighteen_minutes)
{
    begin(-1.0F);
    CHECK_INT(TASK_TIMER(WORK), 0xffff);
    CHECK_INT(steps_to(PLAY_PULL), 0x10000);
}

TEST(the_pull_swings_the_lever_from_rest_to_the_bottom)
{
    int last, i;

    begin(0.0F);
    steps_to(PLAY_PULL);
    step(1);
    CHECK_INT(LEVER, LEVER_REST);
    last = LEVER;
    for (i = 1; i < LEVER_STEPS; i++) {
        CHECK_INT(WORK->submode, PLAY_PULL);
        step(1);
        CHECK(LEVER > last);
        last = LEVER;
    }
    CHECK_INT(WORK->submode, PLAY_SPIN);
    CHECK(LEVER < LEVER_REST + (2 * (int)LEVER_SWING));
    CHECK_NEAR(LEVER, LEVER_REST + (2.0F * LEVER_SWING), 100.0F);
    CHECK_INT(DRUM, DRUM_FIRST_FACE);
}

TEST(the_spin_slows_to_the_speed_it_settles_at)
{
    Uint16 at, before;
    int speed;

    begin(0.0F);
    steps_to(PLAY_SPIN);
    for (speed = DRUM_SPIN; speed > DRUM_SETTLE; speed -= DRUM_SLOWING) {
        CHECK_INT(WORK->submode, PLAY_SPIN);
        before = DRUM;
        step(1);
        at = before + speed;
        CHECK_INT(DRUM, at);
    }
    CHECK_INT(WORK->submode, PLAY_SETTLE);
}

/* each play stops the drum on a face, and always turns it alike */
TEST(the_drum_always_stops_on_a_face)
{
    Uint16 from, turn = 0;
    int play;

    begin(0.0F);
    for (play = 0; play < 9; play++) {
        from = DRUM;
        steps_to(PLAY_SPIN);
        steps_to(PLAY_RELEASE);
        CHECK_INT((DRUM - DRUM_FIRST_FACE) & (DRUM_FACE - 1), 0);
        if (play == 0) {
            turn = DRUM - from;
        }
        CHECK_INT((Uint16)(DRUM - from), turn);
    }
}

/* a drum already on a face when it settles goes on to the next */
TEST(it_settles_on_the_next_face)
{
    begin(0.0F);
    WORK->submode = PLAY_SETTLE;
    DRUM = DRUM_FIRST_FACE;
    CHECK_INT(steps_to(PLAY_RELEASE), DRUM_FACE / DRUM_SETTLE);
    CHECK_INT(DRUM, DRUM_FIRST_FACE + DRUM_FACE);
    WORK->submode = PLAY_SETTLE;
    DRUM = DRUM_FIRST_FACE - 1;
    CHECK_INT(steps_to(PLAY_RELEASE), 1);
    CHECK_INT(DRUM, DRUM_FIRST_FACE);
    WORK->submode = PLAY_SETTLE;
    DRUM = DRUM_FIRST_FACE - DRUM_SETTLE - 1;
    CHECK_INT(steps_to(PLAY_RELEASE), 2);
    CHECK_INT(DRUM, DRUM_FIRST_FACE);
}

TEST(the_lever_comes_up_and_springs_to_rest)
{
    int lowest = 0x10000;

    begin(0.0F);
    steps_to(PLAY_RELEASE);
    step(1);
    CHECK_INT(LEVER, LEVER_REST + (2 * (int)LEVER_SWING));
    step(LEVER_STEPS - 1);
    CHECK_INT(WORK->submode, PLAY_SPRING);
    /* the turn's cosine short of half a turn, and its slope */
    CHECK_NEAR(LEVER, LEVER_MIDDLE + (LEVER_SWING * njCos(15 * RELEASE_TURN)),
               1.0F);
    CHECK_INT(VARS(WORK)->spring, (int)(-njSin(0x7000) * 224.0F * 3.141592F));
    while (WORK->submode == PLAY_SPRING) {
        step(1);
        lowest = (Sint16)LEVER < lowest ? (Sint16)LEVER : lowest;
    }
    /* it overshoots, then rests */
    CHECK(lowest < LEVER_REST);
    CHECK_NEAR(LEVER, LEVER_REST, 2.0F);
    CHECK_INT(TASK_TIMER(WORK), WAIT_STEPS);
}

TEST(each_later_wait_is_sixteen_steps)
{
    begin(100.0F);
    steps_to(PLAY_SPRING);
    CHECK_INT(steps_to(PLAY_WAIT), SPRING_STEPS);
    CHECK_INT(steps_to(PLAY_PULL), WAIT_STEPS + 1);
}

TEST(it_draws_the_drum_and_the_lever_turned)
{
    begin(50.0F);
    WORK->ang.y = 0x4000;
    DRUM = 0x4000;
    LEVER = 0x8000;
    step(1);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &slot_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &slot_drum_model);
    CHECK_VEC(drawn[1].at, 23.0F, 68.0F, 29.5F, 1e-4F);
    CHECK_VEC(drawn[1].y, 1.0F, 0.0F, 0.0F, 1e-5F);
    CHECK_PTR(drawn[2].what, &slot_lever_model);
    CHECK_VEC(drawn[2].at, 10.0F, 51.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[2].y, 0.0F, -1.0F, 0.0F, 1e-5F);
    CHECK_POPPED();
}

TEST(the_editor_labels_its_rows_and_plays_on)
{
    editing = TRUE;
    begin(3.0F);
    CHECK_LOG("%s", "");
    step(1);
    CHECK_LOG("label;label;label;label;");
    CHECK_INT(TASK_TIMER(WORK), 2);
    CHECK_INT(draws, 3);
}
