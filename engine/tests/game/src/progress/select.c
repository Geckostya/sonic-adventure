/* the stage select, src/progress/select.c: its start, its step and the
 * pads' quit, the fade in from the stage it starts on, the character
 * chooser and its wrap, the rows in three columns and every way the cursor
 * moves and wraps between them, the pick, the fade out and the end, and
 * what it prints */
#include "check.h"

#include <string.h>

#include "progress/select.c"

/* ---- the fakes ------------------------------------------------------------- */

static struct task the_task;
static struct task_work the_work;
static Uint16 created_flags;
static int created_level;
static void (*created_step)(struct task *task);

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    created_flags = flags;
    created_level = level;
    created_step = step;
    memset(&the_task, 0, sizeof the_task);
    memset(&the_work, 0, sizeof the_work);
    the_task.work = &the_work;
    the_task.step = step;
    return &the_task;
}

static int step_alls;

/* the selector is the only task */
void task_step_all(void)
{
    step_alls++;
    if (the_task.step != NULL) {
        the_task.step(&the_task);
    }
}

static Bool quit;

Bool pad_quit_pressed(int unused)
{
    (void)unused;
    return quit;
}

/* fade_in_step and fade_out_step's results, a call at a time; past the
 * script they give the last */
static Sint16 fade_ins[16];
static int fade_in_count;
static int fade_in_calls;
static Sint16 fade_outs[16];
static int fade_out_count;
static int fade_out_calls;

Sint16 fade_in_step(void)
{
    int at = fade_in_calls++;

    if (fade_in_count == 0) {
        return 0;
    }
    return at < fade_in_count ? fade_ins[at] : fade_ins[fade_in_count - 1];
}

Sint16 fade_out_step(void)
{
    int at = fade_out_calls++;

    if (fade_out_count == 0) {
        return 0;
    }
    return at < fade_out_count ? fade_outs[at] : fade_outs[fade_out_count - 1];
}

static Uint16 stage_act_now = STAGE_ACT(STAGE_WINDY, 2);

Uint16 stage_get_stage_act(void)
{
    return stage_act_now;
}

static int character_set = -1;

void set_character(Sint16 character)
{
    character_set = character;
}

static int stage_set[2] = {-1, -1};

void stage_set_stage_act(Uint8 stage, Uint8 act)
{
    stage_set[0] = stage;
    stage_set[1] = act;
}

static Uint32 back_colors[3];

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    back_colors[0] = col1;
    back_colors[1] = col2;
    back_colors[2] = col3;
}

static NJS_TEXLIST *loaded;
static NJS_TEXLIST *released;
static int releases;

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    loaded = texlist;
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    released = texlist;
    releases++;
    return 1;
}

/* what was printed: each location, color and text */
struct printed {
    Int loc;
    Uint32 color;
    char text[32];
};
static struct printed prints[256];
static int print_count;
static Uint32 print_color;

void njPrintColor(Uint32 color)
{
    print_color = color;
}

void njPrintC(Int loc, const char *s)
{
    struct printed *p = &prints[print_count++ & 255];

    p->loc = loc;
    p->color = print_color;
    strncpy(p->text, s, sizeof p->text - 1);
}

/* the rows' names as printed: each location and stage */
static Int names_at[128];
static Sint16 names_of[128];
static int name_count;

void debug_print_stage_name(Int loc, Sint16 stage_act)
{
    names_at[name_count & 127] = loc;
    names_of[name_count++ & 127] = stage_act;
}

/* ---- helpers --------------------------------------------------------------- */

static void prints_clear(void)
{
    print_count = 0;
    name_count = 0;
}

/* start the select and step it to picking */
static struct task *to_pick(void)
{
    stage_select_start();
    fade_ins[0] = 1;
    fade_ins[1] = 0;
    fade_ins[2] = 0;
    fade_ins[3] = 1;
    fade_in_count = 4;
    fade_in_calls = 0;
    stage_select_step(); /* the black holds */
    stage_select_step(); /* the textures load */
    stage_select_step(); /* the fade */
    stage_select_step(); /* done */
    CHECK_INT(the_work.mode, SELECT_PICK);
    prints_clear();
    return &the_task;
}

static void press(Uint32 buttons)
{
    pad_press_live[0] = buttons;
    stage_select_step();
    pad_press_live[0] = 0;
}

static int row(void)
{
    return VARS(&the_work)->row;
}

/* ---- start and step ---------------------------------------------------------- */

