/* modules/stg04/clock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/clock.c"

#include "src/smoke/smoke.h"

TEST(highway_clock_step_runs)
{
    smoke_run(highway_clock_step, 60);
}
