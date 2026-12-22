/* src/debug/seq_editor.c: the pages that set the story's progress */
#include "check.h"

#include "debug/seq_editor.c"

#include "src/debug/console.h"

static char calls[256];
static struct seq_box boxes[8];
static int box_count;
static struct story_section sections[40];
static int section_count;
static struct story_record record;

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    struct seq_box *box = &boxes[box_count / 2];

    CHECK_INT(n, 4);
    CHECK_INT(p->num, 4);
    CHECK_FLOAT(p->p[2].y, p->p[1].y);
    CHECK(p->col[0].color == p->col[1].color &&
          p->col[1].color == p->col[2].color &&
          p->col[2].color == p->col[3].color);
    CHECK_FLOAT(p->p[0].y, p->p[3].y);
    CHECK_FLOAT(p->p[1].x, p->p[0].x);
    CHECK_FLOAT(p->p[3].x, p->p[2].x);
    if (box_count++ % 2 == 0) {
        CHECK_FLOAT(pri, -1.0F);
        CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT);
        CHECK_INT(p->col[3].color, BOX_FILL);
        box->x = p->p[0].x;
        box->y = p->p[0].y;
        box->width = p->p[2].x - p->p[0].x;
        box->height = p->p[2].y - p->p[0].y;
    } else {
        CHECK_FLOAT(pri, -0.9F);
        CHECK_INT(attr, NJD_DRAW_NORMAL);
        CHECK_INT(p->col[0].color, TEXT_LIT);
    }
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id | priority | volume, 0);
    CALL("sound %d;", se);
    return 0;
}

void stage_fade_to(Uint8 stage, Uint8 act)
{
    CALL("fade %d %d;", stage, act);
}

void stage_set_entrance(Sint8 entrance)
{
    CALL("entrance %d;", entrance);
}

void stage_end(Sint16 end)
{
    CALL("end %d;", end);
}

void story_go_to(int stage, int act)
{
    CALL("story %d %d;", stage, act);
}

int get_character(void)
{
    return CHARACTER_AMY;
}

struct story_section *story_get_table(int character)
{
    CHECK_INT(character, CHARACTER_AMY);
    return sections;
}

int story_get_length(int character)
{
    CHECK_INT(character, CHARACTER_AMY);
    return section_count;
}

void debug_print_stage_name(Int loc, Sint16 stage_act)
{
    njPrint(loc, "%d-%d", stage_act >> 8, stage_act & 0xff);
}

static int run(int (*page)(void), Uint32 press, Uint32 held)
{
    pad_choose_buttons = PDD_DGT_TA;
    pad_cancel_buttons = PDD_DGT_TB;
    pad_press_live[0] = press;
    pad_held_live[0] = held;
    /* the second pad, which nothing here reads */
    pad_press_live[1] = PDD_DGT_KU;
    pad_held_live[1] = PDD_DGT_KL;
    console_clear();
    box_count = 0;
    return page();
}

static int times(int count, int (*page)(void), Uint32 press, Uint32 held)
{
    int last = 0;

    while (count-- > 0) {
        last = run(page, press, held);
    }
    return last;
}

/* the ports leave the editor out */
TEST(the_port_ends_it_at_once)
{
    seq_editor_init();
    CHECK_INT(seq_mode, SEQ_OPEN);
    CHECK_INT(seq_editor_exec(), -1);
}

TEST(the_menus_cursor_stops_at_the_ends)
{
    seq_page = -1;
    CHECK_INT(run(seq_menu, PDD_DGT_KU, 0), 0);
    CHECK_SHOWN(3, 8, ">");
    CHECK_SHOWN_IN(3, 8, TEXT_CURSOR);
    CHECK_SHOWN(4, 8, "FLAG");
    CHECK_SHOWN_IN(4, 8, TEXT_LIT);
    CHECK_SHOWN(4, 14, "EXIT");
    CHECK_FLOAT(boxes[0].x, 48.0F);
    CHECK_FLOAT(boxes[0].y, 112.0F);
    CHECK_FLOAT(boxes[0].width, 128.0F);
    CHECK_FLOAT(boxes[0].height, 144.0F);
    times(9, seq_menu, PDD_DGT_KD, 0);
    CHECK_SHOWN(3, 14, ">");
    CHECK_INT(run(seq_menu, PDD_DGT_TA, 0), -1);
    CHECK_INT(seq_page, -1);
}

