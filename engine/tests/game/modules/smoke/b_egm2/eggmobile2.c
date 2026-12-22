/* modules/b_egm2/eggmobile2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/eggmobile2.c"

#include "src/smoke/smoke.h"

TEST(eggmobile2_step_runs)
{
    smoke_run(eggmobile2_step, 60);
}

TEST(eggmobile2_sky_step_runs)
{
    smoke_run(eggmobile2_sky_step, 60);
}
