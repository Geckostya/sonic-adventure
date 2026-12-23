/* the life gauge, src/hud/life_gauge.c: its creation with a place or the
 * default, the fill from empty a unit a second, the follow down by a step
 * and up at once, the frame that shrinks with the last unit and the end,
 * the whole units it gives, and the draw's label, caps, whole pieces and
 * cut ends, which waits for a frame's first step and a shown hud */
#include "check.h"

#include <string.h>

#include "hud/life_gauge.c"

static struct task task;
static struct task_work work;
static struct task *parent_given;
static int level_given = -1;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK(step == life_gauge_step);
    level_given = level;
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    parent_given = parent;
    return task_create(flags, 99, step);
}

static struct task *destroyed;

void task_destroy(struct task *t)
{
    destroyed = t;
}

static struct {
    Int n;
    Float x, y, pri;
    Uint32 attr;
    Float sx;
    Float u1;
    int anchor;
} draws[64];
static int draw_count;
static Float material_alpha = -1.0F;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sp, &life_gauge_sprite);
    draws[draw_count & 63].n = n;
    draws[draw_count & 63].x = sp->p.x;
    draws[draw_count & 63].y = sp->p.y;
    draws[draw_count & 63].pri = pri;
    draws[draw_count & 63].attr = attr;
    draws[draw_count & 63].sx = life_gauge_pieces[n].sx;
    draws[draw_count & 63].u1 = life_gauge_pieces[n].u1;
    draws[draw_count++ & 63].anchor = port_wide_anchor;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red, 1.0F);
    CHECK_FLOAT(green, 1.0F);
    CHECK_FLOAT(blue, 1.0F);
    material_alpha = alpha;
}

static Int blends[8];
static int blend_count;

void njColorBlendingMode(Int target, Int mode)
{
    blends[blend_count++ & 7] = (target << 8) | mode;
}

#define ALPHA_COLOR (NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR)

/* ---- creation ------------------------------------------------------------- */

TEST(create_at_a_place)
{
    life_gauge_create(100, 200, 5);
    CHECK_INT(level_given, 6);
    CHECK_FLOAT(work.pos.x, 100.0F);
    CHECK_FLOAT(work.pos.y, 200.0F);
    CHECK_INT(life_gauge_units, 5);
    CHECK_INT(life_gauge_whole, 5);
    CHECK_FLOAT(life_gauge_health, 5.0F);
    CHECK(task.draw == NULL);
}

TEST(create_at_the_default_place)
{
    static const int xs[] = {0, -1, -500};
    int i;

    for (i = 0; i < 3; i++) {
        life_gauge_create(xs[i], 200, 2);
        CHECK_FLOAT(work.pos.x, 600.0F);
        CHECK_FLOAT(work.pos.y, 48.0F);
    }
    life_gauge_create(1, 7, 2);
    CHECK_FLOAT(work.pos.x, 1.0F);
    CHECK_FLOAT(work.pos.y, 7.0F);
}

TEST(create_a_child)
{
    struct task parent;

    life_gauge_create_child(0, 9, 4, &parent);
    CHECK_PTR(parent_given, &parent);
    CHECK_FLOAT(work.pos.x, 600.0F);
    CHECK_FLOAT(work.pos.y, 48.0F);
    CHECK_INT(life_gauge_units, 4);
    CHECK_INT(life_gauge_whole, 4);
    CHECK_FLOAT(life_gauge_health, 4.0F);
    life_gauge_create_child(30, 40, 1, &parent);
    CHECK_FLOAT(work.pos.x, 30.0F);
    CHECK_FLOAT(work.pos.y, 40.0F);
    /* any x over 0 places it, 1 the least */
    life_gauge_create_child(1, 2, 1, &parent);
    CHECK_FLOAT(work.pos.x, 1.0F);
    CHECK_FLOAT(work.pos.y, 2.0F);
}

/* ---- the steps ------------------------------------------------------------- */

