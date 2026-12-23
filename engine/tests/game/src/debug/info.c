/* src/debug/info.c: the menu that turns the debug info on and off */
#include "check.h"

#include "debug/info.c"

#include "system/pad.h"

#include "src/debug/console.h"

static struct debug_info_menu record;
static struct task task;
static int result, kills;

Sint8 debug_menu_select(struct task *asked, int *selection, int count,
                        enum debug_menu_result (*choose)(struct task *task))
{
    CHECK_PTR(asked, &task);
    CHECK_INT(count, 1);
    CHECK_INT(*selection, 0);
    if (result == DEBUG_MENU_DONE) {
        CHECK_INT(choose(asked), DEBUG_MENU_DONE);
    }
    return (Sint8)result;
}

void task_kill(struct task *killed)
{
    CHECK_PTR(killed, &task);
    kills++;
}

static void begin(void)
{
    struct debug_menu_page page = {5, 9, NULL};

    task.motion = (struct task_motion *)&record;
    record.selection = 3;
    CHECK_INT(debug_info_menu_desc.size, sizeof record);
    debug_info_menu_desc.init(&task, &page);
}

TEST(a_choice_flips_the_info)
{
    begin();
    CHECK(debug_info_on());
    debug_info_menu_step(&task);
    CHECK_SHOWN(5, 9, "<Debug info menu>");
    CHECK_SHOWN_IN(5, 9, 0xff00ff00);
    CHECK_SHOWN(5, 10, ">");
    CHECK_SHOWN_IN(5, 10, 0xffff0000);
    CHECK_SHOWN(6, 10, "DEBUG INFO: ON");
    CHECK_SHOWN_IN(6, 10, 0xffffffff);
    result = DEBUG_MENU_DONE;
    debug_info_menu_step(&task);
    CHECK(!debug_info_on());
    CHECK_SHOWN(6, 10, "DEBUG INFO: OFF");
    debug_info_menu_step(&task);
    CHECK(debug_info_on());
    CHECK_INT(kills, 0);
}

TEST(it_closes_and_draws_on_the_first_step_alone)
{
    begin();
    frame_step = 1;
    debug_info_menu_step(&task);
    CHECK_INT(prints, 0);
    result = DEBUG_MENU_CLOSE;
    debug_info_menu_step(&task);
    CHECK_INT(kills, 1);
    record.selection = 1;
    CHECK_INT(debug_info_menu_choose(&task), DEBUG_MENU_NOTHING);
    CHECK(debug_info_on());
}
