/* modules/adv0100/palm_base.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/palm_base.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_palm_base_step_runs)
{
    smoke_run(egg_carrier_palm_base_step, 60);
}
