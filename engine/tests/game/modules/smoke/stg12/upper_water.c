/* modules/stg12/upper_water.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/upper_water.c"

#include "src/smoke/smoke.h"

TEST(shelter_upper_water_start_runs)
{
    fault_zeros = 1;
    smoke_run(shelter_upper_water_start, 60);
}
