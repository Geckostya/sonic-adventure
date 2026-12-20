/* records sampled round a closed curve, and runs along one axis,
 * src/path/curve.c. the layout of a record's fields, how many records a
 * span takes under each rounding mode, the weights of both kinds of curve,
 * how the four keys wrap round the loop, each field type, and the runs'
 * ends, joins and turns */
#include "check.h"

#include <string.h>

#include "path/curve.c"

/* ---- layout_fields ---------------------------------------------------- */

static int layout(const char *format, int *offsets)
{
    memset(offsets, 0x55, sizeof(int) * (FIELDS_MAX + 1));
    return layout_fields(format, offsets);
}

TEST(layout_empty_format_has_no_fields_and_no_size)
{
    int offsets[FIELDS_MAX + 1];

    CHECK_INT(layout("", offsets), 0);
    CHECK_INT(offsets[0], 0);
}

TEST(layout_bytes_pack_with_no_padding)
{
    int offsets[FIELDS_MAX + 1];

    CHECK_INT(layout("cCc", offsets), 3);
    CHECK_INT(offsets[0], 0);
    CHECK_INT(offsets[1], 1);
    CHECK_INT(offsets[2], 2);
    CHECK_INT(offsets[3], 3);
}

TEST(layout_short_aligns_to_two_and_pads_the_record)
{
    int offsets[FIELDS_MAX + 1];

    CHECK_INT(layout("cs", offsets), 2);
    CHECK_INT(offsets[0], 0);
    CHECK_INT(offsets[1], 2);
    CHECK_INT(offsets[2], 4);
    /* a short then a byte: 3 bytes, rounded up to the short's 2 */
    CHECK_INT(layout("Sc", offsets), 2);
    CHECK_INT(offsets[1], 2);
    CHECK_INT(offsets[2], 4);
    /* a short at an even offset needs no pad */
    CHECK_INT(layout("ccS", offsets), 3);
    CHECK_INT(offsets[2], 2);
    CHECK_INT(offsets[3], 4);
}

TEST(layout_four_byte_fields_align_to_four_from_each_offset)
{
    int offsets[FIELDS_MAX + 1];
    const char *letters = "lLIiFfAa";
    const char *p;
    char format[3];

    for (p = letters; *p != '\0'; p++) {
        /* after 1, 2 and 3 bytes, and right at 4 */
        format[0] = 'c';
        format[1] = *p;
        format[2] = '\0';
        CHECK_INT(layout(format, offsets), 2);
        CHECK_INT(offsets[1], 4);
        CHECK_INT(offsets[2], 8);
        CHECK_INT(layout((const char[]){'s', *p, '\0'}, offsets), 2);
        CHECK_INT(offsets[1], 4);
        CHECK_INT(layout((const char[]){'c', 's', *p, '\0'}, offsets), 3);
        CHECK_INT(offsets[1], 2);
        CHECK_INT(offsets[2], 4);
        CHECK_INT(layout((const char[]){'c', 'c', 'c', 'c', *p, '\0'},
                         offsets),
                  5);
        CHECK_INT(offsets[4], 4);
        CHECK_INT(offsets[5], 8);
    }
}

TEST(layout_record_rounds_up_to_its_largest_field)
{
    int offsets[FIELDS_MAX + 1];

    /* 4 + 1 = 5, rounded to 8 */
    CHECK_INT(layout("fc", offsets), 2);
    CHECK_INT(offsets[2], 8);
    /* 4 + 2 + 1 = 7, rounded to 8 */
    CHECK_INT(layout("Lsc", offsets), 3);
    CHECK_INT(offsets[1], 4);
    CHECK_INT(offsets[2], 6);
    CHECK_INT(offsets[3], 8);
    /* already a multiple: 8 stays 8 */
    CHECK_INT(layout("fF", offsets), 2);
    CHECK_INT(offsets[2], 8);
}

TEST(layout_holds_nineteen_fields)
{
    int offsets[FIELDS_MAX + 1];
    int i;

    CHECK_INT(layout("fffffffffffffffffff", offsets), FIELDS_MAX);
    for (i = 0; i <= FIELDS_MAX; i++) {
        CHECK_INT(offsets[i], i * 4);
    }
}

