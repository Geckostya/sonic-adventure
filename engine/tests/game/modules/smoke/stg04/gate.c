/* modules/stg04/gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/gate.c"

#include "src/smoke/smoke.h"

TEST(highway_gate_step_runs)
{
    smoke_run(highway_gate_step, 60);
}

TEST(fence_ff_step_runs)
{
    smoke_run(fence_ff_step, 60);
}
