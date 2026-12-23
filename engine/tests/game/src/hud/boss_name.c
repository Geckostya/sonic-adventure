/* the boss's name, src/hud/boss_name.c: each character's square in
 * b32ascii, the centering, the delay, a letter every 20 steps with each
 * boss stage's click and none for a space, the hold, the fade and what it
 * frees, and the draw of the letters typed so far. an empty name, which no
 * caller passes, types one letter past its squares: a case pins it */
#include "check.h"

#include <stdlib.h>
#include <string.h>

#include "hud/boss_name.c"

/* ---- the fakes ------------------------------------------------------------ */

static struct task task;
static struct task_work work;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 1);
    CHECK(step == boss_name_step);
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    task.work = &work;
    task.step = step;
    return &task;
}

static struct task *killed;

void task_kill(struct task *t)
{
    killed = t;
}

/* the heap: blocks from an arena whose bytes start as 0xa5 */
static Uint8 arena[4096];
static int arena_used;
static void *freed[4];
static int frees;

void *heap_alloc(int size)
{
    void *block = &arena[arena_used];

    CHECK(size >= 0);
    arena_used += (size + 15) & ~15;
    CHECK(arena_used <= (int)sizeof arena - 64);
    return block;
}

void *heap_calloc(int count, int size)
{
    void *block = heap_alloc(count * size);

    memset(block, 0, count * size);
    return block;
}

void heap_free(void *block)
{
    freed[frees++ & 3] = block;
}

static Uint16 stage_act_now;

Uint16 stage_get_stage_act(void)
{
    return stage_act_now;
}

static int clicks[64];
static int click_count;

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    clicks[click_count++ & 63] = se;
    return 0;
}

static struct {
    NJS_TEXANIM *tanim;
    Float x, y, pri;
    Uint32 attr;
    Float alpha;
} draws[64];
static int draw_count;
static Float color_alpha = -1.0F;
static NJS_TEXLIST *texture;

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sp, &boss_name_sprite);
    CHECK_INT(n, 0);
    draws[draw_count & 63].tanim = sp->tanim;
    draws[draw_count & 63].x = sp->p.x;
    draws[draw_count & 63].y = sp->p.y;
    draws[draw_count & 63].pri = pri;
    draws[draw_count & 63].attr = attr;
    draws[draw_count++ & 63].alpha = color_alpha;
}

void njSetConstantMaterial(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 1.0F);
    CHECK_FLOAT(mat->g, 1.0F);
    CHECK_FLOAT(mat->b, 1.0F);
    color_alpha = mat->a;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture = texlist;
    return 1;
}

#define NAME ((struct boss_name *)task.extra)

static void setup(void)
{
    memset(arena, 0xa5, sizeof arena);
}

/* step until n letters show; give the steps */
static int steps_to(int n)
{
    int steps = 0;

    while (NAME->shown < n && steps < 10000) {
        task.step(&task);
        steps++;
    }
    return steps;
}

/* ---- the squares ------------------------------------------------------------ */

static void check_square(const NJS_TEXANIM *letter, int square)
{
    int left = (square % 8) * 32;
    int top = (square / 8) * 32;

    CHECK_INT(letter->sx, 32);
    CHECK_INT(letter->sy, 32);
    CHECK_INT(letter->cx, 0);
    CHECK_INT(letter->cy, 0);
    CHECK_INT(letter->u1, left);
    CHECK_INT(letter->v1, top);
    CHECK_INT(letter->u2, left + 31);
    CHECK_INT(letter->v2, top + 31);
}

TEST(each_characters_square)
{
    static const struct {
        char c;
        int square;
    } squares[] = {{'0', 0},   {'9', 9},   {'A', 10},  {'H', 17},  {'Z', 35},
                   {'a', 36},  {'z', 61},  {'{', 62},  {'|', 63},  {'}', 63},
                   {' ', 63},  {'/', 63},  {':', 63},  {'@', 63},  {'[', 63},
                   {'`', 63},  {'-', 63},  {'~', 63},  {'\x7f', 63}, {'\x80', 63}};
    int i;

    for (i = 0; i < 20; i++) {
        char text[2] = {squares[i].c, '\0'};

        setup();
        boss_name_create(text, 0, 0, 0);
        check_square(&NAME->letters[0], squares[i].square);
    }
}

