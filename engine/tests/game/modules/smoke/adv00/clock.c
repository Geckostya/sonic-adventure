/* modules/adv00/clock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/clock.c"

#include "src/smoke/smoke.h"

TEST(clock_step_runs)
{
    fault_zeros = 1;
    smoke_run(clock_step, 60);
}
