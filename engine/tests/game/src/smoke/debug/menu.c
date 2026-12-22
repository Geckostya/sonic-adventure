/* src/debug/menu.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/menu.c"

#include "src/smoke/smoke.h"

TEST(debug_menu_create_runs)
{
    smoke_boot();
    debug_menu_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(debug_menu_select_runs)
{
    smoke_boot();
    debug_menu_select(smoke_task(smoke_idle), (void *)&smoke_zeros, 0,
                      (void *)smoke_noop);
    smoke_frames(60);
}

TEST(debug_pad_on_runs)
{
    smoke_boot();
    debug_pad_on();
    smoke_frames(60);
}

TEST(debug_pad_press_runs)
{
    smoke_boot();
    debug_pad_press();
    smoke_frames(60);
}

TEST(debug_pad_repeat_runs)
{
    smoke_boot();
    debug_pad_repeat();
    smoke_frames(60);
}
