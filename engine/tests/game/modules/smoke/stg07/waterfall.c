/* modules/stg07/waterfall.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/waterfall.c"

#include "src/smoke/smoke.h"

TEST(waterfall_step_runs)
{
    fault_zeros = 1;
    smoke_run(waterfall_step, 60);
}
