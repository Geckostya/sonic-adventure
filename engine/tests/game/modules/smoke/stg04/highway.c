/* modules/stg04/highway.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/highway.c"

#include "src/smoke/smoke.h"

TEST(highway_step_runs)
{
    smoke_run(highway_step, 60);
}

TEST(highway_sky_step_runs)
{
    smoke_run(highway_sky_step, 60);
}
