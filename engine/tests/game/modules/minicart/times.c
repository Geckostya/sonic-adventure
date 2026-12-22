/* modules/minicart/times.c: the splits, the save's best, and the start boost */
#include "check.h"

#include "minicart/cart_time.c"
#include "minicart/times.c"

#include "src/object/objects.h"

static int clock_now;
static int race_mode = RACE_COUNTDOWN;
static struct save_cart_times saved;
static Float boosted = -1.0F;
static int boosts;
static Float images = -1.0F;
static PDS_PERIPHERAL pad;

int play_time_get(void)
{
    return clock_now;
}

Sint8 cart_race_mode(void)
{
    return race_mode;
}

void cart_copy_times(struct save_cart_times *out)
{
    *out = saved;
}

void cart_set_boost(Float by)
{
    boosted = by;
    boosts++;
}

void cart_afterimage_start(Float size)
{
    images = size;
}

TEST(each_split_and_lap_is_kept_apart)
{
    struct cart_time time;
    int lap;

    for (lap = 0; lap < CART_LAPS; lap++) {
        cart_set_split(lap, 6000 * (lap + 1));
        cart_set_lap(lap, 100 * (lap + 1));
    }
    for (lap = 0; lap < CART_LAPS; lap++) {
        time = cart_get_split(lap);
        CHECK_INT(time.minutes, lap + 1);
        CHECK_INT(time.seconds, 0);
        time = cart_get_lap(lap);
        CHECK_INT(time.minutes, 0);
        CHECK_INT(time.seconds, lap + 1);
    }
    /* the run's time is its last split */
    CHECK_INT(cart_get_time().minutes, 3);
}

static void save_put(int place, int minutes, int seconds, int hundredths)
{
    struct save_time *time = (struct save_time *)&saved + place;

    time->minutes = minutes;
    time->seconds = seconds;
    time->frames = hundredths;
}

TEST(the_best_splits_follow_the_best_times)
{
    save_put(0, 3, 0, 1);
    save_put(1, 4, 0, 0);
    save_put(2, 5, 0, 0);
    save_put(SAVE_BEST, 1, 0, 2);
    save_put(SAVE_BEST + 1, 2, 0, 3);
    CHECK_INT(cart_best_split(0), 6002);
    CHECK_INT(cart_best_split(1), 12003);
    CHECK_INT(cart_best_split(2), 18001);
    CHECK_INT(cart_best_time(), 18001);
}

TEST(a_field_out_of_range_is_held_to_it)
{
    save_put(0, 99, 59, 99);
    CHECK_INT(cart_best_time(), 599999);
    save_put(0, 100, 60, 100);
    CHECK_INT(cart_best_time(), 599999);
    save_put(0, 127, 127, 127);
    CHECK_INT(cart_best_time(), 599999);
    save_put(0, 0, 0, 0);
    CHECK_INT(cart_best_time(), 0);
}

/* press A at a time, and let the race go at 100 */
static void press_at(int when)
{
    world_begin();
    per_info[0] = &pad;
    boost_start();
    CHECK_INT(made, 2);
    CHECK_PTR(MADE(0)->task.step, boost_watch);
    for (clock_now = 90; clock_now <= 100; clock_now++) {
        pad.press = clock_now == when ? PDD_DGT_TA : 0;
        race_mode = clock_now == 100 ? RACE_GO : RACE_COUNTDOWN;
        MADE(0)->task.step(&MADE(0)->task);
    }
    CHECK_PTR(MADE(0)->task.step, boost_hold);
    CHECK_INT(boosts, 0);
    MADE(0)->task.step(&MADE(0)->task);
}

#define BOOST_CASE(name, when, by, size)                                       \
    TEST(name)                                                                 \
    {                                                                          \
        press_at(when);                                                        \
        CHECK_FLOAT(boosted, by);                                              \
        CHECK_FLOAT(images, size);                                             \
    }

BOOST_CASE(a_press_as_it_goes_earns_most, 100, 0.1F, 0.3F)
BOOST_CASE(a_press_a_step_early_earns_less, 99, 0.06F, 0.2F)
BOOST_CASE(a_press_two_steps_early_earns_least, 98, 0.03F, 0.1F)
BOOST_CASE(a_press_three_steps_early_earns_none, 97, 0.0F, -1.0F)
BOOST_CASE(no_press_earns_none, 0, 0.0F, -1.0F)

TEST(the_last_press_counts)
{
    world_begin();
    per_info[0] = &pad;
    boost_start();
    pad.press = PDD_DGT_TA;
    clock_now = 99;
    MADE(0)->task.step(&MADE(0)->task);
    clock_now = 100;
    race_mode = RACE_GO;
    MADE(0)->task.step(&MADE(0)->task);
    CHECK_FLOAT(images, 0.3F);
}

/* the hud's clock starts the watch at 0, so a race that goes within two
 * steps of the clock's start boosts with no press */
TEST(a_clock_near_none_boosts_with_no_press)
{
    world_begin();
    per_info[0] = &pad;
    boost_start();
    clock_now = 1;
    race_mode = RACE_GO;
    MADE(0)->task.step(&MADE(0)->task);
    CHECK_FLOAT(images, 0.2F);
}

TEST(the_boost_holds_for_sixty_two_steps)
{
    int steps;

    press_at(100);
    for (steps = 1; world_log[0] == 0; steps++) {
        CHECK(steps < 100);
        MADE(0)->task.step(&MADE(0)->task);
    }
    CHECK_INT(steps, BOOST_STEPS + 2);
    CHECK_INT(boosts, BOOST_STEPS + 2);
    CHECK_LOG("kill;");
}
