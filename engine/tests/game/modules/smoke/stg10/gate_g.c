/* modules/stg10/gate_g.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/gate_g.c"

#include "src/smoke/smoke.h"

TEST(gate_g_step_runs)
{
    smoke_run(gate_g_step, 60);
}
