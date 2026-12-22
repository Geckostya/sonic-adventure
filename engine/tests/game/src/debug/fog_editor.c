/* src/debug/fog_editor.c: the editor of an act's fog */
#include "check.h"

#include "debug/fog_editor.c"

#include "src/debug/console.h"

static char calls[256];
static Uint8 tables[3 * FOG_TABLE_ENTRIES];
static Uint32 color;
static Float density;
static int taken, fog_switches;

static struct {
    NJS_POINT2 p[4];
    Uint32 col[4];
    Uint32 attr;
} quads[256];
static int quad_count;
static struct {
    NJS_POINT2 p[2];
} graph[FOG_TABLE_ENTRIES];
static int graph_lines;

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    int i;

    CHECK_INT(n, 4);
    CHECK_INT(p->num, 4);
    CHECK_PTR(p->tex, NULL);
    CHECK_FLOAT(pri, -1.0F);
    for (i = 0; i < 4; i++) {
        quads[quad_count & 255].p[i] = p->p[i];
        quads[quad_count & 255].col[i] = p->col[i].color;
    }
    quads[quad_count++ & 255].attr = attr;
}

void njDrawLine2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 1);
    CHECK_INT(p->num, 2);
    CHECK_PTR(p->tex, NULL);
    CHECK_FLOAT(pri, -0.5F);
    CHECK_INT(p->col[0].color, 0xffc0c0c0);
    CHECK_INT(p->col[1].color, 0xffc0c0c0);
    graph[graph_lines].p[0] = p->p[0];
    graph[graph_lines++].p[1] = p->p[1];
}

void njFogDisable(void)
{
    CHECK_INT(fog_switches++ & 1, 0);
}

void njFogEnable(void)
{
    CHECK_INT(fog_switches++ & 1, 1);
}

void editor_take_buttons(int port, Uint32 buttons)
{
    CHECK_INT(port, 0);
    CHECK_INT(buttons, PDD_DGT_TL | PDD_DGT_TR | PDD_DGT_TX | PDD_DGT_TY |
                           PDD_DGT_ST | PDD_DGT_TA | PDD_DGT_TB);
    taken++;
}

void host_save_file(const char *name, void *src, int size)
{
    CHECK_PTR(src, tables);
    CALL("save %s %d;", name, size);
}

Sint32 host_load_file(const char *name, void *dest)
{
    CHECK_PTR(dest, tables);
    CALL("load %s;", name);
    return 0;
}

static int step(Uint32 on, Uint32 press)
{
    pad_put(0, on, press);
    pad_records[0] = pads[0];
    console_clear();
    quad_count = graph_lines = 0;
    return fog_editor_exec();
}

static void steps(int count, Uint32 on)
{
    while (count-- > 0) {
        step(on, 0);
    }
}

static void open_editor(void)
{
    fog_editor_set_tables(tables, 3);
    fog_editor_set_color(&color);
    fog_editor_set_density(&density);
    fog_editor_init();
    CHECK_INT(step(0, 0), 0);
    CHECK_INT(taken, 0);
}

TEST(pages_turn_round_with_x_and_the_last_leaves)
{
    open_editor();
    step(0, 0);
    CHECK_INT(taken, 1);
    CHECK_SHOWN(1, 23, "FOG:");
    step(0, PDD_DGT_KU);
    CHECK_INT(fog_page, FOG_PAGE_EDIT);
    step(PDD_DGT_TX, PDD_DGT_KU);
    CHECK_SHOWN(10, 20, "PRESS \"A\" TO EXIT");
    step(PDD_DGT_TX, PDD_DGT_KU);
    CHECK_SHOWN(10, 22, "SAVE < [FILE] > LOAD");
    step(PDD_DGT_TX, PDD_DGT_KD);
    step(PDD_DGT_TX, PDD_DGT_KD);
    CHECK_SHOWN(1, 23, "FOG:");
    step(PDD_DGT_TX, PDD_DGT_KU);
    CHECK_INT(step(0, PDD_DGT_TA), 0);
    CHECK_INT(step(0, 0), -1);
    /* it opens again on its first page */
    CHECK_INT(step(0, 0), 0);
    CHECK_INT(fog_page, FOG_PAGE_EDIT);
}