TEST(start_creates_the_selector)
{
    select_result = 5;
    stage_select_start();
    CHECK_INT(created_flags, TASK_WORK);
    CHECK_INT(created_level, 1);
    CHECK(created_step == select_step);
    CHECK_INT(stub_calls("heap_init"), 1);
    CHECK_INT(stub_calls("task_init"), 1);
    CHECK_INT(stub_calls("pad_disable"), 1);
    CHECK_INT(select_result, 0);
    CHECK_INT(select_character_count, 6);
}

TEST(step_scans_steps_and_returns_the_result)
{
    stage_select_start();
    CHECK_INT(stage_select_step(), 0);
    CHECK_INT(stub_calls("pad_scan"), 1);
    CHECK_INT(step_alls, 1);
    select_result = SELECT_STEP_PICKED;
    CHECK_INT(stage_select_step(), SELECT_STEP_PICKED);
    CHECK_INT(stub_calls("task_destroy_all"), 0);
}

TEST(the_pads_quit_resets)
{
    stage_select_start();
    select_result = SELECT_STEP_PICKED;
    quit = TRUE;
    CHECK_INT(stage_select_step(), SELECT_STEP_RESET);
    CHECK_INT(stub_calls("task_destroy_all"), 1);
}

/* ---- the fade in ------------------------------------------------------------- */

TEST(fade_in_waits_for_the_black_then_starts_from_the_current_stage)
{
    stage_select_start();
    fade_ins[0] = 1;
    fade_ins[1] = 1;
    fade_ins[2] = 0;
    fade_ins[3] = 0;
    fade_in_count = 4;
    the_task.step(&the_task);
    CHECK_INT(stub_calls("fade_in_start"), 1);
    CHECK_INT(the_work.mode, SELECT_WAIT);
    /* a wait prints nothing */
    CHECK_INT(name_count, 0);
    the_task.step(&the_task);
    CHECK_INT(the_work.mode, SELECT_WAIT);
    CHECK_PTR(loaded, NULL);
    stage_act_now = STAGE_ACT(STAGE_CASINO, 3);
    the_task.step(&the_task);
    CHECK_INT(the_work.mode, SELECT_FADE_IN);
    CHECK_PTR(loaded, &select_character_texlist);
    CHECK_INT(select_stage, STAGE_CASINO);
    CHECK_INT(select_act, 3);
    CHECK_INT(back_colors[0], 0xff000040);
    CHECK_INT(back_colors[1], 0xff100060);
    CHECK_INT(back_colors[2], 0xff002078);
    CHECK_INT(name_count, 79);
    CHECK_INT(stub_calls("fade_in_start"), 1);
}

TEST(fade_in_steps_the_children_until_it_ends)
{
    stage_select_start();
    the_work.mode = SELECT_FADE_IN;
    fade_ins[0] = 0;
    fade_ins[1] = 0;
    fade_ins[2] = 1;
    fade_in_count = 3;
    the_task.step(&the_task);
    the_task.step(&the_task);
    CHECK_INT(the_work.mode, SELECT_FADE_IN);
    CHECK_INT(stub_calls("pad_enable"), 0);
    the_task.step(&the_task);
    CHECK_INT(the_work.mode, SELECT_PICK);
    CHECK_INT(stub_calls("pad_enable"), 1);
    CHECK_INT(stub_calls("task_step_children"), 3);
}

/* ---- the character ----------------------------------------------------------- */

TEST(b_and_x_choose_the_character_and_wrap)
{
    static const struct {
        Uint32 button;
        int submode;
    } presses[] = {
        {PDD_DGT_TB, 1}, {PDD_DGT_TB, 2}, {PDD_DGT_TB, 3}, {PDD_DGT_TB, 4},
        {PDD_DGT_TB, 5}, {PDD_DGT_TB, 0}, {PDD_DGT_TX, 5}, {PDD_DGT_TX, 4},
        {PDD_DGT_TB | PDD_DGT_TX, 3},
    };
    int i;

    to_pick();
    for (i = 0; i < 9; i++) {
        press(presses[i].button);
        CHECK_INT(the_work.submode, presses[i].submode);
    }
}

TEST(the_chooser_prints_the_name_between_arrows)
{
    static const char *names[] = {" SONIC  ", " MILES  ", "KNUCKLES",
                                  "  BIG   ", "  AMY   ", " E_102  "};
    int i;

    to_pick();
    for (i = 0; i < 6; i++) {
        the_work.submode = (Sint8)i;
        prints_clear();
        press(0);
        CHECK_INT(prints[0].loc, NJM_LOCATION(25, 27));
        CHECK_INT(prints[0].color, COLOR_ARROWS);
        CHECK_STR(prints[0].text, "<-X        B->");
        CHECK_INT(prints[1].loc, NJM_LOCATION(28, 27));
        CHECK_INT(prints[1].color, COLOR_TEXT);
        CHECK_STR(prints[1].text, names[i]);
    }
}

