/* modules/stg07/ruin.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/ruin.c"

#include "src/smoke/smoke.h"

TEST(ruin_step_runs)
{
    smoke_run(ruin_step, 60);
}

TEST(ruin_sky_step_runs)
{
    smoke_run(ruin_sky_step, 60);
}