TEST(files_save_and_load_on_a_second_press)
{
    open_editor();
    step(PDD_DGT_TX, PDD_DGT_KD);
    step(0, PDD_DGT_KL);
    CHECK_INT(fog_file_choice, 0);
    step(PDD_DGT_TX, PDD_DGT_KL);
    step(0, 0);
    CHECK_SHOWN(10, 22, "< [SAVE ?]  ");
    step(PDD_DGT_TX, PDD_DGT_KR);
    CHECK_CALLS("");
    step(PDD_DGT_TX, PDD_DGT_KR);
    step(0, 0);
    CHECK_SHOWN(10, 22, "  [LOAD ?] >");
    step(PDD_DGT_TX, PDD_DGT_KL);
    CHECK_CALLS("");
    step(PDD_DGT_TX, PDD_DGT_KL);
    step(PDD_DGT_TX, PDD_DGT_KL);
    CHECK_CALLS("save FOG_MR02.bin 384;");
    step(PDD_DGT_TX, PDD_DGT_KR);
    step(PDD_DGT_TX, PDD_DGT_KR);
    CHECK_CALLS("load FOG_MR02.bin;");
    CHECK_INT(fog_file_choice, 0);
}

TEST(tables_and_editors_turn_round)
{
    open_editor();
    step(PDD_DGT_TX, PDD_DGT_KL);
    CHECK_INT(fog_table_index, 2);
    CHECK_SHOWN(5, 26, "02");
    step(PDD_DGT_TX, PDD_DGT_KR);
    CHECK_INT(fog_table_index, 0);
    step(PDD_DGT_TX, PDD_DGT_TA);
    CHECK_INT(fog_editing, FOG_EDIT_COLOR);
    /* A takes the step from a direction */
    step(PDD_DGT_TX, PDD_DGT_TA | PDD_DGT_KR);
    CHECK_INT(fog_editing, FOG_EDIT_DENSITY);
    CHECK_INT(fog_table_index, 0);
    step(PDD_DGT_TX, PDD_DGT_TA);
    CHECK_INT(fog_editing, FOG_EDIT_LEVELS);
}

TEST(the_cursor_moves_at_once_waits_and_repeats)
{
    open_editor();
    step(PDD_DGT_KR, 0);
    CHECK_INT(fog_cursor, 4);
    steps(7, PDD_DGT_KR);
    CHECK_INT(fog_cursor, 4);
    steps(3, PDD_DGT_KR);
    CHECK_INT(fog_cursor, 16);
    step(0, 0);
    step(PDD_DGT_KR | PDD_DGT_TR, 0);
    CHECK_INT(fog_cursor, 17);
    step(0, 0);
    step(PDD_DGT_KL, 0);
    CHECK_INT(fog_cursor, 13);
    /* it goes round, and back from the last by three */
    fog_cursor = 2;
    step(0, 0);
    step(PDD_DGT_KL, 0);
    CHECK_INT(fog_cursor, 127);
    step(0, 0);
    step(PDD_DGT_KL, 0);
    CHECK_INT(fog_cursor, 124);
    step(0, 0);
    step(PDD_DGT_KR, 0);
    CHECK_INT(fog_cursor, 0);
}

TEST(levels_change_at_the_cursor_or_all_together)
{
    open_editor();
    fog_table_index = 1;
    fog_cursor = 5;
    step(PDD_DGT_TA | PDD_DGT_KU, 0);
    CHECK_INT(tables[128 + 5], 4);
    CHECK_INT(tables[128 + 4], 0);
    CHECK_INT(tables[5], 0);
    steps(7, PDD_DGT_TA | PDD_DGT_KU);
    CHECK_INT(tables[128 + 5], 4);
    steps(2, PDD_DGT_TA | PDD_DGT_KU);
    CHECK_INT(tables[128 + 5], 12);
    step(PDD_DGT_TA, 0);
    step(PDD_DGT_TA | PDD_DGT_TR | PDD_DGT_KD, 0);
    CHECK_INT(tables[128 + 5], 11);
    step(PDD_DGT_TA, 0);
    tables[128 + 9] = 254;
    step(PDD_DGT_TA | PDD_DGT_TL | PDD_DGT_KU, 0);
    CHECK_INT(tables[128 + 5], 15);
    CHECK_INT(tables[128], 4);
    CHECK_INT(tables[128 + 127], 4);
    CHECK_INT(tables[128 + 9], 255);
    CHECK_INT(tables[256], 0);
    step(PDD_DGT_TA, 0);
    tables[128 + 9] = 3;
    step(PDD_DGT_TA | PDD_DGT_TL | PDD_DGT_KD, 0);
    CHECK_INT(tables[128 + 9], 0);
    CHECK_INT(tables[128 + 5], 11);
    CHECK_INT(fog_cursor, 5);
}

