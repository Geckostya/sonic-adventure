/* modules/stg12/gate_2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/gate_2.c"

#include "src/smoke/smoke.h"

TEST(gate_2_step_runs)
{
    smoke_run(gate_2_step, 60);
}

TEST(gate_13_step_runs)
{
    smoke_run(gate_13_step, 60);
}