TEST(a_submode_out_of_range_wraps)
{
    to_pick();
    the_work.submode = 6;
    press(0);
    CHECK_INT(the_work.submode, 0);
    the_work.submode = 100;
    press(0);
    CHECK_INT(the_work.submode, 0);
    the_work.submode = -1;
    press(0);
    CHECK_INT(the_work.submode, 5);
    the_work.submode = -100;
    press(0);
    CHECK_INT(the_work.submode, 5);
}

/* ---- the rows ----------------------------------------------------------------- */

TEST(up_and_down_move_a_row_and_wrap)
{
    to_pick();
    press(PDD_DGT_KD);
    CHECK_INT(row(), 1);
    press(PDD_DGT_KU);
    press(PDD_DGT_KU);
    CHECK_INT(row(), 78);
    press(PDD_DGT_KD);
    CHECK_INT(row(), 0);
    /* down wins over up and the others */
    press(PDD_DGT_KD | PDD_DGT_KU | PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(row(), 1);
    press(PDD_DGT_KU | PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(row(), 0);
    press(PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(row(), 79 - 23 - 28 + 28);
}

TEST(left_and_right_move_a_column)
{
    /* a row r: right gives r + 28 while below 79, else wraps to the first
     * column, past the short third column's 23 rows */
    static const struct {
        int from;
        int right;
        int left;
    } moves[] = {
        {0, 28, 56},   {1, 29, 57},   {22, 50, 78},  {23, 51, 23 + 28},
        {27, 55, 27 + 28}, {28, 56, 0}, {50, 78, 22}, {51, 23, 23},
        {55, 27, 27},  {56, 0, 28},   {78, 22, 50},
    };
    int i;

    to_pick();
    for (i = 0; i < (int)(sizeof moves / sizeof moves[0]); i++) {
        VARS(&the_work)->row = (Sint8)moves[i].from;
        press(PDD_DGT_KR);
        CHECK_INT(row(), moves[i].right);
        VARS(&the_work)->row = (Sint8)moves[i].from;
        press(PDD_DGT_KL);
        CHECK_INT(row(), moves[i].left);
    }
}

TEST(column_moves_stay_on_a_row_property)
{
    int from;

    to_pick();
    for (from = 0; from < 79; from++) {
        int r;

        VARS(&the_work)->row = (Sint8)from;
        press(PDD_DGT_KR);
        r = row();
        CHECK(r >= 0 && r < 79);
        CHECK_INT(r % 28, from % 28);
        VARS(&the_work)->row = (Sint8)from;
        press(PDD_DGT_KL);
        r = row();
        CHECK(r >= 0 && r < 79);
        CHECK_INT(r % 28, from % 28);
        /* three rights from a row the third column has come back */
        if (from % 28 < 23) {
            VARS(&the_work)->row = (Sint8)from;
            press(PDD_DGT_KR);
            press(PDD_DGT_KR);
            press(PDD_DGT_KR);
            CHECK_INT(row(), from);
        }
    }
}

TEST(a_row_out_of_range_wraps)
{
    to_pick();
    VARS(&the_work)->row = 79;
    press(0);
    CHECK_INT(row(), 0);
    VARS(&the_work)->row = 127;
    press(0);
    CHECK_INT(row(), 0);
    VARS(&the_work)->row = -1;
    press(0);
    CHECK_INT(row(), 78);
}

TEST(the_chosen_row_sets_the_stage_and_act)
{
    static const struct {
        int row;
        int stage;
        int act;
    } rows[] = {
        {0, STAGE_PRACTICE, 0},     {1, STAGE_BEACH, 0},
        {25, STAGE_ICECAP, 3},      {29, STAGE_CASINO, 3},
        {41, STAGE_CHAOS6, 1},      {54, STAGE_STATION_SQUARE, 5},
        {66, STAGE_EGG_CARRIER_INSIDE, 5}, {70, STAGE_MYSTIC_RUINS, 3},
        {78, STAGE_ALIFE_RACE, 0},
    };
    int i;

    to_pick();
    for (i = 0; i < 9; i++) {
        VARS(&the_work)->row = (Sint8)rows[i].row;
        press(0);
        CHECK_INT(select_stage, rows[i].stage);
        CHECK_INT(select_act, rows[i].act);
    }
}

TEST(the_rows_print_in_three_columns_with_the_cursor)
{
    int i;

    to_pick();
    VARS(&the_work)->row = 30;
    press(0);
    CHECK_INT(name_count, 79);
    for (i = 0; i < 79; i++) {
        int column = 1 + 12 * (i / 28);
        int line = 1 + i % 28;

        CHECK_INT(names_at[i], NJM_LOCATION(column + 1, line));
        CHECK_INT(names_of[i],
                  (select_rows[i].stage << 8) | select_rows[i].act);
    }
    /* the arrows, the name, then the cursor */
    CHECK_INT(print_count, 3);
    CHECK_INT(prints[2].loc, NJM_LOCATION(13, 3));
    CHECK_INT(prints[2].color, COLOR_CURSOR);
    CHECK_STR(prints[2].text, "@");
    CHECK_INT(print_color, COLOR_TEXT);
}

/* ---- the pick ----------------------------------------------------------------- */

TEST(a_choose_button_picks_the_character_stage_and_act)
{
    to_pick();
    pad_choose_buttons = PDD_DGT_TA | PDD_DGT_ST;
    the_work.submode = 3;
    VARS(&the_work)->row = 13;
    press(0);
    press(PDD_DGT_ST);
    CHECK_INT(the_work.mode, SELECT_FADE_OUT);
    CHECK_INT(character_set, CHARACTER_BIG);
    CHECK_INT(stage_set[0], STAGE_MOUNTAIN);
    CHECK_INT(stage_set[1], 0);
    CHECK_INT(stub_calls("fade_out_start"), 1);
    /* the pick ignores B and X in the same press */
    CHECK_INT(the_work.submode, 3);
}

TEST(the_pick_sets_the_rows_stage_from_before_the_press)
{
    to_pick();
    pad_choose_buttons = PDD_DGT_TA;
    VARS(&the_work)->row = 13;
    press(0);
    press(PDD_DGT_TA | PDD_DGT_KD);
    CHECK_INT(stage_set[0], STAGE_MOUNTAIN);
    CHECK_INT(stage_set[1], 0);
    CHECK_INT(row(), 14);
    CHECK_INT(select_act, 1);
}

TEST(each_character_picks)
{
    static const int characters[] = {CHARACTER_SONIC, CHARACTER_TAILS,
                                     CHARACTER_KNUCKLES, CHARACTER_BIG,
                                     CHARACTER_AMY, CHARACTER_E102};
    int i;

    pad_choose_buttons = PDD_DGT_TA;
    for (i = 0; i < 6; i++) {
        to_pick();
        the_work.submode = (Sint8)i;
        press(PDD_DGT_TA);
        CHECK_INT(character_set, characters[i]);
    }
}

TEST(the_fade_out_ends_the_select)
{
    to_pick();
    pad_choose_buttons = PDD_DGT_TA;
    press(PDD_DGT_TA);
    fade_outs[0] = 0;
    fade_outs[1] = 0;
    fade_outs[2] = 1;
    fade_out_count = 3;
    CHECK_INT(stage_select_step(), 0);
    CHECK_INT(stage_select_step(), 0);
    CHECK_INT(stub_calls("pad_disable"), 1 + 2);
    CHECK_INT(the_work.mode, SELECT_FADE_OUT);
    name_count = 0;
    stage_select_step();
    CHECK_INT(the_work.mode, SELECT_DONE);
    CHECK_INT(select_result, SELECT_STEP_PICKED);
    CHECK_PTR(released, &select_character_texlist);
    CHECK_INT(stub_calls("task_destroy_all"), 1);
    /* the end prints nothing */
    CHECK_INT(name_count, 0);
    CHECK_INT(stage_select_step(), SELECT_STEP_PICKED);
}

TEST(done_ends_again_each_step)
{
    stage_select_start();
    the_work.mode = SELECT_DONE;
    the_task.step(&the_task);
    the_task.step(&the_task);
    CHECK_INT(select_result, SELECT_STEP_PICKED);
    CHECK_INT(releases, 2);
    CHECK_INT(stub_calls("task_destroy_all"), 2);
    CHECK_INT(name_count, 0);
}

TEST(the_tables)
{
    int i;
    int j;

    CHECK_INT(select_rows[0].stage, STAGE_PRACTICE);
    CHECK_INT(select_rows[78].stage, STAGE_ALIFE_RACE);
    /* each row once */
    for (i = 0; i < 79; i++) {
        for (j = 0; j < i; j++) {
            CHECK(select_rows[i].stage != select_rows[j].stage ||
                  select_rows[i].act != select_rows[j].act);
        }
    }
    CHECK_INT(select_characters[3], CHARACTER_BIG);
    CHECK_INT(select_characters[5], CHARACTER_E102);
}
