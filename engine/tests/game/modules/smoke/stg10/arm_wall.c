/* modules/stg10/arm_wall.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/arm_wall.c"

#include "src/smoke/smoke.h"

TEST(arm_wall_step_runs)
{
    smoke_run(arm_wall_step, 60);
}
