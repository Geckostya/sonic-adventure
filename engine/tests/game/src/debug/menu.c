/* src/debug/menu.c: the debug menu and its choices */
#include "check.h"

#include "debug/menu.c"

#include "src/debug/console.h"

static struct debug_menu record;
static struct task task, child;
static char calls[256];
static Bool no_tasks;
static const struct task_desc first_desc, second_desc;
static int argument;
static struct debug_menu_item items[] = {{"FIRST", &first_desc, &argument},
                                         {NULL, &second_desc, NULL},
                                         {"THIRD", &first_desc, NULL},
                                         {"END", NULL, NULL}};
static struct debug_menu_page page = {4, 6, items};

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

struct task *task_create_desc(int level, const struct task_desc *desc,
                              void *arg)
{
    CHECK_INT(level, 0);
    CHECK_PTR(desc, &debug_menu_desc);
    task.motion = (struct task_motion *)&record;
    desc->init(&task, arg);
    return &task;
}

struct task *task_create_desc_child(struct task *parent,
                                    const struct task_desc *desc, void *arg)
{
    CHECK_PTR(parent, &task);
    CALL("child %d %d;", desc == &first_desc, arg == &argument);
    if (no_tasks) {
        return NULL;
    }
    task.child = &child;
    return &child;
}

void task_step_children(struct task *parent)
{
    CALL("step children;");
}

void task_kill(struct task *killed)
{
    CALL("kill;");
}

int sound_play(int se, int id, int priority, int volume)
{
    CALL("sound %d;", se);
    return 0;
}

void pad_enable(void)
{
    CALL("pad on;");
}

void pad_disable(void)
{
    CALL("pad off;");
}

void pause_enable(void)
{
    CALL("pause on;");
}

void pause_disable(void)
{
    CALL("pause off;");
}

static void step(Uint32 on, Uint32 press)
{
    pad_put(3, on, press);
    console_clear();
    debug_menu_step(&task);
}

static void open_menu(void)
{
    CHECK_PTR(debug_menu_create(&page), &task);
    step(PDD_DGT_TY, PDD_DGT_ST);
    CHECK_CALLS("sound 21;pad off;pause off;");
    CHECK_INT(record.mode, DEBUG_MENU_OPEN);
}

TEST(a_page_with_nothing_makes_no_menu)
{
    struct debug_menu_page empty = {0, 0, &items[3]};

    debug_menu_create(&empty);
    CHECK_CALLS("kill;");
    debug_menu_create(NULL);
    CHECK_CALLS("kill;");
}

TEST(y_and_start_open_it)
{
    debug_menu_create(&page);
    CHECK_INT(record.count, 3);
    step(PDD_DGT_ST, 0);
    step(PDD_DGT_TY, 0);
    step(0, PDD_DGT_ST);
    step(PDD_DGT_TY | PDD_DGT_TX, PDD_DGT_ST);
    edit_mode = 1;
    step(PDD_DGT_TY, PDD_DGT_ST);
    CHECK_CALLS("");
    CHECK_INT(prints, 0);
    edit_mode = 0;
    step(PDD_DGT_TY, PDD_DGT_ST);
    CHECK_CALLS("sound 21;pad off;pause off;");
    CHECK_SHOWN(4, 6, "<Main menu>");
    CHECK_SHOWN_IN(4, 6, 0xff00ff00);
    CHECK_SHOWN(4, 7, ">");
    CHECK_SHOWN_IN(4, 7, 0xffff0000);
    CHECK_SHOWN(5, 7, "FIRST");
    CHECK_SHOWN_IN(5, 7, 0xffffffff);
    CHECK_SHOWN(5, 8, "");
    CHECK_SHOWN(5, 9, "THIRD");
    CHECK_INT(prints, 4);
    frame_step = 1;
    step(0, 0);
    CHECK_INT(prints, 0);
}

TEST(the_cursor_goes_round)
{
    static const int down[] = {1, 2, 0};
    static const int up[] = {2, 1, 0};
    int i;

    open_menu();
    for (i = 0; i < 3; i++) {
        pad_press_repeat[0] = PDD_DGT_KD;
        step(0, 0);
        CHECK_CALLS("sound 1;pause off;");
        CHECK_INT(record.selection, down[i]);
        CHECK_SHOWN(4, 7 + down[i], ">");
    }
    for (i = 0; i < 3; i++) {
        pad_press_repeat[0] = PDD_DGT_KU;
        step(0, 0);
        CHECK_INT(record.selection, up[i]);
    }
}

TEST(a_menu_of_one_never_moves)
{
    int selection = 0;

    pad_put(3, 0, 0);
    pad_press_repeat[0] = PDD_DGT_KD;
    CHECK_INT(debug_menu_select(&task, &selection, 1, NULL), DEBUG_MENU_IDLE);
    pad_press_repeat[0] = PDD_DGT_KU;
    CHECK_INT(debug_menu_select(&task, &selection, 1, NULL), DEBUG_MENU_IDLE);
    CHECK_INT(selection, 0);
    CHECK_CALLS("");
}

TEST(a_choice_runs_its_task_until_it_ends)
{
    open_menu();
    step(0, PDD_DGT_TA);
    CHECK_CALLS("child 1 1;sound 21;pause off;");
    CHECK_INT(record.mode, DEBUG_MENU_RUNNING);
    CHECK_INT(prints, 0);
    step(0, PDD_DGT_TB);
    CHECK_CALLS("step children;pause off;");
    CHECK_INT(record.mode, DEBUG_MENU_RUNNING);
    task.child = NULL;
    step(0, 0);
    CHECK_INT(record.mode, DEBUG_MENU_OPEN);
    CHECK_SHOWN(4, 6, "<Main menu>");
}

TEST(a_task_that_isnt_made_leaves_it_open)
{
    open_menu();
    no_tasks = TRUE;
    record.selection = 1;
    step(0, PDD_DGT_TA);
    CHECK_CALLS("child 0 0;sound 16;pause off;");
    CHECK_INT(record.mode, DEBUG_MENU_OPEN);
    record.selection = 3;
    CHECK_INT(debug_menu_choose(&task), DEBUG_MENU_NOTHING);
    CHECK_CALLS("");
}

TEST(b_closes_it_ahead_of_a)
{
    open_menu();
    step(0, PDD_DGT_TB | PDD_DGT_TA);
    CHECK_CALLS("sound 22;pad on;pause on;");
    CHECK_INT(record.mode, DEBUG_MENU_CLOSED);
    CHECK_INT(prints, 0);
    debug_menu_desc.destructor(&task);
    CHECK_CALLS("pad on;pause on;");
}

TEST(only_some_results_sound)
{
    debug_menu_sound(DEBUG_MENU_IDLE);
    debug_menu_sound(-1);
    debug_menu_sound(DEBUG_MENU_RESULTS);
    CHECK_CALLS("");
    debug_menu_sound(DEBUG_MENU_DONE);
    CHECK_CALLS("sound 2;");
}
