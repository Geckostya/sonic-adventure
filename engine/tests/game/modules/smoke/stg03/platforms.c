/* modules/stg03/platforms.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/platforms.c"

#include "src/smoke/smoke.h"

TEST(twinkle_float_step_runs)
{
    smoke_run(twinkle_float_step, 60);
}

TEST(twinkle_flyer_step_runs)
{
    smoke_run(twinkle_flyer_step, 60);
}

TEST(twinkle_foothold_step_runs)
{
    smoke_run(twinkle_foothold_step, 60);
}
