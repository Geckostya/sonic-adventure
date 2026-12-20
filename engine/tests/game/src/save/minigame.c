/* the minigames' records, src/save/minigame.c: the boards' best scores and
 * the cart's best times, their defaults, the place a new one takes among
 * ties, and which records each character and act reads */
#include <string.h>

#include "check.h"

#include "save/minigame.c"

struct save saves[SAVE_COUNT];
int save_slot;
int score;

static int character = CHARACTER_SONIC;
int get_character(void)
{
    return character;
}

static Uint16 stage_act;
Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static struct cart_time run_time;
static struct cart_time splits[3];
static int split_reads;
struct cart_time cart_get_time(void)
{
    return run_time;
}
struct cart_time cart_get_split(Sint8 lap)
{
    split_reads++;
    return splits[lap];
}

static void scores(Sint32 *to, Sint32 a, Sint32 b, Sint32 c)
{
    to[0] = a;
    to[1] = b;
    to[2] = c;
}

#define CHECK_SCORES(s, a, b, c)                                               \
    do {                                                                       \
        CHECK_INT((s)[0], a);                                                  \
        CHECK_INT((s)[1], b);                                                  \
        CHECK_INT((s)[2], c);                                                  \
    } while (0)

static void run(int minutes, int seconds, int hundredths)
{
    run_time.sign = 1;
    run_time.minutes = (Sint8)minutes;
    run_time.seconds = (Sint8)seconds;
    run_time.hundredths = (Sint8)hundredths;
}

#define CHECK_TIME(t, m, s, h)                                                 \
    do {                                                                       \
        CHECK_INT((t).minutes, m);                                             \
        CHECK_INT((t).seconds, s);                                             \
        CHECK_INT((t).frames, h);                                              \
    } while (0)

/* ---- defaults ---- */

TEST(board_defaults_for_sonic_and_tails)
{
    int i;

    memset(saves, 0x5a, sizeof saves);
    board_reset_icecap_scores(&saves[0]);
    board_reset_sunaboard_scores(&saves[0]);
    for (i = 0; i < BOARD_PLAYERS; i++) {
        CHECK_SCORES(saves[0].icecap_scores[i].score, 9000, 6000, 3000);
        CHECK_SCORES(saves[0].sunaboard_scores[i].score, 10000, 6000, 3000);
    }
    /* nothing past the two players */
    CHECK_INT((Uint32)saves[0].mole_scores.score[0], 0x5a5a5a5a);
}

TEST(cart_defaults_for_each_character)
{
    int i;

    cart_reset_times(&saves[1]);
    for (i = 0; i < SAVE_CHARACTERS; i++) {
        CHECK_TIME(saves[1].cart_times[i].time[0], 10, 0, 0);
        CHECK_TIME(saves[1].cart_times[i].time[1], 15, 0, 0);
        CHECK_TIME(saves[1].cart_times[i].time[2], 20, 0, 0);
        /* the default best's splits */
        CHECK_TIME(saves[1].cart_times[i].time[3], 4, 0, 0);
        CHECK_TIME(saves[1].cart_times[i].time[4], 7, 0, 0);
    }
    CHECK_INT(saves[0].cart_times[0].time[0].minutes, 0);
}

TEST(the_later_acts_start_at_the_defaults_in_memory)
{
    int act, c;

    for (act = 0; act < CART_ACTS - 1; act++) {
        for (c = 0; c < SAVE_CHARACTERS; c++) {
            CHECK_TIME(cart_act_times[act][c].time[0], 10, 0, 0);
            CHECK_TIME(cart_act_times[act][c].time[4], 7, 0, 0);
        }
    }
}

/* ---- the boards ---- */

TEST(icecap_places_a_score_by_its_rank)
{
    Sint32 *best = saves[0].icecap_scores[0].score;

    scores(best, 900, 600, 300);
    score = 1000;
    CHECK_INT(board_record_icecap_score(), 0);
    CHECK_SCORES(best, 1000, 900, 600);
    score = 700;
    CHECK_INT(board_record_icecap_score(), 2);
    CHECK_SCORES(best, 1000, 900, 700);
    score = 699;
    CHECK_INT(board_record_icecap_score(), SAVE_BEST);
    CHECK_SCORES(best, 1000, 900, 700);
}

