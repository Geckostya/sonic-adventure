/* where the current matrix puts things. include it after the game's file. a
 * test whose tasks keep records from heap_alloc defines CHILD_HEAP_ALLOC
 * before children.h */
#ifndef TESTS_GAME_B_CHAOS0_PLACED_H
#define TESTS_GAME_B_CHAOS0_PLACED_H

#include <ninja.h>

__attribute__((unused)) static NJS_POINT3 placed(Float x, Float y, Float z)
{
    NJS_POINT3 from, to;

    from.x = x;
    from.y = y;
    from.z = z;
    njCalcPoint(NULL, &from, &to);
    return to;
}

#define CHECK_AT(p, px, py, pz)                                                \
    do {                                                                       \
        CHECK_NEAR((p).x, px, 2e-2F);                                          \
        CHECK_NEAR((p).y, py, 2e-2F);                                          \
        CHECK_NEAR((p).z, pz, 2e-2F);                                          \
    } while (0)

#endif
