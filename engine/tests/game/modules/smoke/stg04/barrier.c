/* modules/stg04/barrier.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/barrier.c"

#include "src/smoke/smoke.h"

TEST(barrier_step_runs)
{
    fault_zeros = 1;
    smoke_run(barrier_step, 60);
}
