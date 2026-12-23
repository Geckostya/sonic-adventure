/* menus, src/hud/menu.c: the debug program select with its cursor, wrap
 * and run, the menu task's modes from open to done, the cursor's moves past
 * disabled items and at the ends, the choices by A, start, B and X with
 * their sounds, the idle count, the blink, pulse and blended colors, the
 * draw of the frame, plates, labels and cursor with faint disabled items,
 * the close and the result, and the US release's allowed item and third
 * kind of menu */
#include "check.h"

#include <math.h>
#include <string.h>

#include "hud/menu.c"

/* ---- the screen ------------------------------------------------------------- */

struct quad {
    int texture;
    Float x, y, z, sx, sy;
    Uint32 color;
    Uint32 corners[4];
    NJS_TEXLIST *texlist;
};

static struct quad quads[64];
static int quad_count;
static Uint32 color_now;
static Uint32 corners_now[4];
static NJS_TEXLIST *texlist_now;
static Uint32 tint_now;
static int blends;
static Float box[5];
static int boxes;

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texlist_now = texlist;
    return 1;
}

void screen_quad_color(Uint32 color)
{
    color_now = color;
}

void screen_quad_colors(Uint32 c0, Uint32 c1, Uint32 c2, Uint32 c3)
{
    corners_now[0] = c0;
    corners_now[1] = c1;
    corners_now[2] = c2;
    corners_now[3] = c3;
}

void screen_quad_tint(Uint32 tint)
{
    tint_now = tint;
}

void screen_quad_draw_scaled(int texture, Float x, Float y, Float z,
                             Float sx, Float sy)
{
    struct quad *q = &quads[quad_count++ & 63];

    q->texture = texture;
    q->x = x;
    q->y = y;
    q->z = z;
    q->sx = sx;
    q->sy = sy;
    q->color = color_now;
    memcpy(q->corners, corners_now, sizeof q->corners);
    q->texlist = texlist_now;
}

void screen_blend_alpha(void)
{
    blends++;
}

void screen_box_draw(Float x, Float y, Float z, Float width, Float height)
{
    box[0] = x;
    box[1] = y;
    box[2] = z;
    box[3] = width;
    box[4] = height;
    boxes++;
}

/* ---- sounds, pausing, prints and programs ------------------------------------ */

static int sounds[16];
static int sound_count;

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sounds[sound_count++ & 15] = se;
    return 1;
}

static int pause_offs;
static int pause_ons;

void pause_disable(void)
{
    pause_offs++;
}

void pause_enable(void)
{
    pause_ons++;
}

static char printed[16][24];
static Int printed_at[16];
static Uint32 printed_color[16];
static int prints;
static Uint32 print_color;

void njPrintColor(Uint32 c)
{
    print_color = c;
}

void njPrintC(Int loc, const char *s)
{
    printed_at[prints & 15] = loc;
    printed_color[prints & 15] = print_color;
    strncpy(printed[prints & 15], s, 23);
    prints++;
}

static int seq_inits;
static int seq_execs;
static int seq_result;
static int light_inits;
static int fog_inits;

void seq_editor_init(void)
{
    seq_inits++;
}

int seq_editor_exec(void)
{
    seq_execs++;
    return seq_result;
}

void light_editor_init(void)
{
    light_inits++;
}

void fog_editor_init(void)
{
    fog_inits++;
}

/* ---- tasks -------------------------------------------------------------------- */

static struct task the_task;
static Bool no_task;
static int create_level;
static int create_flags;
static struct menu_work the_work;
static int allocs;
static int kills;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *))
{
    if (no_task) {
        return NULL;
    }
    memset(&the_task, 0, sizeof the_task);
    create_flags = flags;
    create_level = level;
    the_task.step = step;
    return &the_task;
}

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof(struct menu_work));
    allocs++;
    memset(&the_work, 0x5a, sizeof the_work);
    return &the_work;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &the_task);
    kills++;
}

/* ---- a menu --------------------------------------------------------------------- */

static PDS_PERIPHERAL pad;
static const struct menu_item items[5] = {{-40.0F, 0.0F, 3},
                                          {-20.0F, 0.0F, 4},
                                          {0.0F, 0.0F, 5},
                                          {20.0F, 0.0F, 6},
                                          {40.0F, 0.0F, 7}};
static NJS_TEXLIST labels;
static int view_draws;
static struct menu_view seen;

static void view_draw(struct menu_view *view)
{
    seen = *view;
    view_draws++;
}

static struct menu menu = {MENU_ROW, NULL, &labels, items,
                           &menu_default_sounds, 0x11223344, 0x55667788,
                           320.0F, 240.0F, 100.0F, 200.0F, 50.0F, 0.5F, 0.25F,
                           5, 4};

static struct menu_work *work;

static void setup(void)
{
    per_info[0] = &pad;
    memset(&pad, 0, sizeof pad);
    pad_press_repeat[0] = 0;
    menu.kind = MENU_ROW;
    menu.sounds = &menu_default_sounds;
    menu.count = 5;
    menu.cancel = 4;
    menu.draw = NULL;
    menu.items = items;
    CHECK_PTR(menu_create(), &the_task);
    work = &the_work;
}

static void step(void)
{
    the_task.step(&the_task);
}

/* step with these buttons pressed */
static void press(Uint32 buttons)
{
    pad_press_repeat[0] = buttons;
    step();
    pad_press_repeat[0] = 0;
}

static void open_choosing(Sint8 cursor, Sint8 *disabled)
{
    menu_show(&menu, cursor, disabled);
    sound_count = 0;
}

/* ---- the program select --------------------------------------------------------- */

TEST(the_program_select_inits_each_program)
{
    program_cursor = 5;
    program_mode = PROGRAM_RUN;
    program_select_init();
    CHECK_INT(program_count, 1);
    CHECK_INT(seq_inits, 1);
    CHECK_INT(light_inits, 1);
    CHECK_INT(fog_inits, 1);
    CHECK_INT(program_cursor, 0);
    CHECK_INT(program_mode, PROGRAM_SELECT);
    CHECK_STR(program_table[0].name, "SEQ EDITOR");
    CHECK_PTR(program_table[1].init, NULL);
}

