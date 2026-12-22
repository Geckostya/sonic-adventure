/* modules/stg09/fan.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/fan.c"

#include "src/smoke/smoke.h"

TEST(fan_step_runs)
{
    smoke_run(fan_step, 60);
}

TEST(fan_idle_runs)
{
    smoke_boot();
    fan_idle(0);
    smoke_frames(60);
}
