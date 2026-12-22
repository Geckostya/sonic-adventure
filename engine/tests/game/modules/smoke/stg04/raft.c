/* modules/stg04/raft.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/raft.c"

#include "src/smoke/smoke.h"

TEST(highway_raft_a_step_runs)
{
    smoke_run(highway_raft_a_step, 60);
}

TEST(highway_raft_c_step_runs)
{
    smoke_run(highway_raft_c_step, 60);
}

TEST(highway_raft_joint_step_runs)
{
    smoke_run(highway_raft_joint_step, 60);
}

TEST(heliport_light_step_runs)
{
    smoke_run(heliport_light_step, 60);
}
