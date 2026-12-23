/* modules/stg08/fences.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/fences.c"

#include "src/smoke/smoke.h"

TEST(fence_01_step_runs)
{
    smoke_run(fence_01_step, 60);
}

TEST(fence_01b_step_runs)
{
    smoke_run(fence_01b_step, 60);
}

TEST(fence_02_step_runs)
{
    smoke_run(fence_02_step, 60);
}

TEST(fence_02b_step_runs)
{
    smoke_run(fence_02b_step, 60);
}
