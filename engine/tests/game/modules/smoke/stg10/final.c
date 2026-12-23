/* modules/stg10/final.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/final.c"

#include "src/smoke/smoke.h"

TEST(final_step_runs)
{
    smoke_run(final_step, 60);
}

TEST(final_sky_step_runs)
{
    smoke_run(final_sky_step, 60);
}

TEST(final_light_step_runs)
{
    smoke_run(final_light_step, 60);
}
