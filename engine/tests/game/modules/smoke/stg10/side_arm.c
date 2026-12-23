/* modules/stg10/side_arm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/side_arm.c"

#include "src/smoke/smoke.h"

TEST(side_arm_step_runs)
{
    smoke_run(side_arm_step, 60);
}