/* ---- path_curve_sample: counts ----------------------------------------- */

/* the records a closed curve of count float keys takes at step */
static int sample_count(int count, Float step, enum path_curve_kind kind)
{
    static Float keys[64];
    static Float out[4096];
    struct path_curve curve;

    curve.keys = keys;
    curve.count = count;
    curve.format = "f";
    curve.step = step;
    curve.out = out;
    curve.kind = kind;
    return path_curve_sample(&curve);
}

TEST(sample_no_keys_writes_nothing)
{
    Float out[4] = {1.0F, 2.0F, 3.0F, 4.0F};
    struct path_curve curve = {NULL, 0, "f", 0.25F, out, PATH_CURVE_BSPLINE};

    CHECK_INT(path_curve_sample(&curve), 0);
    CHECK_FLOAT(out[0], 1.0F);
    CHECK_FLOAT(out[3], 4.0F);
}

TEST(sample_counts_exact_steps)
{
    /* steps a binary fraction sums exactly: part runs 0, step, ... 1 - step */
    CHECK_INT(sample_count(3, 0.5F, PATH_CURVE_BSPLINE), 3 * 2);
    CHECK_INT(sample_count(3, 0.25F, PATH_CURVE_BSPLINE), 3 * 4);
    CHECK_INT(sample_count(5, 0.125F, PATH_CURVE_LAGRANGE), 5 * 8);
    CHECK_INT(sample_count(4, 1.0F / 64, PATH_CURVE_LAGRANGE), 4 * 64);
}

TEST(sample_step_of_one_takes_one_record_a_span)
{
    CHECK_INT(sample_count(3, 1.0F, PATH_CURVE_BSPLINE), 3);
    CHECK_INT(sample_count(7, 1.0F, PATH_CURVE_LAGRANGE), 7);
}

TEST(sample_step_over_one_takes_none)
{
    /* part 0 is past 1 - step already */
    CHECK_INT(sample_count(3, 1.0001F, PATH_CURVE_BSPLINE), 0);
    CHECK_INT(sample_count(3, 2.0F, PATH_CURVE_LAGRANGE), 0);
}

TEST(sample_count_toward_zero_as_the_game_rounds)
{
    game_fpu_round_zero();
    CHECK_INT(sample_count(1 + 2, 0.2F, PATH_CURVE_BSPLINE), 3 * 5);
    CHECK_INT(sample_count(3, 0.05F, PATH_CURVE_BSPLINE), 3 * 20);
    CHECK_INT(sample_count(3, 1.0F / 14, PATH_CURVE_BSPLINE), 3 * 14);
}

TEST(sample_count_to_nearest_drops_a_record_at_a_twentieth)
{
    game_fpu_nearest();
    /* summing 0.05F twenty times to nearest overshoots 0.95F at the last */
    CHECK_INT(sample_count(3, 0.05F, PATH_CURVE_BSPLINE), 3 * 19);
}

/* ---- path_curve_sample: values ----------------------------------------- */

static Float sampled[4096];

/* sample float keys with one record a part */
static int sample_floats(const Float *keys, int count, Float step,
                         enum path_curve_kind kind)
{
    struct path_curve curve;

    curve.keys = (void *)keys;
    curve.count = count;
    curve.format = "f";
    curve.step = step;
    curve.out = sampled;
    curve.kind = kind;
    memset(sampled, 0, sizeof sampled);
    return path_curve_sample(&curve);
}

TEST(lagrange_passes_through_every_key)
{
    static const Float keys[] = {3.0F, -7.5F, 100.0F, 0.25F, 42.0F};
    int i;

    CHECK_INT(sample_floats(keys, 5, 0.25F, PATH_CURVE_LAGRANGE), 20);
    for (i = 0; i < 5; i++) {
        CHECK_FLOAT(sampled[i * 4], keys[i]);
    }
}

