/* modules/stg10/conveyor_stop.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/conveyor_stop.c"

#include "src/smoke/smoke.h"

TEST(conveyor_stop_step_runs)
{
    fault_zeros = 1;
    smoke_run(conveyor_stop_step, 60);
}
