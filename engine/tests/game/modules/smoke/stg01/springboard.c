/* modules/stg01/springboard.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/springboard.c"

#include "src/smoke/smoke.h"

TEST(beach_springboard_step_runs)
{
    fault_zeros = 1;
    smoke_run(beach_springboard_step, 60);
}
