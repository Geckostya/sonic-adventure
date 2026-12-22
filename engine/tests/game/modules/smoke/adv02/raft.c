/* modules/adv02/raft.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/raft.c"

#include "src/smoke/smoke.h"

TEST(raft_step_runs)
{
    smoke_run(raft_step, 60);
}
