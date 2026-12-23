/* modules/stg12/lower_water.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/lower_water.c"

#include "src/smoke/smoke.h"

TEST(shelter_lower_water_start_runs)
{
    fault_zeros = 1;
    smoke_run(shelter_lower_water_start, 60);
}