TEST(a_marked_span_is_drawn_straight)
{
    open_editor();
    tables[4] = 10;
    tables[12] = 50;
    tables[13] = 99;
    fog_cursor = 4;
    step(0, 0);
    step(0, PDD_DGT_ST);
    CHECK_INT(fog_marking, 1);
    CHECK_SHOWN(2, 21, "04");
    fog_cursor = 12;
    step(PDD_DGT_ST, 0);
    CHECK_SHOWN(4, 21, ">");
    CHECK_SHOWN(5, 21, "0c");
    CHECK_INT(tables[8], 0);
    step(0, 0);
    CHECK_INT(tables[4], 10);
    CHECK_INT(tables[5], 15);
    CHECK_INT(tables[8], 30);
    CHECK_INT(tables[11], 45);
    CHECK_INT(tables[12], 50);
    CHECK_INT(tables[13], 99);
    CHECK_INT(fog_mark, 12);
    /* back from the mark, downward */
    step(0, PDD_DGT_ST);
    fog_cursor = 8;
    tables[10] = 0;
    step(0, 0);
    CHECK_INT(tables[10], 40);
}

TEST(holding_a_drops_the_mark)
{
    open_editor();
    fog_cursor = 4;
    step(0, PDD_DGT_ST);
    fog_cursor = 12;
    tables[12] = 80;
    step(PDD_DGT_TA, 0);
    CHECK_INT(tables[8], 0);
    CHECK_INT(fog_marking, 0);
    CHECK_INT(fog_mark, 12);
}

TEST(color_changes_by_the_channels_held)
{
    open_editor();
    fog_editing = FOG_EDIT_COLOR;
    color = 0x00102030;
    step(PDD_DGT_KU, 0);
    CHECK_INT(color, 0x00102030);
    step(PDD_DGT_TY | PDD_DGT_KU, 0);
    CHECK_INT(color, 0xff182030);
    steps(7, PDD_DGT_TY | PDD_DGT_KU);
    CHECK_INT(color, 0xff182030);
    step(PDD_DGT_TY | PDD_DGT_KU, 0);
    CHECK_INT(color, 0xff202030);
    step(PDD_DGT_TB, 0);
    step(PDD_DGT_TB | PDD_DGT_TA | PDD_DGT_TR | PDD_DGT_KD, 0);
    CHECK_INT(color, 0xff201f2f);
    step(PDD_DGT_TB, 0);
    color = 0xffff04fc;
    step(PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_TA | PDD_DGT_KU, 0);
    CHECK_INT(color, 0xffff0cff);
    step(PDD_DGT_TB, 0);
    color = 0xff030201;
    step(PDD_DGT_TY | PDD_DGT_TB | PDD_DGT_TA | PDD_DGT_KD, 0);
    CHECK_INT(color, 0xff000000);
    fog_editor_set_color(NULL);
    fog_edit_color();
}

