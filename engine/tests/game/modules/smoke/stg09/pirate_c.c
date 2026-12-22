/* modules/stg09/pirate_c.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/pirate_c.c"

#include "src/smoke/smoke.h"

TEST(pirate_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(pirate_c_step, 60);
}
