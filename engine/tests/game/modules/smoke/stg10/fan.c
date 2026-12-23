/* modules/stg10/fan.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/fan.c"

#include "src/smoke/smoke.h"

TEST(final_fan_step_runs)
{
    smoke_run(final_fan_step, 60);
}
