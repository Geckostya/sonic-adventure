/* the shared tests of a character's moves along a bar and a ledge: his
 * action's frame goes round with him, on or back a pace a step, and he
 * stops at either of two frames once the stick is let go. include it after
 * character_situations.h, and give HANG_TESTS its traits */
#ifndef HANG_CASES_H
#define HANG_CASES_H

/* only the US release gives him one */
#ifndef SE_LEDGE_VOICE
#define SE_LEDGE_VOICE 0
#endif

struct hang_traits {
    void (*move)(struct task_work *work, struct task_motion *motion,
                 struct player *record);
    int character;
    int stopped; /* his mode once he stops */
    Float pace;
    Float rests[2]; /* the frames he stops at */
    Float last; /* the last frame, before 0 comes round */
    int actions[2]; /* what he does stopped at each, or 0 for no change */
    int voice; /* the US release's sound as he passes on, or 0 */
};

static Uint32 hang_counter;

Uint32 us_counter_8c08a71e(void)
{
    return hang_counter;
}

/* he goes along at speed, from frame, driven or not, the stick held or
 * not */
static struct player *hang_begin(const struct hang_traits *traits, Float frame,
                                 Float speed, Bool driven, Bool held)
{
    struct player *record;

    reset();
    heard = 0;
    record = start(0, traits->character);
    record->consts.height = 4.0F;
    work.mode = 99;
    work.flags = 0;
    memset(&work.ang, 0, sizeof work.ang);
    work.pos.x = 10.0F;
    work.pos.y = 20.0F;
    work.pos.z = 30.0F;
    record->anim.action = 98;
    record->anim.frame = frame;
    record->speed.x = speed;
    motion.drive = driven ? 1.0F : 0.0F;
    pad_sticks[0].stroke = held ? 1.0F : 0.0F;
    return record;
}

/* he has stopped at a rest, or, below 0, he goes on at speed */
static void hang_check(const struct hang_traits *traits,
                       const struct player *record, int rest, Float speed)
{
    int action = rest < 0 ? 0 : traits->actions[rest];

    CHECK_INT(work.mode, rest < 0 ? 99 : traits->stopped);
    CHECK_FLOAT(record->speed.x, rest < 0 ? speed : 0.0F);
    CHECK_INT(record->anim.action, action != 0 ? action : 98);
}

static void hang_goes_round(const struct hang_traits *traits)
{
    Float frame;
    int back, held, i;

    for (back = 0; back < 2; back++) {
        for (held = 0; held < 2; held++) {
            for (frame = 0.0F; frame <= traits->last; frame += traits->pace) {
                Float speed = back ? -0.5F : 0.5F;
                Float next = back ? frame - traits->pace : frame + traits->pace;
                struct player *record =
                    hang_begin(traits, frame, speed, TRUE, held);
                int rest = -1;

                next = next > traits->last ? 0.0F
                       : next < 0.0F       ? traits->last
                                           : next;
                for (i = 0; i < 2; i++) {
                    if (next == traits->rests[i] && !held) {
                        rest = i;
                    }
                }
                traits->move(&work, &motion, record);
                CHECK_FLOAT(record->anim.frame, next);
                hang_check(traits, record, rest, speed);
            }
        }
    }
    {
        struct player *record = hang_begin(traits, 6.0F, 0.0F, TRUE, FALSE);

        traits->move(&work, &motion, record);
        CHECK_FLOAT(record->anim.frame, 6.0F);
        hang_check(traits, record, -1, 0.0F);
    }
}

static void hang_is_below_its_point(const struct hang_traits *traits)
{
    struct player *record = hang_begin(traits, 6.0F, 0.0F, TRUE, FALSE);

    traits->move(&work, &motion, record);
    CHECK_FLOAT(work.pos.x, 10.0F);
    CHECK_FLOAT(work.pos.y, 16.0F);
    CHECK_FLOAT(work.pos.z, 30.0F);
    record = hang_begin(traits, 6.0F, 0.0F, TRUE, FALSE);
    work.ang.z = 0x4000;
    traits->move(&work, &motion, record);
    CHECK_NEAR(work.pos.x, 14.0F, 1e-4F);
    CHECK_NEAR(work.pos.y, 20.0F, 1e-4F);
    CHECK_NEAR(work.pos.z, 30.0F, 1e-4F);
}

