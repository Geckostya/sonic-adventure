/* modules/stg12/ornament_1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/ornament_1.c"

#include "src/smoke/smoke.h"

TEST(ornament_1_step_runs)
{
    smoke_run(ornament_1_step, 60);
}
