/* modules/stg07/path_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/path_camera.c"

#include "src/smoke/smoke.h"

TEST(ruin_path_camera_0_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_path_camera_0, 60);
}

TEST(ruin_path_camera_1_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_path_camera_1, 60);
}

TEST(ruin_path_camera_flat_distance_squared_runs)
{
    smoke_boot();
    ruin_path_camera_flat_distance_squared((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
