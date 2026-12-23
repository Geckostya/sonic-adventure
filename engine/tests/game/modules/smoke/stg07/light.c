/* modules/stg07/light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/light.c"

#include "src/smoke/smoke.h"

TEST(ruin_light_step_runs)
{
    smoke_run(ruin_light_step, 60);
}

TEST(ruin_light_glow_step_runs)
{
    smoke_run(ruin_light_glow_step, 60);
}