TEST(a_name_keeps_its_own_copy)
{
    char text[] = "CHAOS";
    int i;

    setup();
    boss_name_create(text, 10, 20, 5);
    text[0] = 'X';
    CHECK_STR(NAME->text, "CHAOS");
    CHECK(NAME->text != text);
    CHECK_INT(NAME->length, 5);
    CHECK_INT(NAME->shown, 0);
    for (i = 0; i < 5; i++) {
        check_square(&NAME->letters[i], "CHAOS"[i] - 'A' + 10);
    }
    CHECK_FLOAT(work.pos.x, 10.0F);
    CHECK_FLOAT(work.pos.y, 20.0F);
    CHECK_INT(VARS(&work)->steps, 6);
}

TEST(a_negative_x_centers)
{
    static const struct {
        const char *text;
        int x;
        Float at;
    } names[] = {{"E", -1, 304.0F},
                 {"EGG", -100, 272.0F},
                 {"CHAOS 0", -1, 208.0F},
                 {"EGG HORNET", 0, 0.0F},
                 {"EGG HORNET", 1, 1.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        setup();
        boss_name_create(names[i].text, names[i].x, 7, 0);
        CHECK_FLOAT(work.pos.x, names[i].at);
        CHECK_FLOAT(work.pos.y, 7.0F);
    }
}

/* ---- the typing ------------------------------------------------------------- */

TEST(the_first_letter_after_the_delay_then_one_every_20_steps)
{
    static const int delays[] = {0, 1, 30};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        stage_act_now = STAGE_ACT(STAGE_CHAOS0, 0);
        boss_name_create("ABC", 0, 0, delays[i]);
        CHECK_INT(steps_to(1), delays[i] + 1);
        CHECK_INT(work.mode, BOSS_NAME_TYPE);
        CHECK_INT(steps_to(2), LETTER_STEPS);
        CHECK_INT(steps_to(3), LETTER_STEPS);
        CHECK_INT(work.mode, BOSS_NAME_WHOLE);
    }
}

TEST(the_init_reads_the_stage_and_act)
{
    setup();
    stage_act_now = STAGE_ACT(STAGE_CHAOS7, 1);
    boss_name_create("A", 0, 0, 3);
    task.step(&task);
    CHECK_INT(boss_name_stage, STAGE_CHAOS7);
    CHECK_INT(boss_name_act, 1);
    CHECK_INT(work.mode, BOSS_NAME_TYPE);
    CHECK_INT(VARS(&work)->steps, 3);
    /* a later stage change does not count */
    stage_act_now = STAGE_ACT(STAGE_CHAOS0, 0);
    task.step(&task);
    CHECK_INT(boss_name_stage, STAGE_CHAOS7);
}

TEST(each_boss_stages_click)
{
    static const struct {
        int stage, act, se;
    } stages[] = {
        {STAGE_CHAOS0, 0, SE_LETTER_CHAOS0},
        {STAGE_CHAOS2, 0, SE_LETTER_CHAOS0},
        {STAGE_CHAOS4, 0, SE_LETTER_CHAOS4},
        {STAGE_CHAOS6, 1, SE_LETTER_CHAOS6},
        {STAGE_CHAOS7, 0, SE_LETTER_CHAOS7},
        {STAGE_CHAOS7, 1, SE_LETTER_CHAOS7_2},
        {STAGE_CHAOS7, 2, SE_LETTER_CHAOS7_2},
        {STAGE_MOUNTAIN, 2, SE_LETTER_MOUNTAIN},
        {STAGE_EGGMOBILE1, 0, SE_LETTER_EGGMOBILE1},
        {STAGE_EGGMOBILE2, 0, SE_LETTER_EGGMOBILE2},
        {STAGE_EGGMOBILE3, 0, SE_LETTER_EGGMOBILE3},
    };
    int i;

    for (i = 0; i < 11; i++) {
        setup();
        click_count = 0;
        stage_act_now = (Uint16)STAGE_ACT(stages[i].stage, stages[i].act);
        boss_name_create("AB", 0, 0, 0);
        steps_to(2);
        CHECK_INT(click_count, 2);
        CHECK_INT(clicks[0], stages[i].se);
        CHECK_INT(clicks[1], stages[i].se);
    }
}

