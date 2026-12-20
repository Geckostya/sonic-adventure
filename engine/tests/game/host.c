/* what every functional test's game reads of the host: SHC's FSCA and FSRRA
 * intrinsics, as play math gives them, as engine/native/shim.c gives them
 * to the native slice */
#include <stdint.h>

#include "play_math.h"

void _builtin_fsca(int32_t angle, float *sine, float *cosine)
{
    float out[2];

    sa_fsca((uint32_t)angle, out);
    *sine = out[0];
    *cosine = out[1];
}

float _builtin_fsrra(float n)
{
    return sa_fsrra(n);
}

/* Ninja's unit matrix, which njGlobal.c's assembly holds */
const float _unit_matrix_[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                                 0, 0, 1, 0, 0, 0, 0, 1};
