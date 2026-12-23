/* modules/stg05/light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/light.c"

#include "src/smoke/smoke.h"

TEST(mountain_light_step_runs)
{
    smoke_run(mountain_light_step, 60);
}

TEST(mountain_light_b_step_runs)
{
    smoke_run(mountain_light_b_step, 60);
}
