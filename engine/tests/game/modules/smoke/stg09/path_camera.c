/* modules/stg09/path_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/path_camera.c"

#include "src/smoke/smoke.h"

TEST(casino_path_camera_0_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_0, 60);
}

TEST(casino_path_camera_1_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_1, 60);
}

TEST(casino_path_camera_2_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_2, 60);
}

TEST(casino_path_camera_3_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_3, 60);
}

TEST(casino_path_camera_4_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_4, 60);
}

TEST(casino_path_camera_5_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_5, 60);
}

TEST(casino_path_camera_6_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_6, 60);
}

TEST(casino_path_camera_7_runs)
{
    fault_zeros = 1;
    smoke_run(casino_path_camera_7, 60);
}

TEST(casino_path_camera_flat_distance_squared_runs)
{
    smoke_boot();
    casino_path_camera_flat_distance_squared((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
