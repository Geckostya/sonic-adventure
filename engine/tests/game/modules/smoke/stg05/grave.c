/* modules/stg05/grave.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/grave.c"

#include "src/smoke/smoke.h"

TEST(grave_step_runs)
{
    smoke_run(grave_step, 60);
}
