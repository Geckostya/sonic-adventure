/* modules/stg05/lava.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/lava.c"

#include "src/smoke/smoke.h"

TEST(lava_step_runs)
{
    fault_zeros = 1;
    smoke_run(lava_step, 60);
}

TEST(lava_pool_step_runs)
{
    fault_zeros = 1;
    smoke_run(lava_pool_step, 60);
}

TEST(lava_e102_step_runs)
{
    fault_zeros = 1;
    smoke_run(lava_e102_step, 60);
}

TEST(lava_anim_step_runs)
{
    smoke_run(lava_anim_step, 60);
}
