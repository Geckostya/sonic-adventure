/* modules/stg10/conveyor_belt.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/conveyor_belt.c"

#include "src/smoke/smoke.h"

TEST(conveyor_belt_step_runs)
{
    smoke_run(conveyor_belt_step, 60);
}
