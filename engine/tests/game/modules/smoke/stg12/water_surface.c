/* modules/stg12/water_surface.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/water_surface.c"

#include "src/smoke/smoke.h"

TEST(shelter_water_surface_start_runs)
{
    fault_zeros = 1;
    smoke_run(shelter_water_surface_start, 60);
}
