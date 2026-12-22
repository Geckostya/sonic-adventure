/* modules/stg04/group.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/group.c"

#include "src/smoke/smoke.h"

TEST(fence_group_step_runs)
{
    smoke_run(fence_group_step, 60);
}

TEST(curb_group_step_runs)
{
    smoke_run(curb_group_step, 60);
}

TEST(fence_2_group_step_runs)
{
    smoke_run(fence_2_group_step, 60);
}

TEST(pinpin_group_step_runs)
{
    smoke_run(pinpin_group_step, 60);
}

TEST(fence_ff_group_step_runs)
{
    smoke_run(fence_ff_group_step, 60);
}

TEST(raft_a_group_step_runs)
{
    fault_zeros = 1;
    smoke_run(raft_a_group_step, 60);
}

TEST(raft_c_group_step_runs)
{
    smoke_run(raft_c_group_step, 60);
}

TEST(green_a_group_step_runs)
{
    smoke_run(green_a_group_step, 60);
}

TEST(green_b_group_step_runs)
{
    smoke_run(green_b_group_step, 60);
}

TEST(green_d_group_step_runs)
{
    smoke_run(green_d_group_step, 60);
}

TEST(corner_light_group_step_runs)
{
    smoke_run(corner_light_group_step, 60);
}
