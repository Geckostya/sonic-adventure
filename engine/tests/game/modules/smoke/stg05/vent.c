/* modules/stg05/vent.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/vent.c"

#include "src/smoke/smoke.h"

TEST(mountain_vent_step_runs)
{
    smoke_run(mountain_vent_step, 60);
}
