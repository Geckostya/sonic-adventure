/* modules/stg04/fence_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/fence_2.c"

#include "src/smoke/smoke.h"

TEST(fence_2_step_runs)
{
    smoke_run(fence_2_step, 60);
}