TEST(a_chosen_page_runs_beside_the_menu)
{
    seq_page = -1;
    run(seq_menu, PDD_DGT_TB, 0);
    CHECK_INT(seq_menu_cursor, SEQ_EXIT);
    seq_menu_cursor = 1;
    run(seq_menu, PDD_DGT_TA, 0);
    CHECK_INT(seq_page, 1);
    run(seq_menu, 0, 0);
    CHECK_INT(seq_page, 1);
    CHECK_SHOWN_IN(4, 8, TEXT_DIM);
    CHECK_SHOWN_IN(4, 9, TEXT_LIT);
    CHECK_SHOWN(19, 10, "OFF");
    CHECK_INT(box_count, 4);
    run(seq_menu, PDD_DGT_TB, 0);
    CHECK_INT(seq_page, -1);
}

/* the flags' page and the events', which go alike */
static void check_list(int (*page)(void), int *cursor, int *top, int count,
                       void *set)
{
    Uint8 *bytes = set;

    CHECK_INT(run(page, PDD_DGT_KU, 0), 0);
    CHECK_INT(*cursor, 0);
    CHECK_INT(*top, 0);
    bytes[3] = 2;
    run(page, PDD_DGT_TA, 0);
    CHECK_CALLS("sound 2;");
    CHECK_INT(bytes[0], 1);
    CHECK_SHOWN(13, 10, ">");
    CHECK_SHOWN(14, 10, "0000");
    CHECK_SHOWN(19, 10, "ON");
    CHECK_SHOWN_IN(19, 10, TEXT_LIT);
    CHECK_SHOWN(19, 11, "OFF");
    CHECK_SHOWN_IN(19, 11, TEXT_DIM);
    CHECK_SHOWN(19, 13, "ON");
    CHECK_SHOWN(14, 23, "000d");
    CHECK_SHOWN(14, 24, "");
    CHECK_FLOAT(boxes[0].width, 160.0F);
    run(page, PDD_DGT_TA, 0);
    CHECK_INT(bytes[0], 0);
    /* the window follows from its row 8 down, and its row 5 up */
    times(8, page, PDD_DGT_KD, 0);
    CHECK_INT(*cursor, 8);
    CHECK_INT(*top, 0);
    times(2, page, 0, PDD_DGT_KR);
    CHECK_INT(*cursor, 10);
    CHECK_INT(*top, 2);
    CHECK_SHOWN(14, 10, "0002");
    CHECK_SHOWN(13, 18, ">");
    times(3, page, 0, PDD_DGT_KL);
    CHECK_INT(*cursor, 7);
    CHECK_INT(*top, 2);
    run(page, PDD_DGT_KU, 0);
    CHECK_INT(*cursor, 6);
    CHECK_INT(*top, 1);
    /* a press beside a hold goes one, and opposites cancel */
    run(page, PDD_DGT_KD, PDD_DGT_KR);
    CHECK_INT(*cursor, 7);
    run(page, PDD_DGT_KD, PDD_DGT_KL);
    CHECK_INT(*cursor, 7);
    times(count - 9, page, 0, PDD_DGT_KR);
    CHECK_INT(*cursor, count - 2);
    run(page, 0, PDD_DGT_KR);
    CHECK_INT(*cursor, count - 1);
    run(page, 0, PDD_DGT_KR);
    CHECK_INT(*cursor, count - 1);
    CHECK_INT(*top, count - 14);
    CHECK_SHOWN(13, 23, ">");
    CHECK_INT(run(page, PDD_DGT_TB, 0), -1);
}

TEST(flags_scroll_and_switch)
{
    check_list(seq_flag_page, &seq_flag_cursor, &seq_flag_top, FLAG_COUNT,
               event_flags);
}

TEST(events_scroll_and_switch)
{
    check_list(seq_event_page, &seq_event_cursor, &seq_event_top, EVENT_COUNT,
               events_played);
}

