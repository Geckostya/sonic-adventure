/* modules/stg05/rocker.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/rocker.c"

#include "src/smoke/smoke.h"

TEST(rocker_step_runs)
{
    smoke_run(rocker_step, 60);
}
