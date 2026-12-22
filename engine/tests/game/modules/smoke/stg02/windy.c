/* modules/stg02/windy.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/windy.c"

#include "src/smoke/smoke.h"

TEST(windy_step_runs)
{
    smoke_run(windy_step, 60);
}

TEST(windy_sky_step_runs)
{
    smoke_run(windy_sky_step, 60);
}
