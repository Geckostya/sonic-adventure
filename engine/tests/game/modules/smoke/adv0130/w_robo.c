/* modules/adv0130/w_robo.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0130/w_robo.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_w_robo_shadowed_step_runs)
{
    smoke_run(egg_carrier_w_robo_shadowed_step, 60);
}

TEST(egg_carrier_w_robo_step_runs)
{
    smoke_run(egg_carrier_w_robo_step, 60);
}
