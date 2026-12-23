/* njInvertMatrix, which the link lacks: of a turn, a scale and a move */
#ifndef TESTS_GAME_B_CHAOS0_INVERT_H
#define TESTS_GAME_B_CHAOS0_INVERT_H

#include <ninja.h>
#include <string.h>

Bool njInvertMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX given;
    Float a[16], b[16];
    Float determinant = 0.0F;
    int i, j;

    njGetMatrix(&given);
    memcpy(a, m == NULL ? &given : m, sizeof a);
    memset(b, 0, sizeof b);
    for (i = 0; i < 3; i++) {
        int next = (i + 1) % 3, last = (i + 2) % 3;

        for (j = 0; j < 3; j++) {
            int right = (j + 1) % 3, far = (j + 2) % 3;

            b[(j * 4) + i] = (a[(next * 4) + right] * a[(last * 4) + far]) -
                             (a[(next * 4) + far] * a[(last * 4) + right]);
        }
    }
    for (j = 0; j < 3; j++) {
        determinant += a[j] * b[j * 4];
    }
    if (determinant == 0.0F) {
        return FALSE;
    }
    for (i = 0; i < 11; i++) {
        b[i] /= determinant;
    }
    for (j = 0; j < 3; j++) {
        b[12 + j] = -((a[12] * b[j]) + (a[13] * b[4 + j]) + (a[14] * b[8 + j]));
    }
    b[15] = 1.0F;
    if (m == NULL) {
        memcpy(&given, b, sizeof b);
        njSetMatrix(NULL, &given);
    } else {
        memcpy(m, b, sizeof b);
    }
    return TRUE;
}

#endif
