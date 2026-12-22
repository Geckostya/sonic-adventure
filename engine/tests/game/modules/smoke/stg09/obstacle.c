/* modules/stg09/obstacle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/obstacle.c"

#include "src/smoke/smoke.h"

TEST(obstacle_left_step_runs)
{
    smoke_run(obstacle_left_step, 60);
}

TEST(obstacle_right_step_runs)
{
    smoke_run(obstacle_right_step, 60);
}
