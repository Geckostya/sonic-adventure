/* modules/stg12/gate_side.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/gate_side.c"

#include "src/smoke/smoke.h"

TEST(gate_side_step_runs)
{
    smoke_run(gate_side_step, 60);
}
