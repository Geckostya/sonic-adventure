/* modules/adv0100/monorail.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/monorail.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_monorail_step_runs)
{
    smoke_run(egg_carrier_monorail_step, 60);
}
