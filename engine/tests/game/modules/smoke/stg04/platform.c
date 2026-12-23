/* modules/stg04/platform.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/platform.c"

#include "src/smoke/smoke.h"

TEST(platform_sink_step_runs)
{
    smoke_run(platform_sink_step, 60);
}

TEST(platform_step_runs)
{
    smoke_run(platform_step, 60);
}

TEST(platform_fly_step_runs)
{
    fault_zeros = 1;
    smoke_run(platform_fly_step, 60);
}