TEST(lagrange_halfway_weights)
{
    /* at part 0.5 the cubic's weights are -1/16, 9/16, 9/16, -1/16, so a
     * line's keys give its midpoint, and a lone spike gives -1/16 or 9/16 */
    static const Float line[] = {0.0F, 10.0F, 20.0F, 30.0F, 40.0F, 50.0F};
    static const Float spike[] = {0.0F, 0.0F, 16.0F, 0.0F, 0.0F, 0.0F};

    sample_floats(line, 6, 0.5F, PATH_CURVE_LAGRANGE);
    /* key 1 and key 2: spans away from the wrap */
    CHECK_FLOAT(sampled[3], 15.0F);
    CHECK_FLOAT(sampled[5], 25.0F);
    sample_floats(spike, 6, 0.5F, PATH_CURVE_LAGRANGE);
    /* key 0's span blends keys 5, 0, 1, 2: the spike is its d */
    CHECK_FLOAT(sampled[1], -1.0F);
    /* key 1's blends 0, 1, 2, 3: c */
    CHECK_FLOAT(sampled[3], 9.0F);
    /* key 2's blends 1, 2, 3, 4: b */
    CHECK_FLOAT(sampled[5], 9.0F);
    /* key 3's blends 2, 3, 4, 5: a */
    CHECK_FLOAT(sampled[7], -1.0F);
    /* key 4 (count - 2) blends 3, 4, 5, 0, and key 5 (count - 1) 4, 5, 0,
     * 1: the spike isn't in them */
    CHECK_FLOAT(sampled[9], 0.0F);
    CHECK_FLOAT(sampled[11], 0.0F);
}

TEST(bspline_start_weights_are_one_four_one_sixths)
{
    /* at part 0 a span blends 1/6 of the key before, 2/3 of its key and
     * 1/6 of the one after, and nothing of the one after that */
    static const Float keys[] = {0.0F, 0.0F, 6.0F, 0.0F, 0.0F, 0.0F};

    sample_floats(keys, 6, 1.0F, PATH_CURVE_BSPLINE);
    CHECK_NEAR(sampled[0], 0.0, 1e-6);
    CHECK_NEAR(sampled[1], 1.0, 1e-6);
    CHECK_NEAR(sampled[2], 4.0, 1e-6);
    CHECK_NEAR(sampled[3], 1.0, 1e-6);
    CHECK_NEAR(sampled[4], 0.0, 1e-6);
    CHECK_NEAR(sampled[5], 0.0, 1e-6);
}

TEST(bspline_keeps_a_constant_curve_constant)
{
    /* the weights sum to 1 at every part */
    static const Float keys[] = {5.0F, 5.0F, 5.0F, 5.0F};
    int records;
    int i;

    records = sample_floats(keys, 4, 1.0F / 16, PATH_CURVE_BSPLINE);
    CHECK_INT(records, 64);
    for (i = 0; i < records; i++) {
        CHECK_NEAR(sampled[i], 5.0, 1e-5);
    }
}

TEST(lagrange_keeps_a_constant_curve_constant)
{
    static const Float keys[] = {-2.0F, -2.0F, -2.0F};
    int records;
    int i;

    records = sample_floats(keys, 3, 1.0F / 8, PATH_CURVE_LAGRANGE);
    CHECK_INT(records, 24);
    for (i = 0; i < records; i++) {
        CHECK_NEAR(sampled[i], -2.0, 1e-5);
    }
}

TEST(minimum_loop_of_three_wraps_both_ends)
{
    /* three keys: key 0 is first, count - 2 and count - 1 at once wrap */
    static const Float keys[] = {1.0F, 10.0F, 100.0F};

    sample_floats(keys, 3, 1.0F, PATH_CURVE_BSPLINE);
    /* (prev + 4 key + next) / 6 */
    CHECK_NEAR(sampled[0], (100.0 + 4.0 + 10.0) / 6.0, 1e-4);
    CHECK_NEAR(sampled[1], (1.0 + 40.0 + 100.0) / 6.0, 1e-4);
    CHECK_NEAR(sampled[2], (10.0 + 400.0 + 1.0) / 6.0, 1e-4);
}