TEST(the_program_select_shows_while_x_is_held)
{
    per_info[0] = &pad;
    program_select_init();
    program_select_step();
    CHECK_INT(prints, 0);
    CHECK_INT(pause_ons, 1);
    pad.on = PDD_DGT_TX;
    program_select_step();
    CHECK_INT(pause_offs, 1);
    CHECK_INT(prints, 3);
    CHECK_STR(printed[0], "<SELECT PROGRAM>");
    CHECK_INT(printed_at[0], NJM_LOCATION(10, 6));
    CHECK_INT(printed_color[0], 0xff00ff00);
    CHECK_STR(printed[1], "SEQ EDITOR");
    CHECK_INT(printed_at[1], NJM_LOCATION(10, 8));
    CHECK_INT(printed_color[1], 0xffc0c0c0);
    CHECK_STR(printed[2], ">");
    CHECK_INT(printed_at[2], NJM_LOCATION(9, 8));
    CHECK_INT(printed_color[2], 0xffff0000);
    CHECK_INT(print_color, 0xffffffff);
}

TEST(the_program_cursor_wraps)
{
    per_info[0] = &pad;
    program_select_init();
    /* the table's dummy row, counted as a second program */
    program_count = 2;
    pad.on = PDD_DGT_TX;
    pad.press = PDD_DGT_KU;
    program_select_step();
    CHECK_INT(program_cursor, 1);
    CHECK_STR(printed[2], "DUMMY");
    CHECK_INT(printed_at[2], NJM_LOCATION(10, 9));
    CHECK_INT(printed_at[prints - 1], NJM_LOCATION(9, 9));
    program_select_step();
    CHECK_INT(program_cursor, 0);
    pad.press = PDD_DGT_KD;
    program_select_step();
    CHECK_INT(program_cursor, 1);
    program_select_step();
    CHECK_INT(program_cursor, 0);
    /* X held alone moves nothing */
    pad.press = 0;
    program_select_step();
    CHECK_INT(program_cursor, 0);
    /* up wins over down */
    pad.press = PDD_DGT_KU | PDD_DGT_KD;
    program_select_step();
    CHECK_INT(program_cursor, 1);
    /* the d-pad does nothing without X */
    pad.on = 0;
    pad.press = PDD_DGT_KD;
    program_select_step();
    CHECK_INT(program_cursor, 1);
    /* one program: the cursor stays on it */
    pad.on = PDD_DGT_TX;
    program_count = 1;
    program_select_step();
    CHECK_INT(program_cursor, 0);
    pad.press = PDD_DGT_KU;
    program_select_step();
    CHECK_INT(program_cursor, 0);
}

TEST(start_runs_the_program_until_it_returns_minus_1)
{
    per_info[0] = &pad;
    program_select_init();
    pad.on = PDD_DGT_TX;
    pad.press = PDD_DGT_ST;
    program_select_step();
    CHECK_INT(program_mode, PROGRAM_RUN);
    CHECK_INT(program_selected, 0);
    CHECK_INT(prints, 0);
    CHECK_INT(pause_offs, 0);
    seq_result = 0;
    program_select_step();
    program_select_step();
    CHECK_INT(seq_execs, 2);
    CHECK_INT(program_mode, PROGRAM_RUN);
    seq_result = -1;
    program_select_step();
    CHECK_INT(program_mode, PROGRAM_SELECT);
    seq_result = 1;
    program_mode = PROGRAM_RUN;
    program_select_step();
    CHECK_INT(program_mode, PROGRAM_RUN);
}

TEST(an_unknown_program_mode_does_nothing)
{
    per_info[0] = &pad;
    program_select_init();
    program_mode = 1;
    pad.on = PDD_DGT_TX;
    program_select_step();
    CHECK_INT(prints, 0);
    CHECK_INT(pause_ons + pause_offs, 0);
    CHECK_INT(seq_execs, 0);
}

/* ---- the task -------------------------------------------------------------------- */

TEST(create_makes_an_idle_menu_task)
{
    setup();
    CHECK_INT(create_level, 3);
    CHECK_INT(create_flags, TASK_EXTRA);
    CHECK_PTR(the_task.extra, &the_work);
    CHECK(the_task.step == menu_step);
    CHECK(the_task.draw == menu_draw);
    CHECK_PTR(menu_task, &the_task);
    CHECK_PTR(work->menu, NULL);
    CHECK_INT(work->mode, MENU_IDLE);
    CHECK_INT(work->tint, 0);
    CHECK_FLOAT(work->scale_x, 0.0F);
    CHECK_FLOAT(work->scale_y, 0.0F);
    CHECK_FLOAT(work->pulse, 1.0F);
    CHECK_INT(work->idle, 0);
    CHECK_INT(work->step, 0);
    {
        int i;

        for (i = 0; i < DISABLED_SIZE; i++) {
            CHECK_INT(work->disabled[i], -1);
        }
    }
#ifdef SA_US
    CHECK_INT(work->us_allowed, -1);
#endif
}

TEST(create_without_a_task)
{
    no_task = TRUE;
    CHECK_PTR(menu_create(), NULL);
    CHECK_INT(allocs, 0);
    CHECK_PTR(menu_task, NULL);
    menu_kill();
    CHECK_INT(kills, 0);
}

TEST(kill_kills_the_task)
{
    setup();
    menu_kill();
    CHECK_INT(kills, 1);
}

TEST(an_idle_menu_resets_each_step)
{
    setup();
    work->tint = 5;
    work->idle = 3;
    step();
    CHECK_INT(work->tint, 0);
    CHECK_INT(work->idle, 0);
    CHECK_INT(work->item_color, COLUMN_ITEM_COLOR);
    CHECK_INT(work->cursor_color, CURSOR_ITEM_COLOR);
}

/* ---- opening and closing ------------------------------------------------------- */

