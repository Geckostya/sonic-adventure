/* modules/b_egm1/eggmobile1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/eggmobile1.c"

#include "src/smoke/smoke.h"

TEST(eggmobile1_sky_step_runs)
{
    smoke_run(eggmobile1_sky_step, 60);
}

TEST(eggmobile1_step_runs)
{
    smoke_run(eggmobile1_step, 60);
}
