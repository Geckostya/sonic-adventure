/* modules/stg01/waterfall.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/waterfall.c"

#include "src/smoke/smoke.h"

TEST(beach_waterfall_step_runs)
{
    fault_zeros = 1;
    smoke_run(beach_waterfall_step, 60);
}
