/* modules/adv00/shop2_fence.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shop2_fence.c"

#include "src/smoke/smoke.h"

TEST(shop2_fence_step_runs)
{
    fault_zeros = 1;
    smoke_run(shop2_fence_step, 60);
}
