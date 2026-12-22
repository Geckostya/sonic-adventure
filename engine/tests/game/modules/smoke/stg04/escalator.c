/* modules/stg04/escalator.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/escalator.c"

#include "src/smoke/smoke.h"

TEST(escalator_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(escalator_1_step, 60);
}

TEST(escalator_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(escalator_2_step, 60);
}
