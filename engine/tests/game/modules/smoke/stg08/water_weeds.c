/* modules/stg08/water_weeds.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/water_weeds.c"

#include "src/smoke/smoke.h"

TEST(water_weed_a_step_runs)
{
    smoke_run(water_weed_a_step, 60);
}

TEST(water_weed_b_step_runs)
{
    smoke_run(water_weed_b_step, 60);
}
