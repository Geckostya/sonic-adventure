/* modules/minicart/arch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "minicart/arch.c"

#include "src/smoke/smoke.h"

TEST(arch_1_step_runs)
{
    smoke_run(arch_1_step, 60);
}

TEST(arch_2_step_runs)
{
    smoke_run(arch_2_step, 60);
}

TEST(light_1_step_runs)
{
    smoke_run(light_1_step, 60);
}

TEST(light_2_step_runs)
{
    smoke_run(light_2_step, 60);
}

TEST(pole_step_runs)
{
    smoke_run(pole_step, 60);
}
