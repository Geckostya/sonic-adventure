/* modules/stg04/street_plant_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/street_plant_2.c"

#include "src/smoke/smoke.h"

TEST(street_plant_2_step_runs)
{
    smoke_run(street_plant_2_step, 60);
}
