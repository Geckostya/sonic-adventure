/* modules/stg12/water_tank.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/water_tank.c"

#include "src/smoke/smoke.h"

TEST(water_tank_start_runs)
{
    fault_zeros = 1;
    smoke_run(water_tank_start, 60);
}
