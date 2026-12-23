/* modules/stg12/water.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/water.c"

#include "src/smoke/smoke.h"

TEST(shelter_water_start_runs)
{
    smoke_boot();
    shelter_water_start();
    smoke_frames(60);
}
