/* the fakes' current matrix, XMTRX. a point (x, y, z) goes to
 * x * m[0] + y * m[4] + z * m[8] + m[12], and likewise for y and z, as
 * FTRV takes a matrix loaded from memory. a turn or a move of the current
 * matrix acts on a point ahead of what the matrix held, as Ninja's do */
#ifndef ENGINE_TESTS_GAME_FAKES_XMTRX_H
#define ENGINE_TESTS_GAME_FAKES_XMTRX_H
#include <ninja.h>

extern NJS_MATRIX host_xmtrx;
/* Ninja's stack: its depth, its room and its base */
extern Sint32 _stack_size_;
extern Sint32 _max_stack_size_;
extern NJS_MATRIX *_nj_base_matrix_ptr_;
/* m, or XMTRX where m is null */
NJS_MATRIX *host_matrix(NJS_MATRIX *m);
/* m = m * by, where by acts on a point first */
void host_multiply(NJS_MATRIX *m, const NJS_MATRIX *by);
void host_identity(NJS_MATRIX *m);
/* FSCA's sine and cosine of an angle, as play math gives them */
void host_sincos(Angle ang, Float *sine, Float *cosine);

#endif
