/* modules/advertise/file_select.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/file_select.c"

#include "src/smoke/smoke.h"

TEST(file_erase_menu_draw_runs)
{
    smoke_boot();
    file_erase_menu_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(file_select_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    file_select_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(file_select_destroy_runs)
{
    smoke_boot();
    file_select_destroy();
    smoke_frames(60);
}

TEST(file_select_next_options_runs)
{
    fault_zeros = 1;
    smoke_boot();
    file_select_next_options();
    smoke_frames(60);
}
