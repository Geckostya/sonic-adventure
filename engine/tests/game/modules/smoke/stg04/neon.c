/* modules/stg04/neon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/neon.c"

#include "src/smoke/smoke.h"

TEST(neon_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(neon_1_step, 60);
}

TEST(neon_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(neon_2_step, 60);
}

TEST(neon_3_step_runs)
{
    fault_zeros = 1;
    smoke_run(neon_3_step, 60);
}

TEST(neon_4_step_runs)
{
    fault_zeros = 1;
    smoke_run(neon_4_step, 60);
}
