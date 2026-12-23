/* modules/stg12/stairs.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/stairs.c"

#include "src/smoke/smoke.h"

TEST(stairs_step_runs)
{
    fault_zeros = 1;
    smoke_run(stairs_step, 60);
}
