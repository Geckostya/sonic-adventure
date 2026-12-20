/* the fakes' own test: Ninja's matrix stack and transforms as
 * engine/tests/game/fakes gives them to the game's tests. a quarter turn is
 * 0x4000 */
#include "check.h"
#include "fakes/xmtrx.h"

static NJS_MATRIX stack[4];

static void point(NJS_MATRIX *m, Float x, Float y, Float z, NJS_POINT3 *out)
{
    NJS_POINT3 p = {x, y, z};

    njCalcPoint(m, &p, out);
}

#define CHECK_POINT(p, ex, ey, ez)                                             \
    do {                                                                       \
        CHECK_NEAR((p).x, ex, 1e-5);                                           \
        CHECK_NEAR((p).y, ey, 1e-5);                                           \
        CHECK_NEAR((p).z, ez, 1e-5);                                           \
    } while (0)

TEST(init_holds_one_unit_matrix)
{
    NJS_POINT3 p;

    njInitMatrix(stack, 4, 0);
    CHECK_INT(_stack_size_, 1);
    CHECK_INT(_max_stack_size_, 4);
    CHECK_PTR(_nj_current_matrix_ptr_, stack);
    point(NULL, 1, 2, 3, &p);
    CHECK_POINT(p, 1, 2, 3);
}

TEST(quarter_turns_are_right_handed)
{
    NJS_POINT3 p;

    njInitMatrix(stack, 4, 0);
    njRotateX(NULL, 0x4000);
    point(NULL, 0, 1, 0, &p);
    CHECK_POINT(p, 0, 0, 1);
    njUnitMatrix(NULL);
    njRotateY(NULL, 0x4000);
    point(NULL, 0, 0, 1, &p);
    CHECK_POINT(p, 1, 0, 0);
    njUnitMatrix(NULL);
    njRotateZ(NULL, 0x4000);
    point(NULL, 1, 0, 0, &p);
    CHECK_POINT(p, 0, 1, 0);
}

TEST(the_last_transform_acts_first)
{
    NJS_POINT3 p;

    njInitMatrix(stack, 4, 0);
    njTranslate(NULL, 10, 0, 0);
    njRotateY(NULL, 0x4000);
    /* turned first, to (1, 0, 0)... then moved */
    point(NULL, 0, 0, 1, &p);
    CHECK_POINT(p, 11, 0, 0);
    /* a vector is turned but not moved: (11, 0, 0) turns to (0, 0, -11) */
    njCalcVector(NULL, &p, &p);
    CHECK_POINT(p, 0, 0, -11);
}

TEST(push_and_pop_keep_the_matrix_below)
{
    NJS_POINT3 p;

    njInitMatrix(stack, 3, 0);
    njTranslate(NULL, 1, 2, 3);
    CHECK(njPushMatrix(NULL));
    CHECK_INT(_stack_size_, 2);
    CHECK_PTR(_nj_current_matrix_ptr_, &stack[1]);
    njTranslate(NULL, 1, 1, 1);
    point(NULL, 0, 0, 0, &p);
    CHECK_POINT(p, 2, 3, 4);
    CHECK(njPopMatrix(1));
    point(NULL, 0, 0, 0, &p);
    CHECK_POINT(p, 1, 2, 3);
    /* the depth itself can't be popped */
    CHECK(!njPopMatrix(1));
    CHECK(!njPopMatrix(0xffffffff));
}

TEST(push_refuses_a_full_stack)
{
    njInitMatrix(stack, 2, 0);
    CHECK(njPushMatrix(NULL));
    CHECK(!njPushMatrix(NULL));
    CHECK_INT(_stack_size_, 2);
}

TEST(push_of_a_matrix_makes_it_current)
{
    NJS_MATRIX m;
    NJS_POINT3 p;

    njInitMatrix(stack, 4, 0);
    host_identity(&m);
    njScale(&m, 2, 3, 4);
    CHECK(njPushMatrix(&m));
    point(NULL, 1, 1, 1, &p);
    CHECK_POINT(p, 2, 3, 4);
}

TEST(vector_math)
{
    NJS_VECTOR a = {3, 0, 4};
    NJS_VECTOR b = {0, 1, 0};
    NJS_VECTOR c;

    CHECK_NEAR(njScalor(&a), 5, 1e-6);
    CHECK_NEAR(njScalor2(&a), 25, 1e-6);
    CHECK_NEAR(njInnerProduct(&a, &b), 0, 0);
    njOuterProduct(&b, &a, &c);
    CHECK_POINT(c, 4, 0, -3);
    CHECK_NEAR(njUnitVector(&a), 5, 1e-6);
    CHECK_POINT(a, 0.6, 0, 0.8);
    CHECK_NEAR(njSin(0x4000), 1, 1e-6);
    CHECK_NEAR(njCos(0x8000), -1, 1e-6);
}