/* no longer driven, he stops on a bar at once, nearest the frame he is at */
static void hang_stops_undriven_on_a_bar(const struct hang_traits *traits)
{
    static const Float frames[8] = {0.0F,  2.0F,  15.0F, 16.0F,
                                    31.0F, 32.0F, 48.0F, 62.0F};
    static const int rests[8] = {0, 0, 0, 1, 1, 1, 1, 1};
    int i;

    for (i = 0; i < 8; i++) {
        struct player *record =
            hang_begin(traits, frames[i], 0.5F, FALSE, TRUE);

        traits->move(&work, &motion, record);
        CHECK_FLOAT(record->anim.frame, frames[i]);
        hang_check(traits, record, rests[i], 0.5F);
    }
}

/* and on a ledge only at the frames he rests at */
static void hang_stops_undriven_on_a_ledge(const struct hang_traits *traits)
{
    Float frame;

    for (frame = 0.0F; frame <= traits->last; frame += 1.0F) {
        struct player *record = hang_begin(traits, frame, -0.5F, FALSE, TRUE);

        if (frame == traits->last - 1.0F && traits->pace > 1.0F) {
            continue; /* between two paces */
        }
        traits->move(&work, &motion, record);
        CHECK_FLOAT(record->anim.frame, frame);
        hang_check(traits, record,
                   frame == traits->rests[0]   ? 0
                   : frame == traits->rests[1] ? 1
                                               : -1,
                   -0.5F);
    }
}

/* the US release may give him a voice as he goes on past a rest, by a
 * counter's low bits: at the first going on, and at the last going back */
static void hang_may_speak(const struct hang_traits *traits)
{
#ifdef SA_US
    static const Uint32 counters[4] = {30, 31, 128 + 30, 127};
    int i, back, rest;

    for (i = 0; i < 4; i++) {
        for (back = 0; back < 2; back++) {
            for (rest = 0; rest < 2; rest++) {
                Float at = traits->rests[rest];
                Float from = back ? at + traits->pace : at - traits->pace;
                struct player *record =
                    hang_begin(traits, from > traits->last ? 0.0F : from,
                               back ? -0.5F : 0.5F, TRUE, TRUE);

                hang_counter = counters[i];
                traits->move(&work, &motion, record);
                CHECK_INT(heard,
                          back == rest && !(i & 1) ? traits->voice * 7 : 0);
            }
        }
    }
#else
    (void)traits;
#endif
}

#define HANG_TESTS(traits)                                                     \
    TEST(his_moves_along_a_bar_go_round)                                       \
    {                                                                          \
        hang_goes_round(&(traits));                                            \
    }                                                                          \
    TEST(he_hangs_his_height_below_the_bar)                                    \
    {                                                                          \
        hang_is_below_its_point(&(traits));                                    \
    }                                                                          \
    TEST(undriven_he_stops_on_the_bar)                                         \
    {                                                                          \
        hang_stops_undriven_on_a_bar(&(traits));                               \
    }

#define LEDGE_TESTS(traits)                                                    \
    TEST(his_moves_along_a_ledge_go_round)                                     \
    {                                                                          \
        hang_goes_round(&(traits));                                            \
    }                                                                          \
    TEST(he_hangs_his_height_below_the_ledge)                                  \
    {                                                                          \
        hang_is_below_its_point(&(traits));                                    \
    }                                                                          \
    TEST(undriven_he_stops_on_the_ledge_at_a_rest)                             \
    {                                                                          \
        hang_stops_undriven_on_a_ledge(&(traits));                             \
    }                                                                          \
    TEST(he_may_speak_along_the_ledge)                                         \
    {                                                                          \
        hang_may_speak(&(traits));                                             \
    }

#endif
