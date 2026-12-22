/* modules/stg09/sling.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/sling.c"

#include "src/smoke/smoke.h"

TEST(sling_left_step_runs)
{
    fault_zeros = 1;
    smoke_run(sling_left_step, 60);
}

TEST(sling_right_step_runs)
{
    fault_zeros = 1;
    smoke_run(sling_right_step, 60);
}
