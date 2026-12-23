/* modules/stg09/burst_statue.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/burst_statue.c"

#include "src/smoke/smoke.h"

TEST(sonic_statue_knuckles_step_runs)
{
    smoke_run(sonic_statue_knuckles_step, 60);
}

TEST(statue_shard_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(statue_shard_1_step, 60);
}

TEST(statue_shard_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(statue_shard_2_step, 60);
}

TEST(statue_shard_3_step_runs)
{
    fault_zeros = 1;
    smoke_run(statue_shard_3_step, 60);
}

TEST(statue_shard_4_step_runs)
{
    fault_zeros = 1;
    smoke_run(statue_shard_4_step, 60);
}

TEST(statue_shard_5_step_runs)
{
    fault_zeros = 1;
    smoke_run(statue_shard_5_step, 60);
}

TEST(statue_shard_6_step_runs)
{
    fault_zeros = 1;
    smoke_run(statue_shard_6_step, 60);
}

TEST(statue_collision_step_runs)
{
    smoke_run(statue_collision_step, 60);
}
