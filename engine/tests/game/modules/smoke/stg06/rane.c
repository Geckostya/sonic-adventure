/* modules/stg06/rane.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg06/rane.c"

#include "src/smoke/smoke.h"

TEST(rane_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(rane_a_step, 60);
}

TEST(rane_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(rane_b_step, 60);
}

TEST(rane_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(rane_c_step, 60);
}

TEST(rane_d_step_runs)
{
    fault_zeros = 1;
    smoke_run(rane_d_step, 60);
}

TEST(rane_e_step_runs)
{
    fault_zeros = 1;
    smoke_run(rane_e_step, 60);
}

TEST(rane_f_step_runs)
{
    fault_zeros = 1;
    smoke_run(rane_f_step, 60);
}

TEST(ana_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(ana_a_step, 60);
}

TEST(ana_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(ana_b_step, 60);
}
