/* modules/stg10/up_arm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/up_arm.c"

#include "src/smoke/smoke.h"

TEST(up_arm_step_runs)
{
    smoke_run(up_arm_step, 60);
}