TEST(a_popup_grows_open_in_16_steps)
{
    Sint8 off[] = {0, -1};
    int i;

    setup();
    menu_popup(&menu, 0, off);
    CHECK_INT(work->mode, MENU_OPEN);
    CHECK_PTR(work->menu, &menu);
    CHECK_INT(work->cursor, 1);
    CHECK_INT(sound_count, 1);
    CHECK_INT(sounds[0], SE_MENU_OPEN);
    work->blink = 0x1234;
    for (i = 0; i < SCALE_STEPS - 1; i++) {
        step();
        CHECK_INT(work->mode, MENU_OPEN);
        CHECK_INT(work->step, i + 1);
        CHECK_INT(work->tint, 0xffffffff);
        CHECK_FLOAT(work->scale_x, menu_open_scales[i].x);
        CHECK_FLOAT(work->scale_y, menu_open_scales[i].y);
    }
    step();
    CHECK_INT(work->mode, MENU_CHOOSE);
    CHECK_INT(work->blink, 0);
    CHECK_INT(work->item_color, ROW_ITEM_COLOR);
}

TEST(a_popup_without_sounds_is_silent)
{
    setup();
    menu.sounds = NULL;
    menu_popup_default(&menu);
    CHECK_INT(work->cursor, 0);
    CHECK_INT(sound_count, 0);
    work->mode = MENU_CHOOSE;
    press(PDD_DGT_KR);
    press(PDD_DGT_TA);
    CHECK_INT(work->mode, MENU_CHOSEN);
    step();
    step();
    step();
    step();
    CHECK_INT(work->mode, MENU_CLOSE);
    CHECK_INT(sound_count, 0);
    open_choosing(0, NULL);
    press(PDD_DGT_TB);
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(sound_count, 0);
}

TEST(show_starts_choosing_at_once)
{
    setup();
    work->idle = 9;
    work->blink = 9;
    menu_show(&menu, 2, NULL);
    CHECK_INT(work->mode, MENU_CHOOSE);
    CHECK_INT(work->cursor, 2);
    CHECK_INT(work->idle, 0);
    CHECK_INT(work->blink, 0);
    CHECK_INT(sound_count, 0);
    step();
    CHECK_FLOAT(work->scale_x, 1.0F);
    CHECK_FLOAT(work->scale_y, 1.0F);
    CHECK_INT(work->tint, 0xffffffff);
}

TEST(a_choice_waits_4_steps_then_shrinks_closed)
{
    int i;

    setup();
    open_choosing(2, NULL);
    press(PDD_DGT_ST);
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(work->step, 0);
    CHECK_INT(sounds[0], SE_CHOOSE);
    for (i = 0; i < CHOSEN_STEPS - 1; i++) {
        step();
        CHECK_INT(work->mode, MENU_CHOSEN);
    }
    CHECK_INT(menu_result(), -1);
    step();
    CHECK_INT(work->mode, MENU_CLOSE);
    CHECK_INT(work->step, 0);
    CHECK_INT(sounds[1], SE_MENU_CLOSE);
    for (i = 0; i < SCALE_STEPS - 1; i++) {
        step();
        CHECK_INT(work->mode, MENU_CLOSE);
        CHECK_FLOAT(work->scale_x, menu_close_scales[i].x);
        CHECK_FLOAT(work->scale_y, menu_close_scales[i].y);
        CHECK_INT(work->tint, 0xffffffff);
    }
    CHECK_INT(menu_result(), -1);
    step();
    CHECK_INT(work->mode, MENU_DONE);
    CHECK_INT(work->tint, 0);
    CHECK_INT(menu_result(), 2);
    step();
    CHECK_INT(work->mode, MENU_DONE);
    CHECK_INT(menu_result(), 2);
}

TEST(close_skips_the_wait)
{
    setup();
    CHECK(!menu_close());
    menu_popup(&menu, 0, NULL);
    CHECK(!menu_close());
    CHECK_INT(work->mode, MENU_OPEN);
    work->mode = MENU_CHOOSE;
    CHECK(menu_close());
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(work->step, CHOSEN_STEPS);
    step();
    CHECK_INT(work->mode, MENU_CLOSE);
    CHECK(menu_close());
    CHECK_INT(work->mode, MENU_CLOSE);
    work->mode = MENU_DONE;
    CHECK(menu_close());
    CHECK_INT(work->mode, MENU_DONE);
}

TEST(an_unknown_mode_does_nothing)
{
    setup();
    open_choosing(0, NULL);
    work->mode = 9;
    work->tint = 7;
    press(PDD_DGT_TA);
    CHECK_INT(work->mode, 9);
    CHECK_INT(work->tint, 7);
    CHECK_INT(menu_result(), 0);
}

/* ---- moving and choosing -------------------------------------------------------- */

TEST(a_row_moves_left_and_right)
{
    setup();
    open_choosing(2, NULL);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 3);
    CHECK_INT(sounds[0], SE_MOVE);
    CHECK_FLOAT(work->pulse, PULSE_MOVED);
    press(PDD_DGT_KL);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 1);
    /* up and down move a column, not a row */
    press(PDD_DGT_KU);
    press(PDD_DGT_KD);
    CHECK_INT(work->cursor, 1);
    CHECK_INT(sound_count, 3);
}

TEST(a_column_moves_up_and_down)
{
    setup();
    menu.kind = MENU_COLUMN;
    open_choosing(2, NULL);
    press(PDD_DGT_KD);
    CHECK_INT(work->cursor, 3);
    press(PDD_DGT_KU);
    CHECK_INT(work->cursor, 2);
    press(PDD_DGT_KR);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 2);
    CHECK_INT(work->item_color, COLUMN_ITEM_COLOR);
}

TEST(the_cursor_stops_at_the_ends)
{
    setup();
    open_choosing(0, NULL);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 0);
    open_choosing(4, NULL);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 4);
    CHECK_INT(sound_count, 0);
    /* at an end, the other key's test runs and moves */
    press(PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(work->cursor, 3);
    open_choosing(0, NULL);
    press(PDD_DGT_KL | PDD_DGT_KR);
    CHECK_INT(work->cursor, 1);
}

