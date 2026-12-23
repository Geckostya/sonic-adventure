/* modules/minicart/cart_time.c: steps to hundredths, and to a clock's parts */
#include "check.h"

#include "minicart/cart_time.c"

#define CHECK_TIME(time, s, m, sec, h)                                         \
    do {                                                                       \
        struct cart_time got = (time);                                         \
        CHECK_INT(got.sign, s);                                                \
        CHECK_INT(got.minutes, m);                                             \
        CHECK_INT(got.seconds, sec);                                           \
        CHECK_INT(got.hundredths, h);                                          \
    } while (0)

/* against the nearest hundredth, a half up. 1000 / 60 is cut to thousandths
 * first, so what lies a whisker under a half goes down */
TEST(steps_round_to_the_nearest_hundredth)
{
    int steps;

    for (steps = 0; steps <= 360000; steps++) {
        long long thousandths = steps * 50LL / 3;

        CHECK_INT(cart_hundredths_of(steps), (thousandths + 5) / 10);
    }
    CHECK_INT(cart_hundredths_of(0), 0);
    CHECK_INT(cart_hundredths_of(1), 2); /* 0.0166 */
    CHECK_INT(cart_hundredths_of(2), 3); /* 0.0333 */
    CHECK_INT(cart_hundredths_of(3), 5);
    CHECK_INT(cart_hundredths_of(60), 100);
    CHECK_INT(cart_hundredths_of(360000), 600000);
}

TEST(more_steps_never_take_less_time)
{
    int steps;

    for (steps = 1; steps <= 360000; steps++) {
        CHECK(cart_hundredths_of(steps) > cart_hundredths_of(steps - 1));
    }
}

TEST(a_time_splits_into_its_parts)
{
    CHECK_TIME(cart_time_of(0), 0, 0, 0, 0);
    CHECK_TIME(cart_time_of(1), 1, 0, 0, 1);
    CHECK_TIME(cart_time_of(99), 1, 0, 0, 99);
    CHECK_TIME(cart_time_of(100), 1, 0, 1, 0);
    CHECK_TIME(cart_time_of(5999), 1, 0, 59, 99);
    CHECK_TIME(cart_time_of(6000), 1, 1, 0, 0);
    CHECK_TIME(cart_time_of(12345), 1, 2, 3, 45);
    CHECK_TIME(cart_time_of(599999), 1, 99, 59, 99);
}

TEST(a_hundred_minutes_stop_the_clock)
{
    CHECK_TIME(cart_time_of(600000), 1, 99, 59, 99);
    CHECK_TIME(cart_time_of(0x7fffffff), 1, 99, 59, 99);
    CHECK_TIME(cart_time_of(-600000), -1, 99, 59, 99);
}

TEST(a_time_below_none_keeps_its_length)
{
    CHECK_TIME(cart_time_of(-1), -1, 0, 0, 1);
    CHECK_TIME(cart_time_of(-12345), -1, 2, 3, 45);
}

TEST(the_parts_add_back_up)
{
    int time;

    for (time = 0; time < 600000; time++) {
        struct cart_time parts = cart_time_of(time);

        CHECK(parts.seconds < 60 && parts.hundredths < 100);
        CHECK_INT((((parts.minutes * 60) + parts.seconds) * 100) +
                      parts.hundredths,
                  time);
    }
}
