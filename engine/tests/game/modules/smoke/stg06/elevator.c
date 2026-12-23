/* modules/stg06/elevator.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/elevator.c"

#include "src/smoke/smoke.h"

TEST(elevator_step_runs)
{
    smoke_run(elevator_step, 60);
}
