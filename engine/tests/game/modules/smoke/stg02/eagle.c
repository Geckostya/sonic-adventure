/* modules/stg02/eagle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/eagle.c"

#include "src/smoke/smoke.h"

TEST(windy_eagle_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_eagle_step, 60);
}