TEST(density_changes_by_a_digit)
{
    static const Float down[] = {100.0F, 10.0F, 1.0F, 0.1F, 0.01F, 0.01F};
    static const int places[] = {3, 2, 1, -1, -2, -2};
    static const Float up[] = {0.1F, 1.0F, 10.0F, 100.0F, 1000.0F, 1000.0F};
    static const int up_places[] = {-1, 1, 2, 3, 4, 4};
    int i;

    open_editor();
    fog_editing = FOG_EDIT_DENSITY;
    step(PDD_DGT_KU, 0);
    CHECK_FLOAT(density, 1.0F);
    step(PDD_DGT_KU, 0);
    CHECK_FLOAT(density, 2.0F);
    step(PDD_DGT_KD, 0);
    CHECK_FLOAT(density, 1.0F);
    for (i = 0; i < 3; i++) {
        step(0, PDD_DGT_KL);
    }
    CHECK_FLOAT(fog_delta, 1000.0F);
    for (i = 0; i < 6; i++) {
        step(0, PDD_DGT_KR);
        CHECK_FLOAT(fog_delta, down[i]);
        CHECK_INT(fog_digit, places[i]);
    }
    for (i = 0; i < 6; i++) {
        step(0, PDD_DGT_KL);
        CHECK_FLOAT(fog_delta, up[i]);
        CHECK_INT(fog_digit, up_places[i]);
    }
    fog_editor_set_density(NULL);
    fog_tables = NULL;
    step(PDD_DGT_KU, 0);
    CHECK_FLOAT(density, 1.0F);
}

TEST(the_edited_digit_blinks)
{
    Float value = -2400.0F;
    int i;

    for (i = 1; i < 16; i++) {
        fog_print_value(&value, 1, 1, 1);
        CHECK_SHOWN(1, 1, "-2400.0");
    }
    fog_print_value(&value, 1, 1, 1);
    CHECK_SHOWN(1, 1, "-240 .0");
    fog_print_value(&value, 1, 1, 0);
    CHECK_SHOWN(1, 1, "-2400.0");
    value = 12.34F;
    fog_print_value(&value, 1, 1, 0);
    CHECK_SHOWN(1, 1, "12.3");
}

TEST(the_page_draws_the_table)
{
    int i;

    open_editor();
    color = 0xff123456;
    density = 5.0F;
    for (i = 0; i < 128; i++) {
        tables[i] = (Uint8)(i * 2);
    }
    fog_cursor = 16;
    step(0, 0);
    CHECK_INT(fog_switches, 2);
    CHECK_SHOWN(5, 23, "20");
    CHECK_SHOWN(5, 26, "00");
    CHECK_SHOWN(1, 22, "LINEAR");
    CHECK_SHOWN(28, 22, "12");
    CHECK_SHOWN(28, 23, "34");
    CHECK_SHOWN(28, 24, "56");
    CHECK_SHOWN_IN(26, 22, 0xffbf0000);
    CHECK_SHOWN_IN(26, 23, 0xff00bf00);
    CHECK_SHOWN_IN(26, 24, 0xff0000bf);
    CHECK_SHOWN(30, 26, "05.0");
    CHECK_SHOWN(2, 21, "");
    CHECK_INT(print_color, 0xffffffff);
    /* the graph, a line from each level to the next */
    CHECK_INT(graph_lines, 127);
    CHECK_FLOAT(graph[0].p[0].x, 128.0F);
    CHECK_FLOAT(graph[0].p[0].y, 432.0F);
    CHECK_FLOAT(graph[126].p[0].x, 380.0F);
    CHECK_FLOAT(graph[126].p[1].x, 382.0F);
    CHECK_FLOAT(graph[126].p[1].y, 432.0F - (254 >> 2));
    /* five boxes, 127 grays, then five more */
    CHECK_INT(quad_count, 5 + 127 + 5);
    CHECK_FLOAT(quads[4].p[0].x, 160.0F);
    CHECK_FLOAT(quads[4].p[1].x, 161.0F);
    CHECK_FLOAT(quads[4].p[0].y, 432.0F);
    CHECK_FLOAT(quads[4].p[2].y, 368.0F);
    CHECK_INT(quads[2].attr, NJD_DRAW_NORMAL);
    CHECK_INT(quads[3].attr, NJD_FILL);
    /* each gray is of the level before it, so the last never shows */
    CHECK_INT(quads[5].col[0], 0xff000000);
    CHECK_INT(quads[5].col[2], 0xff000000);
    CHECK_INT(quads[6].col[2], 0xff010101);
    CHECK_INT(quads[131].col[2], 0xff000000 | (252 * 255 >> 8) * 0x010101);
    CHECK_FLOAT(quads[131].p[2].x, 382.0F);
    CHECK_FLOAT(quads[131].p[2].y, 366.0F);
    CHECK_FLOAT(quads[131].p[3].y, 354.0F);
    CHECK_INT(quads[134].col[0], 0xff123456);
    CHECK_FLOAT(quads[134].p[0].x, 488.0F);
    CHECK_FLOAT(quads[134].p[2].y, 392.0F);
    fog_marking = 1;
    step(PDD_DGT_ST, 0);
    CHECK_INT(quad_count, 7 + 127 + 5);
}