TEST(icecap_puts_a_tie_ahead)
{
    Sint32 *best = saves[0].icecap_scores[0].score;

    scores(best, 900, 600, 300);
    score = 600;
    CHECK_INT(board_record_icecap_score(), 1);
    CHECK_SCORES(best, 900, 600, 600);
    score = 300;
    scores(best, 900, 600, 300);
    CHECK_INT(board_record_icecap_score(), 2);
    CHECK_SCORES(best, 900, 600, 300);
}

TEST(sunaboard_puts_a_tie_after)
{
    Sint32 *best = saves[0].sunaboard_scores[0].score;

    scores(best, 900, 600, 300);
    score = 600;
    CHECK_INT(board_record_sunaboard_score(), 2);
    CHECK_SCORES(best, 900, 600, 600);
    /* a tie with the third has no place */
    scores(best, 900, 600, 300);
    score = 300;
    CHECK_INT(board_record_sunaboard_score(), SAVE_BEST);
    CHECK_SCORES(best, 900, 600, 300);
    score = 901;
    CHECK_INT(board_record_sunaboard_score(), 0);
    CHECK_SCORES(best, 901, 900, 600);
}

TEST(tails_has_board_scores_of_his_own_in_the_slot_played)
{
    save_slot = 2;
    character = CHARACTER_TAILS;
    scores(saves[2].icecap_scores[1].score, 3, 2, 1);
    scores(saves[2].icecap_scores[0].score, 30, 20, 10);
    score = 5;
    CHECK_INT(board_record_icecap_score(), 0);
    CHECK_SCORES(saves[2].icecap_scores[1].score, 5, 3, 2);
    CHECK_SCORES(saves[2].icecap_scores[0].score, 30, 20, 10);
    CHECK_INT(saves[0].icecap_scores[1].score[0], 0);
}

TEST(other_characters_keep_no_board_scores)
{
    static const int others[] = {CHARACTER_KNUCKLES, CHARACTER_AMY,
                                 CHARACTER_E102,     CHARACTER_BIG,
                                 CHARACTER_EGGMAN,   CHARACTER_TIKAL,
                                 -1,                 99};
    struct save before;
    int i;

    score = 0x7fffffff;
    before = saves[0];
    for (i = 0; i < 8; i++) {
        character = others[i];
        CHECK_INT(board_record_icecap_score(), SAVE_BEST);
        CHECK_INT(board_record_sunaboard_score(), SAVE_BEST);
    }
    CHECK_MEM(&saves[0], &before, sizeof before);
}

TEST(negative_and_extreme_scores)
{
    Sint32 *best = saves[0].icecap_scores[0].score;

    scores(best, 0, 0, 0);
    score = -1;
    CHECK_INT(board_record_icecap_score(), SAVE_BEST);
    score = 0;
    CHECK_INT(board_record_icecap_score(), 0);
    scores(best, -5, -10, -2147483647 - 1);
    score = -2147483647 - 1;
    CHECK_INT(board_record_icecap_score(), 2);
    score = 2147483647;
    CHECK_INT(board_record_icecap_score(), 0);
    CHECK_SCORES(best, 2147483647, -5, -10);
}

/* ---- the cart ---- */

TEST(cart_places_a_time_and_keeps_a_bests_splits)
{
    struct save_cart_times *times = &saves[0].cart_times[0];

    cart_reset_times(&saves[0]);
    splits[0].minutes = 1;
    splits[0].seconds = 2;
    splits[0].hundredths = 3;
    splits[1].minutes = 4;
    splits[1].seconds = 5;
    splits[1].hundredths = 6;
    run(9, 59, 99);
    CHECK_INT(cart_record_time(), 0);
    CHECK_TIME(times->time[0], 9, 59, 99);
    CHECK_TIME(times->time[1], 10, 0, 0);
    CHECK_TIME(times->time[2], 15, 0, 0);
    CHECK_TIME(times->time[3], 1, 2, 3);
    CHECK_TIME(times->time[4], 4, 5, 6);
    CHECK_INT(split_reads, 2);
}

TEST(cart_second_and_third_places_keep_the_splits)
{
    struct save_cart_times *times = &saves[0].cart_times[0];

    cart_reset_times(&saves[0]);
    run(12, 0, 0);
    CHECK_INT(cart_record_time(), 1);
    CHECK_TIME(times->time[1], 12, 0, 0);
    CHECK_TIME(times->time[2], 15, 0, 0);
    /* 10, 12, 15 now: 14'59"99 takes the third */
    run(14, 59, 99);
    CHECK_INT(cart_record_time(), 2);
    CHECK_TIME(times->time[2], 14, 59, 99);
    CHECK_TIME(times->time[3], 4, 0, 0);
    CHECK_INT(split_reads, 0);
}

