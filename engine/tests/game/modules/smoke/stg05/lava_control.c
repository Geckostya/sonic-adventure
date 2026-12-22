/* modules/stg05/lava_control.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/lava_control.c"

#include "src/smoke/smoke.h"

TEST(lava_control_step_runs)
{
    smoke_run(lava_control_step, 60);
}
