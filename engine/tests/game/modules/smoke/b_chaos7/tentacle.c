/* modules/b_chaos7/tentacle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/tentacle.c"

#include "src/smoke/smoke.h"

TEST(chaos7_tentacle_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos7_tentacle_step, 60);
}
