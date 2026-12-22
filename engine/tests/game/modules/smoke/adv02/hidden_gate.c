/* modules/adv02/hidden_gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/hidden_gate.c"

#include "src/smoke/smoke.h"

TEST(hidden_gate_step_runs)
{
    fault_zeros = 1;
    smoke_run(hidden_gate_step, 60);
}
