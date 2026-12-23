/* modules/stg06/robo.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/robo.c"

#include "src/smoke/smoke.h"

TEST(robo_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(robo_a_step, 60);
}

TEST(robo_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(robo_b_step, 60);
}

TEST(buket_step_runs)
{
    smoke_run(buket_step, 60);
}

TEST(box_step_runs)
{
    smoke_run(box_step, 60);
}

TEST(ueki_step_runs)
{
    smoke_run(ueki_step, 60);
}
