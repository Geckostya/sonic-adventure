/* modules/stg12/handle_meter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/handle_meter.c"

#include "src/smoke/smoke.h"

TEST(handle_meter_step_runs)
{
    smoke_run(handle_meter_step, 60);
}
