/* modules/stg05/fences.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/fences.c"

#include "src/smoke/smoke.h"

TEST(mountain_fence_step_runs)
{
    smoke_run(mountain_fence_step, 60);
}

TEST(mountain_fence_2_step_runs)
{
    smoke_run(mountain_fence_2_step, 60);
}

TEST(prison_door_step_runs)
{
    smoke_run(prison_door_step, 60);
}

TEST(mountain_fence_outside_step_runs)
{
    smoke_run(mountain_fence_outside_step, 60);
}

TEST(mountain_crate_step_runs)
{
    smoke_run(mountain_crate_step, 60);
}

TEST(iron_fence_step_runs)
{
    smoke_run(iron_fence_step, 60);
}
