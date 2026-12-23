/* modules/adv0130/egg_carrier_inside.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0130/egg_carrier_inside.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_inside_sky_step_runs)
{
    smoke_run(egg_carrier_inside_sky_step, 60);
}

TEST(egg_carrier_inside_step_runs)
{
    smoke_run(egg_carrier_inside_step, 60);
}
