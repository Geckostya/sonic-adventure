/* the host's atan2f, acosf and asinf by their doubles, rounded once. the
 * fingerprints of the players' tests were taken with Windows' C library,
 * which agrees with these. glibc's own differ from both in the last bit for
 * some of the numbers met, which turns an angle by one. a test program
 * includes this once */
#ifndef TESTS_GAME_FAKES_ROUNDED_MATH_H
#define TESTS_GAME_FAKES_ROUNDED_MATH_H

#include <math.h>

float atan2f(float y, float x)
{
    return (float)atan2((double)y, (double)x);
}

float acosf(float x)
{
    return (float)acos((double)x);
}

float asinf(float x)
{
    return (float)asin((double)x);
}

#endif