TEST(other_stages_click_nothing)
{
    static const int stages[] = {STAGE_BEACH, STAGE_E101, STAGE_TWINKLE,
                                 STAGE_STATION_SQUARE};
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        stage_act_now = (Uint16)STAGE_ACT(stages[i], 0);
        boss_name_create("AB", 0, 0, 0);
        steps_to(2);
    }
    CHECK_INT(click_count, 0);
}

TEST(a_space_clicks_nothing_and_draws_nothing)
{
    setup();
    stage_act_now = STAGE_ACT(STAGE_CHAOS4, 0);
    boss_name_create("A B", 100, 50, 0);
    steps_to(3);
    CHECK_INT(click_count, 2);
    draw_count = 0;
    task.step(&task);
    CHECK_INT(draw_count, 2);
    CHECK_FLOAT(draws[0].x, 100.0F);
    CHECK_PTR(draws[0].tanim, &NAME->letters[0]);
    /* the space still moves the next letter on */
    CHECK_FLOAT(draws[1].x, 164.0F);
    CHECK_PTR(draws[1].tanim, &NAME->letters[2]);
}

/* each letter's own click is for itself, not the one before it: spaces at
 * the end click nothing, after two letters that each clicked */
TEST(trailing_spaces_click_nothing)
{
    setup();
    stage_act_now = STAGE_ACT(STAGE_CHAOS4, 0);
    boss_name_create("AB  ", 100, 50, 0);
    steps_to(5);
    CHECK_INT(click_count, 2);
}

/* ---- the hold and the fade --------------------------------------------------- */

TEST(the_whole_name_holds_120_steps)
{
    int steps;

    setup();
    boss_name_create("AB", 0, 0, 0);
    steps_to(2);
    CHECK_INT(work.mode, BOSS_NAME_WHOLE);
    CHECK_FLOAT(boss_name_color.a, 1.0F);
    task.step(&task);
    CHECK_INT(work.mode, BOSS_NAME_HOLD);
    CHECK_INT(VARS(&work)->steps, HOLD_STEPS);
    for (steps = 0; work.mode == BOSS_NAME_HOLD && steps < 1000; steps++) {
        task.step(&task);
    }
    CHECK_INT(steps, HOLD_STEPS);
    CHECK_INT(work.mode, BOSS_NAME_FADE);
}

