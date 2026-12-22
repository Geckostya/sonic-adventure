/* modules/stg12/crash_tv.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/crash_tv.c"

#include "src/smoke/smoke.h"

TEST(crash_tv_step_runs)
{
    smoke_run(crash_tv_step, 60);
}
