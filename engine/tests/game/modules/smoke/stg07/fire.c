/* modules/stg07/fire.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/fire.c"

#include "src/smoke/smoke.h"

TEST(ruin_fire_step_runs)
{
    smoke_run(ruin_fire_step, 60);
}
