/* modules/shooting/scenery.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/scenery.c"

#include "src/smoke/smoke.h"

TEST(shooting_scenery_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_scenery_step, 60);
}

TEST(shooting_low_cloud_step_runs)
{
    smoke_run(shooting_low_cloud_step, 60);
}