/* CHECK a box: its corners go round from x0, y0, each with its color */
static void check_box(int i, Float x0, Float y0, Float x1, Float y1, Uint32 a,
                      Uint32 b, Uint32 c, Uint32 d)
{
    CHECK_FLOAT(quads[i].p[0].x, x0);
    CHECK_FLOAT(quads[i].p[0].y, y0);
    CHECK_FLOAT(quads[i].p[1].x, x1);
    CHECK_FLOAT(quads[i].p[1].y, y0);
    CHECK_FLOAT(quads[i].p[2].x, x1);
    CHECK_FLOAT(quads[i].p[2].y, y1);
    CHECK_FLOAT(quads[i].p[3].x, x0);
    CHECK_FLOAT(quads[i].p[3].y, y1);
    CHECK_INT(quads[i].col[0], a);
    CHECK_INT(quads[i].col[1], b);
    CHECK_INT(quads[i].col[2], c);
    CHECK_INT(quads[i].col[3], d);
}

#define BLACK 0xff000000
#define DARK 0xff303030

/* the colors of each picture of the page: a frame's from 1 to 4 where it
 * isn't lit, so that each corner's shows */
TEST(each_box_of_the_page)
{
    int i;

    open_editor();
    color = 0xff123456;
    density = 5.0F;
    for (i = 0; i < 4; i++) {
        fog_frame[i].color = i + 1;
    }
    fog_table_index = 1;
    for (i = 0; i < 128; i++) {
        tables[128 + i] = (Uint8)(200 - i);
    }
    fog_editing = FOG_EDIT_COLOR;
    fog_mark = 16;
    fog_cursor = 20;
    fog_marking = 1;
    dat_8c1dab40 = 3;
    console_clear();
    quad_count = graph_lines = 0;
    fog_draw();
    CHECK_INT(quad_count, 7 + 127 + 5);
    check_box(0, 13.0F, 349.0F, 115.0F, 435.0F, 1, 2, 3, 4);
    check_box(1, 14.0F, 350.0F, 114.0F, 434.0F, BLACK, DARK, BLACK, DARK);
    check_box(2, 125.0F, 349.0F, 387.0F, 435.0F, 1, 2, 3, 4);
    check_box(3, 126.0F, 350.0F, 386.0F, 434.0F, 0xff101010, 0xff101010,
              0xff404040, 0xff404040);
    check_box(4, 160.0F, 432.0F, 169.0F, 368.0F, 0xff008000, 0xff008000,
              0xff80ff80, 0xff80ff80);
    check_box(5, 13.0F, 333.0F, 115.0F, 352.0F, 0xff202020, 0xff808080,
              0xff404040, 0xffc0c0c0);
    check_box(6, 14.0F, 334.0F, 114.0F, 352.0F, BLACK, DARK, BLACK, DARK);
    for (i = 0; i < 127; i++) {
        /* each strip from the gray of the level before to its own, but the
         * first two levels' are alike */
        int left = 200 - (i > 1 ? i - 1 : 0), right = 200 - i;
        Uint32 from = BLACK | ((left * 255 >> 8) * 0x010101);
        Uint32 to = BLACK | ((right * 255 >> 8) * 0x010101);
        Float x = 128.0F + (i * 2);

        CHECK_FLOAT(quads[7 + i].p[0].x, x);
        CHECK_FLOAT(quads[7 + i].p[0].y, 366.0F);
        CHECK_FLOAT(quads[7 + i].p[1].x, x);
        CHECK_FLOAT(quads[7 + i].p[1].y, 354.0F);
        CHECK_FLOAT(quads[7 + i].p[2].x, x + 2.0F);
        CHECK_FLOAT(quads[7 + i].p[2].y, 366.0F);
        CHECK_FLOAT(quads[7 + i].p[3].x, x + 2.0F);
        CHECK_FLOAT(quads[7 + i].p[3].y, 354.0F);
        CHECK_INT(quads[7 + i].col[0], from);
        CHECK_INT(quads[7 + i].col[1], from);
        CHECK_INT(quads[7 + i].col[2], to);
        CHECK_INT(quads[7 + i].col[3], to);

        CHECK_FLOAT(graph[i].p[0].x, x);
        CHECK_FLOAT(graph[i].p[0].y, 432.0F - ((200 - i) / 4));
        CHECK_FLOAT(graph[i].p[1].x, x + 2.0F);
        CHECK_FLOAT(graph[i].p[1].y, 432.0F - ((199 - i) / 4));
    }
    check_box(134, 413.0F, 349.0F, 547.0F, 403.0F, fog_lit_frame[0].color, 0,
              fog_lit_frame[2].color, 0);
    check_box(135, 414.0F, 350.0F, 546.0F, 402.0F, BLACK, BLACK, BLACK, BLACK);
    check_box(136, 488.0F, 360.0F, 536.0F, 392.0F, color, color, color, color);
    check_box(137, 413.0F, 413.0F, 595.0F, 435.0F, 1, 2, 3, 4);
    check_box(138, 414.0F, 414.0F, 594.0F, 434.0F, BLACK, DARK, BLACK, DARK);
    CHECK_SHOWN(2, 21, "10");
    CHECK_SHOWN(5, 21, "14");
    CHECK_SHOWN(5, 23, "b4");
    CHECK_SHOWN(1, 26, "TBL:");
    CHECK_SHOWN(5, 26, "01");
    CHECK_SHOWN(26, 26, "DEN:");
    CHECK_SHOWN(30, 26, "05.0");
    CHECK_SHOWN_IN(1, 23, 0xffbfbfbf);
    CHECK_SHOWN_IN(28, 22, 0xffbfbfbf);
    CHECK_SHOWN_IN(26, 26, 0xffbfbfbf);
    /* and drawing changes nothing of the editor's */
    CHECK_PTR(fog_color, &color);
    CHECK_INT(fog_change_wait, 0);
    CHECK_INT(fog_move_repeat, 0);
    CHECK_INT(dat_8c1dab40, 3);
    CHECK_FLOAT(fog_delta, 1.0F);
    fog_editing = FOG_EDIT_DENSITY;
    console_clear();
    quad_count = graph_lines = 0;
    fog_draw();
    CHECK_SHOWN(30, 26, "05.0");
}