TEST(the_cursor_skips_disabled_items)
{
    Sint8 off[] = {1, 2, -1};

    setup();
    open_choosing(0, off);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 3);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 0);
}

/* a step from next to an end reaches it, both ways */
TEST(the_cursor_reaches_each_end_from_next_to_it)
{
    setup();
    open_choosing(1, NULL);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 0);
    open_choosing(3, NULL);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 4);
    CHECK_INT(sound_count, 1);
}

/* the skip reaches the last item past a disabled one before it */
TEST(the_cursor_skips_to_the_last_item)
{
    Sint8 off[] = {3, -1};

    setup();
    open_choosing(2, off);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 4);
}

TEST(a_cursor_with_nothing_past_it_stays)
{
    Sint8 off[] = {0, 1, 3, 4, -1};

    setup();
    open_choosing(2, off);
    sound_count = 0;
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 2);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 2);
    CHECK_INT(sound_count, 0);
    CHECK_INT(work->idle, 2);
}

TEST(the_first_cursor_skips_disabled_items_and_wraps)
{
    Sint8 off[] = {3, 4, 0, -1};

    setup();
    menu_show(&menu, 3, off);
    CHECK_INT(work->cursor, 1);
    menu_show(&menu, 1, off);
    CHECK_INT(work->cursor, 1);
    /* with every item disabled it goes round once and stays */
    {
        Sint8 all[] = {0, 1, 2, 3, 4, -1};

        menu_show(&menu, 2, all);
        CHECK_INT(work->cursor, 2);
    }
}

TEST(next_and_prev_items)
{
    Sint8 off[] = {2, -1};
    Sint8 none[] = {-1};

    setup();
    CHECK_INT(menu_next_item(none, 4, 5), 4);
    CHECK_INT(menu_next_item(off, 1, 5), 3);
    CHECK_INT(menu_next_item(off, 0, 5), 1);
    CHECK_INT(menu_prev_item(none, 0), 0);
    CHECK_INT(menu_prev_item(none, -1), -1);
    CHECK_INT(menu_prev_item(off, 3), 1);
    CHECK_INT(menu_prev_item(off, 1), 0);
    {
        Sint8 tail[] = {3, 4, -1};
        Sint8 head[] = {0, 1, -1};

        CHECK_INT(menu_next_item(tail, 2, 5), 2);
        CHECK_INT(menu_prev_item(head, 2), 2);
    }
}

TEST(the_list_ends_at_its_first_negative)
{
    Sint8 list[] = {1, 3, -1, 2};

    setup();
    CHECK(menu_list_has(list, 1));
    CHECK(menu_list_has(list, 3));
    CHECK(!menu_list_has(list, 2));
    CHECK(!menu_list_has(list, -1));
    list[0] = -2;
    CHECK(!menu_list_has(list, 1));
}

TEST(a_disabled_list_is_copied_with_its_end)
{
    Sint8 off[] = {4, 2, -5, 7};

    setup();
    menu_show(&menu, 0, off);
    CHECK_INT(work->disabled[0], 4);
    CHECK_INT(work->disabled[1], 2);
    CHECK_INT(work->disabled[2], -5);
    CHECK_INT(work->disabled[3], -1);
    off[0] = 1;
    CHECK_INT(work->disabled[0], 4);
    /* a full list of 15 */
    {
        Sint8 many[16];
        int i;

        for (i = 0; i < 15; i++) {
            many[i] = (Sint8)(i + 10);
        }
        many[15] = -1;
        menu_show(&menu, 0, many);
        CHECK_INT(work->disabled[14], 24);
        CHECK_INT(work->disabled[15], -1);
    }
}

TEST(a_and_start_choose_and_a_disabled_item_is_not_chosen)
{
    static const Uint32 buttons[] = {PDD_DGT_TA, PDD_DGT_ST,
                                     PDD_DGT_TA | PDD_DGT_ST};
    Sint8 off[] = {1, -1};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        open_choosing(0, off);
        work->cursor = 1;
        press(buttons[i]);
        CHECK_INT(work->mode, MENU_CHOOSE);
        work->cursor = 2;
        press(buttons[i]);
        CHECK_INT(work->mode, MENU_CHOSEN);
        CHECK_INT(sounds[0], SE_CHOOSE);
        CHECK_INT(sound_count, 1);
    }
}

TEST(choosing_the_cancel_item_plays_cancel)
{
    setup();
    open_choosing(4, NULL);
    press(PDD_DGT_TA);
    CHECK_INT(sounds[0], SE_CANCEL);
    CHECK_INT(menu_result(), -1);
}

TEST(b_and_x_take_the_cancel_item)
{
    static const Uint32 buttons[] = {PDD_DGT_TB, PDD_DGT_TX};
    Sint8 off[] = {3, -1};
    int i;

    for (i = 0; i < 2; i++) {
        setup();
        menu.cancel = 3;
        open_choosing(0, off);
        press(buttons[i]);
        /* even a disabled cancel item */
        CHECK_INT(work->cursor, 3);
        CHECK_INT(work->mode, MENU_CHOSEN);
        CHECK_INT(work->step, 0);
        CHECK_INT(sounds[0], SE_CANCEL);
        /* the move to it sounds and pulses too */
        CHECK_INT(sounds[1], SE_MOVE);
        CHECK_INT(sound_count, 2);
    }
    /* already on it, no move */
    setup();
    open_choosing(4, NULL);
    press(PDD_DGT_TB);
    CHECK_INT(sound_count, 1);
}

TEST(a_move_comes_before_a_choice)
{
    setup();
    open_choosing(1, NULL);
    press(PDD_DGT_KR | PDD_DGT_TA);
    CHECK_INT(work->cursor, 2);
#ifdef SA_US
    CHECK_INT(work->mode, MENU_CHOOSE);
#else
    CHECK_INT(work->mode, MENU_CHOOSE);
#endif
    /* a choice comes before a cancel */
    press(PDD_DGT_TA | PDD_DGT_TB);
    CHECK_INT(work->cursor, 2);
    CHECK_INT(work->mode, MENU_CHOSEN);
}

