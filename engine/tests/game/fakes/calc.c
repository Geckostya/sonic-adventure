/* Ninja's transforms of points and vectors, and its vector math, for the
 * game's functional tests */
#include <math.h>

#include "play_math.h"
#include "xmtrx.h"

void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    const float *a = *host_matrix(m);
    NJS_POINT3 p = *ps;

    pd->x = a[0] * p.x + a[4] * p.y + a[8] * p.z + a[12];
    pd->y = a[1] * p.x + a[5] * p.y + a[9] * p.z + a[13];
    pd->z = a[2] * p.x + a[6] * p.y + a[10] * p.z + a[14];
}

void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd)
{
    const float *a = *host_matrix(m);
    NJS_VECTOR v = *vs;

    vd->x = a[0] * v.x + a[4] * v.y + a[8] * v.z;
    vd->y = a[1] * v.x + a[5] * v.y + a[9] * v.z;
    vd->z = a[2] * v.x + a[6] * v.y + a[10] * v.z;
}

void njAddVector(NJS_VECTOR *vd, NJS_VECTOR *vs)
{
    vd->x += vs->x;
    vd->y += vs->y;
    vd->z += vs->z;
}

void njSubVector(NJS_VECTOR *vd, NJS_VECTOR *vs)
{
    vd->x -= vs->x;
    vd->y -= vs->y;
    vd->z -= vs->z;
}

Float njInnerProduct(NJS_VECTOR *v1, NJS_VECTOR *v2)
{
    return v1->x * v2->x + v1->y * v2->y + v1->z * v2->z;
}

Float njOuterProduct(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *ov)
{
    NJS_VECTOR a = *v1;
    NJS_VECTOR b = *v2;

    ov->x = a.y * b.z - a.z * b.y;
    ov->y = a.z * b.x - a.x * b.z;
    ov->z = a.x * b.y - a.y * b.x;
    return sqrtf(ov->x * ov->x + ov->y * ov->y + ov->z * ov->z);
}

Float njScalor(NJS_VECTOR *v)
{
    return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
}

Float njScalor2(NJS_VECTOR *v)
{
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

/* v to length 1, and its old length. a zero vector stays zero */
Float njUnitVector(NJS_VECTOR *v)
{
    Float length = njScalor(v);

    if (length != 0.0F) {
        v->x /= length;
        v->y /= length;
        v->z /= length;
    }
    return length;
}

Float njDistanceP2P(NJS_POINT3 *p1, NJS_POINT3 *p2)
{
    NJS_VECTOR d = {p1->x - p2->x, p1->y - p2->y, p1->z - p2->z};

    return njScalor(&d);
}

Float njSin(Angle n)
{
    Float s, c;

    host_sincos(n, &s, &c);
    return s;
}

Float njCos(Angle n)
{
    Float s, c;

    host_sincos(n, &s, &c);
    return c;
}

Float njTan(Angle n)
{
    Float s, c;

    host_sincos(n, &s, &c);
    return s / c;
}

/* the library's takes the root of a negative's size, and negates it */
Float njSqrt(Float n)
{
    return n < 0.0F ? -sa_fsqrt(-n) : sa_fsqrt(n);
}
