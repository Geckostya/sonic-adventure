/* modules/b_egm1/util.c: curves, headings, turns, trees and splines */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <stdlib.h>
#include <string.h>

#include "b_egm1/util.c"

#include "modules/b_chaos0/luck.h"

static int allocated, given_back;

void *heap_alloc(int size)
{
    allocated++;
    return malloc((size_t)size);
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    given_back++;
    free(mem);
}

TEST(a_curve_goes_from_its_start_to_its_end)
{
    struct curve curve = {
        {0.0F, 10.0F, -4.0F}, {10.0F, 30.0F, 0.0F}, {40.0F, 10.0F, 8.0F}};
    static const struct {
        Float time;
        NJS_POINT3 at;
    } cases[] = {{0.0F, {0.0F, 10.0F, -4.0F}},
                 {0.25F, {6.25F, 17.5F, -1.75F}},
                 {0.5F, {15.0F, 20.0F, 1.0F}},
                 {1.0F, {40.0F, 10.0F, 8.0F}}};
    int i;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 at;

        curve_point(&at, &curve, cases[i].time);
        CHECK_NEAR(at.x, cases[i].at.x, 1e-4F);
        CHECK_NEAR(at.y, cases[i].at.y, 1e-4F);
        CHECK_NEAR(at.z, cases[i].at.z, 1e-4F);
    }
}

TEST(a_vector_has_its_angles)
{
    static const struct {
        NJS_VECTOR vector;
        int rise, yaw;
    } cases[] = {{{0.0F, 0.0F, 1.0F}, 0, 0},
                 {{1.0F, 1.0F, 1.0F}, 0x2000, 0x2000},
                 {{-1.0F, -1.0F, 1.0F}, -0x2000, -0x2000},
                 {{1.0F, 1.0F, -1.0F}, 0x2000, 0x6000},
                 {{1.0F, 5.0F, 0.0F}, 0x4000, 0x4000},
                 {{-3.0F, -5.0F, 0.0F}, -0x4000, -0x4000}};
    int i;

    for (i = 0; i < 6; i++) {
        NJS_VECTOR vector = cases[i].vector;

        CHECK_NEAR(vector_rise(&vector), cases[i].rise, 1.0F);
        CHECK_NEAR(vector_rise_unsigned(&vector), cases[i].rise & 0xffff, 1.0F);
        CHECK_NEAR(vector_pitch(&vector), -cases[i].rise, 1.0F);
        CHECK_NEAR(vector_yaw(&vector), cases[i].yaw, 1.0F);
        CHECK_NEAR(vector_yaw_unsigned(&vector), cases[i].yaw & 0xffff, 1.0F);
    }
}

TEST(a_random_spin_goes_half_its_range_either_way)
{
    roll_all(0.0F);
    CHECK_INT(random_spin(0x1000), -0x800);
    roll_all(0.5F);
    CHECK_INT(random_spin(0x1000), 0);
    roll_all(0.75F);
    CHECK_INT(random_spin(0x1000), 0x400);
    CHECK_INT(random_spin(0), 0);
}

TEST(angles_come_out_of_a_matrix)
{
    NJS_MATRIX matrix;
    struct angles ang;

    memset(&matrix, 0, sizeof matrix);
    matrix[9] = 0.5F;
    matrix[8] = 1.0F;
    matrix[1] = 1.0F;
    matrix[5] = -1.0F;
    fun_0c901780(&matrix, &ang);
    CHECK_NEAR(ang.x, 5461, 1.0F);
    CHECK_NEAR(ang.y, 0x4000, 1.0F);
    CHECK_NEAR(ang.z, 0x2000, 1.0F);
    memset(&matrix, 0, sizeof matrix);
    matrix[6] = -1.0F;
    matrix[10] = -1.0F;
    matrix[2] = -0.5F;
    matrix[1] = 1.0F;
    matrix[0] = 1.0F;
    fun_0c901820(&matrix, &ang);
    CHECK_NEAR(ang.x, -0x2000, 1.0F);
    CHECK_NEAR(ang.y, -5461, 1.0F);
    CHECK_NEAR(ang.z, 0x6000, 1.0F);
}

