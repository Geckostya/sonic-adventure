/* modules/stg07/tap.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/tap.c"

#include "src/smoke/smoke.h"

TEST(tap_step_runs)
{
    fault_zeros = 1;
    smoke_run(tap_step, 60);
}