TEST(the_first_step_sets_up_and_starts_the_fill)
{
    life_gauge_create(0, 0, 3);
    life_gauge_filled = 9.0F;
    life_gauge_length = 0.0F;
    task.step(&task);
    CHECK(task.draw == life_gauge_draw);
    CHECK(task.destructor == life_gauge_destroy);
    CHECK_INT(work.mode, LIFE_GAUGE_FILL);
    CHECK_FLOAT(life_gauge_filled, 1.0F / 60.0F);
    CHECK_FLOAT(life_gauge_length, 3.0F);
    task.destructor(&task);
}

TEST(the_fill_takes_a_second_a_unit)
{
    Float expected = 0.0F;
    int steps = 0;

    life_gauge_create(0, 0, 2);
    while (work.mode != LIFE_GAUGE_FOLLOW && steps < 1000) {
        task.step(&task);
        steps++;
        expected = 2 < expected + FILL_STEP ? 2.0F : expected + FILL_STEP;
        CHECK_FLOAT(life_gauge_filled, expected);
    }
    CHECK(steps >= 119 && steps <= 121);
    CHECK_FLOAT(life_gauge_filled, 2.0F);
    /* the fill ignores the health */
    life_gauge_create(0, 0, 2);
    life_gauge_health = 0.0F;
    task.step(&task);
    CHECK_INT(work.mode, LIFE_GAUGE_FILL);
    CHECK_PTR(destroyed, NULL);
}

TEST(a_fill_past_full_stops_at_full)
{
    life_gauge_create(0, 0, 1);
    task.step(&task);
    life_gauge_filled = 0.999F;
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 1.0F);
    CHECK_INT(work.mode, LIFE_GAUGE_FOLLOW);
    /* just short of a unit, it fills on */
    life_gauge_create(0, 0, 1);
    task.step(&task);
    life_gauge_filled = 0.9F;
    task.step(&task);
    CHECK_INT(work.mode, LIFE_GAUGE_FILL);
}

static void following(int units, Float filled, Float health)
{
    life_gauge_create(0, 0, units);
    task.step(&task);
    work.mode = LIFE_GAUGE_FOLLOW;
    life_gauge_filled = filled;
    life_gauge_health = health;
}

TEST(the_fill_follows_down_a_step_at_a_time)
{
    following(4, 3.0F, 2.95F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 3.0F - FILL_STEP);
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 3.0F - FILL_STEP - FILL_STEP);
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 2.95F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 2.95F);
    CHECK_FLOAT(life_gauge_length, 4.0F);
}

TEST(the_fill_follows_up_at_once)
{
    following(4, 1.0F, 3.5F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 3.5F);
    /* past the bar's length too */
    life_gauge_health = 9.0F;
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 9.0F);
}

TEST(the_whole_units)
{
    static const struct {
        Float health;
        int whole;
    } wholes[] = {{3.0F, 3}, {2.99F, 2}, {0.5F, 0}, {-0.5F, 0}, {-1.5F, -1}};
    int i;

    for (i = 0; i < 5; i++) {
        following(4, 1.0F, wholes[i].health);
        task.step(&task);
        CHECK_INT(life_gauge_whole, wholes[i].whole);
    }
}

TEST(at_no_health_the_frame_shrinks_and_the_gauge_ends)
{
    int steps = 0;

    following(3, 0.1F, 0.0F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_filled, 0.1F - FILL_STEP);
    CHECK_FLOAT(life_gauge_length, (0.1F - FILL_STEP) * 3);
    CHECK_PTR(destroyed, NULL);
    while (destroyed == NULL && steps < 100) {
        task.step(&task);
        steps++;
    }
    CHECK_INT(steps, 6);
    CHECK_PTR(destroyed, &task);
    CHECK(life_gauge_filled <= 0.0F);
    CHECK_FLOAT(life_gauge_length, life_gauge_filled * 3);
}