TEST(a_blocked_move_lets_a_choice_through)
{
    setup();
    open_choosing(0, NULL);
    press(PDD_DGT_KL | PDD_DGT_TA);
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(work->cursor, 0);
}

/* at the last item, a move past it is blocked and A chooses */
TEST(a_blocked_move_at_the_last_item_lets_a_choice_through)
{
    setup();
    open_choosing(4, NULL);
    press(PDD_DGT_KR | PDD_DGT_TA);
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(work->cursor, 4);
}

/* showing a menu or popping one up starts its idle count and blink over */
TEST(each_new_menu_starts_idle_and_blink_at_0)
{
    setup();
    open_choosing(0, NULL);
    menu_set_idle(77);
    work->blink = 0x1234;
    menu_show(&menu, 1, NULL);
    CHECK_INT(menu_get_idle(), 0);
    CHECK_INT(work->blink, 0);
    menu_set_idle(77);
    menu_popup(&menu, 1, NULL);
    CHECK_INT(menu_get_idle(), 0);
#ifdef SA_US
    menu_set_idle(77);
    work->blink = 0x1234;
    menu_show_allowing(&menu, 1, NULL, 2);
    CHECK_INT(menu_get_idle(), 0);
    CHECK_INT(work->blink, 0);
    menu_set_idle(77);
    menu_popup_allowing(&menu, 1, NULL, 2);
    CHECK_INT(menu_get_idle(), 0);
#endif
}

TEST(the_idle_count_runs_until_a_move_and_stops_at_7fff)
{
    setup();
    open_choosing(0, NULL);
    step();
    step();
    CHECK_INT(menu_get_idle(), 2);
    press(PDD_DGT_KR);
    CHECK_INT(menu_get_idle(), 0);
    menu_set_idle(0x7ffe);
    step();
    CHECK_INT(menu_get_idle(), 0x7fff);
    step();
    CHECK_INT(menu_get_idle(), 0x7fff);
    menu_set_idle(-3);
    step();
    CHECK_INT(menu_get_idle(), -2);
}

/* ---- the cursor's blink, pulse and colors -------------------------------------- */

TEST(the_cursor_step_blinks_and_settles_the_pulse)
{
    Uint8 alpha = 0;
    Angle blink = 0;
    Float pulse = PULSE_MOVED;
    int i;

    menu_cursor_step(&alpha, &blink, &pulse);
    CHECK_INT(blink, BLINK_STEP);
    CHECK_FLOAT(pulse, 1.45F);
    CHECK_INT(alpha, (Uint8)((1.0F - sqrtf(0.9F)) * 255.0F));
    for (i = 0; i < 20; i++) {
        menu_cursor_step(&alpha, &blink, &pulse);
    }
    CHECK(fabsf(pulse - 1.0F) < 0.01F);
    pulse = 1.0F;
    menu_cursor_step(&alpha, &blink, &pulse);
    CHECK_FLOAT(pulse, 1.0F);
    CHECK_INT(alpha, 255);
    pulse = 0.5F;
    menu_cursor_step(&alpha, &blink, &pulse);
    CHECK_FLOAT(pulse, 1.0F);
}

TEST(blend_mixes_each_channel)
{
    CHECK_INT(menu_blend_color(0x00000000, 0xffffffff, 0.0F), 0x00000000);
    CHECK_INT(menu_blend_color(0x00000000, 0xffffffff, 1.0F), 0xffffffff);
    CHECK_INT(menu_blend_color(0x10204080, 0x30604020, 0.5F), 0x20404050);
    CHECK_INT(menu_blend_color(0xff000000, 0x00ff0000, 0.25F), 0xbf3f0000);
    CHECK_INT(menu_blend_color(0x000000ff, 0x0000ff00, 0.75F), 0x0000bf3f);
}

TEST(the_cursor_blinks_between_its_kinds_color_and_red)
{
    setup();
    open_choosing(0, NULL);
    work->blink = -BLINK_STEP;
    step();
    /* cos 0 is 1: all red */
    CHECK_INT(work->cursor_color, CURSOR_ITEM_COLOR);
    work->blink = 0x8000 - BLINK_STEP;
    step();
    CHECK_INT(work->cursor_color, ROW_ITEM_COLOR);
    menu.kind = MENU_COLUMN;
    work->blink = 0x8000 - BLINK_STEP;
    step();
    CHECK_INT(work->cursor_color, COLUMN_ITEM_COLOR);
    /* and at cos 0 a column's is all red too */
    work->blink = -BLINK_STEP;
    step();
    CHECK_INT(work->cursor_color, CURSOR_ITEM_COLOR);
    /* outside choosing it is red */
    work->mode = MENU_CHOSEN;
    step();
    CHECK_INT(work->cursor_color, CURSOR_ITEM_COLOR);
}

/* ---- the draw ------------------------------------------------------------------- */

static void draw(void)
{
    quad_count = 0;
    boxes = 0;
    the_task.draw(&the_task);
}

TEST(nothing_draws_untinted_or_unscaled)
{
    setup();
    open_choosing(0, NULL);
    work->tint = 0;
    work->scale_x = work->scale_y = 1.0F;
    draw();
    CHECK_INT(quad_count, 0);
    work->tint = 0xffffffff;
    work->scale_x = work->scale_y = 0.0F;
    draw();
    CHECK_INT(quad_count, 0);
    CHECK_INT(boxes, 0);
    /* one scale is enough */
    work->scale_x = 0.5F;
    draw();
    CHECK_INT(boxes, 1);
    work->scale_x = 0.0F;
    work->scale_y = 0.5F;
    draw();
    CHECK_INT(boxes, 1);
}

