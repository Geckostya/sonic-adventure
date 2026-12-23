/* modules/stg12/crane.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/crane.c"

#include "src/smoke/smoke.h"

TEST(shelter_crane_step_runs)
{
    fault_zeros = 1;
    smoke_run(shelter_crane_step, 60);
}