TEST(other_kinds_sample_as_bspline)
{
    static const Float keys[] = {1.0F, -3.0F, 8.0F, 2.0F};
    Float bspline[64];
    struct path_curve curve = {(void *)keys, 4, "f", 0.25F, sampled,
                               (enum path_curve_kind)7};
    int i;

    sample_floats(keys, 4, 0.25F, PATH_CURVE_BSPLINE);
    memcpy(bspline, sampled, sizeof bspline);
    memset(sampled, 0, sizeof sampled);
    CHECK_INT(path_curve_sample(&curve), 16);
    for (i = 0; i < 16; i++) {
        CHECK_FLOAT(sampled[i], bspline[i]);
    }
    CHECK(sampled[1] != sampled[0]);
}

TEST(bspline_is_continuous_from_span_to_span)
{
    /* the end of one span meets the start of the next */
    static const Float keys[] = {0.0F, 4.0F, -2.0F, 9.0F, 1.0F};
    int i;

    sample_floats(keys, 5, 1.0F / 32, PATH_CURVE_BSPLINE);
    for (i = 0; i < 5; i++) {
        double last = sampled[i * 32 + 31];
        double next = sampled[((i + 1) % 5) * 32];
        CHECK_NEAR(last, next, 0.5);
    }
}

/* ---- path_curve_sample: field types ------------------------------------ */

struct mixed {
    Uint8 c;
    Sint8 C;
    Uint16 s;
    Sint16 S;
    Uint32 l;
    Sint32 L;
    Sint32 A;
    Sint32 a;
    int I;
    int i;
    Float F;
    Float f;
};

TEST(every_field_type_samples_through_its_keys)
{
    static struct mixed keys[3];
    static struct mixed out[3 * 2 + 1];
    struct path_curve curve;
    int k;

    for (k = 0; k < 3; k++) {
        keys[k].c = (Uint8)(200 + k);
        keys[k].C = (Sint8)(-100 - k);
        keys[k].s = (Uint16)(60000 + k);
        keys[k].S = (Sint16)(-30000 - k);
        keys[k].l = 3000000000U + (Uint32)k * 256;
        keys[k].L = -5 - k;
        keys[k].A = 0x4000 * (k + 1);
        keys[k].a = -0x8000 * k;
        keys[k].I = 1 << (20 + k);
        keys[k].i = -(1 << (20 + k));
        keys[k].F = 1.5F * (Float)k;
        keys[k].f = -0.25F * (Float)(k + 1);
    }
    memset(out, 0xa5, sizeof out);
    curve.keys = keys;
    curve.count = 3;
    curve.format = "cCsSlLAaIiFf";
    curve.step = 0.5F;
    curve.out = out;
    curve.kind = PATH_CURVE_LAGRANGE;
    CHECK_INT(path_curve_sample(&curve), 6);
    for (k = 0; k < 3; k++) {
        const struct mixed *o = &out[k * 2];
        CHECK_INT(o->c, keys[k].c);
        CHECK_INT(o->C, keys[k].C);
        CHECK_INT(o->s, keys[k].s);
        CHECK_INT(o->S, keys[k].S);
        CHECK_INT(o->l, keys[k].l);
        CHECK_INT(o->L, keys[k].L);
        CHECK_INT(o->A, keys[k].A);
        CHECK_INT(o->a, keys[k].a);
        CHECK_INT(o->I, keys[k].I);
        CHECK_INT(o->i, keys[k].i);
        CHECK_FLOAT(o->F, keys[k].F);
        CHECK_FLOAT(o->f, keys[k].f);
    }
    /* the record past the last stays as it was */
    CHECK_INT(((Uint8 *)&out[6])[0], 0xa5);
}

TEST(integer_fields_truncate_toward_zero)
{
    /* a span from 0 to 3 halfway: a line's midpoint, 1.5 and -1.5 */
    static const Sint32 keys[] = {0, 0, 3, 6, 9};
    static const Sint32 negative[] = {0, 0, -3, -6, -9};
    Sint32 out[10];
    struct path_curve curve = {(void *)keys, 5, "L", 0.5F, out,
                               PATH_CURVE_LAGRANGE};

    path_curve_sample(&curve);
    /* key 2's span blends 0, 3, 6, 9: 4.5 */
    CHECK_INT(out[5], 4);
    curve.keys = (void *)negative;
    path_curve_sample(&curve);
    CHECK_INT(out[5], -4);
}

