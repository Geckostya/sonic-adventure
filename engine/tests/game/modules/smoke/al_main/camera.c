/* modules/al_main/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/camera.c"

#include "src/smoke/smoke.h"

TEST(garden_camera_step_runs)
{
    smoke_boot();
    garden_camera_step((void *)&smoke_zeros);
    smoke_frames(60);
}
