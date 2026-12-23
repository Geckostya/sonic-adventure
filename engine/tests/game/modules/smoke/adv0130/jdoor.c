/* modules/adv0130/jdoor.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0130/jdoor.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_jdoor_step_runs)
{
    smoke_run(egg_carrier_jdoor_step, 60);
}

TEST(egg_carrier_jswitch_step_runs)
{
    smoke_run(egg_carrier_jswitch_step, 60);
}
