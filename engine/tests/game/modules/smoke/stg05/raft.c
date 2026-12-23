/* modules/stg05/raft.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/raft.c"

#include "src/smoke/smoke.h"

TEST(tomb_step_runs)
{
    smoke_run(tomb_step, 60);
}

TEST(chair_step_runs)
{
    smoke_run(chair_step, 60);
}

TEST(raft_step_runs)
{
    smoke_run(raft_step, 60);
}
