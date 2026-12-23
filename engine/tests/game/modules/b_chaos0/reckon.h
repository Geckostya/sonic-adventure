/* the angles and distances of system/math.h and util.h that bosses reckon
 * by. include it after the game's file */
#ifndef TESTS_GAME_B_CHAOS0_RECKON_H
#define TESTS_GAME_B_CHAOS0_RECKON_H

#include <math.h>
#include <ninja.h>

#include "system/math.h"
#include "system/util.h"

#undef angle_distance
Angle angle_distance(Angle from, Angle to)
{
    int turn = (Sint16)(to - from);

    return turn < 0 ? -turn : turn;
}

Angle angle_arc_tan2(Float y, Float x)
{
    return y == 0.0F && x == 0.0F
               ? (Angle)0x80000000
               : (Angle)(atan2f(y, x) * 32768.0F / 3.14159265F);
}

Float point_distance_squared_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = to->x - from->x, z = to->z - from->z;

    return (x * x) + (z * z);
}

Float point_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return njSqrt(point_distance_squared_across(from, to));
}

Float point_distance_squared(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float y = to->y - from->y;

    return point_distance_squared_across(from, to) + (y * y);
}

Float vector_unit(NJS_VECTOR *vector, NJS_VECTOR *out)
{
    Float length = njScalor(vector);
    Float scale = length == 0.0F ? HUGE_VALF : 1.0F / length;

    /* the console's gives the reciprocal, and no number out for no length */
    out->x = vector->x * scale;
    out->y = vector->y * scale;
    out->z = vector->z * scale;
    return scale;
}

#undef vector_inner_product_across
Float vector_inner_product_across(NJS_VECTOR *a, NJS_VECTOR *b)
{
    return (a->x * b->x) + (a->z * b->z);
}

Float vector_magnitude(NJS_VECTOR *vector)
{
    return njScalor(vector);
}

#undef vector_magnitude_across
Float vector_magnitude_across(NJS_VECTOR *vector)
{
    return njSqrt((vector->x * vector->x) + (vector->z * vector->z));
}

#endif
