/* modules/advertise/mode_select.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/mode_select.c"

#include "src/smoke/smoke.h"

TEST(mode_menu_draw_runs)
{
    smoke_boot();
    mode_menu_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(trial_menu_draw_runs)
{
    smoke_boot();
    trial_menu_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mode_select_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mode_select_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mode_select_destroy_runs)
{
    smoke_boot();
    mode_select_destroy();
    smoke_frames(60);
}

TEST(mode_select_back_card_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mode_select_back_card();
    smoke_frames(60);
}
