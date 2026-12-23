/* modules/stg04/green.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/green.c"

#include "src/smoke/smoke.h"

TEST(green_step_runs)
{
    smoke_run(green_step, 60);
}

TEST(green_a_step_runs)
{
    smoke_run(green_a_step, 60);
}

TEST(green_b_step_runs)
{
    smoke_run(green_b_step, 60);
}

TEST(green_d_step_runs)
{
    smoke_run(green_d_step, 60);
}

TEST(green_e_step_runs)
{
    smoke_run(green_e_step, 60);
}
