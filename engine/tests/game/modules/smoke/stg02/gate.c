/* modules/stg02/gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/gate.c"

#include "src/smoke/smoke.h"

TEST(windy_gate_step_runs)
{
    smoke_run(windy_gate_step, 60);
}
