/* modules/sboard/gate_combo.c: more points for each sand gate in a row */
#include "check.h"

#include "sboard/gate_combo.c"

#include "src/object/objects.h"

static struct unit combo;
static int scored;
static int glyphs;
static struct {
    int texture;
    Float x, y, pri;
} glyph[4];

#define RECORD ((struct gate_combo_record *)combo.task.motion)

struct task *act_task_create(const struct task_desc *desc, void *arg)
{
    unit_init(&combo);
    desc->init(&combo.task, arg);
    return &combo.task;
}

void score_add(int points)
{
    scored = points;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    CHECK(glyphs < 4);
    glyph[glyphs].texture = gate_combo_frame.texid;
    glyph[glyphs].x = sprite->p.x;
    glyph[glyphs].y = sprite->p.y;
    glyph[glyphs++].pri = pri;
}

void njColorBlendingMode(Int target, Int mode)
{
}

static void step(int steps)
{
    while (steps--) {
        glyphs = 0;
        gate_combo_step(&combo.task);
    }
}

TEST(with_no_combo_each_gate_is_ten)
{
    gate_combo_add();
    CHECK_INT(scored, 10);
    gate_combo_add();
    CHECK_INT(scored, 10);
}

TEST(each_gate_in_a_row_is_ten_more_up_to_fifty)
{
    int gate;

    CHECK_PTR(gate_combo_create(), &combo.task);
    for (gate = 1; gate <= 55; gate++) {
        gate_combo_add();
        CHECK_INT(scored, 10 * (gate < 50 ? gate : 50));
    }
}

TEST(three_seconds_end_it)
{
    gate_combo_create();
    gate_combo_add();
    step(COMBO_STEPS);
    gate_combo_add(); /* just in time */
    CHECK_INT(scored, 20);
    step(COMBO_STEPS);
    CHECK_INT(RECORD->count, 2);
    step(1);
    CHECK_INT(RECORD->count, 0);
    gate_combo_add();
    CHECK_INT(scored, 10);
}

TEST(one_digit_stands_where_the_last_of_two_does)
{
    gate_combo_create();
    step(1);
    CHECK_INT(glyphs, 0);
    RECORD->count = 9;
    RECORD->steps = 5;
    step(1);
    CHECK_INT(glyphs, 2);
    CHECK_INT(glyph[0].texture, COMBO_TIMES);
    CHECK_FLOAT(glyph[0].x, 560.0F);
    CHECK_INT(glyph[1].texture, 9);
    CHECK_FLOAT(glyph[1].x, 592.0F);
    RECORD->count = 10;
    step(1);
    CHECK_INT(glyphs, 3);
    CHECK_FLOAT(glyph[0].x, 528.0F);
    CHECK_INT(glyph[1].texture, 1);
    CHECK_FLOAT(glyph[1].x, 560.0F);
    CHECK_INT(glyph[2].texture, 0);
    CHECK_FLOAT(glyph[2].x, 592.0F);
    CHECK_FLOAT(glyph[2].y, 32.0F);
    /* no two side by side share a depth */
    CHECK(glyph[0].pri != glyph[1].pri && glyph[1].pri != glyph[2].pri);
}

TEST(it_draws_once_a_frame_and_not_with_the_hud_hidden)
{
    gate_combo_create();
    gate_combo_add();
    frame_step = 1;
    step(1);
    CHECK_INT(glyphs, 0);
    frame_step = 0;
    hud_hidden = -1;
    step(1);
    CHECK_INT(glyphs, 0);
    hud_hidden = 0;
    step(1);
    CHECK_INT(glyphs, 2);
}

TEST(only_its_own_end_forgets_it)
{
    struct unit older;

    gate_combo_create();
    unit_init(&older);
    gate_combo_destroy(&older.task);
    CHECK_PTR(gate_combo, RECORD);
    gate_combo_destroy(&combo.task);
    CHECK_PTR(gate_combo, NULL);
}