TEST(the_fade_takes_30_steps_and_frees_the_name)
{
    Float alpha = 1.0F;
    char *text;
    NJS_TEXANIM *letters;
    int steps = 0;

    setup();
    boss_name_create("EGG", 5, 6, 0);
    text = NAME->text;
    letters = NAME->letters;
    steps_to(3);
    task.step(&task);
    work.mode = BOSS_NAME_FADE;
    while (killed == NULL && steps < 100) {
        draw_count = 0;
        task.step(&task);
        steps++;
        alpha -= 1.0F / FADE_STEPS;
        if (killed == NULL) {
            CHECK_FLOAT(boss_name_color.a, alpha);
            CHECK_INT(draw_count, 3);
            CHECK_INT(draws[0].attr, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
            CHECK_FLOAT(draws[0].alpha, alpha);
        }
    }
    CHECK(steps >= 30 && steps <= 31);
    CHECK_PTR(killed, &task);
    CHECK_INT(draw_count, 0);
    CHECK_INT(frees, 2);
    CHECK_PTR(freed[0], text);
    CHECK_PTR(freed[1], letters);
}

/* the fade ends on the step that leaves the name clear, not after it:
 * from just one step's worth, at exactly 0 */
TEST(a_fade_that_reaches_exactly_clear_ends_there)
{
    setup();
    boss_name_create("EGG", 5, 6, 0);
    steps_to(3);
    task.step(&task);
    work.mode = BOSS_NAME_FADE;
    boss_name_color.a = 1.0F / FADE_STEPS;
    draw_count = 0;
    task.step(&task);
    CHECK_FLOAT(boss_name_color.a, 0.0F);
    CHECK_PTR(killed, &task);
    CHECK_INT(draw_count, 0);
}

/* and a hair over one step's worth leaves one more step drawn */
TEST(a_fade_short_of_clear_draws_on)
{
    setup();
    boss_name_create("EGG", 5, 6, 0);
    steps_to(3);
    task.step(&task);
    work.mode = BOSS_NAME_FADE;
    boss_name_color.a = (1.0F / FADE_STEPS) + 0.001F;
    draw_count = 0;
    task.step(&task);
    CHECK(killed == NULL);
    CHECK_INT(draw_count, 3);
}

TEST(the_next_name_starts_opaque)
{
    setup();
    boss_name_color.a = 0.0F;
    boss_name_create("A", 0, 0, 0);
    task.step(&task);
    CHECK_FLOAT(boss_name_color.a, 1.0F);
}

/* ---- the draw --------------------------------------------------------------- */

TEST(the_letters_typed_so_far)
{
    int i;

    setup();
    boss_name_create("CHAOS", 64, 96, 0);
    for (i = 1; i <= 5; i++) {
        int k;

        steps_to(i);
        draw_count = 0;
        task.step(&task);
        CHECK_INT(draw_count, i);
        for (k = 0; k < i; k++) {
            CHECK_FLOAT(draws[k].x, 64.0F + (32.0F * k));
            CHECK_FLOAT(draws[k].y, 96.0F);
            CHECK_FLOAT(draws[k].pri, 0.0F);
            CHECK_INT(draws[k].attr, NJD_SPRITE_ALPHA);
            CHECK_PTR(draws[k].tanim, &NAME->letters[k]);
        }
    }
    CHECK_PTR(texture, &b32ascii_texlist);
    /* before the first letter, nothing */
    setup();
    boss_name_create("CHAOS", 64, 96, 5);
    draw_count = 0;
    task.step(&task);
    CHECK_INT(draw_count, 0);
}

TEST(a_letters_width_moves_the_next)
{
    setup();
    boss_name_create("AB", 0, 0, 0);
    NAME->letters[0].sx = 10;
    steps_to(2);
    draw_count = 0;
    task.step(&task);
    CHECK_FLOAT(draws[1].x, 10.0F);
}

TEST(an_empty_name_types_past_its_squares)
{
    /* @bug memory: the first letter shows before the length is tested, so
     * an empty name draws one square past its zero-long array, the next
     * block's bytes */
    setup();
    stage_act_now = STAGE_ACT(STAGE_CHAOS0, 0);
    boss_name_create("", 0, 0, 0);
    CHECK_INT(NAME->length, 0);
    task.step(&task);
    CHECK_INT(NAME->shown, 1);
    CHECK_INT(work.mode, BOSS_NAME_WHOLE);
    /* the text's '\0' is no space: it clicks and draws */
    CHECK_INT(click_count, 1);
    CHECK_INT(draw_count, 1);
    CHECK_PTR(draws[0].tanim, NAME->letters);
}

TEST(the_data)
{
    CHECK_INT(b32ascii_textures[0].attr, NJD_TEXATTR_GLOBALINDEX);
    CHECK_INT(b32ascii_textures[0].texaddr, 400999);
    CHECK_FLOAT(boss_name_color.r, 1.0F);
    CHECK_FLOAT(boss_name_color.a, 1.0F);
}
