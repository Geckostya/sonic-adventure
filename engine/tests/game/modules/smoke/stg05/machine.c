/* modules/stg05/machine.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/machine.c"

#include "src/smoke/smoke.h"

TEST(mountain_machine_step_runs)
{
    smoke_run(mountain_machine_step, 60);
}
