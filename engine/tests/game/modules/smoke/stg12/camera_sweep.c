/* modules/stg12/camera_sweep.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/camera_sweep.c"

#include "src/smoke/smoke.h"

TEST(shelter_camera_restore_runs)
{
    smoke_run(shelter_camera_restore, 60);
}

TEST(fun_0c9166a6_runs)
{
    smoke_boot();
    fun_0c9166a6();
    smoke_frames(60);
}

TEST(shelter_camera_sweep_start_runs)
{
    smoke_boot();
    shelter_camera_sweep_start((void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(shelter_ray_create_runs)
{
    smoke_boot();
    shelter_ray_create((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