TEST(x_alone_keeps_the_table)
{
    open_editor();
    step(PDD_DGT_TX, 0);
    CHECK_INT(fog_table_index, 0);
}

TEST(a_step_of_1_and_the_ends_of_a_level)
{
    open_editor();
    step(0, 0);
    CHECK_INT(fog_cursor, 0); /* no end sends it round */
    step(PDD_DGT_TA | PDD_DGT_TR | PDD_DGT_KU, 0);
    CHECK_INT(tables[0], 1);
    step(PDD_DGT_TA, 0);
    tables[0] = 252;
    step(PDD_DGT_TA | PDD_DGT_KU, 0);
    CHECK_INT(tables[0], 255);
    /* a new press waits again */
    step(PDD_DGT_TA, 0);
    step(PDD_DGT_TA | PDD_DGT_KD, 0);
    step(PDD_DGT_TA | PDD_DGT_KD, 0);
    CHECK_INT(tables[0], 251);
}

TEST(a_new_press_of_a_direction_waits_again)
{
    open_editor();
    step(PDD_DGT_KR, 0);
    step(0, 0);
    step(PDD_DGT_KR, 0);
    step(PDD_DGT_KR, 0);
    CHECK_INT(fog_cursor, 8);
}

TEST(start_marks_where_the_cursor_has_come)
{
    open_editor();
    step(PDD_DGT_KR, PDD_DGT_ST);
    CHECK_INT(fog_cursor, 4);
    CHECK_INT(fog_mark, 4);
}

