/* modules/stg01/crash.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/crash.c"

#include "src/smoke/smoke.h"

TEST(beach_crash_step_runs)
{
    fault_zeros = 1;
    smoke_run(beach_crash_step, 60);
}
