/* modules/stg02/fences.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/fences.c"

#include "src/smoke/smoke.h"

TEST(windy_fence_a_step_runs)
{
    smoke_run(windy_fence_a_step, 60);
}

TEST(windy_fence_b_step_runs)
{
    smoke_run(windy_fence_b_step, 60);
}
