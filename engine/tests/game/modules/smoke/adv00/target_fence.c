/* modules/adv00/target_fence.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/target_fence.c"

#include "src/smoke/smoke.h"

TEST(target_fence_plain_init_runs)
{
    smoke_run(target_fence_plain_init, 60);
}

TEST(target_fence_init_runs)
{
    smoke_run(target_fence_init, 60);
}
