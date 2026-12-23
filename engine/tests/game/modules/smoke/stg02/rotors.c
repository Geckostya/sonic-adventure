/* modules/stg02/rotors.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/rotors.c"

#include "src/smoke/smoke.h"

TEST(windy_fence_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_fence_c_step, 60);
}

TEST(windy_propeller_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_propeller_a_step, 60);
}

TEST(windy_propeller_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_propeller_b_step, 60);
}

TEST(windy_big_flower_step_runs)
{
    fault_zeros = 1;
    smoke_run(windy_big_flower_step, 60);
}

TEST(windy_hasie_step_runs)
{
    smoke_run(windy_hasie_step, 60);
}
