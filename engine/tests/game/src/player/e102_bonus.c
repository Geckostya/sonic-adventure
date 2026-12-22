/* src/player/e102_bonus.c: E-102's time bonuses, and his cubes' strips */
#include <stdlib.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "player/e102_bonus.c"

static struct task tasks[8];
static struct bonus_work works[8];
static int made, room, destroys, beeps, goes, seconds, draws, frees;
static struct task *destroyed;
static Bool no_memory;
static struct {
    int number;
    Float x, y, sx, sy, pri;
} sprites[16];
static Float material[4];

static struct task *make(void (*step)(struct task *of))
{
    if (made >= room) {
        return NULL;
    }
    memset(&tasks[made], 0, sizeof tasks[0]);
    memset(&works[made], 0, sizeof works[0]);
    tasks[made].work = (struct task_work *)&works[made];
    tasks[made].step = step;
    return &tasks[made++];
}

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *of))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, step == tally_step ? 1 : 2);
    return make(step);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *of),
                               struct task *parent)
{
    struct task *task = make(step);

    CHECK_INT(flags, TASK_WORK);
    if (task != NULL) {
        task->parent = parent;
    }
    return task;
}

void task_destroy(struct task *of)
{
    destroyed = of;
    destroys++;
}

void *heap_calloc(int count, int size)
{
    return no_memory ? NULL : calloc(count, size);
}

void *heap_alloc(int size)
{
    return malloc(size);
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    free(mem);
    frees++;
}

void time_add_seconds(int more)
{
    seconds += more;
}

int sound_play(int se, int id, int priority, int volume)
{
    if (se == SE_BEEP) {
        beeps++;
    } else {
        CHECK_INT(se, SE_BONUS_GOES);
        goes++;
    }
    return 0;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    material[0] = a;
    material[1] = r;
    material[2] = g;
    material[3] = b;
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sp, &e102time_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK(draws < 16);
    sprites[draws].number = n;
    sprites[draws].x = sp->p.x;
    sprites[draws].y = sp->p.y;
    sprites[draws].sx = sp->sx;
    sprites[draws].sy = sp->sy;
    sprites[draws++].pri = pri;
}

static struct task *run;

static void step(int times)
{
    while (times-- > 0) {
        draws = 0;
        run->step(run);
    }
}

static void setup(void)
{
    made = 0;
    room = 8;
    frame_step = 0;
    hud_hidden = 0;
    e102_time_runs = TRUE;
}

/* a volley bonus of shots shots, past its first step */
static void volley(int shots)
{
    setup();
    run = task_create(TASK_WORK, 2, e102_bonus_step);
    works[0].volley[VOLLEY_SHOTS] = shots;
    step(1);
}

#define EXTRA ((struct bonus_extra *)run->extra)
#define TIME_EXTRA ((struct time_bonus_extra *)run->extra)

TEST(two_digits_draw_side_by_side)
{
    e102time_sprite.p.x = 100.0F;
    e102time_sprite.p.y = 50.0F;
    e102_draw_two_digits(47);
    CHECK_INT(draws, 2);
    CHECK_INT(sprites[0].number, 4);
    CHECK_FLOAT(sprites[0].x, 100.0F);
    CHECK_INT(sprites[1].number, 7);
    CHECK_FLOAT(sprites[1].x, 124.0F);
    CHECK_FLOAT(sprites[1].pri, -2.0F);
    CHECK_FLOAT(e102time_sprite.p.x, 148.0F);
    draws = 0;
    e102_draw_two_digits(5);
    CHECK_INT(sprites[0].number, 0);
    CHECK_INT(sprites[1].number, 5);
}

