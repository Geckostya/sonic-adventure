/* modules/stg05/camera_sweep.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/camera_sweep.c"

#include "src/smoke/smoke.h"

TEST(camera_sweep_start_runs)
{
    smoke_boot();
    camera_sweep_start((void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(camera_sweep_set_reach_runs)
{
    smoke_boot();
    camera_sweep_set_reach(1.0F);
    smoke_frames(60);
}
