/* modules/stg07/gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/gate.c"

#include "src/smoke/smoke.h"

TEST(ruin_gate_step_runs)
{
    smoke_run(ruin_gate_step, 60);
}
