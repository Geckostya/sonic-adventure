/* Ninja's moves, turns and scales of a matrix for the game's functional
 * tests. each acts on a point ahead of what the matrix held */
#include <string.h>

#include "play_math.h"
#include "xmtrx.h"

void host_sincos(Angle ang, Float *sine, Float *cosine)
{
    float out[2];

    sa_fsca((uint32_t)ang, out);
    *sine = out[0];
    *cosine = out[1];
}

void host_multiply(NJS_MATRIX *m, const NJS_MATRIX *by)
{
    NJS_MATRIX product;
    int row, column, k;

    /* in column terms, m[4 * column + row] */
    for (column = 0; column < 4; column++) {
        for (row = 0; row < 4; row++) {
            float sum = 0.0F;

            for (k = 0; k < 4; k++) {
                sum += (*m)[4 * k + row] * (*by)[4 * column + k];
            }
            product[4 * column + row] = sum;
        }
    }
    memcpy(*m, product, sizeof product);
}

void njMultiMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    host_multiply(host_matrix(md), (const NJS_MATRIX *)ms);
}

void njTranslate(NJS_MATRIX *m, Float x, Float y, Float z)
{
    NJS_MATRIX move;

    host_identity(&move);
    move[12] = x;
    move[13] = y;
    move[14] = z;
    host_multiply(host_matrix(m), (const NJS_MATRIX *)&move);
}

void njTranslateV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    njTranslate(m, v->x, v->y, v->z);
}

static void turn(NJS_MATRIX *m, int axis, Angle ang)
{
    NJS_MATRIX by;
    Float s, c;
    int a = axis == 0 ? 1 : 0;
    int b = axis == 2 ? 1 : 2;

    host_identity(&by);
    host_sincos(ang, &s, &c);
    /* the right-handed turns SH4ZAM's shz_vec3_rotate_* give: about x, y
     * turns toward z; about z, x toward y */
    if (axis == 1) {
        /* about y: x' = x cos + z sin, z' = z cos - x sin */
        by[0] = c;
        by[2] = -s;
        by[8] = s;
        by[10] = c;
    } else {
        by[4 * a + a] = c;
        by[4 * a + b] = s;
        by[4 * b + a] = -s;
        by[4 * b + b] = c;
    }
    host_multiply(host_matrix(m), (const NJS_MATRIX *)&by);
}

void njRotateX(NJS_MATRIX *m, Angle ang)
{
    turn(m, 0, ang);
}

void njRotateY(NJS_MATRIX *m, Angle ang)
{
    turn(m, 1, ang);
}

void njRotateZ(NJS_MATRIX *m, Angle ang)
{
    turn(m, 2, ang);
}

/* a point turns about x, then y, then z. each turn here acts on a point ahead
 * of those before it, so the calls run the other way round, as the SDK's and
 * the port's do */
void njRotateXYZ(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    njRotateZ(m, angz);
    njRotateY(m, angy);
    njRotateX(m, angx);
}

/* a point turns about z, then x, then y */
void njRotateZXY(NJS_MATRIX *m, Angle angx, Angle angy, Angle angz)
{
    njRotateY(m, angy);
    njRotateX(m, angx);
    njRotateZ(m, angz);
}

void njScale(NJS_MATRIX *m, Float sx, Float sy, Float sz)
{
    NJS_MATRIX by;

    host_identity(&by);
    by[0] = sx;
    by[5] = sy;
    by[10] = sz;
    host_multiply(host_matrix(m), (const NJS_MATRIX *)&by);
}

void njScaleV(NJS_MATRIX *m, NJS_VECTOR *v)
{
    njScale(m, v->x, v->y, v->z);
}
