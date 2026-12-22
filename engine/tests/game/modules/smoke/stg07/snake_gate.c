/* modules/stg07/snake_gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/snake_gate.c"

#include "src/smoke/smoke.h"

TEST(snake_gate_step_runs)
{
    fault_zeros = 1;
    smoke_run(snake_gate_step, 60);
}
