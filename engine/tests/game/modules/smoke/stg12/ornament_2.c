/* modules/stg12/ornament_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/ornament_2.c"

#include "src/smoke/smoke.h"

TEST(ornament_2_step_runs)
{
    smoke_run(ornament_2_step, 60);
}
