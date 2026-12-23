/* modules/stg09/tube.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/tube.c"

#include "src/smoke/smoke.h"

TEST(tube_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(tube_a_step, 60);
}

TEST(tube_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(tube_b_step, 60);
}

TEST(tube_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(tube_c_step, 60);
}
