/* modules/stg12/robo_tv.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/robo_tv.c"

#include "src/smoke/smoke.h"

TEST(robo_tv_step_runs)
{
    fault_zeros = 1;
    smoke_run(robo_tv_step, 60);
}
