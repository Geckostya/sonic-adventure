/* modules/b_e101/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101/camera.c"

#include "src/smoke/smoke.h"

TEST(e101_camera_hold_start_runs)
{
    smoke_boot();
    e101_camera_hold_start((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_camera_sweep_start_runs)
{
    smoke_boot();
    e101_camera_sweep_start((void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(e101_camera_sweep_set_reach_runs)
{
    smoke_boot();
    e101_camera_sweep_set_reach(1.0F);
    smoke_frames(60);
}
