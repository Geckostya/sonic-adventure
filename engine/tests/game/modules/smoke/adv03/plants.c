/* modules/adv03/plants.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/plants.c"

#include "src/smoke/smoke.h"

TEST(shida_step_runs)
{
    smoke_run(shida_step, 60);
}

TEST(sotetsu_step_runs)
{
    smoke_run(sotetsu_step, 60);
}
