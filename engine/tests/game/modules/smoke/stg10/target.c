/* modules/stg10/target.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/target.c"

#include "src/smoke/smoke.h"

TEST(target_box_step_runs)
{
    fault_zeros = 1;
    smoke_run(target_box_step, 60);
}

TEST(moving_target_step_runs)
{
    smoke_run(moving_target_step, 60);
}

TEST(pop_up_target_step_runs)
{
    smoke_run(pop_up_target_step, 60);
}