TEST(a_row_menu_draws_frame_plates_labels_and_cursor)
{
    int i;

    setup();
    open_choosing(2, NULL);
    step();
    work->scale_x = 0.5F;
    work->scale_y = 2.0F;
    work->tint = 0x80ffffff;
    work->alpha = 0x40;
    work->pulse = 1.5F;
    work->cursor_color = 0xff00ff00;
    work->item_color = 0xff0000ff;
    menu.draw = view_draw;
    draw();
    CHECK_INT(tint_now, 0x80ffffff);
    /* the frame: centered on the menu, its size scaled */
    CHECK_INT(boxes, 1);
    CHECK_FLOAT(box[0], 320.0F - 50.0F);
    CHECK_FLOAT(box[1], 240.0F - 50.0F);
    CHECK_FLOAT(box[2], 96.0F);
    CHECK_FLOAT(box[3], 100.0F);
    CHECK_FLOAT(box[4], 100.0F);
    /* each item: a plate of two quads, then its label */
    CHECK_INT(quad_count, 5 * 3 + 1);
    for (i = 0; i < 5; i++) {
        struct quad *plate = &quads[i * 3];
        struct quad *rim = &quads[(i * 3) + 1];
        struct quad *label = &quads[(i * 3) + 2];
        Float scale = i == 2 ? CURSOR_SCALE : 1.0F;
        Uint32 color = i == 2 ? 0xff00ff00 : 0xff0000ff;

        CHECK_FLOAT(plate->x, 320.0F + (items[i].x * 0.5F));
        CHECK_FLOAT(plate->y, 240.0F);
        CHECK_FLOAT(plate->z, 100.0F - 6.0F - 0.3F);
        CHECK_INT(plate->texture, QUAD_CENTERED | 2);
        CHECK_PTR(plate->texlist, &menu_row_texlist);
        CHECK_INT(plate->color, color);
        CHECK_FLOAT(plate->sx, 0.5F * 0.5F * scale);
        CHECK_FLOAT(plate->sy, 0.25F * 2.0F * scale);
        CHECK_INT(rim->texture, QUAD_CENTERED | 1);
        CHECK_FLOAT(rim->z, 100.0F - 6.0F - 0.6F);
        CHECK_INT(rim->color, (color & 0xff000000) | 0xffffff);
        CHECK_INT(label->texture, items[i].texture | QUAD_CENTERED);
        CHECK_PTR(label->texlist, &labels);
        CHECK_INT(label->color, 0xffffffff);
        CHECK_FLOAT(label->z, 100.0F - 8.0F);
        CHECK_FLOAT(label->sx, 0.5F * scale);
        CHECK_FLOAT(label->sy, 2.0F * scale);
    }
    /* the cursor over item 2, yellow to orange */
    {
        struct quad *cursor = &quads[15];

        CHECK_INT(cursor->texture, QUAD_CENTERED | 3);
        CHECK_PTR(cursor->texlist, &menu_row_texlist);
        CHECK_FLOAT(cursor->x, 320.0F);
        CHECK_FLOAT(cursor->z, 90.0F);
        CHECK_FLOAT(cursor->sx, 0.5F * 0.5F * 1.5F * CURSOR_SCALE);
        CHECK_FLOAT(cursor->sy, 0.25F * 2.0F * 1.5F * CURSOR_SCALE);
        CHECK_INT(cursor->corners[0], 0x40000000 | CURSOR_YELLOW);
        CHECK_INT(cursor->corners[1], 0x40000000 | CURSOR_ORANGE);
        CHECK_INT(cursor->corners[2], 0x40000000 | CURSOR_YELLOW);
        CHECK_INT(cursor->corners[3], 0x40000000 | CURSOR_ORANGE);
    }
    /* then the menu's own draw */
    CHECK_INT(view_draws, 1);
    CHECK_FLOAT(seen.x, 320.0F);
    CHECK_FLOAT(seen.y, 240.0F);
    CHECK_FLOAT(seen.z, 100.0F);
    CHECK_FLOAT(seen.scale_x, 0.5F);
    CHECK_FLOAT(seen.scale_y, 2.0F);
    CHECK_INT(seen.cursor, 2);
}

TEST(the_frame_takes_the_menus_colors)
{
    setup();
    open_choosing(0, NULL);
    step();
    blends = 0;
    draw();
    CHECK_INT(blends, 1);
    CHECK_INT(quads[0].corners[0], 0x11223344);
    CHECK_INT(quads[0].corners[1], 0x55667788);
    CHECK_INT(quads[0].corners[2], 0x11223344);
    CHECK_INT(quads[0].corners[3], 0x55667788);
}

TEST(a_column_menu_draws_its_own_plates_and_cursor)
{
    setup();
    menu.kind = MENU_COLUMN;
    open_choosing(1, NULL);
    step();
    work->alpha = 0x80;
    work->pulse = 1.0F;
    draw();
    CHECK_INT(quads[0].texture, QUAD_CENTERED | 0);
    CHECK_PTR(quads[0].texlist, &menu_column_texlist);
    CHECK_FLOAT(quads[0].z, 100.0F - 6.0F - 0.3F);
    CHECK_INT(quads[1].texture, QUAD_CENTERED | 1);
    CHECK_FLOAT(quads[1].z, 100.0F - 6.0F);
    CHECK_FLOAT(quads[1].sx, 0.5F * 1.0460432F);
    CHECK_FLOAT(quads[1].sy, 0.25F * 1.1770245F);
    CHECK_INT(quads[15].texture, QUAD_CENTERED | 2);
    CHECK_PTR(quads[15].texlist, &menu_column_texlist);
    CHECK_INT(quads[15].color, 0x80000000 | CURSOR_ORANGE);
    CHECK_FLOAT(quads[15].x, 320.0F - 20.0F);
}

/* items off the menu's middle both ways, each placed by the scales */
static const struct menu_item spread_items[5] = {{-40.0F, 10.0F, 3},
                                                 {-20.0F, -30.0F, 4},
                                                 {0.0F, 20.0F, 5},
                                                 {20.0F, -30.0F, 6},
                                                 {40.0F, 50.0F, 7}};

