/* modules/adv0130/station.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0130/station.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_station_step_runs)
{
    fault_zeros = 1;
    smoke_run(egg_carrier_station_step, 60);
}
