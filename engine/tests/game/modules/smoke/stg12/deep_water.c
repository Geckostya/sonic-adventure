/* modules/stg12/deep_water.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/deep_water.c"

#include "src/smoke/smoke.h"

TEST(shelter_deep_water_start_runs)
{
    smoke_run(shelter_deep_water_start, 60);
}