TEST(a_number_is_centered_and_leaves_the_scale_at_1)
{
    NJS_POINT3 pos = {200.0F, 100.0F, 0.0F};

    draw_number(7, &pos, 2.0F);
    CHECK_INT(draws, 1);
    CHECK_FLOAT(sprites[0].x, 200.0F);
    CHECK_NEAR(sprites[0].y, 100.0F - 14.4F, 0.001F);
    CHECK_FLOAT(sprites[0].sx, 2.0F);
    CHECK_FLOAT(sprites[0].sy, 2.0F);
    CHECK_FLOAT(e102time_sprite.sx, 1.0F);
    CHECK_FLOAT(e102time_sprite.sy, 1.0F);
    CHECK_FLOAT(material[0], 1.0F);
    CHECK_FLOAT(material[2], 1.0F);
    CHECK_FLOAT(material[3], 0.0F);
    draws = 0;
    draw_number(10, &pos, 1.0F);
    CHECK_INT(draws, 2);
    CHECK_INT(sprites[0].number, 0);
    CHECK_FLOAT(sprites[0].x, 212.0F);
    CHECK_INT(sprites[1].number, 1);
    CHECK_FLOAT(sprites[1].x, 188.0F);
    draws = 0;
    draw_number(100, &pos, 1.0F);
    CHECK_INT(draws, 3);
    CHECK_FLOAT(sprites[0].x, 224.0F);
    CHECK_FLOAT(sprites[2].x, 176.0F);
    draws = 0;
    draw_number(0, &pos, 1.0F);
    CHECK_INT(draws, 0);
}

TEST(a_tally_adds_a_second_every_4_steps_then_runs_the_time)
{
    setup();
    run = task_create(TASK_WORK, 1, tally_step);
    TALLY(run->work)->seconds = 3;
    e102_time_runs = FALSE;
    step(1);
    CHECK_INT(seconds, 1);
    step(3);
    CHECK_INT(seconds, 1);
    step(1);
    CHECK_INT(seconds, 2);
    step(3);
    CHECK_INT(destroys, 0);
    CHECK_INT(e102_time_runs, FALSE);
    step(1);
    CHECK_INT(seconds, 3);
    CHECK_INT(beeps, 3);
    CHECK_INT(destroys, 1);
    CHECK_INT(e102_time_runs, TRUE);
}

TEST(a_tally_of_nothing_ends_at_once)
{
    setup();
    run = task_create(TASK_WORK, 1, tally_step);
    e102_time_runs = FALSE;
    step(1);
    CHECK_INT(seconds, 0);
    CHECK_INT(beeps, 0);
    CHECK_INT(destroys, 1);
    CHECK_INT(e102_time_runs, TRUE);
}

TEST(a_volley_stops_the_time_and_waits_300_steps_for_a_hit)
{
    volley(2);
    CHECK_INT(e102_time_runs, FALSE);
    CHECK_PTR(volley_bonus, run);
    CHECK_FLOAT(works[0].pos.x, BONUS_X);
    CHECK_FLOAT(works[0].pos.y, BONUS_Y);
    CHECK_INT(draws, 0);
    step(298);
    CHECK_INT(works[0].mode, BONUS_WAIT);
    step(1);
    CHECK_INT(works[0].mode, BONUS_END);
}

TEST(a_hit_counts_only_with_a_shot_to_land)
{
    volley(0);
    works[0].volley[VOLLEY_HITS] = 1;
    step(1);
    CHECK_INT(works[0].mode, BONUS_WAIT);
    works[0].volley[VOLLEY_SHOTS] = 1;
    step(1);
    CHECK_INT(works[0].mode, BONUS_HIT);
    step(1);
    CHECK_INT(works[0].mode, BONUS_PULSING);
    CHECK_INT(works[0].volley[VOLLEY_HITS], 0);
    CHECK_INT(works[0].volley[VOLLEY_SHOTS], 0);
    CHECK_INT(EXTRA->total, 1);
    CHECK_INT(EXTRA->waited, 0);
}

TEST(each_hit_is_worth_a_second_more_up_to_5)
{
    static const int totals[] = {1, 3, 6, 10, 15, 20, 25};
    int i;

    volley(8);
    for (i = 0; i < 7; i++) {
        works[0].volley[VOLLEY_HITS] = 1;
        step(1);
        CHECK_INT(works[0].mode, BONUS_HIT);
        step(1);
        CHECK_INT(EXTRA->total, totals[i]);
        step(13);
        CHECK_INT(works[0].mode, BONUS_PULSING);
        step(1);
        CHECK_INT(works[0].mode, BONUS_WAIT);
    }
    works[0].volley[VOLLEY_HITS] = 1;
    step(16);
    /* no shot is left */
    CHECK_INT(works[0].mode, BONUS_END);
}