TEST(the_frame_shrinks_only_below_its_length)
{
    /* a fill of 2 of 3 units at 0 health is 6, past the length of 3 */
    following(3, 2.0F, -0.5F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_length, 3.0F);
    following(3, 1.0F, 0.0F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_length, 3.0F * (1.0F - FILL_STEP));
    /* the frame does not shrink while there is health */
    following(3, 0.5F, 0.01F);
    task.step(&task);
    CHECK_FLOAT(life_gauge_length, 3.0F);
    CHECK_PTR(destroyed, NULL);
}

TEST(an_empty_fill_with_health_stays)
{
    following(3, 0.0F, 0.0001F);
    task.step(&task);
    CHECK_PTR(destroyed, NULL);
    /* an empty fill at no health ends at once, without a draw */
    following(3, 0.0F, 0.0F);
    draw_count = 0;
    task.step(&task);
    CHECK_PTR(destroyed, &task);
    CHECK_INT(draw_count, 0);
}

/* ---- the draw -------------------------------------------------------------- */

static void check_draw(int at, Int n, Float x, Float y, Float pri, Uint32 attr)
{
    CHECK_INT(draws[at].n, n);
    CHECK_FLOAT(draws[at].x, x);
    CHECK_FLOAT(draws[at].y, y);
    CHECK_FLOAT(draws[at].pri, pri);
    CHECK_INT(draws[at].attr, attr);
    CHECK_INT(draws[at].anchor, WIDE_RIGHT);
}

TEST(a_full_bar_of_whole_pieces)
{
    int i;

    life_gauge_units = 3;
    life_gauge_length = 3.0F;
    life_gauge_filled = 1.0F;
    life_gauge_draw(&task);
    /* label, cap, six frames, cap, two fills */
    CHECK_INT(draw_count, 11);
    check_draw(0, PIECE_LABEL, 480.0F, 16.0F, -3.0F, ALPHA_COLOR);
    check_draw(1, PIECE_CAP, 588.0F, 48.0F, -2.0F,
               ALPHA_COLOR | NJD_SPRITE_HFLIP);
    for (i = 0; i < 6; i++) {
        check_draw(2 + i, PIECE_FRAME, 572.0F - (16.0F * i), 48.0F, -3.0F,
                   ALPHA_COLOR);
    }
    check_draw(8, PIECE_CAP, 480.0F, 48.0F, -3.0F, ALPHA_COLOR);
    check_draw(9, PIECE_FILL, 572.0F, 55.0F, -2.0F, ALPHA_COLOR);
    check_draw(10, PIECE_FILL, 556.0F, 55.0F, -2.0F, ALPHA_COLOR);
    CHECK_FLOAT(material_alpha, 1.0F);
    CHECK_INT(blend_count, 4);
    CHECK_INT(blends[0], (NJD_SOURCE_COLOR << 8) | NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1],
              (NJD_DESTINATION_COLOR << 8) | NJD_COLOR_BLENDING_INVSRCALPHA);
    CHECK_INT(blends[2], (NJD_SOURCE_COLOR << 8) | NJD_COLOR_BLENDING_ONE);
    CHECK_INT(blends[3], (NJD_DESTINATION_COLOR << 8) | NJD_COLOR_BLENDING_ONE);
    CHECK_INT(port_wide_anchor, WIDE_MIDDLE);
}

TEST(cut_ends_of_the_frame_and_fill)
{
    life_gauge_units = 3;
    /* 83 pixels: five frames and a 3 pixel end */
    life_gauge_length = 2.6F;
    /* 9 pixels: no whole fill, a 9 pixel end */
    life_gauge_filled = 0.3F;
    life_gauge_draw(&task);
    CHECK_INT(draw_count, 1 + 1 + 5 + 1 + 1 + 1);
    check_draw(6, PIECE_FRAME, 508.0F, 48.0F, -3.0F, ALPHA_COLOR);
    check_draw(7, PIECE_FRAME_END, 505.0F, 48.0F, -3.0F, ALPHA_COLOR);
    CHECK_FLOAT(draws[7].sx, 3.0F);
    CHECK_FLOAT(draws[7].u1, (28 - 3) * 256 / 64);
    check_draw(8, PIECE_CAP, 493.0F, 48.0F, -3.0F, ALPHA_COLOR);
    check_draw(9, PIECE_FILL_END, 579.0F, 55.0F, -2.0F, ALPHA_COLOR);
    CHECK_FLOAT(draws[9].sx, 9.0F);
    CHECK_FLOAT(draws[9].u1, (16 - 9) * 256 / 64);
}

