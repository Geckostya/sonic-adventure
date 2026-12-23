/* modules/stg09/water_spray2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/water_spray2.c"

#include "src/smoke/smoke.h"

TEST(water_spray2_step_runs)
{
    smoke_run(water_spray2_step, 60);
}
