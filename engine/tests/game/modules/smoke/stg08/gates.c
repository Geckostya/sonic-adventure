/* modules/stg08/gates.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/gates.c"

#include "src/smoke/smoke.h"

TEST(icecap_gate_step_runs)
{
    smoke_run(icecap_gate_step, 60);
}

TEST(icecap_gate_combo_step_runs)
{
    smoke_run(icecap_gate_combo_step, 60);
}
