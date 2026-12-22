/* modules/stg10/updraft.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/updraft.c"

#include "src/smoke/smoke.h"

TEST(updraft_step_runs)
{
    fault_zeros = 1;
    smoke_run(updraft_step, 60);
}
