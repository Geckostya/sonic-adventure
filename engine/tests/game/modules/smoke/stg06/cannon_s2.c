/* modules/stg06/cannon_s2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/cannon_s2.c"

#include "src/smoke/smoke.h"

TEST(cannon_s2_step_runs)
{
    fault_zeros = 1;
    smoke_run(cannon_s2_step, 60);
}
