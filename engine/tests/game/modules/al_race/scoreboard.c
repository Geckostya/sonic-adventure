/* modules/al_race/scoreboard.c: the Chao race's clock, places and records */
#include "check.h"

#include <ninja.h>
#include <sg_xpt.h>

/* the image's names come as zeros here, so the test writes its own */
#define const
#include "al_race/scoreboard.c"
#undef const

static struct racer racers[RACE_LANES];
static struct race_standings places;
static struct race_records kept;
static int home; /* a bit for each lane at its goal */

int racer_at_goal(struct racer *racer)
{
    return home >> (racer - racers) & 1;
}

static struct race_time at(int minutes, int seconds, int steps)
{
    struct race_time time;

    race_time_set(&time, minutes, seconds, steps);
    return time;
}

static int drawn[256], drawn_count;

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    drawn[drawn_count++] = n;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
}

void njColorBlendingMode(Int target, Int mode)
{
}

static Uint8 letters[64];
static int letter_count;
static Float letter_x[64];

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    letters[letter_count] =
        32 + (p->tex[0].tex.v / 16 * 16) + (p->tex[0].tex.u / 16);
    letter_x[letter_count++] = p->p[0].x;
}

TEST(a_clock_counts_sixtieths)
{
    struct race_clock clock;
    int steps;

    race_clock_clear(&clock);
    for (steps = 1; steps <= 3 * 3600; steps++) {
        race_clock_step(&clock);
        CHECK_INT(clock.time.steps, steps % 60);
        CHECK_INT(clock.time.seconds, steps / 60 % 60);
        CHECK_INT(clock.time.minutes, steps / 3600);
    }
}

/* a known @bug: the minutes stop at 100, and the rest runs on */
TEST(a_clock_stops_its_minutes_at_a_hundred)
{
    struct race_time time = at(99, 59, 59);

    race_time_step(&time);
    CHECK_INT(time.minutes, 100);
    time = at(100, 59, 59);
    race_time_step(&time);
    CHECK_INT(time.minutes, 100);
    CHECK_INT(time.seconds, 0);
    race_time_draw(&time, &clock_style);
    CHECK_INT(drawn[0], DIGIT_SEPARATOR); /* the tens of 100 */
}

TEST(every_time_shows_its_digits)
{
    char digits[6];
    int value;

    for (value = 0; value < 100; value++) {
        struct race_time time = at(value, value % 60, value % 60);
        int hundredths = value % 60 * 100 / 60;

        race_time_digits(&time, digits);
        CHECK_INT((digits[0] * 10) + digits[1], value);
        CHECK_INT((digits[2] * 10) + digits[3], value % 60);
        CHECK_INT((digits[4] * 10) + digits[5], hundredths);
        CHECK(digits[1] >= 0 && digits[1] < 10 && digits[3] >= 0 &&
              digits[3] < 10 && digits[5] >= 0 && digits[5] < 10);
    }
}

TEST(a_time_draws_with_two_separators)
{
    static int expected[] = {1, 2, 10, 3, 4, 10, 5, 0};
    struct race_time time = at(12, 34, 30);

    race_time_draw(&time, &clock_style);
    CHECK_INT(drawn_count, 8);
    CHECK_MEM(drawn, expected, sizeof expected);
    frame_step = 1;
    race_time_draw(&time, &clock_style);
    CHECK_INT(drawn_count, 8);
}

TEST(times_compare_by_minutes_then_seconds_then_steps)
{
    struct race_time a = at(1, 0, 0), b = at(0, 59, 59), c = at(1, 0, 1);

    CHECK_INT(race_time_compare(&a, &b), 1);
    CHECK_INT(race_time_compare(&b, &a), 0);
    CHECK_INT(race_time_compare(&c, &a), 1);
    CHECK_INT(race_time_compare(&a, &a), -1);
    CHECK_INT(race_time_swap(&a, &b), 1);
    CHECK_INT(a.seconds, 59);
    CHECK_INT(b.minutes, 1);
    race_time_copy(&a, &c);
    CHECK_INT(race_time_compare(&a, &c), -1);
    race_time_copy_to(&b, &a);
    CHECK_INT(race_time_compare(&a, &b), -1);
}

static void fill_names(void)
{
    int i;

    for (i = 0; i < RIVAL_NAMES; i++) {
        child_rival_names[i][0] = 'c';
        child_rival_names[i][1] = '0' + i;
        adult_rival_names[i][0] = 'a';
        silver_rival_names[i][0] = 's';
        gold_rival_names[i][0] = 'g';
        adult_rival_names[i][1] = silver_rival_names[i][1] = '0' + i;
        gold_rival_names[i][1] = '0' + i;
    }
}

