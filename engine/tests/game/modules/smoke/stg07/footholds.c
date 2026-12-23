/* modules/stg07/footholds.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/footholds.c"

#include "src/smoke/smoke.h"

TEST(ruin_foothold_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_foothold_1_step, 60);
}

TEST(ruin_foothold_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_foothold_2_step, 60);
}

TEST(ruin_foothold_3_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_foothold_3_step, 60);
}

TEST(ruin_foothold_wall_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_foothold_wall_1_step, 60);
}

TEST(ruin_foothold_wall_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(ruin_foothold_wall_2_step, 60);
}
