/* modules/stg09/water_spray.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/water_spray.c"

#include "src/smoke/smoke.h"

TEST(water_spray_step_runs)
{
    smoke_run(water_spray_step, 60);
}
