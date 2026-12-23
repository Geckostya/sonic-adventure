/* modules/stg12/handle_lift.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/handle_lift.c"

#include "src/smoke/smoke.h"

TEST(handle_lift_step_runs)
{
    smoke_run(handle_lift_step, 60);
}
