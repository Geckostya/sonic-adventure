/* modules/b_chaos6/frog.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/frog.c"

#include "src/smoke/smoke.h"

TEST(chaos6_frog_camera_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos6_frog_camera();
    smoke_frames(60);
}

TEST(chaos6_frog_step_runs)
{
    smoke_run(chaos6_frog_step, 60);
}
