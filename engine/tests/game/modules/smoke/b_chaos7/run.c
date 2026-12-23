/* modules/b_chaos7/run.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/run.c"

#include "src/smoke/smoke.h"

TEST(chaos7_run_0_step_runs)
{
    smoke_run(chaos7_run_0_step, 60);
}

TEST(chaos7_run_1_step_runs)
{
    smoke_run(chaos7_run_1_step, 60);
}

TEST(chaos7_run_2_step_runs)
{
    smoke_run(chaos7_run_2_step, 60);
}
