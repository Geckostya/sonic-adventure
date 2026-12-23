/* modules/stg02/debris.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/debris.c"

#include "src/smoke/smoke.h"

TEST(windy_tornado_debris_step_runs)
{
    smoke_run(windy_tornado_debris_step, 60);
}

TEST(windy_haze_step_runs)
{
    smoke_run(windy_haze_step, 60);
}

TEST(windy_tornado_spiral_step_runs)
{
    smoke_run(windy_tornado_spiral_step, 60);
}

TEST(windy_dust_source_step_runs)
{
    smoke_run(windy_dust_source_step, 60);
}
