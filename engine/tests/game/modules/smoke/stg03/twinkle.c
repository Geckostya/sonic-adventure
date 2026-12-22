/* modules/stg03/twinkle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/twinkle.c"

#include "src/smoke/smoke.h"

TEST(twinkle_step_runs)
{
    smoke_run(twinkle_step, 60);
}

TEST(twinkle_sky_step_runs)
{
    smoke_run(twinkle_sky_step, 60);
}