static void draw_spread(int kind)
{
    setup();
    menu.kind = (Sint8)kind;
    menu.items = spread_items;
    open_choosing(3, NULL);
    step();
    work->scale_x = 0.5F;
    work->scale_y = 2.0F;
    work->tint = 0xffffffff;
    work->alpha = 0x80;
    work->pulse = 1.0F;
    work->cursor_color = 0x8000ff00;
    work->item_color = 0x400000ff;
    draw();
    CHECK_INT(quad_count, 5 * 3 + 1);
}

TEST(a_row_menus_items_and_cursor_sit_where_the_scales_put_them)
{
    int i;

    draw_spread(MENU_ROW);
    for (i = 0; i < 5; i++) {
        Float x = 320.0F + (spread_items[i].x * 0.5F);
        Float y = 240.0F + (spread_items[i].y * 2.0F);

        CHECK_FLOAT(quads[i * 3].x, x);
        CHECK_FLOAT(quads[i * 3].y, y);
        CHECK_FLOAT(quads[(i * 3) + 2].x, x);
        CHECK_FLOAT(quads[(i * 3) + 2].y, y);
    }
    CHECK_FLOAT(quads[15].x, 330.0F);
    CHECK_FLOAT(quads[15].y, 180.0F);
    CHECK_FLOAT(quads[15].z, 90.0F);
}

TEST(a_column_menus_items_and_cursor_sit_where_the_scales_put_them)
{
    int i;

    draw_spread(MENU_COLUMN);
    for (i = 0; i < 5; i++) {
        Float x = 320.0F + (spread_items[i].x * 0.5F);
        Float y = 240.0F + (spread_items[i].y * 2.0F);
        Float scale = i == 3 ? CURSOR_SCALE : 1.0F;
        Uint32 color = i == 3 ? 0x8000ff00 : 0x400000ff;

        CHECK_FLOAT(quads[i * 3].x, x);
        CHECK_FLOAT(quads[i * 3].y, y);
        CHECK_FLOAT(quads[i * 3].sx, 0.5F * 0.5F * scale);
        CHECK_FLOAT(quads[i * 3].sy, 0.25F * 2.0F * scale);
        CHECK_INT(quads[i * 3].color, color);
        /* the rim keeps the plate's alpha, in white */
        CHECK_INT(quads[(i * 3) + 1].color, (color & 0xff000000) | 0xffffff);
        CHECK_FLOAT(quads[(i * 3) + 1].sx, 0.5F * 0.5F * scale * 1.0460432F);
        CHECK_FLOAT(quads[(i * 3) + 1].sy, 0.25F * 2.0F * scale * 1.1770245F);
    }
    CHECK_FLOAT(quads[15].x, 330.0F);
    CHECK_FLOAT(quads[15].y, 180.0F);
    CHECK_FLOAT(quads[15].z, 90.0F);
}

TEST(a_disabled_item_is_faint_and_halves_the_cursor)
{
    Sint8 off[] = {2, -1};

    setup();
    open_choosing(2, NULL);
    step();
    menu_set_disabled(off);
    work->alpha = 0x41;
    work->item_color = 0xff123456;
    draw();
    CHECK_INT(quads[6].color, 0x30123456);
    CHECK_INT(quads[7].color, 0x30ffffff);
    CHECK_INT(quads[8].color, 0xb0ffffff);
    CHECK_INT(quads[15].corners[0], 0x20000000 | CURSOR_YELLOW);
    /* a disabled item away from the cursor is faint too */
    CHECK_INT(quads[3].color, 0xff123456);
}

TEST(a_cursor_past_the_items_draws_none)
{
    setup();
    open_choosing(0, NULL);
    step();
    work->cursor = 5;
    draw();
    CHECK_INT(quad_count, 15);
    /* no item is under the cursor: none is enlarged */
    CHECK_FLOAT(quads[0].sx, 0.5F);
    CHECK_FLOAT(quads[6].sx, 0.5F);
}

TEST(a_menu_of_another_kind_draws_labels_only)
{
    setup();
    menu.kind = (enum menu_kind)7;
    open_choosing(0, NULL);
    work->tint = 0xffffffff;
    work->scale_x = work->scale_y = 1.0F;
    draw();
    CHECK_INT(quad_count, 5);
    CHECK_INT(quads[0].texture, items[0].texture | QUAD_CENTERED);
}

TEST(the_tables)
{
    CHECK_INT(menu_default_sounds.open, SE_MENU_OPEN);
    CHECK_INT(menu_default_sounds.close, SE_MENU_CLOSE);
    CHECK_INT(menu_default_sounds.move, SE_MOVE);
    CHECK_INT(menu_default_sounds.select, SE_CHOOSE);
    CHECK_INT(menu_default_sounds.cancel, SE_CANCEL);
    CHECK_INT(menu_keys[MENU_ROW].prev, PDD_DGT_KL);
    CHECK_INT(menu_keys[MENU_ROW].next, PDD_DGT_KR);
    CHECK_INT(menu_keys[MENU_COLUMN].prev, PDD_DGT_KU);
    CHECK_INT(menu_keys[MENU_COLUMN].next, PDD_DGT_KD);
}

TEST(the_box_is_centered)
{
    boxes = 0;
    menu_draw_box(10.0F, 20.0F, 3.0F, 8.0F, 6.0F);
    CHECK_FLOAT(box[0], 6.0F);
    CHECK_FLOAT(box[1], 17.0F);
    CHECK_FLOAT(box[2], 3.0F);
    CHECK_FLOAT(box[3], 8.0F);
    CHECK_FLOAT(box[4], 6.0F);
}

TEST(a_row_cursors_alpha_is_its_low_byte)
{
    menu_draw_row_cursor(0x1ff, 0.0F, 0.0F, 0.0F, 1.0F, 1.0F);
    CHECK_INT(quads[0].corners[0], 0xff000000 | CURSOR_YELLOW);
    CHECK_INT(quads[0].corners[1], 0xff000000 | CURSOR_ORANGE);
}

#ifdef SA_US
/* ---- the US release ------------------------------------------------------------ */

