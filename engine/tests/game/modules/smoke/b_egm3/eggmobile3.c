/* modules/b_egm3/eggmobile3.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm3/eggmobile3.c"

#include "src/smoke/smoke.h"

TEST(eggmobile3_step_runs)
{
    fault_zeros = 1;
    smoke_run(eggmobile3_step, 60);
}

TEST(eggmobile3_sky_step_runs)
{
    smoke_run(eggmobile3_sky_step, 60);
}
