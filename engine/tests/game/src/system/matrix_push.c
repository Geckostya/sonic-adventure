/* the matrix stack's push that starts the new top as a unit matrix,
 * src/system/matrix_push.c: a full stack pushes nothing, a push keeps the
 * current matrix in the old top's slot, and both XMTRX and the new top's
 * slot become the unit matrix */
#include "check.h"

#include <string.h>

#include "system/matrix_push.c"
#include "fakes/xmtrx.h"

static NJS_MATRIX stack[4];

static const NJS_MATRIX unit = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
static const NJS_MATRIX turned = {0, 1, 0, 0, -1, 0, 0, 0,
                                  0, 0, 1, 0, 5, 6, 7, 1};

TEST(push_keeps_the_current_matrix_and_starts_a_unit_one)
{
    njInitMatrix(stack, 4, 0);
    memcpy(host_xmtrx, turned, sizeof turned);
    memset(stack[1], 0x55, sizeof stack[1]);
    CHECK_INT(matrix_push_unit(), TRUE);
    CHECK_INT(_stack_size_, 2);
    CHECK_PTR(_nj_current_matrix_ptr_, &stack[1]);
    CHECK_MEM(stack[0], turned, sizeof turned);
    CHECK_MEM(stack[1], unit, sizeof unit);
    CHECK_MEM(host_xmtrx, unit, sizeof unit);
    /* a pop brings the matrix back */
    njPopMatrix(1);
    CHECK_MEM(host_xmtrx, turned, sizeof turned);
}

TEST(push_on_a_full_stack_pushes_nothing)
{
    njInitMatrix(stack, 2, 0);
    CHECK_INT(matrix_push_unit(), TRUE);
    memcpy(host_xmtrx, turned, sizeof turned);
    memset(stack[2], 0x55, sizeof stack[2]);
    CHECK_INT(matrix_push_unit(), FALSE);
    CHECK_INT(_stack_size_, 2);
    CHECK_PTR(_nj_current_matrix_ptr_, &stack[1]);
    /* XMTRX isn't touched, nor the slot past the stack */
    CHECK_MEM(host_xmtrx, turned, sizeof turned);
    CHECK_INT(((unsigned char *)stack[2])[0], 0x55);
}

TEST(push_fills_the_stack_to_its_size)
{
    int pushes = 0;

    njInitMatrix(stack, 4, 0);
    while (matrix_push_unit()) {
        pushes++;
    }
    CHECK_INT(pushes, 3);
    CHECK_INT(_stack_size_, 4);
}
