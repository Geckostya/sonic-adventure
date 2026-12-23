/* modules/minicart/start_robot.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/start_robot.c"

#include "src/smoke/smoke.h"

TEST(start_robot_step_runs)
{
    smoke_run(start_robot_step, 60);
}