TEST(a_rival_takes_one_of_eight_names)
{
    Uint8 name[CHAO_NAME_SIZE];

    fill_names();
    memset(name, 'x', sizeof name);
    race_rival_name_by_type(name, CHAO_CHILD, 7);
    CHECK_STR((char *)name, "c7");
    race_rival_name_by_type(name, CHAO_CHAOS, 8);
    CHECK_STR((char *)name, "a0");
    race_rival_name_by_type(name, CHAO_STANDARD, 8 * 100 + 3);
    CHECK_STR((char *)name, "a3");
    race_rival_name_by_egg(name, 0, 1);
    CHECK_STR((char *)name, "s1");
    race_rival_name_by_egg(name, 1, 10);
    CHECK_STR((char *)name, "g2");
}

static void reset(void)
{
    int place;

    for (place = 0; place < RACE_BEST; place++) {
        default_names[place][0] = 'A' + place;
    }
    race_records_reset_unmarked(&kept);
}

TEST(records_without_the_mark_start_again)
{
    int kind, place;

    memset(&kept, 0x55, sizeof kept);
    reset();
    CHECK_INT(kept.flags, 0);
    for (kind = 0; kind < CHAO_RACES; kind++) {
        for (place = 0; place < RACE_BEST; place++) {
            CHECK_INT(kept.times[kind][place].minutes, 8 + place);
            CHECK_INT(kept.times[kind][place].seconds, 0);
            CHECK_INT(kept.names[kind][place][0], 'A' + place);
            /* what was past the default name stays */
            CHECK_INT(kept.names[kind][place][1], 0x55);
        }
    }
    kept.flags = 3;
    race_records_reset_unmarked(&kept);
    CHECK_INT(kept.flags, 3);
    kept.mark[7] ^= 1;
    race_records_reset_unmarked(&kept);
    CHECK_INT(kept.flags, 0);
}

static void enter(const char *name, int minutes, int seconds)
{
    static struct chao chao;
    struct race_time time = at(minutes, seconds, 0);

    memset(chao.name, 0, sizeof chao.name);
    memcpy(chao.name, name, strlen(name));
    race_records_enter(&kept, &time, &chao, 2);
}

TEST(a_better_time_takes_its_place)
{
    reset();
    enter("slow", 10, 0); /* equal to the third: no better */
    CHECK_INT(kept.names[2][2][0], 'C');
    enter("mid", 8, 30);
    CHECK_STR((char *)kept.names[2][1], "mid");
    CHECK_INT(kept.names[2][2][0], 'B');
    enter("eightlet", 7, 0);
    CHECK_MEM(kept.names[2][0], "eightlet", 8);
    CHECK_INT(kept.times[2][0].minutes, 7);
    CHECK_INT(kept.names[2][1][0], 'A');
    CHECK_STR((char *)kept.names[2][2], "mid");
    /* an equal time goes after the one before it */
    enter("tie", 7, 0);
    CHECK_MEM(kept.names[2][0], "eightlet", 8);
    CHECK_STR((char *)kept.names[2][1], "tie");
    CHECK_INT(kept.names[2][2][0], 'A');
    /* the other kinds stay */
    CHECK_INT(kept.times[1][0].minutes, 8);
    CHECK_INT(kept.times[3][0].minutes, 8);
}

/* it cuts an eighth letter off the record itself */
TEST(a_name_shows_seven_letters)
{
    reset();
    enter("EIGHTLET", 7, 0);
    race_name_draw(kept.names[2][0], 100.0F, 50.0F, 10.0F);
    CHECK_INT(letter_count, 7);
    CHECK_MEM(letters, "EIGHTLE", 7);
    CHECK_FLOAT(letter_x[0], 95.0F);
    CHECK_NEAR(letter_x[6], 95.0F + (6 * 11.5F), 1e-3F);
    CHECK_INT(kept.names[2][0][7], 0);
}

TEST(a_letter_off_the_font_is_a_blank)
{
    race_draw_letter(31, 0.0F, 0.0F, 1.0F);
    race_draw_letter(192, 0.0F, 0.0F, 1.0F);
    race_draw_letter(191, 0.0F, 0.0F, 1.0F);
    CHECK_INT(letters[0], 32);
    CHECK_INT(letters[1], 32);
    CHECK_INT(letters[2], 191);
}

/* settle on the places by distance */
static void settle(void)
{
    int i;

    for (i = 0; i < RACE_LANES; i++) {
        standings_update(&places, racers, 0);
    }
}

