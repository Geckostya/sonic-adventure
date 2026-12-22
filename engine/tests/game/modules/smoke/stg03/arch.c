/* modules/stg03/arch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/arch.c"

#include "src/smoke/smoke.h"

TEST(twinkle_arch_1_step_runs)
{
    smoke_run(twinkle_arch_1_step, 60);
}

TEST(twinkle_arch_2_step_runs)
{
    smoke_run(twinkle_arch_2_step, 60);
}

TEST(twinkle_light_1_step_runs)
{
    smoke_run(twinkle_light_1_step, 60);
}

TEST(twinkle_light_2_step_runs)
{
    smoke_run(twinkle_light_2_step, 60);
}

TEST(twinkle_pole_step_runs)
{
    smoke_run(twinkle_pole_step, 60);
}
