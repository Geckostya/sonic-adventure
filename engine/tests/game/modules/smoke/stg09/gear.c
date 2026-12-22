/* modules/stg09/gear.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/gear.c"

#include "src/smoke/smoke.h"

TEST(gear_step_runs)
{
    smoke_run(gear_step, 60);
}