TEST(records_pad_to_their_size_and_padding_stays)
{
    struct rec {
        Uint8 c;
        Uint8 pad[3];
        Float f;
        Sint16 S;
        Uint8 tail[2];
    };
    static struct rec keys[4];
    static struct rec out[5];
    struct path_curve curve;
    int k;

    for (k = 0; k < 4; k++) {
        keys[k].c = (Uint8)(k * 10);
        keys[k].f = (Float)k;
        keys[k].S = (Sint16)(-k);
    }
    memset(out, 0x77, sizeof out);
    curve.keys = keys;
    curve.count = 4;
    curve.format = "cfS";
    curve.step = 1.0F;
    curve.out = out;
    curve.kind = PATH_CURVE_LAGRANGE;
    CHECK_INT(sizeof(struct rec), 12);
    CHECK_INT(path_curve_sample(&curve), 4);
    for (k = 0; k < 4; k++) {
        CHECK_INT(out[k].c, k * 10);
        CHECK_FLOAT(out[k].f, (Float)k);
        CHECK_INT(out[k].S, -k);
        CHECK_INT(out[k].pad[0], 0x77);
        CHECK_INT(out[k].pad[2], 0x77);
        CHECK_INT(out[k].tail[0], 0x77);
        CHECK_INT(out[k].tail[1], 0x77);
    }
    CHECK_INT(out[4].c, 0x77);
}

TEST(count_of_keys_is_read_after_the_layout)
{
    /* a zero count still lays out format, and nothing else happens */
    Uint8 out = 9;
    struct path_curve curve = {NULL, 0, "cSlf", 0.1F, &out,
                               PATH_CURVE_LAGRANGE};

    CHECK_INT(path_curve_sample(&curve), 0);
    CHECK_INT(out, 9);
}

/* ---- path_axis_position and path_axis_length ---------------------------- */

#define END (-1.0F)

TEST(axis_rising_run)
{
    static const Float stops[] = {0.0F, 10.0F, END};

    CHECK_FLOAT(path_axis_position(stops, 0.0F), 0.0F);
    CHECK_FLOAT(path_axis_position(stops, 2.5F), 2.5F);
    CHECK_FLOAT(path_axis_position(stops, 9.99F), 9.99F);
    /* at its end and past it: the last stop */
    CHECK_FLOAT(path_axis_position(stops, 10.0F), 10.0F);
    CHECK_FLOAT(path_axis_position(stops, 1000.0F), 10.0F);
    CHECK_FLOAT(path_axis_length(stops), 10.0F);
}

TEST(axis_falling_run)
{
    static const Float stops[] = {10.0F, 4.0F, END};

    CHECK_FLOAT(path_axis_position(stops, 0.0F), 10.0F);
    CHECK_FLOAT(path_axis_position(stops, 3.0F), 7.0F);
    CHECK_FLOAT(path_axis_position(stops, 6.0F), 4.0F);
    CHECK_FLOAT(path_axis_position(stops, 7.0F), 4.0F);
    CHECK_FLOAT(path_axis_length(stops), 6.0F);
}

TEST(axis_turns_back_at_a_stop)
{
    static const Float stops[] = {0.0F, 10.0F, 5.0F, 20.0F, END};

    CHECK_FLOAT(path_axis_length(stops), 10.0F + 5.0F + 15.0F);
    CHECK_FLOAT(path_axis_position(stops, 9.0F), 9.0F);
    /* right at the turn */
    CHECK_FLOAT(path_axis_position(stops, 10.0F), 10.0F);
    /* on the way back */
    CHECK_FLOAT(path_axis_position(stops, 12.0F), 8.0F);
    CHECK_FLOAT(path_axis_position(stops, 15.0F), 5.0F);
    /* and out again */
    CHECK_FLOAT(path_axis_position(stops, 16.0F), 6.0F);
    CHECK_FLOAT(path_axis_position(stops, 30.0F), 20.0F);
    CHECK_FLOAT(path_axis_position(stops, 31.0F), 20.0F);
}

