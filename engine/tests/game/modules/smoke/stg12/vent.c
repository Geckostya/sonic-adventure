/* modules/stg12/vent.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/vent.c"

#include "src/smoke/smoke.h"

TEST(vent_step_runs)
{
    smoke_run(vent_step, 60);
}
