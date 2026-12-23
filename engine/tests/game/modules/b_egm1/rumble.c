/* modules/b_egm1/rumble.c: the pad's two rumbles */
#include "check.h"

#include <ninja.h>

#include "b_egm1/rumble.c"

static int power, freq, length;

void vibration_start(int pad, int strength, int rate, int time)
{
    CHECK_INT(pad, 0);
    power = strength;
    freq = rate;
    length = time;
}

TEST(a_missile_is_weak_and_a_landing_strong)
{
    rumble_weak();
    CHECK_INT(power, 3);
    CHECK_INT(freq, 8);
    CHECK_INT(length, 1);
    rumble_strong();
    CHECK_INT(power, 6);
    CHECK_INT(freq, 59);
    CHECK_INT(length, 3);
}
