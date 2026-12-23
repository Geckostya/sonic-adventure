/* modules/stg04/path_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/path_camera.c"

#include "src/smoke/smoke.h"

TEST(highway_path_camera_0_runs)
{
    fault_zeros = 1;
    smoke_run(highway_path_camera_0, 60);
}

TEST(highway_path_camera_1_runs)
{
    fault_zeros = 1;
    smoke_run(highway_path_camera_1, 60);
}

TEST(highway_path_camera_2_runs)
{
    fault_zeros = 1;
    smoke_run(highway_path_camera_2, 60);
}

TEST(highway_path_camera_3_runs)
{
    fault_zeros = 1;
    smoke_run(highway_path_camera_3, 60);
}

TEST(highway_path_camera_4_runs)
{
    fault_zeros = 1;
    smoke_run(highway_path_camera_4, 60);
}

TEST(highway_path_camera_flat_distance_squared_runs)
{
    smoke_boot();
    highway_path_camera_flat_distance_squared((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
