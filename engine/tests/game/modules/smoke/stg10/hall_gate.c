/* modules/stg10/hall_gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/hall_gate.c"

#include "src/smoke/smoke.h"

TEST(hall_gate_step_runs)
{
    fault_zeros = 1;
    smoke_run(hall_gate_step, 60);
}