TEST(a_volley_leaves_after_60_steps_and_tallies_its_seconds)
{
    int steps = 0;

    volley(1);
    works[0].volley[VOLLEY_HITS] = 1;
    step(16);
    CHECK_INT(works[0].mode, BONUS_END);
    step(59);
    CHECK_INT(works[0].mode, BONUS_PAUSE);
    step(1);
    CHECK_INT(works[0].mode, BONUS_LEAVE);
    step(1);
    CHECK_FLOAT(works[0].pos.x, BONUS_X - 14.0F);
    CHECK_FLOAT(works[0].pos.y, BONUS_Y - 3.0F);
    CHECK_NEAR(works[0].scale, 1.15F * 29.0F / 30.0F, 0.001F);
    while (destroys == 0 && steps++ < 60) {
        step(1);
    }
    CHECK_NEAR(steps, 29, 1);
    CHECK_PTR(destroyed, run);
    CHECK_INT(made, 2);
    CHECK_INT(TALLY(tasks[1].work)->seconds, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(seconds, 0);
}

static int late(int shots)
{
    volley(shots);
    works[0].mode = BONUS_LEAVE;
    works[0].scale = 0.0F;
    step(1);
    return TALLY(tasks[1].work)->seconds;
}

TEST(up_to_6_late_shots_count_as_hits)
{
    CHECK_INT(late(0), 0);
    CHECK_INT(late(1), 1);
    CHECK_INT(late(5), 15);
    CHECK_INT(late(6), 20);
    CHECK_INT(late(7), 20);
}

TEST(a_volleys_end_runs_the_time_and_forgets_it)
{
    volley(1);
    CHECK(run->destructor != NULL);
    run->destructor(run);
    CHECK_PTR(volley_bonus, NULL);
    CHECK_INT(e102_time_runs, TRUE);
}

TEST(a_volley_with_no_memory_ends)
{
    no_memory = TRUE;
    volley(1);
    CHECK_INT(destroys, 1);
    CHECK_INT(draws, 0);
}

/* the sign as a volley of total seconds shows it, in no pulse */
static Float sign(int total)
{
    volley(1);
    works[0].flags = BONUS_SHOWN;
    works[0].scale = 1.0F;
    EXTRA->total = total;
    draws = 0;
    run->draw(run);
    CHECK_INT(sprites[0].number, E102TIME_GETSECBG);
    CHECK_FLOAT(sprites[0].pri, -3.0F);
    CHECK_FLOAT(sprites[0].x, BONUS_X);
    CHECK_FLOAT(sprites[0].y, BONUS_Y);
    CHECK_FLOAT(sprites[0].sx, sprites[0].sy);
    return sprites[0].sx;
}

TEST(a_sign_grows_with_its_seconds)
{
    CHECK_FLOAT(sign(5), 1.0F);
    CHECK_FLOAT(sign(6), 1.25F);
    CHECK_FLOAT(sign(14), 1.25F);
    CHECK_FLOAT(sign(15), 1.5F);
    CHECK_FLOAT(sign(24), 1.5F);
    CHECK_FLOAT(sign(25), 1.75F);
    CHECK_FLOAT(sign(99), 1.75F);
    CHECK_NEAR(sign(100), 1.75F * 1.15F, 0.001F);
    /* its digits don't take the last growth */
    CHECK_FLOAT(sprites[1].sx, 1.75F);
}

TEST(a_sign_swells_by_half_in_the_middle_of_its_pulse)
{
    sign(1);
    EXTRA->pulse = 7;
    draws = 0;
    run->draw(run);
    CHECK_NEAR(sprites[0].sx, 1.0F + (0.5F * 0.9945F), 0.001F);
}

TEST(a_sign_shows_once_a_frame_when_shown_and_with_the_hud)
{
    sign(1);
    frame_step = 1;
    draws = 0;
    run->draw(run);
    CHECK_INT(draws, 0);
    frame_step = 0;
    works[0].flags = 0;
    run->draw(run);
    CHECK_INT(draws, 0);
    works[0].flags = BONUS_SHOWN;
    hud_hidden = -1;
    step(1);
    CHECK_INT(draws, 0);
    hud_hidden = 0;
    step(1);
    CHECK_INT(draws, 2);
}

TEST(a_hit_makes_a_volley_or_joins_the_one_running)
{
    setup();
    e102_bonus_hit(0);
    CHECK_INT(made, 1);
    CHECK(tasks[0].step == e102_bonus_step);
    CHECK_INT(works[0].volley[VOLLEY_HITS], 1);
    CHECK_INT(works[0].volley[VOLLEY_SHOTS], 0);
    run = &tasks[0];
    step(1);
    e102_bonus_hit(0);
    CHECK_INT(made, 1);
    CHECK_INT(works[0].volley[VOLLEY_HITS], 2);
    CHECK_INT(seconds, 0);
}

TEST(a_hit_with_no_task_is_worth_a_second_at_once)
{
    setup();
    room = 0;
    e102_bonus_hit(0);
    CHECK_INT(seconds, 1);
    CHECK_INT(beeps, 1);
    e102_bonus_count(NULL);
    CHECK_INT(seconds, 2);
    CHECK_INT(beeps, 2);
}

TEST(a_counted_hit_brings_its_own_shot_unless_its_bonus_is_named)
{
    setup();
    e102_bonus_count(NULL);
    CHECK_INT(works[0].volley[VOLLEY_HITS], 1);
    CHECK_INT(works[0].volley[VOLLEY_SHOTS], 1);
    run = &tasks[0];
    step(1);
    e102_bonus_count(NULL);
    CHECK_INT(made, 1);
    CHECK_INT(works[0].volley[VOLLEY_SHOTS], 2);
    e102_bonus_count(&tasks[0]);
    CHECK_INT(works[0].volley[VOLLEY_HITS], 3);
    CHECK_INT(works[0].volley[VOLLEY_SHOTS], 2);
}

static struct task parent;

static void time_bonus(void)
{
    setup();
    e102_time_bonus_create(&parent);
    run = &tasks[0];
    CHECK_PTR(run->parent, &parent);
    CHECK_PTR(time_bonus_task, run);
    step(1);
}

static void give(int more)
{
    TIME_EXTRA->pending += more;
    TIME_EXTRA->ready = 1;
}

TEST(the_time_bonus_idles_until_it_is_ready)
{
    time_bonus();
    step(10);
    CHECK_INT(works[0].mode, TIME_BONUS_IDLE);
    CHECK_INT(draws, 0);
    CHECK_INT(e102_time_runs, TRUE);
    give(3);
    step(1);
    CHECK_INT(works[0].mode, TIME_BONUS_RESTART);
    CHECK_INT(e102_time_runs, FALSE);
    CHECK_FLOAT(works[0].pos.x, BONUS_X);
    CHECK_FLOAT(works[0].pos.y, BONUS_Y);
}

TEST(the_time_bonus_counts_a_second_every_2_steps_of_its_pulse)
{
    time_bonus();
    give(10);
    step(2);
    CHECK_INT(TIME_EXTRA->count, 1);
    step(1);
    CHECK_INT(TIME_EXTRA->count, 1);
    step(1);
    CHECK_INT(TIME_EXTRA->count, 2);
    step(11);
    CHECK_INT(works[0].mode, TIME_BONUS_COUNT);
    step(1);
    CHECK_INT(works[0].mode, TIME_BONUS_HOLD);
    CHECK_INT(TIME_EXTRA->ready, 0);
    /* a pulse has room for 8, and the rest wait for the next */
    CHECK_INT(TIME_EXTRA->count, 8);
    CHECK_INT(TIME_EXTRA->pending, 2);
    give(0);
    step(2);
    CHECK_INT(TIME_EXTRA->count, 9);
}

TEST(the_time_bonus_holds_240_steps_and_shrinks_into_a_tally)
{
    int steps = 0;

    time_bonus();
    give(2);
    step(16);
    CHECK_INT(works[0].mode, TIME_BONUS_HOLD);
    step(239);
    CHECK_INT(works[0].mode, TIME_BONUS_HOLD);
    CHECK_INT(goes, 0);
    CHECK_INT(draws, 2);
    step(1);
    CHECK_INT(works[0].mode, TIME_BONUS_LEAVE);
    CHECK_INT(goes, 1);
    step(1);
    CHECK_FLOAT(works[0].pos.x, BONUS_X - 14.0F);
    CHECK_FLOAT(works[0].pos.y, BONUS_Y - 3.0F);
    while (made == 1 && steps++ < 60) {
        step(1);
    }
    CHECK_NEAR(steps, 29, 1);
    CHECK_INT(TALLY(tasks[1].work)->seconds, 2);
    CHECK_INT(works[0].mode, TIME_BONUS_IDLE);
    CHECK_INT(draws, 0);
    CHECK_INT(destroys, 0);
}

TEST(more_seconds_as_the_sign_leaves_cut_it_short)
{
    time_bonus();
    give(2);
    step(16 + 240 + 1);
    give(1);
    step(1);
    CHECK_INT(made, 2);
    CHECK_INT(TALLY(tasks[1].work)->seconds, 2);
    CHECK_INT(works[0].mode, TIME_BONUS_IDLE);
    /* and a new sign starts from nothing */
    step(2);
    CHECK_INT(TIME_EXTRA->count, 1);
    CHECK_FLOAT(works[0].scale, BONUS_SCALE);
}

TEST(the_time_bonus_sign_grows_as_a_volleys_does)
{
    static const struct {
        int count;
        Float scale;
    } signs[] = {{5, 1.0F},  {6, 1.25F},  {14, 1.25F}, {15, 1.5F},
                 {24, 1.5F}, {25, 1.75F}, {99, 1.75F}, {100, 1.75F * 1.15F}};
    unsigned i;

    time_bonus();
    works[0].flags = BONUS_SHOWN;
    works[0].scale = 1.0F;
    for (i = 0; i < sizeof signs / sizeof signs[0]; i++) {
        TIME_EXTRA->count = signs[i].count;
        draws = 0;
        run->draw(run);
        CHECK_NEAR(sprites[0].sx, signs[i].scale, 0.001F);
        CHECK_NEAR(sprites[0].sy, signs[i].scale, 0.001F);
    }
    TIME_EXTRA->count = 1;
    TIME_EXTRA->pulse = 7;
    draws = 0;
    run->draw(run);
    CHECK_NEAR(sprites[0].sx, 1.0F + (0.5F * 0.9945F), 0.001F);
    frame_step = 1;
    draws = 0;
    run->draw(run);
    CHECK_INT(draws, 0);
}

TEST(the_time_bonus_hides_with_the_hud)
{
    time_bonus();
    give(1);
    hud_hidden = -1;
    step(2);
    CHECK_INT(draws, 0);
    CHECK_INT(works[0].flags & BONUS_SHOWN, 0);
    hud_hidden = 0;
    step(1);
    CHECK_INT(draws, 2);
    CHECK_INT(works[0].flags & BONUS_SHOWN, BONUS_SHOWN);
    run->destructor(run);
    CHECK_PTR(time_bonus_task, NULL);
}

TEST(the_strips_lay_out_each_edges_two_ends)
{
    struct lockon_strip inner, outer;
    int i;

    for (i = 0; i < 8; i++) {
        cube_corners[i].x = i;
        cube_red[i].color = 100 + i;
        cube_yellow[i].color = 200 + i;
    }
    for (i = 0; i < CUBE_EDGES * 2; i++) {
        cube_edges[i] = (i * 3) % 8;
    }
    e102_make_strips(&inner, &outer);
    CHECK_INT(inner.lines.num, 24);
    CHECK_PTR(inner.lines.tex, NULL);
    CHECK_INT(outer.lines.num, 24);
    CHECK(inner.lines.p != outer.lines.p);
    for (i = 0; i < 24; i++) {
        CHECK_FLOAT(inner.lines.p[i].x, (i * 3) % 8);
        CHECK_FLOAT(outer.lines.p[i].x, (i * 3) % 8);
        CHECK_INT(inner.lines.col[i].color, 100 + ((i * 3) % 8));
        CHECK_INT(outer.lines.col[i].color, 200 + ((i * 3) % 8));
    }
    /* the cubes themselves stay unbuilt */
    CHECK_PTR(inner_cube.lines.p, NULL);
    e102_free_strips(&inner, &outer);
    CHECK_INT(frees, 4);
}

static NJS_POINT3COL *line_drawn;
static Uint32 line_attr;

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, CUBE_EDGES);
    line_drawn = p;
    line_attr = attr;
}

TEST(a_strip_draws_an_edge_for_each_pair)
{
    struct lockon_strip strip = inner_cube;

    e102_draw_strip(&strip, 0x1234);
    CHECK_PTR(line_drawn, &strip.lines);
    CHECK_INT(line_attr, 0x1234);
}
