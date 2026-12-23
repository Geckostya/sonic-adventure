/* modules/stg12/shelter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/shelter.c"

#include "src/smoke/smoke.h"

TEST(shelter_step_runs)
{
    smoke_run(shelter_step, 60);
}

TEST(shelter_sky_step_runs)
{
    smoke_run(shelter_sky_step, 60);
}