TEST(a_colors_step_of_1_its_ends_and_its_repeat)
{
    open_editor();
    fog_editing = FOG_EDIT_COLOR;
    color = 0xff101010;
    step(PDD_DGT_TA | PDD_DGT_TR | PDD_DGT_KU, 0);
    CHECK_INT(color, 0xff101011);
    step(PDD_DGT_TA, 0);
    color = 0xfff8f8f8;
    step(PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_TY | PDD_DGT_KU, 0);
    CHECK_INT(color, 0xffffffff);
    step(PDD_DGT_TA, 0);
    color = 0xff000080;
    step(PDD_DGT_TA | PDD_DGT_KD, 0);
    step(PDD_DGT_TA | PDD_DGT_KD, 0);
    CHECK_INT(color, 0xff000078); /* a new press waits again */
    steps(6, PDD_DGT_TA | PDD_DGT_KD);
    CHECK_INT(color, 0xff000078);
    steps(3, PDD_DGT_TA | PDD_DGT_KD);
    CHECK_INT(color, 0xff000060); /* and then goes every step */
}

TEST(the_picked_editors_frame_is_lit)
{
    static const int frames[] = {2, 132, 135};
    int editor, i;

    open_editor();
    for (editor = 0; editor < 3; editor++) {
        fog_editing = editor;
        step(0, 0);
        for (i = 0; i < 3; i++) {
            CHECK_INT(quads[frames[i]].col[0],
                      i == editor ? fog_lit_frame[0].color : 0);
        }
    }
}

/* at its brightest the green passes 0xff, into the red, and leaves 0 */
TEST(the_lit_frame_blinks)
{
    fog_blink_frame();
    CHECK_INT(fog_lit_frame[0].color, 0xffff0080);
    CHECK_INT(fog_lit_frame[1].color, 0);
    CHECK_INT(fog_lit_frame[3].color, 0);
    CHECK_INT(fog_blink_angle, 0x400);
    fog_blink_frame();
    CHECK_INT(fog_lit_frame[2].color, 0xffffff80);
    fog_blink_angle = 0x8000;
    fog_blink_frame();
    CHECK_INT(fog_lit_frame[0].color, 0xffff8080);
    fog_blink_angle = 0xfc00;
    fog_blink_frame();
    CHECK_INT(fog_blink_angle, 0);
}

TEST(a_table_is_made_scaled)
{
    static Float made[FOG_TABLE_ENTRIES];

    fun_8c0a8da0(made, 0);
    CHECK_FLOAT(made[0], 0.0F);
    fog_editor_set_tables(tables, 3);
    tables[128] = 255;
    tables[255] = 51;
    fun_8c0a8da0(made, 1);
    CHECK_NEAR(made[0], 1.0F, 1e-6F);
    CHECK_FLOAT(made[1], 0.0F);
    CHECK_NEAR(made[127], 0.2F, 1e-6F);
    tables[0] = 51;
    fun_8c0a8da0(made, 0);
    CHECK_NEAR(made[0], 0.2F, 1e-6F);
    tables[0] = 102;
    fog_editor_make_table(made, 0, 1.0F);
    CHECK_NEAR(made[0], 0.4F, 1e-6F);
    fog_editor_make_table(made, 1, 0.5F);
    CHECK_NEAR(made[0], 0.5F, 1e-6F);
    CHECK_NEAR(made[127], 0.1F, 1e-6F);
    fog_editor_make_table(made, 1, 3.0F);
    CHECK_NEAR(made[0], 1.0F, 1e-6F);
    fog_editor_make_table(made, 1, -3.0F);
    CHECK_FLOAT(made[0], 0.0F);
    made[0] = 7.0F;
    fog_editor_make_table(made, 3, 1.0F);
    fog_editor_make_table(made, -1, 1.0F);
    fun_8c0a8da0(made, 3);
    fun_8c0a8da0(made, -1);
    fog_editor_reset();
    fog_editor_make_table(made, 1, 1.0F);
    CHECK_FLOAT(made[0], 7.0F);
    CHECK_PTR(fog_color, NULL);
    CHECK_PTR(fog_density, NULL);
    CHECK_INT(fog_table_count, 0);
    fun_8c0a8d62();
}

TEST(without_tables_nothing_draws)
{
    fog_draw();
    CHECK_INT(fog_switches, 0);
    CHECK_INT(quad_count, 0);
}
