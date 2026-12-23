/* modules/adv02/mystic_ruins.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/mystic_ruins.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_step_runs)
{
    fault_zeros = 1;
    smoke_run(mystic_ruins_step, 60);
}

TEST(mystic_ruins_sky_step_runs)
{
    smoke_run(mystic_ruins_sky_step, 60);
}
