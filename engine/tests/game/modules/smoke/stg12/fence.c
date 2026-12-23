/* modules/stg12/fence.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/fence.c"

#include "src/smoke/smoke.h"

TEST(shelter_fence_step_runs)
{
    smoke_run(shelter_fence_step, 60);
}
