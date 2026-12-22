/* modules/stg09/ts_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/ts_door.c"

#include "src/smoke/smoke.h"

TEST(ts_door_step_runs)
{
    fault_zeros = 1;
    smoke_run(ts_door_step, 60);
}