TEST(us_the_allowed_item_is_never_disabled_nor_chosen_by_a)
{
    Sint8 off[] = {1, 2, -1};

    setup();
    menu_show_allowing(&menu, 1, off, 1);
    CHECK_INT(work->us_allowed, 1);
    CHECK_INT(work->mode, MENU_CHOOSE);
    /* the cursor may rest on it */
    CHECK_INT(work->cursor, 1);
    CHECK(!menu_list_has(work->disabled, 1));
    CHECK(menu_list_has(work->disabled, 2));
    press(PDD_DGT_TA);
    CHECK_INT(work->mode, MENU_CHOOSE);
    /* B still takes the cancel item */
    press(PDD_DGT_TB);
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(work->cursor, 4);
}

TEST(us_the_allowed_item_draws_plain)
{
    Sint8 off[] = {1, -1};

    setup();
    menu_show_allowing(&menu, 0, off, 1);
    step();
    work->item_color = 0xff0000ff;
    draw();
    CHECK_INT(quads[3].color, 0xff0000ff);
    CHECK_INT(quads[5].color, 0xffffffff);
}

TEST(us_popup_allowing_opens_with_its_sound)
{
    setup();
    menu_popup_allowing(&menu, 0, NULL, 3);
    CHECK_INT(work->mode, MENU_OPEN);
    CHECK_INT(work->us_allowed, 3);
    CHECK_INT(sounds[0], SE_MENU_OPEN);
    menu.sounds = NULL;
    sound_count = 0;
    menu_popup_allowing(&menu, 0, NULL, 3);
    CHECK_INT(sound_count, 0);
    menu_popup(&menu, 0, NULL);
    CHECK_INT(work->us_allowed, -1);
    menu_show(&menu, 0, NULL);
    CHECK_INT(work->us_allowed, -1);
}

TEST(us_a_reset_forgets_the_allowed_item)
{
    setup();
    menu_show_allowing(&menu, 0, NULL, 3);
    work->mode = MENU_IDLE;
    step();
    CHECK_INT(work->us_allowed, -1);
}

static const struct menu_item grid[6] = {
    {0.0F, 0.0F, 0},   {30.0F, 0.0F, 1},   {60.0F, 0.0F, 2},
    {0.0F, 20.0F, 3},  {30.0F, 20.0F, 4},  {60.0F, 20.0F, 5},
};

TEST(us_the_third_kind_moves_to_the_nearest_item_that_way)
{
    setup();
    menu.kind = MENU_US_KIND_2;
    menu.items = grid;
    menu.count = 6;
    menu.cancel = 0;
    open_choosing(0, NULL);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 1);
    CHECK_INT(sounds[0], SE_MOVE);
    press(PDD_DGT_KD);
    CHECK_INT(work->cursor, 4);
    press(PDD_DGT_KL);
    CHECK_INT(work->cursor, 3);
    press(PDD_DGT_KU);
    CHECK_INT(work->cursor, 0);
    /* nothing that way: it stays, and the choice is read */
    press(PDD_DGT_KU);
    CHECK_INT(work->cursor, 0);
    press(PDD_DGT_KL | PDD_DGT_TA);
    CHECK_INT(work->mode, MENU_CHOSEN);
    CHECK_INT(work->item_color, ROW_ITEM_COLOR);
    menu.items = items;
}

TEST(us_the_third_kind_counts_rows_double)
{
    static const struct menu_item spread[3] = {
        {0.0F, 0.0F, 0}, {30.0F, 0.0F, 1}, {10.0F, 20.0F, 2}};

    setup();
    menu.kind = MENU_US_KIND_2;
    menu.items = spread;
    menu.count = 3;
    open_choosing(0, NULL);
    /* to the right: 1 is 30 off, 2 is 10 across and 20 down, 40 doubled */
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 1);
    /* both ways at once need both */
    open_choosing(0, NULL);
    press(PDD_DGT_KR | PDD_DGT_KD);
    CHECK_INT(work->cursor, 2);
    /* within 5 is no step that way */
    {
        static const struct menu_item close[2] = {{0.0F, 0.0F, 0},
                                                  {5.0F, 0.0F, 1}};

        menu.items = close;
        menu.count = 2;
        open_choosing(0, NULL);
        press(PDD_DGT_KR);
        CHECK_INT(work->cursor, 0);
    }
    menu.items = items;
}

/* exactly 5 off is no step any way, nothing pressed moves nothing, and of
 * two as near, the first listed wins */
TEST(us_the_third_kind_needs_more_than_5_and_keeps_the_first_of_a_tie)
{
    static const struct menu_item edge[5] = {{0.0F, 0.0F, 0},
                                             {-5.0F, 0.0F, 1},
                                             {5.0F, 0.0F, 2},
                                             {0.0F, -5.0F, 3},
                                             {0.0F, 5.0F, 4}};
    static const struct menu_item tie[3] = {{0.0F, 0.0F, 0},
                                            {20.0F, -10.0F, 1},
                                            {20.0F, 10.0F, 2}};
    static const Uint32 ways[4] = {PDD_DGT_KL, PDD_DGT_KR, PDD_DGT_KU,
                                   PDD_DGT_KD};
    int i;

    setup();
    menu.kind = MENU_US_KIND_2;
    menu.items = edge;
    menu.count = 5;
    menu.cancel = 0;
    for (i = 0; i < 4; i++) {
        open_choosing(0, NULL);
        press(ways[i]);
        CHECK_INT(work->cursor, 0);
        CHECK_INT(sound_count, 0);
    }
    open_choosing(0, NULL);
    press(0);
    CHECK_INT(work->cursor, 0);
    menu.items = tie;
    menu.count = 3;
    open_choosing(0, NULL);
    press(PDD_DGT_KR);
    CHECK_INT(work->cursor, 1);
    menu.items = items;
}

TEST(us_the_third_kind_draws_as_a_row)
{
    setup();
    menu.kind = MENU_US_KIND_2;
    open_choosing(0, NULL);
    step();
    draw();
    CHECK_INT(quads[0].texture, QUAD_CENTERED | 2);
    CHECK_PTR(quads[0].texlist, &menu_row_texlist);
    CHECK_INT(quads[15].texture, QUAD_CENTERED | 3);
}
#endif
