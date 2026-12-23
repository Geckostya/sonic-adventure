/* modules/stg10/gate_f.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/gate_f.c"

#include "src/smoke/smoke.h"

TEST(gate_f_step_runs)
{
    smoke_run(gate_f_step, 60);
}