TEST(cart_puts_a_tie_ahead_and_a_slower_run_nowhere)
{
    struct save_cart_times *times = &saves[0].cart_times[0];

    cart_reset_times(&saves[0]);
    run(15, 0, 0);
    CHECK_INT(cart_record_time(), 1);
    CHECK_TIME(times->time[2], 15, 0, 0);
    run(15, 0, 1);
    CHECK_INT(cart_record_time(), SAVE_BEST);
    run(20, 0, 0);
    CHECK_INT(cart_record_time(), SAVE_BEST);
}

TEST(cart_compares_minutes_seconds_and_hundredths_as_one_count)
{
    struct save_cart_times *times = &saves[0].cart_times[0];

    cart_reset_times(&saves[0]);
    times->time[0].minutes = 1;
    times->time[0].seconds = 0;
    times->time[0].frames = 0;
    /* 0'59"99 is below 1'00"00 */
    run(0, 59, 99);
    CHECK_INT(cart_record_time(), 0);
    /* a time of seconds past 59 counts as its hundredths say */
    times->time[0].minutes = 1;
    times->time[0].seconds = 1;
    times->time[0].frames = 0;
    run(0, 61, 0);
    CHECK_INT(cart_record_time(), 0);
}

TEST(each_character_has_cart_times_and_others_take_sonics)
{
    static const struct {
        int character, record;
    } records[] = {
        {CHARACTER_SONIC, 0}, {CHARACTER_TAILS, 1}, {CHARACTER_KNUCKLES, 2},
        {CHARACTER_AMY, 3},   {CHARACTER_E102, 4},  {CHARACTER_BIG, 5},
        {CHARACTER_EGGMAN, 0}, {CHARACTER_TIKAL, 0}, {42, 0},
    };
    int i, j;

    for (i = 0; i < 9; i++) {
        cart_reset_times(&saves[0]);
        character = records[i].character;
        run(1, 0, 0);
        CHECK_INT(cart_record_time(), 0);
        for (j = 0; j < SAVE_CHARACTERS; j++) {
            CHECK_INT(saves[0].cart_times[j].time[0].minutes,
                      j == records[i].record ? 1 : 10);
        }
    }
}

TEST(the_later_acts_keep_their_times_in_memory)
{
    int act;

    for (act = 1; act < CART_ACTS; act++) {
        cart_reset_times(&saves[0]);
        stage_act = (Uint16)(STAGE_ACT(STAGE_CART, 0) + act);
        run(2, 0, act);
        CHECK_INT(cart_record_time(), 0);
        CHECK_TIME(cart_act_times[act - 1][0].time[0], 2, 0, act);
        CHECK_TIME(saves[0].cart_times[0].time[0], 10, 0, 0);
    }
}

TEST(an_act_past_the_last_reads_the_saves)
{
    stage_act = 6;
    cart_reset_times(&saves[0]);
    run(1, 1, 1);
    cart_record_time();
    CHECK_TIME(saves[0].cart_times[0].time[0], 1, 1, 1);
    /* the act's byte alone counts: 0x106 is act 6, 0x101 act 1 */
    stage_act = 0x106;
    cart_reset_times(&saves[0]);
    cart_record_time();
    CHECK_TIME(saves[0].cart_times[0].time[0], 1, 1, 1);
    stage_act = 0x101;
    run(0, 1, 1);
    cart_record_time();
    CHECK_TIME(cart_act_times[0][0].time[0], 0, 1, 1);
    /* 0xff is past the last too */
    stage_act = 0xff;
    cart_reset_times(&saves[0]);
    cart_record_time();
    CHECK_TIME(saves[0].cart_times[0].time[0], 0, 1, 1);
}

TEST(copy_times_gives_the_act_and_characters_times)
{
    struct save_cart_times out;

    memset(&out, 0, sizeof out);
    cart_reset_times(&saves[1]);
    save_slot = 1;
    character = CHARACTER_AMY;
    saves[1].cart_times[3].time[2].seconds = 17;
    cart_copy_times(&out);
    CHECK_TIME(out.time[0], 10, 0, 0);
    CHECK_TIME(out.time[2], 20, 17, 0);
    stage_act = 3;
    cart_copy_times(&out);
    CHECK_TIME(out.time[2], 20, 0, 0);
    cart_copy_times(NULL);
}
