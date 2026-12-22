/* modules/stg04/crane.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/crane.c"

#include "src/smoke/smoke.h"

TEST(crane_step_runs)
{
    fault_zeros = 1;
    smoke_run(crane_step, 60);
}
