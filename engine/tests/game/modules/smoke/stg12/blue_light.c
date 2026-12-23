/* modules/stg12/blue_light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/blue_light.c"

#include "src/smoke/smoke.h"

TEST(shelter_blue_light_step_runs)
{
    fault_zeros = 1;
    smoke_run(shelter_blue_light_step, 60);
}
