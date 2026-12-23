/* modules/stg04/fence.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/fence.c"

#include "src/smoke/smoke.h"

TEST(fence_step_runs)
{
    smoke_run(fence_step, 60);
}
