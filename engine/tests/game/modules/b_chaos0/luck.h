/* rand as a test sets it, and the angle helpers the bosses turn by. include
 * it after the game's file */
#ifndef TESTS_GAME_B_CHAOS0_LUCK_H
#define TESTS_GAME_B_CHAOS0_LUCK_H

#include <ninja.h>
#include <stdlib.h>
#include <string.h>

/* what rand gives in turn, as shares of its range. the last goes on */
#define ROLLS 8
static Float rolls[ROLLS];
static int roll;

int rand(void)
{
    Float share = rolls[roll];

    if (roll < ROLLS - 1) {
        roll++;
    }
    return (int)(share * ((Float)RAND_MAX + 1.0F));
}

/* every call gives share, but for those a test sets after */
static void roll_all(Float share)
{
    for (roll = ROLLS; roll > 0;) {
        rolls[--roll] = share;
    }
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 difference = (Sint16)(to - from);

    if (difference <= step && difference >= -step) {
        return (Uint16)to;
    }
    return (Uint16)(difference < 0 ? from - step : from + step);
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

#endif
