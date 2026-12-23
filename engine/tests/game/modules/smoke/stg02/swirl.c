/* modules/stg02/swirl.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/swirl.c"

#include "src/smoke/smoke.h"

TEST(windy_swirl_step_runs)
{
    smoke_run(windy_swirl_step, 60);
}