TEST(a_scene_is_picked_from_a_ring)
{
    CHECK_INT(run(seq_scene_page, PDD_DGT_KU, 0), 0);
    CHECK_INT(seq_scene_cursor, SEQ_SCENES - 1);
    CHECK_SHOWN(14, 10, "SELECT STAGE");
    CHECK_SHOWN(14, 17, "0-0");
    CHECK_SHOWN_IN(14, 17, TEXT_LIT);
    CHECK_SHOWN(14, 14, "42-0"); /* the last three rows are blank */
    CHECK_SHOWN_IN(14, 14, TEXT_DIM);
    CHECK_SHOWN(14, 19, "0-1");
    CHECK_SHOWN(14, 23, "");
    CHECK_SHOWN(14, 4, "STAGE:");
    CHECK_SHOWN(14, 5, "ENTER:");
    run(seq_scene_page, PDD_DGT_KD, 0);
    CHECK_INT(seq_scene_cursor, 0);
    run(seq_scene_page, 0, 0);
    CHECK_INT(seq_scene_cursor, 0);
    times(4, seq_scene_page, 0, PDD_DGT_KR);
    run(seq_scene_page, 0, PDD_DGT_KL);
    CHECK_SHOWN(20, 4, "1-0");
    CHECK_SHOWN(14, 17, "1-0");
    CHECK_SHOWN(14, 12, "0-0");
    CHECK_SHOWN(14, 22, "2-2");
    CHECK_INT(box_count, 4);
    run(seq_scene_page, PDD_DGT_TA, 0);
    CHECK_CALLS("fade 1 0;entrance 0;sound 2;");
    CHECK_INT(run(seq_scene_page, PDD_DGT_TB, 0), -1);
}

TEST(a_scene_takes_an_entrance)
{
    run(seq_scene_page, PDD_DGT_TR, 0);
    CHECK_SHOWN(14, 10, "SELECT ENTRANCE");
    times(3, seq_scene_page, PDD_DGT_KD, 0);
    run(seq_scene_page, PDD_DGT_KU, 0);
    CHECK_SHOWN(20, 5, " 2");
    CHECK_INT(seq_scene_cursor, 0);
    run(seq_scene_page, PDD_DGT_TA, 0);
    CHECK_CALLS("fade 0 0;entrance 2;sound 2;");
    run(seq_scene_page, PDD_DGT_TR, 0);
    CHECK_SHOWN(14, 10, "SELECT STAGE");
    run(seq_scene_page, PDD_DGT_TR, 0);
    run(seq_scene_page, PDD_DGT_TL, 0);
    CHECK_SHOWN(14, 10, "SELECT STAGE");
    /* L should go round to the entrance, as the test for below 0 asks. the
     * enum is unsigned here, so the step below 0 lands past the last mode,
     * which goes to the first */
    run(seq_scene_page, PDD_DGT_TL, 0);
    CHECK_SHOWN(14, 10, "SELECT STAGE");
}

static void story(int count)
{
    int i;

    section_count = count;
    for (i = 0; i < 40; i++) {
        snprintf(sections[i].name, sizeof sections[i].name, "PART %d", i);
        sections[i].stage = (Uint8)i;
        sections[i].act = (Uint8)(i + 1);
        sections[i].entrance = (Sint16)(i + 2);
    }
    player_record = &record;
    record.section = 1;
    record.seq = 45;
}

TEST(a_short_story_fits_the_window)
{
    story(3);
    CHECK_INT(run(seq_section_page, PDD_DGT_KU, 0), 0);
    CHECK_SHOWN(18, 8, "SELECT SECTION");
    CHECK_SHOWN(13, 10, ">");
    CHECK_SHOWN(14, 10, "PART 0");
    CHECK_SHOWN_IN(14, 10, TEXT_LIT);
    CHECK_SHOWN_IN(14, 11, TEXT_CURRENT);
    CHECK_SHOWN(14, 12, "PART 2");
    CHECK_SHOWN(14, 13, "");
    CHECK_SHOWN(14, 24, "SEQNO:");
    CHECK_SHOWN(20, 24, " 45");
    run(seq_section_page, PDD_DGT_KD, 0);
    CHECK_INT(seq_section_cursor, 1);
    times(5, seq_section_page, PDD_DGT_KD, 0);
    CHECK_INT(seq_section_cursor, 2);
    CHECK_INT(seq_section_top, 0);
    CHECK_INT(run(seq_section_page, PDD_DGT_TA, 0), -1);
    snprintf(printed[0].text, sizeof printed[0].text,
             "entrance 4;fade 2 3;end %d;", STAGE_END_CLEAR);
    CHECK_CALLS(printed[0].text);
    CHECK_INT(record.section, 2);
    CHECK_INT(record.seq, -1);
}

