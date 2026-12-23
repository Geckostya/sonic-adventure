/* modules/advertise/preview.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/preview.c"

#include "src/smoke/smoke.h"

TEST(preview_create_runs)
{
    smoke_boot();
    preview_create();
    smoke_frames(60);
}

TEST(preview_kill_runs)
{
    smoke_boot();
    preview_kill();
    smoke_frames(60);
}

TEST(preview_set_chosen_runs)
{
    fault_zeros = 1;
    smoke_boot();
    preview_set_chosen(0);
    smoke_frames(60);
}

TEST(preview_reset_pose_runs)
{
    fault_zeros = 1;
    smoke_boot();
    preview_reset_pose();
    smoke_frames(60);
}
