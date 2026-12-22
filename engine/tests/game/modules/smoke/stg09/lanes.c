/* modules/stg09/lanes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/lanes.c"

#include "src/smoke/smoke.h"

TEST(lanes_step_runs)
{
    smoke_run(lanes_step, 60);
}

TEST(right_lane_step_runs)
{
    smoke_run(right_lane_step, 60);
}
