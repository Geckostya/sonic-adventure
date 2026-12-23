/* modules/stg09/kaz.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/kaz.c"

#include "src/smoke/smoke.h"

TEST(kaz_b_step_runs)
{
    smoke_run(kaz_b_step, 60);
}

TEST(kaz_c_step_runs)
{
    smoke_run(kaz_c_step, 60);
}

TEST(kaz_d_step_runs)
{
    smoke_run(kaz_d_step, 60);
}

TEST(kaz_e_step_runs)
{
    smoke_run(kaz_e_step, 60);
}

TEST(kaz_f_step_runs)
{
    smoke_run(kaz_f_step, 60);
}

TEST(kaz_g_step_runs)
{
    smoke_run(kaz_g_step, 60);
}

TEST(kaz_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(kaz_a_step, 60);
}
