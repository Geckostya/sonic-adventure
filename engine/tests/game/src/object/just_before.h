#ifndef TESTS_GAME_OBJECT_JUST_BEFORE_H
#define TESTS_GAME_OBJECT_JUST_BEFORE_H

#include <math.h>

#include "check.h"

/* the value that a step of plus takes to just sum */
__attribute__((unused)) static Float just_before(Float sum, Float plus)
{
    volatile Float value = sum - plus, after;
    int i;

    value = nextafterf(nextafterf(value, -1.0e9F), -1.0e9F);
    for (i = 0; i < 5; i++) {
        after = value + plus;
        if (after == sum) {
            return value;
        }
        value = nextafterf(value, 1.0e9F);
    }
    CHECK(FALSE);
    return 0.0F;
}

#endif
