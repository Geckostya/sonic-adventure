/* modules/b_chaos2/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/camera.c"

#include "src/smoke/smoke.h"

TEST(chaos2_camera_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos2_camera_step((void *)&smoke_zeros);
    smoke_frames(60);
}
