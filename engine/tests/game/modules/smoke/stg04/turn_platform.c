/* modules/stg04/turn_platform.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/turn_platform.c"

#include "src/smoke/smoke.h"

TEST(turn_platform_step_runs)
{
    smoke_run(turn_platform_step, 60);
}
