/* modules/adv0100/pool_water.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/pool_water.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_pool_water_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_carrier_pool_water_step, 60);
}
