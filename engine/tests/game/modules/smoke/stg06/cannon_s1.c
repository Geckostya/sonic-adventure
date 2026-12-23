/* modules/stg06/cannon_s1.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/cannon_s1.c"

#include "src/smoke/smoke.h"

TEST(cannon_s1_step_runs)
{
    fault_zeros = 1;
    smoke_run(cannon_s1_step, 60);
}
