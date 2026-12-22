/* modules/stg10/side_arm_fixed.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/side_arm_fixed.c"

#include "src/smoke/smoke.h"

TEST(side_arm_fixed_step_runs)
{
    fault_zeros = 1;
    smoke_run(side_arm_fixed_step, 60);
}
