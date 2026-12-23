/* modules/stg05/propeller.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/propeller.c"

#include "src/smoke/smoke.h"

TEST(mountain_propeller_step_runs)
{
    fault_zeros = 1;
    smoke_run(mountain_propeller_step, 60);
}