TEST(the_places_follow_the_distances)
{
    static const Float distances[] = {3, 8, 1, 6, 5, 2, 7, 4};
    static const Uint8 expected[] = {1, 6, 3, 4, 7, 0, 5, 2};
    int i;

    standings_init(&places);
    CHECK_FLOAT(places.scales[2], TOP_SCALE);
    CHECK_FLOAT(places.scales[3], OTHER_SCALE);
    for (i = 0; i < RACE_LANES; i++) {
        racers[i].distance = distances[i];
    }
    settle();
    CHECK_MEM(places.lanes, expected, sizeof expected);
    CHECK_INT(standings_lane(&places, 0), 1);
    CHECK_INT(standings_lane(&places, 7), 2);
    CHECK_INT(standings_lane(&places, -1), -1);
    CHECK_INT(standings_lane(&places, 8), -1);
}

/* it holds the racer it began with as others take his place, so one update
 * leaves the last to pass him first, and not the farthest on */
TEST(one_update_may_misplace_two_who_pass)
{
    standings_init(&places);
    racers[0].distance = 1.0F;
    racers[1].distance = 3.0F;
    racers[2].distance = 2.0F;
    standings_update(&places, racers, 0);
    CHECK_INT(places.lanes[0], 2);
    CHECK_INT(places.lanes[1], 1);
    standings_update(&places, racers, 0);
    CHECK_INT(places.lanes[0], 1);
    CHECK_INT(places.lanes[1], 2);
    CHECK_INT(places.lanes[2], 0);
}

TEST(those_at_the_goal_keep_their_places)
{
    int i;

    standings_init(&places);
    for (i = 0; i < RACE_LANES; i++) {
        racers[i].distance = 100.0F - i;
    }
    home = 1 << 0 | 1 << 1;
    racers[0].distance = 0.0F;
    racers[1].distance = 50.0F;
    settle();
    CHECK_INT(places.lanes[0], 0);
    CHECK_INT(places.lanes[1], 1);
    CHECK_INT(places.lanes[2], 2);
    home |= 1 << 7; /* he passes the five still on the way */
    settle();
    CHECK_INT(places.lanes[2], 7);
    CHECK_INT(places.lanes[3], 2);
}

/* the same stale racer turns round two who get home in one step behind one
 * who hasn't, and nothing puts them right after */
TEST(two_home_at_once_behind_another_swap)
{
    int i;

    standings_init(&places);
    for (i = 0; i < RACE_LANES; i++) {
        racers[i].distance = 100.0F - i;
    }
    home = 1 << 1 | 1 << 2;
    settle();
    CHECK_INT(places.lanes[0], 2);
    CHECK_INT(places.lanes[1], 1);
}

TEST(a_new_leader_s_sprite_grows_and_shrinks_back)
{
    int i;

    standings_init(&places);
    racers[1].distance = 1.0F;
    standings_update(&places, racers, 0);
    CHECK_NEAR(places.scales[0], PASSED_SCALE - SCALE_STEP, 1e-5F);
    CHECK_NEAR(places.scales[1], PASSED_SCALE - SCALE_STEP, 1e-5F);
    CHECK_FLOAT(places.scales[2], TOP_SCALE);
    for (i = 0; i < 20; i++) {
        standings_update(&places, racers, 0);
    }
    CHECK_FLOAT(places.scales[0], TOP_SCALE);
    CHECK_INT(places.timer, 21);
}

TEST(the_spin_starts_again_after_two_turns)
{
    int i;

    standings_init(&places);
    for (i = 0; i < 240; i++) {
        standings_update(&places, racers, 0);
        CHECK_INT(places.spin, (i + 1) * SPIN_STEP);
    }
    CHECK_INT(places.spin <= SPIN_END, TRUE);
    standings_update(&places, racers, 0);
    CHECK_INT(places.spin, 0);
}

TEST(the_marker_floats_near_its_racer)
{
    NJS_POINT3 pos = {0.0F, 100.0F, 0.0F};
    int i;

    standings_init(&places);
    for (i = 0; i < 2000; i++) {
        Float before;

        pos.y = i < 1000 ? 100.0F : 130.0F;
        before = places.marker_y;
        standings_draw_marker(&places, 3, &pos);
        CHECK(places.marker_y >= pos.y - 5.01F &&
              places.marker_y <= pos.y + 5.01F);
        if (i != 0 && i != 1000) {
            CHECK(fabsf(places.marker_y - before) <= 0.251F);
        }
    }
    CHECK_NEAR(places.marker_y, 130.0F, 2.0F);
    pos.y = 500.0F;
    standings_draw_marker(&places, 4, &pos); /* another lane: at once */
    CHECK_NEAR(places.marker_y, 500.0F, 0.3F);
}
