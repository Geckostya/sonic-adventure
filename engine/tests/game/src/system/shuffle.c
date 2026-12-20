/* shuffles, src/system/shuffle.c: Fisher-Yates from the array's end, by
 * the game's 15-bit rand. the test gives rand its own sequence, so each
 * draw is known */
#include <string.h>

#include "check.h"

#include "system/shuffle.c"

/* the game's rand gives 15 bits; RAND_SCALE takes RAND_MAX from the host's
 * stdlib.h, 0x7fff on Windows and wider on Linux */
static int draws[64];
static int draw_count;
static int draw_next;
int rand(void)
{
    int value = draw_next < draw_count ? draws[draw_next] : 0;

    draw_next++;
    return value;
}

static void sequence(const int *values, int count)
{
    memcpy(draws, values, count * sizeof *values);
    draw_count = count;
    draw_next = 0;
}

/* the rand that picks pick of left records */
static int draw_for(int pick, int left)
{
    /* the least draw whose scaled product truncates to pick */
    return (int)(((double)pick * (RAND_MAX + 1.0)) / left) + 1;
}

TEST(no_records_or_one_draw_nothing)
{
    int one = 7;

    sequence(NULL, 0);
    array_shuffle(NULL, 0, 4);
    CHECK_INT(draw_next, 0);
    array_shuffle(&one, 1, sizeof one);
    CHECK_INT(draw_next, 0);
    CHECK_INT(one, 7);
}

TEST(a_negative_count_draws_nothing)
{
    int values[2] = {1, 2};

    sequence(NULL, 0);
    array_shuffle(values, -3, sizeof values[0]);
    CHECK_INT(draw_next, 0);
    CHECK_INT(values[0], 1);
    CHECK_INT(values[1], 2);
}

TEST(each_record_past_the_first_takes_one_draw)
{
    int values[5] = {0, 1, 2, 3, 4};

    sequence(NULL, 0);
    array_shuffle(values, 5, sizeof values[0]);
    CHECK_INT(draw_next, 4);
}

TEST(draws_of_zero_rotate_the_first_record_to_the_end)
{
    /* each pass swaps the first record with the last unpicked one */
    int values[4] = {10, 11, 12, 13};
    int expected[4] = {11, 12, 13, 10};

    sequence(NULL, 0);
    array_shuffle(values, 4, sizeof values[0]);
    CHECK_MEM(values, expected, sizeof values);
}

TEST(the_highest_draws_leave_the_order)
{
    /* RAND_MAX picks the last of the records left, which stays */
    int values[4] = {10, 11, 12, 13};
    int expected[4] = {10, 11, 12, 13};
    int highest[3] = {RAND_MAX, RAND_MAX, RAND_MAX};

    sequence(highest, 3);
    array_shuffle(values, 4, sizeof values[0]);
    CHECK_MEM(values, expected, sizeof values);
}

TEST(a_known_sequence_gives_a_known_order)
{
    /* picks 1 of 4, then 2 of 3, then 0 of 2 */
    Uint8 values[4] = {'a', 'b', 'c', 'd'};
    int picks[3];

    picks[0] = draw_for(1, 4);
    picks[1] = draw_for(2, 3);
    picks[2] = draw_for(0, 2);
    sequence(picks, 3);
    array_shuffle(values, 4, 1);
    /* b<->d: a d c b. c stays: a d c b. a<->d: d a c b */
    CHECK_MEM(values, "dacb", 4);
}

TEST(records_wider_than_a_byte_move_whole)
{
    struct record {
        int key;
        char name[7];
    } records[3] = {{1, "one"}, {2, "two"}, {3, "three"}};

    sequence(NULL, 0);
    array_shuffle(records, 3, sizeof records[0]);
    /* zeros: the first record goes to the end, the rest move up */
    CHECK_INT(records[0].key, 2);
    CHECK_STR(records[0].name, "two");
    CHECK_INT(records[1].key, 3);
    CHECK_STR(records[1].name, "three");
    CHECK_INT(records[2].key, 1);
    CHECK_STR(records[2].name, "one");
}

TEST(every_sequence_of_a_small_array_is_a_permutation)
{
    /* a property: whatever rand gives, each record stays exactly once.
     * every draw of a coarse grid over 15 bits, for 5 records */
    static const int grid[] = {0, 1, 0x1fff, 0x3fff, 0x4000, 0x5fff, 0x7ffe,
                               RAND_MAX};
    int a, b, c, d, i;

    for (a = 0; a < 8; a++) {
        for (b = 0; b < 8; b++) {
            for (c = 0; c < 8; c++) {
                for (d = 0; d < 8; d++) {
                    int values[5] = {0, 1, 2, 3, 4};
                    int seen = 0;
                    int picks[4];

                    picks[0] = grid[a];
                    picks[1] = grid[b];
                    picks[2] = grid[c];
                    picks[3] = grid[d];
                    sequence(picks, 4);
                    array_shuffle(values, 5, sizeof values[0]);
                    for (i = 0; i < 5; i++) {
                        CHECK(values[i] >= 0 && values[i] < 5);
                        seen |= 1 << values[i];
                    }
                    CHECK_INT(seen, 0x1f);
                }
            }
        }
    }
}

TEST(every_order_of_three_is_reachable)
{
    /* 3 records have 6 orders, and the 3 by 2 picks reach each once */
    int found = 0;
    int p, q;

    for (p = 0; p < 3; p++) {
        for (q = 0; q < 2; q++) {
            int values[3] = {0, 1, 2};
            int picks[2];

            picks[0] = draw_for(p, 3);
            picks[1] = draw_for(q, 2);
            sequence(picks, 2);
            array_shuffle(values, 3, sizeof values[0]);
            found |= 1 << (values[0] * 9 + values[1] * 3 + values[2]);
        }
    }
    /* 012 021 102 120 201 210 */
    CHECK_INT(found, (1 << 5) | (1 << 7) | (1 << 11) | (1 << 15) | (1 << 19) |
                         (1 << 21));
}

TEST(a_size_of_zero_moves_nothing_but_still_draws)
{
    int values[3] = {1, 2, 3};

    sequence(NULL, 0);
    array_shuffle(values, 3, 0);
    CHECK_INT(draw_next, 2);
    CHECK_INT(values[0], 1);
    CHECK_INT(values[2], 3);
}