TEST(a_long_story_scrolls)
{
    story(20);
    times(10, seq_section_page, PDD_DGT_KD, 0);
    CHECK_INT(seq_section_top, 2);
    CHECK_SHOWN(14, 10, "PART 2");
    CHECK_SHOWN(14, 23, "PART 15");
    times(4, seq_section_page, 0, PDD_DGT_KL);
    CHECK_INT(seq_section_top, 1);
    times(12, seq_section_page, 0, PDD_DGT_KR);
    CHECK_INT(seq_section_cursor, 18);
    run(seq_section_page, 0, PDD_DGT_KR);
    CHECK_INT(seq_section_cursor, 19);
    times(17, seq_section_page, 0, PDD_DGT_KR);
    CHECK_INT(seq_section_cursor, 19);
    CHECK_INT(seq_section_top, 6);
    times(30, seq_section_page, 0, PDD_DGT_KL);
    CHECK_INT(seq_section_cursor, 0);
    CHECK_INT(seq_section_top, 0);
    run(seq_section_page, 0, PDD_DGT_KL);
    CHECK_INT(seq_section_top, 0);
    CHECK_INT(run(seq_section_page, PDD_DGT_TB, 0), -1);
}

TEST(without_a_record_the_sections_are_blank)
{
    player_record = NULL;
    CHECK_INT(run(seq_section_page, PDD_DGT_TA, 0), 0);
    CHECK_INT(prints, 0);
    CHECK_INT(box_count, 2);
    CHECK_FLOAT(boxes[0].width, 384.0F);
}

TEST(clears_switch_by_row)
{
    Sint8 *clears = stage_clears[CHARACTER_AMY];

    pad_put(0, 0, 0);
    clears[27] = 5;
    CHECK_INT(run(seq_complete_page, PDD_DGT_KU, 0), 0);
    CHECK_INT(seq_complete_cursor, 27);
    CHECK_SHOWN(14, 17, "36-1");
    CHECK_SHOWN_IN(14, 17, TEXT_LIT);
    CHECK_SHOWN(28, 17, "YES");
    CHECK_SHOWN(14, 16, "36-0");
    CHECK_SHOWN(14, 15, "25-0");
    CHECK_SHOWN(14, 18, "0-0");
    CHECK_SHOWN(28, 18, "NO");
    CHECK_SHOWN(14, 10, "SELECT STAGE");
    CHECK_SHOWN(14, 23, "");
    run(seq_complete_page, PDD_DGT_TA, 0);
    CHECK_INT(clears[27], 0);
    run(seq_complete_page, PDD_DGT_TA, 0);
    CHECK_INT(clears[27], 1);
    run(seq_complete_page, 0, PDD_DGT_KR);
    CHECK_INT(seq_complete_cursor, 0);
    run(seq_complete_page, 0, 0);
    CHECK_INT(seq_complete_cursor, 0);
    times(2, seq_complete_page, PDD_DGT_KD, 0);
    CHECK_CALLS("");
    pad_put(0, PDD_DGT_TX, 0);
    CHECK_INT(run(seq_complete_page, PDD_DGT_TA, 0), -1);
    CHECK_CALLS("sound 2;story 2 0;");
    CHECK_INT(clears[2], 0);
    CHECK_INT(run(seq_complete_page, PDD_DGT_TB, 0), -1);
}

TEST(player_0_shows_where_they_are)
{
    static struct task_work work;

    player_work[0] = &work;
    work.pos.x = 1.5F;
    work.pos.y = -2.0F;
    work.pos.z = 3.25F;
    work.ang.x = 0x12;
    work.ang.y = 0x4000;
    work.ang.z = 0xffff;
    CHECK_INT(run(seq_debug_page, 0, 0), 0);
    CHECK_SHOWN(24, 6, "1.5000");
    CHECK_SHOWN(24, 7, "-2.0000");
    CHECK_SHOWN(24, 8, "3.2500");
    CHECK_SHOWN(24, 9, "0012");
    CHECK_SHOWN(24, 10, "4000");
    CHECK_SHOWN(24, 11, "ffff");
    CHECK_SHOWN(15, 6, "PLPOS X:");
    CHECK_SHOWN(15, 9, "PLANG X:");
    CHECK_SHOWN(21, 7, "Y:");
    CHECK_SHOWN(21, 8, "Z:");
    CHECK_SHOWN(21, 10, "Y:");
    CHECK_SHOWN(21, 11, "Z:");
    CHECK_FLOAT(boxes[0].y, 64.0F);
    CHECK_INT(run(seq_debug_page, PDD_DGT_TB, 0), -1);
}
