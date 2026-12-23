/* modules/stg10/gate_b.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/gate_b.c"

#include "src/smoke/smoke.h"

TEST(gate_b_step_runs)
{
    smoke_run(gate_b_step, 60);
}
