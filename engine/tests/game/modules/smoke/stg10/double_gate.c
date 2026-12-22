/* modules/stg10/double_gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/double_gate.c"

#include "src/smoke/smoke.h"

TEST(double_gate_step_runs)
{
    smoke_run(double_gate_step, 60);
}
