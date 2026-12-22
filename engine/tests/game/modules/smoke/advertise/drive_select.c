/* modules/advertise/drive_select.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/drive_select.c"

#include "src/smoke/smoke.h"

TEST(drive_select_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    drive_select_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(drive_select_destroy_runs)
{
    smoke_boot();
    drive_select_destroy();
    smoke_frames(60);
}

TEST(drive_select_back_options_runs)
{
    fault_zeros = 1;
    smoke_boot();
    drive_select_back_options();
    smoke_frames(60);
}
