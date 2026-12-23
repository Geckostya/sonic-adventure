/* modules/stg09/water_drops.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/water_drops.c"

#include "src/smoke/smoke.h"

TEST(water_drops_step_runs)
{
    smoke_run(water_drops_step, 60);
}
