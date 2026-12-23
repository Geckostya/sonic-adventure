/* modules/b_chaos7/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/camera.c"

#include "src/smoke/smoke.h"

TEST(chaos7_camera_entry_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_camera_entry((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos7_shot_start_runs)
{
    smoke_boot();
    chaos7_shot_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos7_camera_watch_step_runs)
{
    smoke_boot();
    chaos7_camera_watch_step((void *)&smoke_zeros);
    smoke_frames(60);
}
