/* modules/stg03/doors.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/doors.c"

#include "src/smoke/smoke.h"

TEST(door_step_runs)
{
    smoke_run(door_step, 60);
}

TEST(door_b_step_runs)
{
    smoke_run(door_b_step, 60);
}

TEST(double_door_step_runs)
{
    fault_zeros = 1;
    smoke_run(double_door_step, 60);
}
