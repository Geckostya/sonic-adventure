/* a value inside a range, snapped to one of its ends, src/system/range.c.
 * the threshold is half the range's width, not its midpoint, so a range
 * that doesn't start at 0 snaps nearly every value inside it to hi. the
 * cases pin that as the game ships it */
#include "check.h"

#include "system/range.c"

static const struct {
    int x, lo, hi, snapped;
} snaps[] = {
    /* outside the range: unchanged, either side, by one and by far */
    {-1, 0, 10, -1},
    {11, 0, 10, 11},
    {-2147483647 - 1, 0, 10, -2147483647 - 1},
    {2147483647, 0, 10, 2147483647},
    /* the ends themselves are inside */
    {0, 0, 10, 0},
    {10, 0, 10, 10},
    /* half of 10 is 5: below it to lo, at it and above to hi */
    {4, 0, 10, 0},
    {5, 0, 10, 10},
    {6, 0, 10, 10},
    /* an odd width: (11 - 0) >> 1 is 5 */
    {4, 0, 11, 0},
    {5, 0, 11, 11},
    /* a range from 100 to 110: half its width is 5, and every value
     * inside is at least 100, so all snap to hi, lo itself too */
    {100, 100, 110, 110},
    {104, 100, 110, 110},
    {110, 100, 110, 110},
    /* a negative range: half of -10 to -2's width is 4, and each value
     * inside is below it, so all snap to lo, hi itself too */
    {-10, -10, -2, -10},
    {-2, -10, -2, -10},
    /* across 0: half of -4 to 6's width is 5 */
    {-4, -4, 6, -4},
    {4, -4, 6, -4},
    {5, -4, 6, 6},
    /* an empty range, lo == hi: the one value inside snaps to it */
    {3, 3, 3, 3},
    {0, 0, 0, 0},
    /* a width of 1: half is 0 */
    {0, 0, 1, 1},
    {1, 0, 1, 1},
    /* an inverted range, lo above hi, holds nothing: every x is outside */
    {5, 10, 0, 5},
    {10, 10, 0, 10},
    {0, 10, 0, 0},
    /* the shift is arithmetic: half of -8 to -1's width, 7 >> 1, is 3 */
    {-8, -8, -1, -8},
    {-1, -8, -1, -8},
};

TEST(int_snaps_each_case)
{
    int i;

    for (i = 0; i < (int)(sizeof snaps / sizeof snaps[0]); i++) {
        if (range_snap(snaps[i].x, snaps[i].lo, snaps[i].hi) !=
            snaps[i].snapped) {
            game_test_fail(__FILE__, __LINE__,
                           "range_snap(%d, %d, %d) is %d, expected %d",
                           snaps[i].x, snaps[i].lo, snaps[i].hi,
                           range_snap(snaps[i].x, snaps[i].lo, snaps[i].hi),
                           snaps[i].snapped);
        }
    }
}

TEST(int_snap_returns_an_end_or_x_for_every_x_of_a_window)
{
    /* a property over a window of x: the answer is x, lo or hi, and it is
     * x only outside the range */
    static const int ranges[][2] = {{0, 16}, {-7, 9}, {20, 30}, {-30, -20},
                                     {5, 5}, {9, 2}};
    int r, x, snapped;

    for (r = 0; r < 6; r++) {
        int lo = ranges[r][0];
        int hi = ranges[r][1];

        for (x = -40; x <= 40; x++) {
            snapped = range_snap(x, lo, hi);
            if (x < lo || x > hi) {
                CHECK_INT(snapped, x);
            } else {
                CHECK(snapped == lo || snapped == hi);
                CHECK_INT(snapped, x < ((hi - lo) >> 1) ? lo : hi);
            }
        }
    }
}

TEST(float_outside_is_unchanged)
{
    CHECK_FLOAT(range_snap_float(-0.5F, 0.0F, 1.0F), -0.5F);
    CHECK_FLOAT(range_snap_float(1.5F, 0.0F, 1.0F), 1.5F);
    /* the least float past an end */
    CHECK_FLOAT(range_snap_float(float_of_bits(0x3f800001), 0.0F, 1.0F),
                float_of_bits(0x3f800001));
    CHECK_FLOAT(range_snap_float(-1e-45F, 0.0F, 1.0F), -1e-45F);
}

TEST(float_snaps_at_half_the_width)
{
    CHECK_FLOAT(range_snap_float(0.0F, 0.0F, 1.0F), 0.0F);
    CHECK_FLOAT(range_snap_float(0.49999997F, 0.0F, 1.0F), 0.0F);
    CHECK_FLOAT(range_snap_float(0.5F, 0.0F, 1.0F), 1.0F);
    CHECK_FLOAT(range_snap_float(1.0F, 0.0F, 1.0F), 1.0F);
    /* the width's half, not the midpoint: 2 to 4 snaps all to hi */
    CHECK_FLOAT(range_snap_float(2.0F, 2.0F, 4.0F), 4.0F);
    /* and -4 to -2 all to lo */
    CHECK_FLOAT(range_snap_float(-2.0F, -4.0F, -2.0F), -4.0F);
}

TEST(float_empty_and_inverted_ranges)
{
    CHECK_FLOAT(range_snap_float(3.0F, 3.0F, 3.0F), 3.0F);
    /* lo above hi: nothing is inside */
    CHECK_FLOAT(range_snap_float(5.0F, 10.0F, 0.0F), 5.0F);
}

TEST(float_negative_zero_is_inside_a_range_from_zero)
{
    /* -0.0 compares equal to 0.0, so it lies inside, and 0.0 is below half
     * the width: it snaps to lo, +0.0 */
    CHECK_FLOAT(range_snap_float(-0.0F, 0.0F, 1.0F), 0.0F);
}

TEST(float_nan_fails_both_tests_and_snaps_to_hi)
{
    /* a NaN is neither below lo nor above hi, nor below half: it snaps to
     * hi. a NaN end makes half a NaN too */
    float nan = float_of_bits(0x7fc00000);

    CHECK_FLOAT(range_snap_float(nan, 0.0F, 1.0F), 1.0F);
    CHECK_FLOAT(range_snap_float(0.25F, nan, 1.0F), 1.0F);
    CHECK_FLOAT(range_snap_float(0.25F, 0.0F, nan), nan);
}

TEST(float_infinite_ends)
{
    float infinity = float_of_bits(0x7f800000);

    /* 0 to infinity: half is infinite, so every finite x snaps to lo */
    CHECK_FLOAT(range_snap_float(1e30F, 0.0F, infinity), 0.0F);
    CHECK_FLOAT(range_snap_float(infinity, 0.0F, infinity), infinity);
}
