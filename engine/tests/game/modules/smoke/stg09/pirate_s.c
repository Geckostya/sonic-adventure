/* modules/stg09/pirate_s.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/pirate_s.c"

#include "src/smoke/smoke.h"

TEST(pirate_s_step_runs)
{
    fault_zeros = 1;
    smoke_run(pirate_s_step, 60);
}