TEST(a_matrix_turns_about_z_then_x_then_y)
{
    static const struct {
        struct angles ang;
        NJS_POINT3 from, to;
    } cases[] = {{{0, 0, 0}, {1.0F, 2.0F, 3.0F}, {1.0F, 2.0F, 3.0F}},
                 {{0x4000, 0, 0}, {0.0F, 0.0F, 1.0F}, {0.0F, -1.0F, 0.0F}},
                 {{0, 0x4000, 0}, {0.0F, 0.0F, 1.0F}, {1.0F, 0.0F, 0.0F}},
                 {{0, 0, 0x4000}, {1.0F, 0.0F, 0.0F}, {0.0F, 1.0F, 0.0F}},
                 /* y's turn takes z to x, and z's then takes x to y */
                 {{0, 0x4000, 0x4000}, {0.0F, 0.0F, 1.0F}, {0.0F, 1.0F, 0.0F}}};
    int i;

    for (i = 0; i < 5; i++) {
        NJS_MATRIX matrix;
        struct angles ang = cases[i].ang;
        NJS_POINT3 from = cases[i].from, to;

        njUnitMatrix(&matrix);
        njTranslate(&matrix, 5.0F, 6.0F, 7.0F);
        matrix_turn_zxy(&matrix, &ang);
        njCalcPoint(&matrix, &from, &to);
        CHECK_NEAR(to.x, 5.0F + cases[i].to.x, 1e-3F);
        CHECK_NEAR(to.y, 6.0F + cases[i].to.y, 1e-3F);
        CHECK_NEAR(to.z, 7.0F + cases[i].to.z, 1e-3F);
        matrix_clear_translation(&matrix);
        njCalcPoint(&matrix, &from, &to);
        CHECK_NEAR(to.x, cases[i].to.x, 1e-3F);
        CHECK_NEAR(to.y, cases[i].to.y, 1e-3F);
        CHECK_NEAR(to.z, cases[i].to.z, 1e-3F);
    }
}

TEST(a_tree_counts_its_children_and_siblings)
{
    NJS_OBJECT nodes[5];

    memset(nodes, 0, sizeof nodes);
    CHECK_INT(tree_count_nodes(&nodes[0]), 1);
    nodes[0].child = &nodes[1];
    nodes[1].sibling = &nodes[2];
    nodes[2].child = &nodes[3];
    nodes[0].sibling = &nodes[4];
    CHECK_INT(tree_count_nodes(&nodes[0]), 5);
    CHECK_INT(tree_count_nodes(&nodes[1]), 3);
}

/* ---- the splines -------------------------------------------------------- */

TEST(a_spline_goes_through_its_values)
{
    static const Float knots[] = {0.0F, 1.0F, 2.0F};
    static const Float values[] = {0.0F, 1.0F, 0.0F};
    struct spline *spline = spline_create(3);

    CHECK_INT(allocated, 6);
    CHECK_INT(spline->count, 3);
    spline_set_values(spline, knots, values);
    CHECK_INT(allocated - given_back, 6); /* its scratch is given back */
    CHECK_FLOAT(spline->param[0], 0.0F);
    CHECK_NEAR(spline->param[1], -0.5F, 1e-6F);
    CHECK_FLOAT(spline->param[2], 0.0F);
    CHECK_NEAR(spline_value(spline, 0.0F), 0.0F, 1e-5F);
    CHECK_NEAR(spline_value(spline, 0.5F), 0.6875F, 1e-5F);
    CHECK_NEAR(spline_value(spline, 1.0F), 1.0F, 1e-5F);
    CHECK_NEAR(spline_value(spline, 1.5F), 0.6875F, 1e-5F);
    CHECK_NEAR(spline_value(spline, 2.0F), 0.0F, 1e-5F);
    /* past an end, the end's piece goes on */
    CHECK_NEAR(spline_value(spline, -1.0F), -1.0F, 1e-5F);
    CHECK_NEAR(spline_value(spline, 3.0F), -1.0F, 1e-5F);
    spline_free(spline);
    CHECK_INT(allocated, given_back);
}

TEST(a_spline_is_smooth_over_uneven_knots)
{
    static const Float knots[] = {0.0F, 1.0F, 3.0F, 4.0F, 7.0F, 8.0F};
    static const Float values[] = {2.0F, -1.0F, 4.0F, 4.0F, 0.0F, 5.0F};
    struct spline *spline = spline_create(6);
    int i;

    spline_set_values(spline, knots, values);
    for (i = 0; i < 6; i++) {
        CHECK_NEAR(spline_value(spline, knots[i]), values[i], 1e-4F);
    }
    for (i = 1; i < 5; i++) {
        Float before = values[i] - spline_value(spline, knots[i] - 0.01F);
        Float after = spline_value(spline, knots[i] + 0.01F) - values[i];

        CHECK_NEAR(before, after, 0.003F);
    }
    spline_free(spline);
}

TEST(a_path_runs_by_its_length)
{
    static const Float x[] = {0.0F, 3.0F, 12.0F};
    static const Float y[] = {0.0F, 4.0F, 16.0F};
    struct spline *spline = spline_create(3);
    static const Float times[] = {0.0F, 0.1F, 0.25F, 0.6F, 1.0F};
    int i;

    spline_set_path(spline, x, y, 10.0F, 30.0F);
    CHECK_FLOAT(spline->param[0], 0.0F);
    CHECK_NEAR(spline->param[1], 0.25F, 1e-6F);
    CHECK_FLOAT(spline->param[2], 1.0F);
    for (i = 0; i < 5; i++) {
        Float at_x, at_y, at_z;

        spline_point(spline, times[i], &at_x, &at_y, &at_z);
        CHECK_NEAR(at_x, times[i] * 12.0F, 1e-4F); /* a straight line */
        CHECK_NEAR(at_y, times[i] * 16.0F, 1e-4F);
        CHECK_NEAR(at_z, 10.0F + (times[i] * 20.0F), 1e-4F);
    }
    spline_free(spline);
}
