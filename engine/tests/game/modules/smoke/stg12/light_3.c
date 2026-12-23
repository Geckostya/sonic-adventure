/* modules/stg12/light_3.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/light_3.c"

#include "src/smoke/smoke.h"

TEST(shelter_light_3_step_runs)
{
    smoke_run(shelter_light_3_step, 60);
}
