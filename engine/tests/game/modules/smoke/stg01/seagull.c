/* modules/stg01/seagull.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/seagull.c"

#include "src/smoke/smoke.h"

TEST(beach_seagull_step_runs)
{
    fault_zeros = 1;
    smoke_run(beach_seagull_step, 60);
}

TEST(beach_seagull_l_step_runs)
{
    smoke_run(beach_seagull_l_step, 60);
}