TEST(axis_lone_stop_is_where_the_run_stays)
{
    static const Float stops[] = {4.0F, END};

    CHECK_FLOAT(path_axis_length(stops), 0.0F);
    CHECK_FLOAT(path_axis_position(stops, 0.0F), 4.0F);
    CHECK_FLOAT(path_axis_position(stops, 50.0F), 4.0F);
}

TEST(axis_repeated_stop_adds_no_length)
{
    static const Float stops[] = {3.0F, 3.0F, 8.0F, END};

    CHECK_FLOAT(path_axis_length(stops), 5.0F);
    CHECK_FLOAT(path_axis_position(stops, 0.0F), 3.0F);
    CHECK_FLOAT(path_axis_position(stops, 2.0F), 5.0F);
    CHECK_FLOAT(path_axis_position(stops, 5.0F), 8.0F);
}

TEST(axis_zero_and_negative_zero_are_stops_not_the_end)
{
    static const Float stops[] = {1.0F, 0.0F, 5.0F, END};
    Float signed_zero[] = {1.0F, 0.0F, 5.0F, END};

    signed_zero[1] = -0.0F;
    CHECK_FLOAT(path_axis_length(stops), 6.0F);
    CHECK_FLOAT(path_axis_length(signed_zero), 6.0F);
    CHECK_FLOAT(path_axis_position(signed_zero, 3.0F), 2.0F);
    CHECK_FLOAT(path_axis_position(stops, 0.5F), 0.5F);
}

TEST(axis_any_negative_ends_the_run)
{
    static const Float stops[] = {0.0F, 2.0F, -0.001F, 50.0F, END};

    CHECK_FLOAT(path_axis_length(stops), 2.0F);
    CHECK_FLOAT(path_axis_position(stops, 40.0F), 2.0F);
}

TEST(axis_bad_distances_repaired_to_the_first_stop)
{
    static const Float stops[] = {6.0F, 9.0F, END};

    CHECK_FLOAT(path_axis_position(stops, -0.001F), 6.0F);
    CHECK_FLOAT(path_axis_position(stops, -1e30F), 6.0F);
    CHECK_FLOAT(path_axis_position(stops, float_of_bits(0x7fc00000)), 6.0F);
    CHECK_FLOAT(path_axis_position(stops, float_of_bits(0xffc00000)), 6.0F);
    /* -0 is not below 0: the run's start */
    CHECK_FLOAT(path_axis_position(stops, -0.0F), 6.0F);
    /* infinity runs off the end */
    CHECK_FLOAT(path_axis_position(stops, float_of_bits(0x7f800000)), 9.0F);
}

TEST(axis_position_moves_by_distance_property)
{
    /* along a zigzag, the distance from the start's position to any later
     * one's is never more than the distance gone, and each position lies
     * within the stops' span */
    static const Float stops[] = {5.0F, 12.0F, 1.0F, 1.5F, 30.0F, 0.0F, END};
    Float length = path_axis_length(stops);
    Float d;
    Float last = path_axis_position(stops, 0.0F);

    CHECK_FLOAT(length, 7.0F + 11.0F + 0.5F + 28.5F + 30.0F);
    for (d = 0.25F; d <= length + 2.0F; d += 0.25F) {
        Float at = path_axis_position(stops, d);
        CHECK(at >= 0.0F && at <= 30.0F);
        CHECK_NEAR(at, last, 0.2500001);
        last = at;
    }
    CHECK_FLOAT(last, 0.0F);
}

TEST(sample_holds_nineteen_fields)
{
    static Sint32 keys[3][FIELDS_MAX];
    static Sint32 out[3][FIELDS_MAX];
    struct path_curve curve = {keys, 3, "lLIiAalLIiAalLIiAal", 1.0F, out,
                               PATH_CURVE_LAGRANGE};
    int k;
    int f;

    for (k = 0; k < 3; k++) {
        for (f = 0; f < FIELDS_MAX; f++) {
            keys[k][f] = k * 100 + f;
        }
    }
    CHECK_INT(path_curve_sample(&curve), 3);
    for (k = 0; k < 3; k++) {
        for (f = 0; f < FIELDS_MAX; f++) {
            CHECK_INT(out[k][f], k * 100 + f);
        }
    }
}