TEST(piece_boundaries)
{
    static const struct {
        Float units;
        int whole;
        int end;
    } lengths[] = {{0.0F, 0, 0},     {15.0F / 32, 0, 15}, {16.0F / 32, 1, 0},
                   {17.0F / 32, 1, 1}, {31.0F / 32, 1, 15}, {1.0F, 2, 0},
                   {-0.5F, 0, 0}};
    int i;

    for (i = 0; i < 7; i++) {
        int k;
        int frames = 0;
        int ends = 0;
        int fills = 0;
        int fill_ends = 0;

        draw_count = 0;
        life_gauge_units = 1;
        life_gauge_length = lengths[i].units;
        life_gauge_filled = lengths[i].units;
        life_gauge_draw(&task);
        for (k = 0; k < draw_count; k++) {
            frames += draws[k].n == PIECE_FRAME;
            ends += draws[k].n == PIECE_FRAME_END;
            fills += draws[k].n == PIECE_FILL;
            fill_ends += draws[k].n == PIECE_FILL_END;
            if (draws[k].n == PIECE_FRAME_END) {
                CHECK_FLOAT(draws[k].sx, lengths[i].end);
            }
            if (draws[k].n == PIECE_FILL_END) {
                CHECK_FLOAT(draws[k].sx, lengths[i].end);
            }
        }
        CHECK_INT(frames, lengths[i].whole);
        CHECK_INT(fills, lengths[i].whole);
        CHECK_INT(ends, lengths[i].end > 0);
        CHECK_INT(fill_ends, lengths[i].end > 0);
    }
}

TEST(the_label_sits_above_the_bars_left_end)
{
    static const int units[] = {0, 1, 5, 18};
    int i;

    for (i = 0; i < 4; i++) {
        draw_count = 0;
        life_gauge_units = (Sint8)units[i];
        life_gauge_length = 0.0F;
        life_gauge_filled = 0.0F;
        life_gauge_draw(&task);
        CHECK_FLOAT(draws[0].x, 576.0F - (32.0F * units[i]));
        CHECK_INT(draw_count, 3);
        CHECK_FLOAT(draws[2].x, 576.0F);
    }
}

TEST(no_draw_after_a_frames_first_step_or_with_the_hud_hidden)
{
    life_gauge_units = 2;
    life_gauge_length = 2.0F;
    frame_step = 1;
    life_gauge_draw(&task);
    frame_step = 0;
    hud_hidden = -1;
    life_gauge_draw(&task);
    CHECK_INT(draw_count, 0);
    CHECK_INT(blend_count, 0);
    hud_hidden = 1;
    life_gauge_draw(&task);
    CHECK(draw_count > 0);
    draw_count = 0;
    hud_hidden = 0;
    life_gauge_draw(&task);
    CHECK(draw_count > 0);
}

TEST(each_step_draws)
{
    life_gauge_create(0, 0, 1);
    task.step(&task);
    CHECK_INT(draw_count, 5);
    work.mode = 9;
    draw_count = 0;
    task.step(&task);
    CHECK_INT(draw_count, 5);
}

TEST(the_data)
{
    CHECK_INT(life_gauge_texanim_count, PIECES);
    CHECK_INT(sizeof dat_8c5a6be0, 92);
    CHECK_INT(sizeof life_gauge_textures / sizeof life_gauge_textures[0], 2);
}
