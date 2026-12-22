/* modules/minicart/zone.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/zone.c"

#include "src/smoke/smoke.h"

TEST(goal_zone_step_runs)
{
    smoke_run(goal_zone_step, 60);
}

TEST(previous_zone_step_runs)
{
    smoke_run(previous_zone_step, 60);
}

TEST(next_zone_step_runs)
{
    smoke_run(next_zone_step, 60);
}
