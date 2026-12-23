/* modules/stg12/gear_1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/gear_1.c"

#include "src/smoke/smoke.h"

TEST(gear_1_step_runs)
{
    smoke_run(gear_1_step, 60);
}
