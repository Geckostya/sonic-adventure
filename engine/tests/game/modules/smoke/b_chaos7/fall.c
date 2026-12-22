/* modules/b_chaos7/fall.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/fall.c"

#include "src/smoke/smoke.h"

TEST(chaos7_fall_0_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_fall_0_step, 60);
}
