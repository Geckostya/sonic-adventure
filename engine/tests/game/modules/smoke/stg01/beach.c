/* modules/stg01/beach.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/beach.c"

#include "src/smoke/smoke.h"

TEST(beach_step_runs)
{
    smoke_run(beach_step, 60);
}

TEST(beach_sky_step_runs)
{
    smoke_run(beach_sky_step, 60);
}
