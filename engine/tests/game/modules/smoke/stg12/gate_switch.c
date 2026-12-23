/* modules/stg12/gate_switch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/gate_switch.c"

#include "src/smoke/smoke.h"

TEST(gate_switch_step_runs)
{
    smoke_run(gate_switch_step, 60);
}
