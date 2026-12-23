/* modules/stg09/roll_up.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/roll_up.c"

#include "src/smoke/smoke.h"

TEST(roll_up_right_step_runs)
{
    fault_zeros = 1;
    smoke_run(roll_up_right_step, 60);
}

TEST(roll_up_left_step_runs)
{
    fault_zeros = 1;
    smoke_run(roll_up_left_step, 60);
}

TEST(roll_down_left_step_runs)
{
    fault_zeros = 1;
    smoke_run(roll_down_left_step, 60);
}
