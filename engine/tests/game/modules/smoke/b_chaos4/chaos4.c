/* modules/b_chaos4/chaos4.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/chaos4.c"

#include "src/smoke/smoke.h"

TEST(chaos4_step_runs)
{
    smoke_run(chaos4_step, 60);
}

TEST(chaos4_sky_step_runs)
{
    smoke_run(chaos4_sky_step, 60);
}
